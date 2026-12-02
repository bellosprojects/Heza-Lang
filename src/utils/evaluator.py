import math
from typing import TYPE_CHECKING, Any

import engine.HSCE as cas
import models

if TYPE_CHECKING:
    from interpreter import Interpreter


def _number(value: object) -> float:
    if not isinstance(value, cas.Arithmetics) or not value.is_numeric():
        raise TypeError("Se esperaba un valor numérico")
    return value.to_double()


def _tuple_values(value: cas.TupleExpr) -> list[object]:
    return [
        value.extract(index)
        for index in range(int(value.cardinality().to_double()))
    ]


def _set_values(value: cas.FiniteSet) -> list[object]:
    return list(value)


def _sequence_values(value: object, operation: str) -> list[object]:
    if isinstance(value, cas.FiniteSet):
        return _set_values(value)
    if isinstance(value, cas.TupleExpr):
        return _tuple_values(value)
    if isinstance(value, models.HezaList):
        return value.to_list()
    raise TypeError(f"{operation} requiere un conjunto, una lista o una tupla")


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


def _predicate(left: object, operation: str, right: object) -> cas.ABoolExpr:
    operators = {
        "equal": "=",
        "nEqual": "≠",
        "greater": ">",
        "greaterEqual": "≥",
        "less": "<",
        "lessEqual": "≤",
        "in": "∈",
        "notin": "∉",
        "subset": "⊂",
    }
    return cas.ABoolExpr(f"({left} {operators[operation]} {right})")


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
            raise NotImplementedError("El valor absoluto simbólico no está implementado")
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


def _symbolic_call(name: str, args: list[object]) -> cas.Arithmetics:
    if name == "simplify":
        if len(args) != 1 or not isinstance(args[0], cas.Arithmetics):
            raise TypeError("simplify requiere una expresión aritmética")
        return args[0].simplify()
    if len(args) != 1 or not isinstance(args[0], cas.Arithmetics):
        raise TypeError(f"{name} requiere un argumento aritmético")
    argument = args[0]
    if name == "ln":
        return cas.LogExpr(argument)
    if name == "sqrt":
        return argument ** cas.Number(0.5)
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
        if isinstance(value, (cas.TupleExpr, cas.FiniteSet, models.HezaList)):
            return cas.Number(len(_sequence_values(value, "Number")))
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
        if isinstance(value, cas.TupleExpr):
            return _finite_set(_tuple_values(value))
        if isinstance(value, models.HezaList):
            return _finite_set(value.to_list())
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
        else:
            raise TypeError("Solo se puede descomponer una tupla o lista")
        if len(values) != len(variables):
            raise ValueError("La tupla no coincide con la cantidad de variables")
    else:
        values = [element]
    for name, value in zip(variables, values):
        scope.add_var(name, value, in_this=True)
    return scope


def evaluate_node_from_scope(
    node: dict[str, Any],
    scope: models.Scope,
    interpreter: "Interpreter | None" = None,
    var_name: str | None = None,
    allow_block: bool = False,
) -> object:
    node_type = node["type"]

    if node_type == "id":
        value = scope.get_value(node["value"], interpreter, allow_block=allow_block)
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
        ):
            return _symbolic_call(callee_node["value"], args)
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
        if isinstance(value, cas.TupleExpr):
            return _resolve_reference(
                value.extract(int(index)), scope, interpreter
            )
        if isinstance(value, models.HezaList):
            try:
                return _resolve_reference(value[int(index)], scope, interpreter)
            except IndexError as error:
                raise IndexError("Índice fuera de rango") from error
        raise TypeError("Se esperaba un texto, una tupla o una lista para acceder por índice")
    if node_type in ("foreach", "exist", "summation", "production", "filter", "transformation"):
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
        return _finite_set(result_values)

    if node_type == "derivative":
        expression = _symbolic_expression(
            _symbolic_node(node["expresion"], scope),
            scope,
        )
        variable = cas.Variable(node["var"])
        return expression.diff(variable).simplify()
    if node_type == "eval":
        expression = _symbolic_expression(
            _symbolic_node(node["expresion"], scope),
            scope,
        )
        replacement = evaluate_node_from_scope(node["value"], scope, interpreter)
        if not isinstance(replacement, cas.Expr):
            raise TypeError("El valor de sustitución debe ser una expresión HSCE")
        return expression.subs({node["var"]: replacement}).simplify()
    if node_type == "totalEval":
        expression = _symbolic_expression(
            _symbolic_node(node["expresion"], scope),
            scope,
        ).simplify()
        if not expression.is_numeric():
            raise ValueError("La expresión todavía contiene variables libres")
        return cas.Number(expression.to_double())
    if node_type in {"indefiniteIntegral", "definiteIntegral", "lim"}:
        raise NotImplementedError(f"La operación simbólica '{node_type}' está deshabilitada")
    raise ValueError(f"Tipo de expresión desconocido: {node_type}")


def binary_operation(left: object, right: object, operation: str) -> object:
    if operation == "equal":
        if _same(left, right):
            return cas.BoolExpr(True)
        if _is_symbolic(left) or _is_symbolic(right):
            return _predicate(left, operation, right)
        return cas.BoolExpr(False)
    if operation == "nEqual":
        if _same(left, right):
            return cas.BoolExpr(False)
        if _is_symbolic(left) or _is_symbolic(right):
            return _predicate(left, operation, right)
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
            result = _predicate(left, "in", right)
        elif isinstance(right, (cas.TupleExpr, models.HezaList)):
            result = cas.BoolExpr(
                any(_same(left, value) for value in _sequence_values(right, "La pertenencia"))
            )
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
    if operation == "dot":
        if not isinstance(left, cas.TupleExpr) or not isinstance(right, cas.TupleExpr):
            raise TypeError("El producto punto requiere dos tuplas")
        left_values, right_values = _tuple_values(left), _tuple_values(right)
        if len(left_values) != len(right_values):
            raise ValueError("El producto punto requiere tuplas de igual longitud")
        result = sum(
            _number(left_value) * _number(right_value)
            for left_value, right_value in zip(left_values, right_values)
        )
        return cas.Number(result)
    if operation in ("union", "inter", "symDiff", "cross", "sub", "del", "subset") and isinstance(left, cas.SetExpr) and isinstance(right, cas.SetExpr):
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
                return left.cartesian_product(right)
            return cas.AbstractSet(f"({left} × {right})")
        return left.difference(right)
    if operation == "pow" and isinstance(left, cas.FiniteSet) and isinstance(right, cas.Arithmetics):
        exponent = _number(right)
        if not exponent.is_integer() or exponent < 0:
            raise ValueError("Un conjunto solo se puede elevar a un entero no negativo")
        if exponent == 0:
            return cas.FiniteSet([])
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
        return cas.Number(math.sqrt(_number(value)))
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
