"""Acelerador de comprensiones.

Compila la expresión y el filtro de una comprensión a un bytecode que
ejecuta la VM de C++. Si algo no es compilable, devuelve None y el
llamador cae al intérprete lento.
"""
from __future__ import annotations
from typing import TYPE_CHECKING, Any
import engine.HSCE as cas
import models

if TYPE_CHECKING:
    from interpreter import Interpreter


# Cache de compilaciones: el mismo AST recompilado cuesta ~50 µs,
# pero en bucles que evalúan la misma comprensión muchas veces se nota.
_COMPILE_CACHE: dict[int, Any] = {}


def _op(name: str) -> int:
    return getattr(cas, name)


_BINOP_MAP = {
    "add": "OP_ADD", "sub": "OP_SUB", "mul": "OP_MUL",
    "div": "OP_DIV", "pow": "OP_POW", "mod": "OP_MOD",
    "less": "OP_LT", "lessEqual": "OP_LE",
    "greater": "OP_GT", "greaterEqual": "OP_GE",
    "equal": "OP_EQ", "nEqual": "OP_NE",
    "and": "OP_AND", "or": "OP_OR",
}

_UNOP_MAP = {
    "neg": "OP_NEG",
    "sqrt": "OP_SQRT",  # tratado aparte
}


def _compile_expr(node, var_slots, scope, interpreter):
    out: list[tuple[int, float, int]] = []

    def emit(op_name: str, val: float = 0.0, arg: int = 0):
        out.append((_op(op_name), val, arg))

    def recur(n: dict[str, Any]) -> bool:
        t = n["type"]

        if t == "number":
            emit("OP_PUSH", float(n["value"]))
            return True

        if t == "id":
            name = n["value"]
            # 1) ¿Es una variable de iteración? → slot
            if name in var_slots:
                emit("OP_LOAD_TUPLE", 0.0, var_slots[name])
                return True
            # 2) ¿Es una constante numérica del scope? → PUSH
            try:
                value = scope.get_value(name, interpreter)
            except NameError:
                return False
            if isinstance(value, cas.Arithmetics) and value.is_numeric():
                emit("OP_PUSH", value.to_double())
                return True
            return False  # variable simbólica → fallback

        if t == "binaryOperation":
            if not recur(n["leftValue"]): return False
            if not recur(n["rightValue"]): return False
            op = _BINOP_MAP.get(n["operation"])
            if op is None: return False
            emit(op)
            return True

        if t == "unaryOperation":
            op = n["operation"]
            if op == "pos": return recur(n["value"])
            if op == "neg":
                if not recur(n["value"]): return False
                emit("OP_NEG")
                return True
            if op == "sqrt":
                if not recur(n["value"]): return False
                emit("OP_PUSH", 0.5)
                emit("OP_POW")
                return True
            return False

        if t == "abs":
            if not recur(n["value"]): return False
            emit("OP_ABS")
            return True

        return False

    if not recur(node):
        return None
    emit("OP_HALT")
    return out


def _compile_body(node, var_slots, scope, interpreter):
    if node["type"] == "tuple":
        values = node["values"]
        code: list = []
        for v in values:
            c = _compile_expr(v, var_slots, scope, interpreter)
            if c is None:
                return None
            if c and c[-1][0] == _op("OP_HALT"):
                code.extend(c[:-1])
            else:
                code.extend(c)
        code.append((_op("OP_HALT"), 0.0, 0))
        return code, len(values)

    c = _compile_expr(node, var_slots, scope, interpreter)
    if c is None:
        return None
    return c, 1


def _extract_values(value: object, component_count: int):
    """Extrae los valores de un set/tuple/list/range y los aplana a
    una lista plana de floats.

    Retorna (values, component_count) o None si no se puede.
    """
    try:

        if isinstance(value, cas.NumericArray):
            if value.component_count() == component_count:
                return value.data()
            return None

        if isinstance(value, cas.FiniteSet):
            items = list(value)
        elif isinstance(value, cas.TupleExpr):
            items = [
                value.extract(i)
                for i in range(int(value.cardinality().to_double()))
            ]
        elif isinstance(value, models.HezaList):
            items = value.to_list()
        else:
            return None
    except Exception:
        return None

    flat: list[float] = []
    for item in items:
        if component_count == 1:
            if not isinstance(item, cas.Arithmetics) or not item.is_numeric():
                return None
            flat.append(item.to_double())
        else:
            if not isinstance(item, cas.TupleExpr):
                return None
            if int(item.cardinality().to_double()) != component_count:
                return None
            for j in range(component_count):
                comp = item.extract(j)
                if not isinstance(comp, cas.Arithmetics) or not comp.is_numeric():
                    return None
                flat.append(comp.to_double())

    return flat


def try_accelerate(node: dict[str, Any], scope, interpreter) -> object | None:
    """Intenta ejecutar una comprensión por C++.

    Retorna el resultado (FiniteSet/HezaList/TupleExpr) o None si no
    se puede acelerar (el llamador debe hacer fallback).
    """


    node_type = node.get("type")
    if node_type not in ("transformation", "filter"):
        return None

    # 1. Evaluar el set (esto sí es Python, pero se hace UNA vez)
    from utils.evaluator import evaluate_node_from_scope
    try:
        set_value = evaluate_node_from_scope(node["set"], scope, interpreter)
    except Exception as _:
        return None

    # 2. Determinar descomposición
    descompose = node["descompose"]
    if descompose["type"] == "normal":
        var_names = descompose["vars"]
        component_count = 1
        var_slots = {var_names[0]: 0}
    elif descompose["type"] == "tuple":
        var_names = descompose["vars"]
        component_count = len(var_names)
        var_slots = {name: i for i, name in enumerate(var_names)}
    else:
        return None

    # 3. Extraer valores (aplanados) del set
    extracted = _extract_values(set_value, component_count)
    if extracted is None:
        return None
    values, _ = extracted, component_count

    # 4. Compilar el cuerpo (o la condición, si es filter)
    if node_type == "transformation":
        compiled = _compile_body(node["expresion"], var_slots, scope, interpreter)
        if compiled is None:
            return None
        body_code, tuple_size = compiled
        filter_code = []
        if node.get("condition") and not _is_trivially_true(node["condition"]):
            fc = _compile_expr(node["condition"], var_slots, scope, interpreter)
            if fc is None:
                return None
            filter_code = fc
    else:  # filter
        body_code = []
        for i in range(component_count):
            body_code.append((_op("OP_LOAD_TUPLE"), 0.0, i))
        body_code.append((_op("OP_HALT"), 0.0, 0))
        tuple_size = component_count
        
        fc = _compile_expr(node["condition"], var_slots, scope, interpreter)
        if fc is None:
            return None
        filter_code = fc


    dedupe = (node.get("format") == "set")
    try:
        raw = cas.run_comprehension(
            values=values,
            component_count=component_count,
            body_code=[cas._Instr(*c) for c in body_code],
            filter_code=[cas._Instr(*c) for c in filter_code],
            tuple_size=tuple_size,
            dedupe=dedupe,
            return_numeric=True
        )

    except Exception as _:
        return None

    fmt = node.get("format", "set")

    if fmt == "tuple":
        return raw.to_tuple_expr()
    
    return raw


def _is_trivially_true(node: dict[str, Any]) -> bool:
    return node.get("type") == "bool" and node.get("value") is True