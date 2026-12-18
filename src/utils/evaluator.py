import math
from typing import TYPE_CHECKING, Any

import engine.HSCE as cas
from .funs import _finite_integer
import models

_DIRECT_BUILTIN_CALLS = {
    "solveSOR",
    "solveLinear",
    "solveFlow",
    "GArea", "GBand", "GStairs", "GParametric2D",
    "GLines", "GStems", "GHistogram", "GErrorBars",
    "slider", "slider_int", "check", "combo", "controls",
    "G2D", "GBars", "GScatter", "section", "plot", "graph", "style",
    "GMatrix", "GHeatmap", "GSparseMatrix", "GContour",
    "GLine3D", "GScatter3D", "GSurface3D", "GParametric3D",
    "GSurfaceFn3D", "GVectorField", "GNetwork",
    "GPolar", "GContourFilled", "GBoxPlot", "GViolin", "GHistogram2D",
    "GAnnotated", "GPie", "GImage", "GQuiverFromFn", "GStreamlines",
    "GWireframe", "GWireframeFn", "GScatter3DColor", "GBars3D", "GPolarBars",
    "GRefLine", "GRefRegion", "on_y2",
}

if TYPE_CHECKING:
    from interpreter import Interpreter

_ACCELERATOR_ENABLE = True

def set_accelerator(enabled: bool) -> None:
    global _ACCELERATOR_ENABLE
    _ACCELERATOR_ENABLE = bool(enabled)

def get_accelerator() -> bool:
    return _ACCELERATOR_ENABLE


def _number(value: object) -> float:
    if not isinstance(value, cas.Arithmetics) or not value.is_numeric():
        raise TypeError("Se esperaba un valor numérico")
    return value.to_double()


def _tuple_values(value: cas.TupleExpr) -> list[object]:
    return [
        value.extract(index)
        for index in range(int(value.cardinality().to_double()))
    ]


def _matrix_rows(value: cas.TupleExpr) -> list[list[object]] | None:
    values = _tuple_values(value)
    if not values or not any(isinstance(item, cas.TupleExpr) for item in values):
        return None
    if not all(isinstance(item, cas.TupleExpr) for item in values):
        raise TypeError("Una matriz debe contener únicamente filas-tupla")
    rows = []
    for item in values:
        if not isinstance(item, cas.TupleExpr):
            raise TypeError("Una matriz debe contener únicamente filas-tupla")
        rows.append(_tuple_values(item))
    if any(isinstance(cell, cas.TupleExpr) for row in rows for cell in row):
        raise ValueError("Solo se admiten vectores y matrices de dos dimensiones")
    width = len(rows[0])
    if any(len(row) != width for row in rows):
        raise ValueError("Todas las filas de la matriz deben tener la misma longitud")
    return rows


def _validate_tuple_arithmetic(value: cas.TupleExpr) -> None:
    rows = _matrix_rows(value)
    components = (
        [component for row in rows for component in row]
        if rows is not None
        else _tuple_values(value)
    )
    if not all(isinstance(component, cas.Arithmetics) for component in components):
        raise TypeError("El álgebra de tuplas requiere componentes aritméticos")


def _tuple_map(value: cas.TupleExpr, scalar: object, operation: str) -> cas.TupleExpr:
    _validate_tuple_arithmetic(value)
    return cas.TupleExpr([
        _tuple_map(item, scalar, operation)
        if isinstance(item, cas.TupleExpr)
        else binary_operation(item, scalar, operation)
        for item in _tuple_values(value)
    ])


def _tuple_binary(
    left: cas.TupleExpr, right: cas.TupleExpr, operation: str
) -> cas.TupleExpr:
    _validate_tuple_arithmetic(left)
    _validate_tuple_arithmetic(right)
    left_values, right_values = _tuple_values(left), _tuple_values(right)
    if len(left_values) != len(right_values):
        raise ValueError(f"La operación {operation} requiere tuplas de igual forma")
    left_rows, right_rows = _matrix_rows(left), _matrix_rows(right)
    if (left_rows is None) != (right_rows is None):
        raise ValueError(f"La operación {operation} requiere tuplas de igual forma")
    if left_rows is not None and right_rows is not None:
        if len(left_rows) != len(right_rows) or len(left_rows[0]) != len(right_rows[0]):
            raise ValueError(f"La operación {operation} requiere matrices de igual forma")
    return cas.TupleExpr([
        binary_operation(a, b, operation)
        for a, b in zip(left_values, right_values)
    ])


def _dot_product(left: list[object], right: list[object]) -> object:
    if len(left) != len(right):
        raise ValueError("El producto punto requiere tuplas de igual longitud")
    if not all(
        isinstance(value, cas.Arithmetics)
        for value in (*left, *right)
    ):
        raise TypeError("El producto punto requiere componentes de valor numérico")
    result: object = cas.Number(0)
    for left_value, right_value in zip(left, right):
        result = binary_operation(
            result,
            binary_operation(left_value, right_value, "mul"),
            "add",
        )
    return result


def _vector_norm(value: object) -> cas.Arithmetics:
    if not isinstance(value, cas.TupleExpr):
        raise TypeError("La norma euclídea requiere un vector")
    if _matrix_rows(value) is not None:
        raise TypeError("La norma euclídea solo está definida aquí para vectores")

    components = _tuple_values(value)
    if not all(isinstance(component, cas.Arithmetics) for component in components):
        raise TypeError("La norma euclídea requiere componentes aritméticos")

    squared_norm: cas.Arithmetics = cas.Number(0)
    for component in components:
        squared_norm = binary_operation(
            squared_norm,
            binary_operation(component, component, "mul"),
            "add",
        )
    return (squared_norm ** cas.Number(0.5)).simplify()


def _matrix_determinant(value: object) -> cas.Arithmetics:
    if not isinstance(value, cas.TupleExpr):
        raise TypeError("det requiere una matriz cuadrada")
    rows = _matrix_rows(value)
    if rows is None or not rows or len(rows) != len(rows[0]):
        raise ValueError("det requiere una matriz cuadrada no vacía")
    if not all(
        isinstance(component, cas.Arithmetics)
        for row in rows
        for component in row
    ):
        raise TypeError("det requiere componentes aritméticos")

    def expand(matrix: list[list[object]]) -> cas.Arithmetics:
        size = len(matrix)
        if size == 1:
            component = matrix[0][0]
            if not isinstance(component, cas.Arithmetics):
                raise TypeError("det requiere componentes aritméticos")
            return component

        result: cas.Arithmetics = cas.Number(0)
        for column, component in enumerate(matrix[0]):
            minor = [
                row[:column] + row[column + 1:]
                for row in matrix[1:]
            ]
            term = binary_operation(component, expand(minor), "mul")
            result = binary_operation(
                result,
                term,
                "add" if column % 2 == 0 else "sub",
            )
        return result

    return expand(rows)


def _set_values(value: cas.FiniteSet) -> list[object]:
    return list(value)


def _sequence_values(value: object, operation: str) -> list[object]:
    if isinstance(value, cas.FiniteSet):
        return _set_values(value)
    if isinstance(value, cas.TupleExpr):
        return _tuple_values(value)
    if isinstance(value, models.HezaList):
        return value.to_list()
    if isinstance(value, cas.NumericArray):
        return value.to_list()
    raise TypeError(f"{operation} requiere un conjunto, una lista o una tupla")

def _is_sequence(value: object) -> bool:
    """True si el valor es un contenedor secuencial."""
    return isinstance(value, (
        cas.FiniteSet, cas.TupleExpr, models.HezaList, cas.NumericArray
    ))


def _sequence_len(value: object) -> int:
    if isinstance(value, cas.NumericArray):
        return value.size()
    if isinstance(value, cas.FiniteSet):
        return int(value.cardinality().to_double())
    if isinstance(value, cas.TupleExpr):
        return int(value.cardinality().to_double())
    if isinstance(value, models.HezaList):
        return len(value)
    raise TypeError(f"Se esperaba una secuencia y se recibió {type(value).__name__}")


def _sequence_get(value: object, index: int) -> object:
    """Acceso por índice sin materializar el contenedor completo."""
    if isinstance(value, cas.NumericArray):
        return value[index]
    if isinstance(value, cas.FiniteSet):
        return list(value)[index]
    if isinstance(value, cas.TupleExpr):
        return value.extract(index)
    if isinstance(value, models.HezaList):
        return value[index]
    raise TypeError(f"Acceso por índice no soportado para {type(value).__name__}")


def _sequence_iter(value: object):
    """Itera sin materializar cuando sea posible."""
    if isinstance(value, cas.NumericArray):
        for i in range(value.size()):
            yield value[i]
    elif isinstance(value, cas.FiniteSet):
        yield from value
    elif isinstance(value, cas.TupleExpr):
        n = int(value.cardinality().to_double())
        for i in range(n):
            yield value.extract(i)
    elif isinstance(value, models.HezaList):
        yield from value
    else:
        raise TypeError(f"Iteración no soportada para {type(value).__name__}")


def _as_numeric_flat(value: object):
    """Retorna (list[float], component_count) si el contenedor es numérico puro.
    Retorna None en otro caso. NO materializa si ya es NumericArray."""
    if isinstance(value, cas.NumericArray):
        return value.data(), value.component_count()
    items = None
    if isinstance(value, cas.FiniteSet):
        items = list(value)
    elif isinstance(value, models.HezaList):
        items = value.to_list()
    elif isinstance(value, cas.TupleExpr):
        n = int(value.cardinality().to_double())
        items = [value.extract(i) for i in range(n)]
    if items is None:
        return None
    if not all(isinstance(x, cas.Arithmetics) and x.is_numeric() for x in items):
        return None
    return [x.to_double() for x in items], 1 # type: ignore


def _build_sequence(items: list, hint: type) -> object:
    """Reconstruye una secuencia del tipo `hint` a partir de una lista de elementos."""
    if hint is cas.NumericArray:
        flat = []
        for x in items:
            if isinstance(x, cas.Arithmetics) and x.is_numeric():
                flat.append(x.to_double())
            else:
                return models.HezaList(items)
        return cas.NumericArray(flat, 1)
    if hint is cas.FiniteSet:
        return cas.FiniteSet(items)
    if hint is cas.TupleExpr:
        return cas.TupleExpr(items)
    return models.HezaList(items)

def _same(left: object, right: object) -> bool:
    if isinstance(left, cas.Expr) and isinstance(right, cas.Expr):
        return left.is_equal(right)
    return left == right


def _resolve_reference(
    value: object,
    scope: models.Scope,
    interpreter: "Interpreter | None",
    allow_block: bool = False,
) -> object:
    while isinstance(value, models.Reference):
        value = value.evaluate(scope, interpreter, allow_block=allow_block)
    if isinstance(value, models.HezaBlock) and not allow_block:
        raise TypeError("Los bloques solo pueden usarse como destino de una llamada")
    return value


def _call_value(
    value: object, args: list[object], interpreter: "Interpreter | None"
) -> object:
    call = getattr(value, "call", None)
    if not callable(call):
        raise TypeError(f"El objeto {value} no es invocable")
    return call(args, interpreter)


def _finite_set(values: list[object]) -> cas.FiniteSet:
    return cas.FiniteSet(values)


def _is_symbolic(value: object) -> bool:
    if isinstance(value, cas.Arithmetics):
        return not value.is_numeric()
    if isinstance(value, cas.LogicExpr):
        return not isinstance(value, cas.BoolExpr)
    if isinstance(value, cas.SetExpr):
        return not isinstance(value, cas.FiniteSet)
    return False



def _symbolic_node(node: dict[str, Any], scope: models.Scope) -> object:
    node_type = node["type"]
    if node_type == "number":
        return cas.Number(node["value"])
    if node_type == "id":
        try:
            value = scope.get_value(node["value"], None)
        except NameError:
            return cas.Variable(node["value"])
        if isinstance(value, (cas.Arithmetics, cas.LogicExpr, cas.SetExpr)):
            return value
        raise TypeError(f"'{node['value']}' no es un símbolo matemático")
    if node_type == "expresion":
        from lexer import Lexer
        from parser import Parser

        parser = Parser(Lexer(node["value"]).tokenize())
        expression = parser.parse_expresion()
        if parser.current_token is not None:
            raise ValueError("La expresión simbólica contiene tokens sobrantes")
        return _symbolic_node(expression, scope)
    if node_type == "binaryOperation":
        left = _symbolic_node(node["leftValue"], scope)
        right = _symbolic_node(node["rightValue"], scope)
        return binary_operation(left, right, node["operation"])
    if node_type == "unaryOperation":
        return unary_operation(
            _symbolic_node(node["value"], scope),
            node["operation"],
        )
    if node_type == "abs":
        value = _symbolic_node(node["value"], scope)
        if isinstance(value, cas.Arithmetics):
            if value.is_numeric():
                return cas.Number(abs(value.to_double()))
            return (value ** cas.Number(2)) ** cas.Number(0.5)
    if node_type == "call":
        callee = node["callee"]
        if callee.get("type") == "id":
            args = [_symbolic_node(arg, scope) for arg in node["args"]]
            return _symbolic_call(callee["value"], args)
    raise NotImplementedError(
        f"El nodo '{node_type}' no está disponible en una expresión simbólica"
    )


def _symbolic_expression(value: object, scope: models.Scope) -> cas.Arithmetics:
    if isinstance(value, cas.Arithmetics):
        return value
    if isinstance(value, str):
        result = _symbolic_node({"type": "expresion", "value": value}, scope)
    else:
        raise TypeError("Se esperaba una expresión simbólica")
    if not isinstance(result, cas.Arithmetics):
        raise TypeError("La expresión no es aritmética")
    return result


def _simplify_arithmetic(value: cas.Arithmetics) -> cas.Arithmetics:
    simplified = value.simplify()
    if not isinstance(simplified, cas.Arithmetics):
        raise TypeError("La simplificación no produjo una expresión aritmética")
    return simplified


def _symbolic_expression_node(
    node: dict[str, Any],
    scope: models.Scope,
    interpreter: "Interpreter | None",
) -> cas.Arithmetics:
    node_type = node.get("type")
    if node_type == "derivative":
        expression = _symbolic_expression_node(node["expresion"], scope, interpreter)
        return expression.diff(cas.Variable(node["var"])).simplify()
    if node_type == "eval":
        expression = _symbolic_expression_node(node["expresion"], scope, interpreter)
        substitutions = node.get("substitutions")
        if substitutions is None:
            substitutions = [{"var": node["var"], "value": node["value"]}]
        replacements = {}
        for substitution in substitutions:
            replacement = evaluate_node_from_scope(
                substitution["value"], scope, interpreter
            )
            if not isinstance(replacement, cas.Expr):
                raise TypeError("El valor de sustitución debe ser una expresión HSCE")
            replacements[substitution["var"]] = replacement
        return expression.subs(replacements).simplify()
    if node_type == "totalEval":
        expression = _symbolic_expression_node(node["expresion"], scope, interpreter)
        expression = _simplify_arithmetic(expression)
        if not expression.is_numeric():
            raise ValueError("La expresión todavía contiene variables libres")
        return cas.Number(expression.to_double())
    return _symbolic_expression(_symbolic_node(node, scope), scope)


def _nabla(
    expression: object,
    variables_node: dict[str, Any],
    scope: models.Scope,
    interpreter: "Interpreter | None",
) -> object:
    if variables_node.get("type") != "tuple":
        raise TypeError("∇ requiere una tupla de variables")

    variables = []
    for node in variables_node["values"]:
        if node.get("type") != "id":
            raise TypeError("Las variables de ∇ deben ser identificadores")
        name = node["value"]
        try:
            variable = _resolve_reference(scope.get_value(name, interpreter), scope, interpreter)
        except NameError:
            variable = cas.Variable(name)
        if not isinstance(variable, cas.Variable):
            raise TypeError(f"'{name}' no es una variable escalar simbólica")
        if any(variable.is_equal(existing) for existing in variables):
            raise ValueError("La tupla de variables de ∇ no puede contener duplicados")
        variables.append(variable)
    if not variables:
        raise ValueError("∇ requiere al menos una variable")

    if isinstance(expression, cas.Arithmetics):
        return cas.TupleExpr([
            expression.diff(variable).simplify()
            for variable in variables
        ])
    if isinstance(expression, cas.TupleExpr):
        components = _tuple_values(expression)
        if len(components) != len(variables):
            raise ValueError("La divergencia requiere un componente por cada variable")
        arithmetic_components = []
        for component in components:
            if not isinstance(component, cas.Arithmetics):
                raise TypeError("La divergencia requiere componentes aritméticos")
            arithmetic_components.append(component)
        result: cas.Arithmetics = cas.Number(0)
        for component, variable in zip(arithmetic_components, variables):
            result = _simplify_arithmetic(result + component.diff(variable))
        return result
    raise TypeError("∇ requiere una expresión escalar o un campo vectorial")


def _symbolic_call(name: str, args: list[object]) -> cas.Arithmetics:
    if name == "simplify":
        if len(args) != 1 or not isinstance(args[0], cas.Arithmetics):
            raise TypeError("simplify requiere una expresión aritmética")
        return _simplify_arithmetic(args[0])
    if name == "log":
        if (
            len(args) != 2
            or not isinstance(args[0], cas.Arithmetics)
            or not isinstance(args[1], cas.Arithmetics)
        ):
            raise TypeError("log requiere un argumento y una base aritméticos")
        return _simplify_arithmetic(
            cas.LogExpr(args[0])
            * (cas.LogExpr(args[1]) ** cas.Number(-1))
        )
    if len(args) != 1 or not isinstance(args[0], cas.Arithmetics):
        raise TypeError(f"{name} requiere un argumento aritmético")
    argument = args[0]
    if name == "ln":
        return cas.LogExpr(argument)
    if name == "sqrt":
        return argument ** cas.Number(0.5)
    if name == "abs":
        return (argument ** cas.Number(2)) ** cas.Number(0.5)
    if name in {
        "exp", "sin", "cos", "tan", "cot", "sec", "csc",
        "arcsin", "arccos", "arctan", "arccot", "arcsec", "arccsc",
        "sinh", "cosh", "tanh", "coth", "sech", "csch",
        "arcsinh", "arccosh", "arctanh", "arccoth", "arcsech", "arccsch",
    }:
        return cas.FunctionExpr(name, argument)
    raise NotImplementedError(
        f"La función simbólica '{name}' todavía no está implementada"
    )


def _truthy(
    value: object,
    scope: models.Scope | None = None,
    interpreter: "Interpreter | None" = None,
) -> bool:
    if scope is not None:
        value = _resolve_reference(value, scope, interpreter)
    if isinstance(value, cas.BoolExpr):
        return bool(value)
    if isinstance(value, cas.LogicExpr):
        raise TypeError("Una expresión booleana abstracta no tiene un valor de verdad conocido")
    if isinstance(value, cas.Arithmetics):
        return _number(value) != 0
    if isinstance(value, cas.TextExpr):
        return str(value) != ""
    if isinstance(value, cas.TupleExpr):
        return bool(_tuple_values(value))
    if isinstance(value, cas.FiniteSet):
        return bool(_set_values(value))
    if isinstance(value, cas.NumericArray):
        return value.size() > 0
    if isinstance(value, models.HezaList):
        return bool(value)
    if isinstance(value, cas.NullExpr):
        return False
    if isinstance(value, cas.Infinite):
        return True
    if isinstance(value, cas.Indeterminate):
        raise TypeError("El objeto ∄ no puede convertirse a booleano")
    if isinstance(value, (
        models.HezaObject,
        models.HezaFunction,
        models.BuiltinFunction,
        models.Reference,
    )):
        return True
    raise TypeError(f"No se puede convertir {type(value).__name__} a booleano")


def _text(value: object) -> str:
    if isinstance(value, cas.Expr):
        return value.to_str()
    if isinstance(value, models.HezaObject):
        return value.to_text().value
    if isinstance(value, models.HezaList):
        return str(value)
    if isinstance(value, cas.NumericArray):
        n = value.size()
        if value.component_count() == 1:
            items = [str(value[i]) for i in range(min(n, 10))]
        else:
            items = [str(value[i]) for i in range(min(n, 10))]
        suffix = "..." if n > 10 else ""
        return "[" + ", ".join(items) + suffix + "]"
    return str(value)


def _convert(value: object, target: str) -> object:
    if target == "Number":
        if isinstance(value, cas.Arithmetics):
            return cas.Number(_number(value))
        if isinstance(value, cas.TextExpr):
            try:
                return cas.Number(float(str(value)))
            except ValueError as error:
                raise ValueError("El texto no se puede convertir a número") from error
        if isinstance(value, cas.BoolExpr):
            return cas.Number(1 if bool(value) else 0)
        if _is_sequence(value):
            return cas.Number(_sequence_len(value))
        if isinstance(value, cas.NullExpr):
            return cas.Number(0)
        raise TypeError(f"No se puede convertir {type(value).__name__} a número")
    if target == "Text":
        return cas.TextExpr(_text(value))
    if target == "Bool":
        return cas.BoolExpr(_truthy(value))
    if target == "Set":
        if isinstance(value, cas.FiniteSet):
            return value
        if _is_sequence(value):
            return _finite_set(list(_sequence_iter(value)))
        return _finite_set([value])
    if target == "Null":
        return cas.NullExpr()
    if target == "Inf":
        if isinstance(value, cas.Infinite):
            return value
        if isinstance(value, cas.Arithmetics):
            return cas.Infinite(1 if _number(value) >= 0 else -1)
        if isinstance(value, cas.BoolExpr):
            return cas.Infinite(1 if bool(value) else -1)
        return cas.Infinite()
    if target == "Nah":
        return cas.Indeterminate()
    if target == "Tuple":
        if isinstance(value, cas.TupleExpr):
            return value
        if _is_sequence(value):
            return cas.TupleExpr(list(_sequence_iter(value)))
        return cas.TupleExpr([value])
    if target == "List":
        if isinstance(value, models.HezaList):
            return value
        if _is_sequence(value):
            return models.HezaList(list(_sequence_iter(value)))
        return models.HezaList([value])
    raise ValueError(f"El tipo '{target}' no es un tipo permitido para conversion")

def _iteration_scope(
    parent: models.Scope, pattern: dict[str, Any], element: object
) -> models.Scope:
    scope = models.Scope(parent)
    variables = pattern["vars"]
    if pattern["type"] == "tuple":
        if isinstance(element, cas.TupleExpr):
            values = _tuple_values(element)
        elif isinstance(element, models.HezaList):
            values = element.to_list()
        elif isinstance(element, cas.NumericArray):
            # Cada elemento ya es un TupleExpr materializado por _sequence_get
            if isinstance(element, cas.Arithmetics):
                values = [element]
            else:
                raise TypeError("NumericArray esperado como tupla en _iteration_scope")
        else:
            raise TypeError("Solo se puede descomponer una tupla o lista")
        if len(values) != len(variables):
            raise ValueError("La tupla no coincide con la cantidad de variables")
    else:
        values = [element]
    for name, value in zip(variables, values):
        scope.add_var(name, value, in_this=True)
    return scope


from utils.funs import SUPERINDEX_FUNCTIONS

def evaluate_node_from_scope(
    node: dict[str, Any],
    scope: models.Scope,
    interpreter: "Interpreter | None" = None,
    var_name: str | None = None,
    allow_block: bool = False,
) -> object:
    node_type = node["type"]

    if node_type == "id":
        
        name = node['value']

        try:
            value = scope.get_value(name, interpreter, allow_block=allow_block)
        except NameError:
            for sup_fun in SUPERINDEX_FUNCTIONS:
                if name.endswith(sup_fun):
                    base_name = name[:-1]
                    base_val = scope.get_value(base_name, interpreter, allow_block=allow_block)
                    value = SUPERINDEX_FUNCTIONS[sup_fun](base_val)
                    break
            else:
                value = scope.get_value(name, interpreter, allow_block=allow_block)

        if isinstance(value, models.HezaBlock) and not allow_block:
            raise TypeError("Los bloques solo pueden usarse como destino de una llamada")

        return value

    if node_type == "number":
        return cas.Number(node["value"])
    if node_type == "text":
        return cas.TextExpr(node["value"])
    if node_type == "bool":
        return cas.BoolExpr(node["value"])
    if node_type == "null":
        return cas.NullExpr()
    if node_type == "infinite":
        return cas.Infinite()
    if node_type == "indeterminate":
        return cas.Indeterminate()
    if node_type == "expresion":
        return _symbolic_expression(node["value"], scope)
    if node_type == "reference":
        return models.Reference(node["expresion"])
    if node_type == "tuple":
        return cas.TupleExpr([
            evaluate_node_from_scope(value, scope, interpreter)
            for value in node["values"]
        ])
    if node_type == "norm":
        value = _resolve_reference(
            evaluate_node_from_scope(node["value"], scope, interpreter),
            scope,
            interpreter,
        )
        return _vector_norm(value)
    if node_type == "nabla":
        expression = _resolve_reference(
            evaluate_node_from_scope(node["expression"], scope, interpreter),
            scope,
            interpreter,
        )
        return _nabla(expression, node["variables"], scope, interpreter)
    if node_type == "list":
        return models.HezaList(
            evaluate_node_from_scope(value, scope, interpreter)
            for value in node["values"]
        )
    if node_type == "set":
        return _finite_set([
            evaluate_node_from_scope(value, scope, interpreter)
            for value in node["value"]
        ])
    if node_type == "abstract":
        definition = node["definition"]
        if definition == "Tuple":
            return cas.TupleExpr([
                cas.Variable(name)
                for name in node["params"]
            ])
        if var_name is None:
            raise ValueError(
                f"@{definition} requiere asignarse a una variable para nombrar el símbolo"
            )
        if definition == "Scalar":
            return cas.Variable(var_name)
        if definition == "Bool":
            return cas.ABoolExpr(var_name)
        if definition == "Set":
            return cas.AbstractSet(var_name)
        raise ValueError(f"Definición abstracta desconocida: {definition}")
    if node_type == "range":
        start = _number(evaluate_node_from_scope(node["fromValue"], scope, interpreter))
        end = _number(evaluate_node_from_scope(node["toValue"], scope, interpreter))
        step_node = node.get("step")
        step = _number(evaluate_node_from_scope(step_node, scope, interpreter)) if step_node else (1 if start <= end else -1)
        if not all(map(math.isfinite, (start, end, step))):
            raise ValueError("Los límites y el paso del rango deben ser finitos")
        if step == 0 or (start < end and step < 0) or (start > end and step > 0):
            raise ValueError("Paso de rango incompatible con sus límites")
        values = []
        current = start
        while current <= end if step > 0 else current >= end:
            values.append(cas.Number(current))
            next_value = current + step
            if next_value == current:
                raise ValueError("El paso del rango no avanza entre sus límites")
            current = next_value
        return _finite_set(values)
    if node_type == "constantText":
        return cas.TextExpr({"ESP": " ", "LINE": "\n"}.get(node["value"], "\t"))
    if node_type == "binaryOperation":
        left = _resolve_reference(
            evaluate_node_from_scope(node["leftValue"], scope, interpreter), scope, interpreter
        )
        right = _resolve_reference(
            evaluate_node_from_scope(node["rightValue"], scope, interpreter), scope, interpreter
        )
        return binary_operation(left, right, node["operation"])
    if node_type == "unaryOperation":
        return unary_operation(
            _resolve_reference(
                evaluate_node_from_scope(node["value"], scope, interpreter), scope, interpreter
            ),
            node["operation"],
        )
    if node_type == "ternaryOperation":
        condition = evaluate_node_from_scope(node["condition"], scope, interpreter)
        branch = "trueValue" if _truthy(condition, scope, interpreter) else "falseValue"
        return evaluate_node_from_scope(node[branch], scope, interpreter)
    if node_type == "abs":
        value = _resolve_reference(
            evaluate_node_from_scope(node["value"], scope, interpreter), scope, interpreter
        )
        if isinstance(value, cas.TextExpr):
            return value.length()
        if isinstance(value, cas.TupleExpr):
            return cas.Number(value.cardinality().to_double())
        if isinstance(value, cas.SetExpr):
            return value.cardinality()
        if isinstance(value, models.HezaList):
            return cas.Number(len(value))
        if isinstance(value, cas.Arithmetics):
            return cas.Number(abs(_number(value)))
        if isinstance(value, cas.Infinite):
            return cas.Infinite(1)
        if isinstance(value, cas.Indeterminate):
            return value
        if isinstance(value, models.HezaObject):
            return cas.Number(len(value.attributes))
        if isinstance(value, cas.NumericArray):
            return cas.Number(value.size())
        raise TypeError("La operación de valor absoluto no soporta este tipo")
    if node_type == "convertion":
        target = node["toType"]
        if target.get("type") != "id":
            raise ValueError("Se esperaba un identificador como tipo para conversión")
        return _convert(
            _resolve_reference(
                evaluate_node_from_scope(node["value"], scope, interpreter), scope, interpreter
            ),
            target["value"],
        )
    if node_type == "attribute_access":
        obj = evaluate_node_from_scope(node["object"], scope, interpreter)
        if not isinstance(obj, models.HezaObject):
            raise TypeError("Se intenta acceder a un atributo de un objeto que no es HezaObject")
        value = _resolve_reference(obj.get(node["attribute"]), scope, interpreter, allow_block)
        if isinstance(value, models.HezaBlock) and not allow_block:
            raise TypeError("Los bloques solo pueden usarse como destino de una llamada")
        return value
    if node_type == "object_instantiation":
        name = node["object_name"]
        definition = scope.get_object(name)
        obj = models.HezaObject(definition.attributes.copy(), name)
        for attr_name, attr_ast in node["attr_values"].items():
            if attr_name not in obj.attributes:
                raise AttributeError(f"El objeto '{name}' no tiene el atributo '{attr_name}'")
            obj.set(attr_name, evaluate_node_from_scope(attr_ast, scope, interpreter))
        return obj
    if node_type == "method_call":
        obj = evaluate_node_from_scope(node["object"], scope, interpreter)
        if not isinstance(obj, models.HezaObject):
            raise TypeError("Se intenta llamar un método de un objeto que no es HezaObject")
        method = _resolve_reference(
            obj.get(node["method_name"]), scope, interpreter, allow_block=True
        )
        args = [evaluate_node_from_scope(arg, scope, interpreter) for arg in node["args"]]
        if not callable(getattr(method, "call", None)):
            raise TypeError(f"El atributo '{node['method_name']}' no es invocable")
        return _call_value(method, args, interpreter)
    if node_type == "call":
        callee_node = node["callee"]
        args = [evaluate_node_from_scope(arg, scope, interpreter) for arg in node["args"]]
        if (
            callee_node.get("type") == "id"
            and any(_is_symbolic(argument) for argument in args)
            and callee_node["value"] not in _DIRECT_BUILTIN_CALLS
        ):
            try:
                callee = evaluate_node_from_scope(
                    callee_node, scope, interpreter, allow_block=True
                )
            except NameError:
                return _symbolic_call(callee_node["value"], args)
            if isinstance(callee, models.BuiltinFunction):
                if callee.name in _DIRECT_BUILTIN_CALLS:
                    return _call_value(callee, args, interpreter)
                return _symbolic_call(callee.name, args)
            return _call_value(callee, args, interpreter)
        try:
            callee = evaluate_node_from_scope(callee_node, scope, interpreter, allow_block=True)
        except NameError:
            if callee_node["type"] != "id":
                raise
            import utils.funs as funs
            name = callee_node["value"]
            if not hasattr(funs, name):
                raise NameError(f"Función '{name}' no definida")
            return getattr(funs, name)(*args)
        return _call_value(callee, args, interpreter)
    if node_type == "access":
        index = _number(evaluate_node_from_scope(node["index"], scope, interpreter))
        if not index.is_integer() or index < 0:
            raise IndexError("Índice fuera de rango")
        value = evaluate_node_from_scope(node["set"], scope, interpreter)
        if isinstance(value, cas.TextExpr):
            return value.charAt(cas.Number(index))
        if _is_sequence(value):
            try:
                item = _sequence_get(value, int(index))
            except IndexError as error:
                raise IndexError("Índice fuera de rango") from error
            return _resolve_reference(item, scope, interpreter)
        raise TypeError(
            f"Se esperaba texto o secuencia para acceder por índice y se recibió {type(value).__name__}"
        )
    
    if node_type in ("foreach", "exist", "summation", "production", "filter", "transformation"):
        
        if _ACCELERATOR_ENABLE and node_type == "transformation":
            from utils.comprehension_accel import try_accelerate
            accelerated = try_accelerate(node=node, scope=scope, interpreter=interpreter)
            if accelerated is not None:
                return accelerated
        
        values = evaluate_node_from_scope(node["set"], scope, interpreter)
        sequence = _sequence_values(values, "La iteración")
        result_values = []
        result = cas.Number(0 if node_type == "summation" else 1)
        matched = node_type != "exist"
        for item in sequence:
            inner = _iteration_scope(scope, node["descompose"], item)
            if node_type in ("foreach", "exist"):
                current = _truthy(
                    evaluate_node_from_scope(node["condition"], inner, interpreter),
                    inner,
                    interpreter,
                )
                matched = matched and current if node_type == "foreach" else matched or current
                if (node_type == "foreach" and not matched) or (node_type == "exist" and matched):
                    break
            elif node_type in ("summation", "production"):
                current = evaluate_node_from_scope(node["expresion"], inner, interpreter)
                if not isinstance(current, cas.Arithmetics):
                    raise TypeError("La expresión del iterador debe ser numérica")
                result = result + current if node_type == "summation" else result * current
            elif _truthy(
                evaluate_node_from_scope(node["condition"], inner, interpreter),
                inner,
                interpreter,
            ):
                if node_type == "filter":
                    result_values.append(item)
                else:
                    result_values.append(evaluate_node_from_scope(node["expresion"], inner, interpreter))
        if node_type in ("foreach", "exist"):
            return cas.BoolExpr(matched)
        if node_type in ("summation", "production"):
            return result

        format_iter = node.get('format', 'set')
        if format_iter == 'set':
            return _finite_set(result_values)
        elif format_iter == 'list':
            return models.HezaList(result_values)
        elif format_iter == 'tuple':
            return cas.TupleExpr(result_values)
        else:
            raise ValueError(f"Formato de iteracion invalido: '{format_iter}'")

    if node_type == "derivative":
        expression = _symbolic_expression_node(node["expresion"], scope, interpreter)
        variable = cas.Variable(node["var"])
        return expression.diff(variable).simplify()
    if node_type == "eval":
        return _symbolic_expression_node(node, scope, interpreter)
    if node_type == "totalEval":
        return _symbolic_expression_node(node, scope, interpreter)
    if node_type in {"indefiniteIntegral", "definiteIntegral", "lim"}:
        raise NotImplementedError(f"La operación simbólica '{node_type}' está deshabilitada")
    raise ValueError(f"Tipo de expresión desconocido: {node_type}")


def binary_operation(left: object, right: object, operation: str) -> object:
    if operation == "equal":
        if _same(left, right):
            return cas.BoolExpr(True)
        if _is_symbolic(left) or _is_symbolic(right):
            return _predicate(left, operation, right)
        if isinstance(left, cas.NumericArray) and isinstance(right, cas.NumericArray):
            if (left.size() != right.size()
                or left.component_count() != right.component_count()):
                return cas.BoolExpr(False)
            ld, rd = left.data(), right.data()
            return cas.BoolExpr(all(abs(a - b) < 1e-12 for a, b in zip(ld, rd)))
        return cas.BoolExpr(False)
    if operation == "nEqual":
        if _same(left, right):
            return cas.BoolExpr(False)
        if _is_symbolic(left) or _is_symbolic(right):
            return _predicate(left, operation, right)
        if isinstance(left, cas.NumericArray) and isinstance(right, cas.NumericArray):
            if (left.size() != right.size()
                or left.component_count() != right.component_count()):
                return cas.BoolExpr(False)
            ld, rd = left.data(), right.data()
            return cas.BoolExpr(any(abs(a - b) >= 1e-12 for a, b in zip(ld, rd)))
        return cas.BoolExpr(True)
    if operation in ("greater", "greaterEqual", "less", "lessEqual"):
        if isinstance(left, cas.Indeterminate) or isinstance(right, cas.Indeterminate):
            raise TypeError("El objeto ∄ no soporta comparaciones de orden")
        if _is_symbolic(left) or _is_symbolic(right):
            return _predicate(left, operation, right)
        if isinstance(left, cas.Infinite) or isinstance(right, cas.Infinite):
            a, b = _ordered_values(left, right)
            comparisons = {
                "greater": a > b,
                "greaterEqual": a >= b,
                "less": a < b,
                "lessEqual": a <= b,
            }
            return cas.BoolExpr(comparisons[operation])
        a, b = _number(left), _number(right)
        comparisons = {
            "greater": a > b,
            "greaterEqual": a >= b,
            "less": a < b,
            "lessEqual": a <= b,
        }
        return cas.BoolExpr(comparisons[operation])
    if isinstance(left, cas.Indeterminate) or isinstance(right, cas.Indeterminate):
        if operation in ("add", "sub", "mul", "div", "mod", "pow"):
            return cas.Indeterminate()
    if operation in ("in", "notin"):
        if isinstance(right, cas.FiniteSet):
            contains = right.contains(left)
            result: object = cas.BoolExpr(contains)
        elif isinstance(right, cas.SetExpr):
            result = cas.BoolExpr(right.contains(left))
        elif isinstance(right, (cas.TupleExpr, models.HezaList)):
            result = cas.BoolExpr(
                any(_same(left, value) for value in _sequence_values(right, "La pertenencia"))
            )
        elif isinstance(right, cas.NumericArray):
            if isinstance(left, cas.Arithmetics) and left.is_numeric() and right.component_count() == 1:
                target = left.to_double()
                data = right.data()
                result = cas.BoolExpr(any(abs(v - target) < 1e-12 for v in data))
            elif isinstance(left, cas.TupleExpr):
                n = int(left.cardinality().to_double())
                if n == right.component_count():
                    target = []
                    ok = True
                    for i in range(n):
                        comp = left.extract(i)
                        if isinstance(comp, cas.Arithmetics) and comp.is_numeric():
                            target.append(comp.to_double())
                        else:
                            ok = False
                            break
                    if not ok:
                        result = cas.BoolExpr(False)
                    else:
                        data = right.data()
                        cc = right.component_count()
                        found = False
                        for i in range(right.size()):
                            if all(abs(data[i*cc + c] - target[c]) < 1e-12 for c in range(cc)):
                                found = True
                                break
                        result = cas.BoolExpr(found)
                else:
                    result = cas.BoolExpr(False)
            else:
                result = cas.BoolExpr(False)
        else:
            raise TypeError("El operando derecho debe ser un conjunto, una lista o una tupla")
        if operation == "notin":
            return cas.make_not(result) if isinstance(result, cas.LogicExpr) else cas.BoolExpr(not bool(result))
        return result
    if operation in ("and", "or", "then"):
        if isinstance(left, cas.LogicExpr) or isinstance(right, cas.LogicExpr):
            if not isinstance(left, cas.LogicExpr) or not isinstance(right, cas.LogicExpr):
                raise TypeError("Los operadores lógicos requieren valores booleanos")
            if operation == "and":
                return cas.make_and([left, right])
            if operation == "or":
                return cas.make_or([left, right])
            return cas.make_or([cas.make_not(left), right])
        a, b = _truthy(left), _truthy(right)
        return cas.BoolExpr((not a or b) if operation == "then" else (a and b if operation == "and" else a or b))
    if operation in ("add", "sub") and isinstance(left, cas.TupleExpr) and isinstance(right, cas.TupleExpr):
        return _tuple_binary(left, right, operation)
    if operation == "mul" and isinstance(left, cas.TupleExpr) and isinstance(right, cas.Arithmetics):
        return _tuple_map(left, right, operation)
    if operation == "mul" and isinstance(right, cas.TupleExpr) and isinstance(left, cas.Arithmetics):
        return _tuple_map(right, left, operation)
    if operation == "dot":
        if not isinstance(left, cas.TupleExpr) or not isinstance(right, cas.TupleExpr):
            raise TypeError("El producto punto requiere dos tuplas")
        left_values, right_values = _tuple_values(left), _tuple_values(right)
        if _matrix_rows(left) is not None or _matrix_rows(right) is not None:
            raise TypeError("El producto punto solo está definido para vectores")
        return _dot_product(left_values, right_values)
    if operation == "cross" and isinstance(left, cas.TupleExpr) and isinstance(right, cas.TupleExpr):
        _validate_tuple_arithmetic(left)
        _validate_tuple_arithmetic(right)
        left_values, right_values = _tuple_values(left), _tuple_values(right)
        left_rows, right_rows = _matrix_rows(left), _matrix_rows(right)
        if left_rows is None and right_rows is None:
            if len(left_values) != 3 or len(right_values) != 3:
                raise ValueError("El producto vectorial requiere vectores de tres componentes")
            return cas.TupleExpr([
                binary_operation(
                    binary_operation(left_values[1], right_values[2], "mul"),
                    binary_operation(left_values[2], right_values[1], "mul"),
                    "sub",
                ),
                binary_operation(
                    binary_operation(left_values[2], right_values[0], "mul"),
                    binary_operation(left_values[0], right_values[2], "mul"),
                    "sub",
                ),
                binary_operation(
                    binary_operation(left_values[0], right_values[1], "mul"),
                    binary_operation(left_values[1], right_values[0], "mul"),
                    "sub",
                ),
            ])

        def matrix_vector(rows: list[list[object]], vector: list[object]) -> list[object]:
            if not rows or len(rows[0]) != len(vector):
                raise ValueError("Las dimensiones no son compatibles para multiplicar")
            return [_dot_product(row, vector) for row in rows]

        if left_rows is not None and right_rows is not None:
            columns = list(zip(*right_rows))
            if left_rows and len(left_rows[0]) != len(right_rows):
                raise ValueError("Las dimensiones no son compatibles para multiplicar matrices")
            return cas.TupleExpr([
                cas.TupleExpr([_dot_product(row, list(column)) for column in columns])
                for row in left_rows
            ])
        if left_rows is not None:
            return cas.TupleExpr(matrix_vector(left_rows, right_values))
        if right_rows is not None:
            columns = [list(column) for column in zip(*right_rows)]
            if len(left_values) != len(right_rows):
                raise ValueError("Las dimensiones no son compatibles para multiplicar")
            return cas.TupleExpr([_dot_product(left_values, column) for column in columns])
    if operation in ("del", "sub") and _is_sequence(left) and _is_sequence(right):
        left_flat = _as_numeric_flat(left)
        right_flat = _as_numeric_flat(right)
        if (left_flat is not None and right_flat is not None
            and left_flat[1] == right_flat[1]):
            # Ambos son numéricos puros con igual "shape" → intentar diferencias en C++
            if isinstance(left, cas.NumericArray) and isinstance(right, cas.NumericArray):
                return left.difference(right)
            # Convertir a NumericArray temporal y hacerlo en C++
            larr = cas.NumericArray(left_flat[0], left_flat[1])
            rarr = cas.NumericArray(right_flat[0], right_flat[1])
            result = larr.difference(rarr)
            # Respetar el tipo original de `left` si no era NumericArray
            if not isinstance(left, cas.NumericArray):
                items = result.to_list()
                return _build_sequence(items, type(left))
            return result
        
        # Fallback: si hay elementos no numéricos (simbólicos), hacerlo en Python
        left_items = list(_sequence_iter(left))
        right_items = list(_sequence_iter(right))
        # Comparar con _same para permitir igualdad simbólica
        def _in(x, seq):
            return any(_same(x, y) for y in seq)
        filtered = [x for x in left_items if not _in(x, right_items)]
        return _build_sequence(filtered, type(left))
    if operation in ("union", "inter", "symDiff", "cross", "subset") and isinstance(left, cas.SetExpr) and isinstance(right, cas.SetExpr):
        if operation == "subset":
            if isinstance(left, cas.FiniteSet) and isinstance(right, cas.FiniteSet):
                return cas.BoolExpr(left.is_subset(right))
            return _predicate(left, operation, right)
        if operation == "union":
            return left.union(right)
        if operation == "inter":
            return left.intersection(right)
        if operation == "symDiff":
            if isinstance(left, cas.FiniteSet) and isinstance(right, cas.FiniteSet):
                return left.symetric_difference(right)
            return cas.AbstractSet(f"({left} △ {right})")
        if operation == "cross":
            if isinstance(left, cas.FiniteSet) and isinstance(right, cas.FiniteSet):
                left_items = list(left)
                right_items = list(right)
                left_all_num = all(
                    isinstance(x, cas.Arithmetics) and x.is_numeric()
                    for x in left_items
                )
                right_all_num = all(
                    isinstance(x, cas.Arithmetics) and x.is_numeric()
                    for x in right_items
                )

                if left_items and right_items and left_all_num and right_all_num:
                    left_vals = [x.to_double() for x in left_items]
                    right_vals = [x.to_double() for x in right_items]
                    return cas.cartesian_numeric(left_vals, right_vals)
                return left.cartesian_product(right)
            return cas.AbstractSet(f"({left} × {right})")
    if operation == "pow" and isinstance(left, cas.FiniteSet) and isinstance(right, cas.Arithmetics):
        exponent = _number(right)
        if not exponent.is_integer() or exponent < 0:
            raise ValueError("Un conjunto solo se puede elevar a un entero no negativo")
        if exponent == 0:
            return cas.FiniteSet([cas.TupleExpr([])])
        result = left
        for _ in range(int(exponent) - 1):
            result = binary_operation(result, left, "cross")
        return result
    if operation == "add" and isinstance(left, cas.TextExpr):
        return cas.TextExpr(_text(left) + _text(right))
    if operation == "add" and isinstance(right, cas.TextExpr):
        return cas.TextExpr(_text(left) + _text(right))
    if operation == "add" and isinstance(left, models.HezaList) and isinstance(right, models.HezaList):
        return models.HezaList([*left, *right])
    if operation == "mul" and isinstance(left, models.HezaList) and isinstance(right, cas.Arithmetics):
        count = _number(right)
        if not count.is_integer() or count < 0:
            raise ValueError("La repetición de listas requiere un entero no negativo")
        return models.HezaList(left.to_list() * int(count))
    if operation == "mul" and isinstance(right, models.HezaList) and isinstance(left, cas.Arithmetics):
        return binary_operation(right, left, operation)
    if operation == "mul" and isinstance(left, cas.TextExpr) and isinstance(right, cas.Arithmetics):
        return left * right
    if operation == "mul" and isinstance(right, cas.TextExpr) and isinstance(left, cas.Arithmetics):
        return right * left
    if operation in ("add", "sub", "mul", "div", "mod", "pow") and (
        isinstance(left, cas.Infinite) or isinstance(right, cas.Infinite)
    ):
        return _infinite_operation(left, right, operation)

    left_null = isinstance(left, cas.NullExpr)
    right_null = isinstance(right, cas.NullExpr)
    if operation == "add" and (left_null or right_null):
        return right if left_null else left
    if operation == "sub" and right_null and isinstance(left, cas.Arithmetics):
        return left
    if operation == "sub" and left_null and right_null:
        return cas.NullExpr()
    if operation == "sub" and left_null and isinstance(right, cas.Arithmetics):
        return -right
    if operation == "mul" and (left_null or right_null):
        return cas.NullExpr()
    if operation == "div" and left_null:
        right_is_zero = (
            isinstance(right, cas.Arithmetics) and _number(right) == 0
        )
        return cas.Indeterminate() if right_null or right_is_zero else cas.NullExpr()
    if operation == "div" and right_null:
        return cas.Indeterminate()
    if operation == "mod" and left_null:
        return cas.Indeterminate() if right_null else cas.NullExpr()
    if operation == "mod" and right_null:
        return cas.NullExpr()
    if operation == "pow" and left_null:
        return cas.NullExpr()
    if operation == "pow" and right_null and isinstance(left, cas.Arithmetics):
        return cas.Number(1)
    if operation in ("add", "sub", "mul", "div", "mod", "pow") and isinstance(left, cas.Arithmetics) and isinstance(right, cas.Arithmetics):
        if operation == "pow" and left.is_numeric() and right.is_numeric():
            base, exponent = _number(left), _number(right)
            if base == 0 and exponent < 0:
                raise ZeroDivisionError("No se puede elevar cero a un exponente negativo")
            if base < 0 and not exponent.is_integer():
                raise ValueError("La potencia no produce un número real")
        if operation == "add":
            return (left + right).simplify()
        if operation == "sub":
            return (left + (-right)).simplify()
        if operation == "mul":
            return (left * right).simplify()
        if operation == "div":
            if right.is_numeric() and _number(right) == 0:
                return cas.Indeterminate()
            return (left * (right ** cas.Number(-1))).simplify()
        if operation == "mod":
            if not left.is_numeric() or not right.is_numeric():
                raise NotImplementedError("El módulo simbólico no está implementado")
            if _number(right) == 0:
                return cas.Indeterminate()
            return cas.Number(_number(left) % _number(right))
        return (left ** right).simplify()

    if operation == "add" and _is_sequence(left) and _is_sequence(right):
        # Fast path: ambos numéricos con igual component_count → concat en C++
        left_flat = _as_numeric_flat(left)
        right_flat = _as_numeric_flat(right)
        if (left_flat is not None and right_flat is not None
            and left_flat[1] == right_flat[1]):
            larr = left if isinstance(left, cas.NumericArray) else cas.NumericArray(left_flat[0], left_flat[1])
            rarr = right if isinstance(right, cas.NumericArray) else cas.NumericArray(right_flat[0], right_flat[1])
            return larr + rarr  # concat en C++
        # Fallback general
        items = list(_sequence_iter(left)) + list(_sequence_iter(right))
        return _build_sequence(items, type(left))
    
    if operation == "mul" and isinstance(left, cas.NumericArray) and isinstance(right, cas.Arithmetics):
        count = _number(right)
        if not count.is_integer() or count < 0:
            raise ValueError("La repetición de NumericArray requiere un entero no negativo")
        return left * int(count)   # NumericArray.__mul__ = repeat en C++

    if operation == "mul" and isinstance(right, cas.NumericArray) and isinstance(left, cas.Arithmetics):
        return right * _finite_integer(left, "mul")

    elif isinstance(right, cas.NumericArray):
        if isinstance(left, cas.Arithmetics) and left.is_numeric() and right.component_count() == 1:
            target = left.to_double()
            data = right.data()
            result = cas.BoolExpr(any(abs(v - target) < 1e-12 for v in data))
        elif isinstance(left, cas.TupleExpr):
            n = int(left.cardinality().to_double())
            if n == right.component_count():
                target = []
                ok = True
                for i in range(n):
                    comp = left.extract(i)
                    if isinstance(comp, cas.Arithmetics) and comp.is_numeric():
                        target.append(comp.to_double())
                    else:
                        ok = False
                        break
                if not ok:
                    result = cas.BoolExpr(False)
                else:
                    data = right.data()
                    cc = right.component_count()
                    found = False
                    for i in range(right.size()):
                        if all(abs(data[i*cc + c] - target[c]) < 1e-12 for c in range(cc)):
                            found = True
                            break
                    result = cas.BoolExpr(found)
            else:
                result = cas.BoolExpr(False)
        else:
            result = cas.BoolExpr(False)
    
    raise TypeError(f"Operación '{operation}' no soportada para {type(left).__name__} y {type(right).__name__}")


def unary_operation(value: object, operation: str) -> object:
    if operation == "pos":
        return value
    if operation == "neg" and isinstance(value, cas.Arithmetics):
        return (-value).simplify()
    if operation == "neg" and isinstance(value, cas.Infinite):
        return cas.Infinite(-value.sign)
    if operation == "neg" and isinstance(value, cas.Indeterminate):
        return value
    if operation == "neg" and isinstance(value, cas.NullExpr):
        return value
    if operation == "not":
        if isinstance(value, cas.LogicExpr):
            return cas.make_not(value)
        return cas.BoolExpr(not _truthy(value))
    if operation == "fact" and isinstance(value, cas.Arithmetics):
        number = _number(value)
        if not number.is_integer() or number < 0:
            raise ValueError("El factorial requiere un entero no negativo")
        return cas.Number(math.factorial(int(number)))
    if operation == "sqrt" and isinstance(value, cas.Arithmetics):
        if value.is_numeric():
            return cas.Number(math.sqrt(_number(value)))
        return value ** cas.Number(0.5)
    if operation == "sqrt" and isinstance(value, cas.Infinite):
        return value if value.sign > 0 else cas.Indeterminate()
    if operation == "sqrt" and isinstance(value, cas.Indeterminate):
        return value
    raise TypeError(f"Operación unaria '{operation}' no soportada")


def heza_range(
    limI: object, limS: object, step: object | None = None
) -> cas.FiniteSet:
    start, end = _number(limI), _number(limS)
    stride = _number(step) if step is not None else (1 if start <= end else -1)
    if not all(map(math.isfinite, (start, end, stride))):
        raise ValueError("Los límites y el paso del rango deben ser finitos")
    if stride == 0 or (start < end and stride < 0) or (start > end and stride > 0):
        raise ValueError("Paso de rango incompatible con sus límites")
    result = []
    current = start
    while current <= end if stride > 0 else current >= end:
        result.append(cas.Number(current))
        next_value = current + stride
        if next_value == current:
            raise ValueError("El paso del rango no avanza entre sus límites")
        current = next_value
    return _finite_set(result)


def _ordered_values(left: object, right: object) -> tuple[float, float]:
    if isinstance(left, cas.Infinite):
        a = float("-inf") if left.sign < 0 else float("inf")
    elif isinstance(left, cas.Arithmetics):
        a = _number(left)
    else:
        raise TypeError("Los valores solo se pueden ordenar con números e infinitos")
    if isinstance(right, cas.Infinite):
        b = float("-inf") if right.sign < 0 else float("inf")
    elif isinstance(right, cas.Arithmetics):
        b = _number(right)
    else:
        raise TypeError("Los valores solo se pueden ordenar con números e infinitos")
    return a, b


def _infinite_operation(left: object, right: object, operation: str) -> object:
    left_infinite = isinstance(left, cas.Infinite)
    right_infinite = isinstance(right, cas.Infinite)

    if operation in ("add", "sub"):
        right_sign = right.sign if isinstance(right, cas.Infinite) else 0
        if operation == "sub":
            right_sign = -right_sign
        if left_infinite and right_infinite:
            if left.sign == right_sign:
                return cas.Infinite(left.sign)
            return cas.Indeterminate()
        if left_infinite:
            return left
        return cas.Infinite(right_sign)

    if operation == "mul":
        if left_infinite and right_infinite:
            return cas.Infinite(left.sign * right.sign)
        finite = right if left_infinite else left
        if left_infinite:
            sign = left.sign
        elif isinstance(right, cas.Infinite):
            sign = right.sign
        else:
            raise TypeError("La multiplicación con infinito requiere un operando infinito")
        if isinstance(finite, cas.NullExpr):
            return cas.Indeterminate()
        number = _number(finite)
        if number == 0:
            return cas.Indeterminate()
        return cas.Infinite(sign * (1 if number > 0 else -1))

    if operation == "div":
        if left_infinite and right_infinite:
            return cas.Indeterminate()
        if right_infinite:
            return cas.NullExpr()
        if isinstance(right, cas.NullExpr):
            return left
        divisor = _number(right)
        if divisor == 0:
            return left
        if not isinstance(left, cas.Infinite):
            raise TypeError("El operando izquierdo de la division debe ser infinito")
        return cas.Infinite(left.sign * (1 if divisor > 0 else -1))

    if operation == "mod":
        if left_infinite:
            return cas.Indeterminate()
        return left

    if operation == "pow":
        if left_infinite and right_infinite:
            return cas.Indeterminate()
        if left_infinite:
            if isinstance(right, cas.NullExpr):
                return cas.Indeterminate()
            exponent = _number(right)
            if exponent == 0:
                return cas.Indeterminate()
            if exponent < 0:
                return cas.NullExpr()
            if left.sign < 0 and not exponent.is_integer():
                return cas.Indeterminate()
            sign = -1 if left.sign < 0 and int(exponent) % 2 else 1
            return cas.Infinite(sign)

        base = 0 if isinstance(left, cas.NullExpr) else _number(left)
        if base == 1:
            return cas.Indeterminate()
        if base < 0:
            return cas.Indeterminate()
        if not isinstance(right, cas.Infinite):
            raise TypeError("El operando derecho de la potencia debe ser infinito")
        if right.sign > 0:
            return cas.Infinite() if base > 1 else cas.NullExpr()
        if base > 1:
            return cas.NullExpr()
        return cas.Infinite()

    raise TypeError(f"Operación '{operation}' no soportada con infinito")
