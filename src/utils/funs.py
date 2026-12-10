import builtins
import math
import random
import time
from collections.abc import Callable

import keyboard
import engine.HSCE as cas


def _finite_number(value: object, function_name: str) -> float:
    if not isinstance(value, cas.Arithmetics) or not value.is_numeric():
        raise TypeError(f"{function_name} requiere un argumento numérico")
    number = value.to_double()
    if not math.isfinite(number):
        raise ValueError(f"{function_name} requiere un argumento numérico finito")
    return number


def _apply_math(function: Callable[[float], float], value: object, name: str) -> cas.Number:
    return cas.Number(function(_finite_number(value, name)))


def _finite_integer(value: object, function_name: str) -> int:
    number = _finite_number(value, function_name)
    if not number.is_integer():
        raise ValueError(f"{function_name} requiere un entero")
    return int(number)


def _text_value(value: object, function_name: str) -> str:
    if not isinstance(value, cas.TextExpr):
        raise TypeError(f"{function_name} requiere un texto")
    return str(value)


def _reciprocal_trig(
    function: Callable[[float], float], value: object, name: str
) -> object:
    result = function(_finite_number(value, name))
    if math.fabs(result) <= 1e-15:
        return cas.Indeterminate()
    return cas.Number(1 / result)


def max(values: object) -> object:
    from utils.evaluator import _ordered_values, _sequence_values

    candidates = _sequence_values(values, "max")
    if not candidates:
        raise ValueError("max no acepta una colección vacía")
    result = candidates[0]
    for candidate in candidates[1:]:
        candidate_value, result_value = _ordered_values(candidate, result)
        if math.isnan(candidate_value) or math.isnan(result_value):
            raise ValueError("max requiere valores numéricos ordenables")
        if candidate_value > result_value:
            result = candidate
    return result


def min(values: object) -> object:
    from utils.evaluator import _ordered_values, _sequence_values

    candidates = _sequence_values(values, "min")
    if not candidates:
        raise ValueError("min no acepta una colección vacía")
    result = candidates[0]
    for candidate in candidates[1:]:
        candidate_value, result_value = _ordered_values(candidate, result)
        if math.isnan(candidate_value) or math.isnan(result_value):
            raise ValueError("min requiere valores numéricos ordenables")
        if candidate_value < result_value:
            result = candidate
    return result


def rand(start: object, end: object) -> cas.Number:
    lower = _finite_number(start, "rand")
    upper = _finite_number(end, "rand")
    if not lower.is_integer() or not upper.is_integer():
        raise ValueError("rand requiere límites enteros")
    if lower > upper:
        raise ValueError("El límite inicial de rand debe ser menor o igual al final")
    return cas.Number(random.randint(int(lower), int(upper)))


def sin(value: object) -> cas.Number:
    return _apply_math(math.sin, value, "sin")


def cos(value: object) -> cas.Number:
    return _apply_math(math.cos, value, "cos")


def tan(value: object) -> object:
    number = _finite_number(value, "tan")
    if math.fabs(math.cos(number)) <= 1e-15:
        return cas.Indeterminate()
    return cas.Number(math.tan(number))


def cot(value: object) -> object:
    number = _finite_number(value, "cot")
    sine = math.sin(number)
    if math.fabs(sine) <= 1e-15:
        return cas.Indeterminate()
    cosine = math.cos(number)
    if math.fabs(cosine) <= 1e-15:
        return cas.Number(0)
    return cas.Number(cosine / sine)


def sec(value: object) -> object:
    return _reciprocal_trig(math.cos, value, "sec")


def csc(value: object) -> object:
    return _reciprocal_trig(math.sin, value, "csc")


def arcsin(value: object) -> cas.Number:
    return _apply_math(math.asin, value, "arcsin")


def arccos(value: object) -> cas.Number:
    return _apply_math(math.acos, value, "arccos")


def arctan(value: object) -> cas.Number:
    return _apply_math(math.atan, value, "arctan")


def arccot(value: object) -> cas.Number:
    return _apply_math(lambda number: math.atan2(1, number), value, "arccot")


def arcsec(value: object) -> cas.Number:
    number = _finite_number(value, "arcsec")
    if math.fabs(number) < 1:
        raise ValueError("arcsec requiere un argumento con valor absoluto mayor o igual a 1")
    return cas.Number(math.acos(1 / number))


def arccsc(value: object) -> cas.Number:
    number = _finite_number(value, "arccsc")
    if math.fabs(number) < 1:
        raise ValueError("arccsc requiere un argumento con valor absoluto mayor o igual a 1")
    return cas.Number(math.asin(1 / number))


def sinh(value: object) -> cas.Number:
    return _apply_math(math.sinh, value, "sinh")


def cosh(value: object) -> cas.Number:
    return _apply_math(math.cosh, value, "cosh")


def tanh(value: object) -> cas.Number:
    return _apply_math(math.tanh, value, "tanh")


def coth(value: object) -> object:
    return _reciprocal_trig(math.tanh, value, "coth")


def sech(value: object) -> object:
    return _reciprocal_trig(math.cosh, value, "sech")


def csch(value: object) -> object:
    return _reciprocal_trig(math.sinh, value, "csch")


def arcsinh(value: object) -> cas.Number:
    return _apply_math(math.asinh, value, "arcsinh")


def arccosh(value: object) -> cas.Number:
    return _apply_math(math.acosh, value, "arccosh")


def arctanh(value: object) -> cas.Number:
    return _apply_math(math.atanh, value, "arctanh")


def arccoth(value: object) -> cas.Number:
    number = _finite_number(value, "arccoth")
    if math.fabs(number) <= 1:
        raise ValueError("arccoth requiere un argumento con valor absoluto mayor que 1")
    return cas.Number(math.atanh(1 / number))


def arcsech(value: object) -> cas.Number:
    number = _finite_number(value, "arcsech")
    if not 0 < number <= 1:
        raise ValueError("arcsech requiere un argumento en el intervalo (0, 1]")
    return cas.Number(math.acosh(1 / number))


def arccsch(value: object) -> cas.Number:
    number = _finite_number(value, "arccsch")
    if number == 0:
        raise ValueError("arccsch no está definida en cero")
    return cas.Number(math.asinh(1 / number))


def ln(value: object) -> cas.Number:
    return _apply_math(math.log, value, "ln")


def exp(value: object) -> cas.Number:
    return _apply_math(math.exp, value, "exp")


def sqrt(value: object) -> cas.Number:
    return _apply_math(math.sqrt, value, "sqrt")


def floor(value: object) -> cas.Number:
    return cas.Number(math.floor(_finite_number(value, "floor")))


def ceil(value: object) -> cas.Number:
    return cas.Number(math.ceil(_finite_number(value, "ceil")))


def abs(value: object) -> cas.Number:
    return _apply_math(math.fabs, value, "abs")


def round(value: object, digits: object = cas.Number(0)) -> cas.Number:
    places = _finite_integer(digits, "round")
    return cas.Number(builtins.round(_finite_number(value, "round"), places))


def trunc(value: object) -> cas.Number:
    return cas.Number(math.trunc(_finite_number(value, "trunc")))


def sign(value: object) -> cas.Number:
    number = _finite_number(value, "sign")
    return cas.Number((number > 0) - (number < 0))


def log(value: object, base: object) -> cas.Number:
    argument = _finite_number(value, "log")
    logarithm_base = _finite_number(base, "log")
    if argument <= 0 or logarithm_base <= 0 or logarithm_base == 1:
        raise ValueError("log requiere un argumento positivo y una base positiva distinta de 1")
    return cas.Number(math.log(argument, logarithm_base))


def degrees(value: object) -> cas.Number:
    return _apply_math(math.degrees, value, "degrees")


def radians(value: object) -> cas.Number:
    return _apply_math(math.radians, value, "radians")


def hypot(left: object, right: object) -> cas.Number:
    return cas.Number(math.hypot(
        _finite_number(left, "hypot"),
        _finite_number(right, "hypot"),
    ))


def factorial(value: object) -> cas.Number:
    number = _finite_integer(value, "factorial")
    if number < 0:
        raise ValueError("factorial requiere un entero no negativo")
    return cas.Number(math.factorial(number))


def gcd(left: object, right: object) -> cas.Number:
    return cas.Number(math.gcd(
        _finite_integer(left, "gcd"),
        _finite_integer(right, "gcd"),
    ))


def lcm(left: object, right: object) -> cas.Number:
    return cas.Number(math.lcm(
        _finite_integer(left, "lcm"),
        _finite_integer(right, "lcm"),
    ))


def is_even(value: object) -> cas.BoolExpr:
    return cas.BoolExpr(_finite_integer(value, "is_even") % 2 == 0)


def is_odd(value: object) -> cas.BoolExpr:
    return cas.BoolExpr(_finite_integer(value, "is_odd") % 2 != 0)


def length(value: object) -> cas.Number:
    if isinstance(value, cas.TextExpr):
        return value.length()
    from utils.evaluator import _sequence_values

    return cas.Number(len(_sequence_values(value, "length")))


def char_at(value: object, index: object) -> cas.TextExpr:
    text = _text_value(value, "char_at")
    position = _finite_integer(index, "char_at")
    if position < 0:
        raise IndexError("Índice fuera de rango")
    return cas.TextExpr(text).charAt(cas.Number(position))


def substring(value: object, start: object, end: object) -> cas.TextExpr:
    text = _text_value(value, "substring")
    begin = _finite_integer(start, "substring")
    finish = _finite_integer(end, "substring")
    if begin < 0 or finish < begin or finish > len(text):
        raise IndexError("Rango fuera de texto")
    return cas.TextExpr(text[begin:finish])


def contains(value: object, search: object) -> cas.BoolExpr:
    return cas.BoolExpr(
        _text_value(search, "contains") in _text_value(value, "contains")
    )


def starts_with(value: object, prefix: object) -> cas.BoolExpr:
    return cas.BoolExpr(
        _text_value(value, "starts_with").startswith(_text_value(prefix, "starts_with"))
    )


def ends_with(value: object, suffix: object) -> cas.BoolExpr:
    return cas.BoolExpr(
        _text_value(value, "ends_with").endswith(_text_value(suffix, "ends_with"))
    )


def upper(value: object) -> cas.TextExpr:
    return cas.TextExpr(_text_value(value, "upper").upper())


def lower(value: object) -> cas.TextExpr:
    return cas.TextExpr(_text_value(value, "lower").lower())


def trim(value: object) -> cas.TextExpr:
    return cas.TextExpr(_text_value(value, "trim").strip())


def replace(value: object, old: object, new: object) -> cas.TextExpr:
    return cas.TextExpr(
        _text_value(value, "replace").replace(
            _text_value(old, "replace"),
            _text_value(new, "replace"),
        )
    )


def split(value: object, separator: object) -> object:
    from models import HezaList

    parts = _text_value(value, "split").split(_text_value(separator, "split"))
    return HezaList(cas.TextExpr(part) for part in parts)


def join(separator: object, values: object) -> cas.TextExpr:
    from utils.evaluator import _sequence_values

    items = _sequence_values(values, "join")
    return cas.TextExpr(
        _text_value(separator, "join").join(
            _text_value(item, "join") for item in items
        )
    )


def random_value() -> cas.Number:
    return cas.Number(random.random())


def choice(values: object) -> object:
    from utils.evaluator import _sequence_values

    candidates = _sequence_values(values, "choice")
    if not candidates:
        raise ValueError("choice no acepta una colección vacía")
    return random.choice(candidates)


def det(matrix: object) -> cas.Arithmetics:
    from utils.evaluator import _matrix_determinant

    return _matrix_determinant(matrix)


def simplify(value: object) -> object:
    if not isinstance(value, cas.Expr):
        raise TypeError("simplify requiere una expresión HSCE")
    return value.simplify()


def pressed(key: object) -> cas.BoolExpr:
    return cas.BoolExpr(keyboard.is_pressed(str(key)))


def sleep(milliseconds: object) -> cas.NullExpr:
    duration = _finite_number(milliseconds, "sleep")
    if duration < 0:
        raise ValueError("sleep requiere una duración no negativa")
    time.sleep(duration / 1000)
    return cas.NullExpr()

def now_ns() -> cas.Number:
    return cas.Number(time.perf_counter_ns())

def plt2d(expr: cas.Arithmetics, var: cas.Variable, limI: object, limS: object) -> cas.NullExpr:
    if not isinstance(var, cas.Variable):
        raise ValueError(f"la funcion 'graph2d' esperaba una variable como segundo parametro y se recibio: {type(var)}")
    cas.plot_2d(expr, var.__str__(), _finite_number(limI, "graph2d"), _finite_number(limS, "graph2d"))

    return cas.NullExpr()

def pltMatrix(matrix: object, paint: object = None) -> cas.NullExpr:
    if not isinstance(matrix, cas.TupleExpr):
        raise TypeError("graphMatrix requiere una matriz (tupla de tuplas)")
    if paint is None:
        paint = cas.FiniteSet([])
    if not isinstance(paint, cas.FiniteSet):
        raise TypeError(
            "graphMatrix: el segundo argumento debe ser un conjunto {v1, v2, ...}"
        )

    n_rows = int(matrix.cardinality().to_double())
    if n_rows == 0:
        raise ValueError("graphMatrix: matriz vacia")

    n_cols = -1
    for r in range(n_rows):
        row = matrix.extract(r)
        if not isinstance(row, cas.TupleExpr):
            raise TypeError(f"graphMatrix: la fila {r} no es una tupla")
        cols = int(row.cardinality().to_double())
        if n_cols < 0:
            n_cols = cols
        elif cols != n_cols:
            raise ValueError(
                f"graphMatrix: la fila {r} tiene {cols} columnas, "
                f"se esperaban {n_cols}"
            )

    cas.plot_matrix(matrix, paint)
    return cas.NullExpr()

def pltSparseMatrix(vals: object, rows: object, cols: object) -> cas.NullExpr:
    from utils.evaluator import _sequence_values
    v = cas.TupleExpr(_sequence_values(vals, "graphSparseMatrix"))
    r = cas.TupleExpr(_sequence_values(rows, "graphSparseMatrix"))
    c = cas.TupleExpr(_sequence_values(cols, "graphSparseMatrix"))
    cas.plot_sparse_matrix(v, r, c)
    return cas.NullExpr()

def pltFlow(sources: object, targets: object, values: object, kappa: object) -> cas.NullExpr:
    from utils.evaluator import _sequence_values
    s = cas.TupleExpr(_sequence_values(sources, "graphFlow"))
    t = cas.TupleExpr(_sequence_values(targets, "graphFlow"))
    v = cas.TupleExpr(_sequence_values(values, "graphFlow"))
    cas.plot_network(s, t, v, _finite_integer(kappa, "graphFlow"))
    return cas.NullExpr()

def solve_sor_heza(neighbors: object, b: object, omega: object,
                   max_iter: object, tol: object) -> object:
    from utils.evaluator import _sequence_values
    from models import HezaList

    # Convertir neighbors: HezaList de HezaList de Number → list[list[int]]
    neighbors_py = []
    for n_list in _sequence_values(neighbors, "solveSOR"):
        neighbors_py.append([
            _finite_integer(v, "solveSOR")
            for v in _sequence_values(n_list, "solveSOR")
        ])

    # Convertir b: HezaList de Number → list[float]
    b_py = [_finite_number(v, "solveSOR") for v in _sequence_values(b, "solveSOR")]

    y_py = cas.solve_sor(
        neighbors_py,
        b_py,
        _finite_number(omega, "solveSOR"),
        _finite_integer(max_iter, "solveSOR"),
        _finite_number(tol, "solveSOR"),
    )

    return HezaList([cas.Number(v) for v in y_py])

def solveLinear(A: object, b: object, method: object = "auto") -> cas.TupleExpr:
    if not isinstance(A, cas.TupleExpr):
        raise TypeError("solveLinear requiere una matriz (tupla de tuplas)")
    if not isinstance(b, cas.TupleExpr):
        raise TypeError("solveLinear requiere un vector b")
    m = method if isinstance(method, str) else _text_value(method, "solveLinear")
    return cas.solve_linear(A, b, m)

def transpose(value: object) -> cas.TupleExpr:
    if not isinstance(value, cas.TupleExpr):
        raise TypeError("traspose requiere una matriz (tupla de tuplas)")
    return cas.transpose(value)

def solveFlow(origins: object, targets: object, b: object,
              n_nodes: object, method: object = "laplacian") -> cas.TupleExpr:
    m = method if isinstance(method, str) else _text_value(method, "solveFlow")
    return cas.solve_flow(origins, targets, b,
                          _finite_integer(n_nodes, "solveFlow"), m)

BUILTIN_FUNCTIONS: dict[str, Callable[..., object]] = {
    "max": max,
    "min": min,
    "rand": rand,
    "sin": sin,
    "cos": cos,
    "tan": tan,
    "cot": cot,
    "sec": sec,
    "csc": csc,
    "arcsin": arcsin,
    "arccos": arccos,
    "arctan": arctan,
    "arccot": arccot,
    "arcsec": arcsec,
    "arccsc": arccsc,
    "sinh": sinh,
    "cosh": cosh,
    "tanh": tanh,
    "coth": coth,
    "sech": sech,
    "csch": csch,
    "arcsinh": arcsinh,
    "arccosh": arccosh,
    "arctanh": arctanh,
    "arccoth": arccoth,
    "arcsech": arcsech,
    "arccsch": arccsch,
    "ln": ln,
    "exp": exp,
    "sqrt": sqrt,
    "floor": floor,
    "ceil": ceil,
    "abs": abs,
    "round": round,
    "trunc": trunc,
    "sign": sign,
    "log": log,
    "degrees": degrees,
    "radians": radians,
    "hypot": hypot,
    "factorial": factorial,
    "gcd": gcd,
    "lcm": lcm,
    "is_even": is_even,
    "is_odd": is_odd,
    "length": length,
    "char_at": char_at,
    "substring": substring,
    "contains": contains,
    "starts_with": starts_with,
    "ends_with": ends_with,
    "upper": upper,
    "lower": lower,
    "trim": trim,
    "replace": replace,
    "split": split,
    "join": join,
    "random": random_value,
    "choice": choice,
    "det": det,
    "simplify": simplify,
    "pressed": pressed,
    "sleep": sleep,
    "now": now_ns,
    "graph2d": plt2d,
    "graphMatrix": pltMatrix,
    "graphSparseMatrix": pltSparseMatrix,
    "graphFlow": pltFlow,
    "solveSOR": solve_sor_heza,
    "solveLinear": solveLinear,
    "traspose": transpose,
    "solveFlow": solveFlow
}
