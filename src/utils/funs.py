import builtins
import math
import random
import time
from collections.abc import Callable
from pydantic import BaseModel

import keyboard
import engine.HSCE as cas


def _finite_number(value: object, function_name: str = "function") -> float:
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


def rand_int(start: object, end: object) -> cas.Number:
    lower = _finite_number(start, "rand")
    upper = _finite_number(end, "rand")
    if not lower.is_integer() or not upper.is_integer():
        raise ValueError("rand requiere límites enteros")
    if lower > upper:
        raise ValueError("El límite inicial de rand debe ser menor o igual al final")
    return cas.Number(random.randint(int(lower), int(upper)))

def randunif(start: object, end: object) -> cas.Number:
    lower = _finite_number(start, "rand")
    upper = _finite_number(end, "rand")
    if lower > upper:
        raise ValueError("El límite inicial de rand debe ser menor o igual al final")
    return cas.Number(random.uniform(int(lower), int(upper)))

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

def slider(var, min_val, max_val, default, label=""):
    if not isinstance(var, cas.Variable):
        raise TypeError("slider requiere una Variable como primer argumento")
    lbl = label if isinstance(label, str) else _text_value(label, "slider")
    return cas.make_slider(var.__str__(),
                          _finite_number(min_val, "slider"),
                          _finite_number(max_val, "slider"),
                          _finite_number(default, "slider"), lbl)

def slider_int(var, min_val, max_val, default, label=""):
    if not isinstance(var, cas.Variable):
        raise TypeError("slider_int requiere una Variable")
    lbl = label if isinstance(label, str) else _text_value(label, "slider_int")
    return cas.make_slider_int(var.__str__(),
                              _finite_integer(min_val, "slider_int"),
                              _finite_integer(max_val, "slider_int"),
                              _finite_integer(default, "slider_int"), lbl)

def check(var, default=False, label=""):
    if not isinstance(var, cas.Variable):
        raise TypeError("check requiere una Variable")
    lbl = label if isinstance(label, str) else _text_value(label, "check")
    if not isinstance(default, cas.BoolExpr):
        raise TypeError("check default debe ser booleano")
    return cas.make_check(var.__str__(), bool(default), lbl)

def combo(var, options, default=0, label=""):
    if not isinstance(var, cas.Variable):
        raise TypeError("combo requiere una Variable")
    from utils.evaluator import _sequence_values
    items = _sequence_values(options, "combo")
    strs = []
    for it in items:
        if isinstance(it, cas.TextExpr):
            strs.append(str(it))
        else:
            raise TypeError("combo: opciones deben ser textos")
    lbl = label if isinstance(label, str) else _text_value(label, "combo")
    return cas.make_combo(var.__str__(), strs,
                         _finite_integer(default, "combo"), lbl)

def controls(*items):
    return cas.make_control_list(list(items))

def G2D(expr, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("G2D requiere una Variable como segundo argumento")
    if not isinstance(expr, cas.Arithmetics):
        raise ValueError("G2D requiere una expresion aritmetica")
    lbl = label if isinstance(label, str) else _text_value(label, "G2D")
    return cas.make_line2d(expr, var.__str__(),
                           _finite_number(limI, "G2D"),
                           _finite_number(limS, "G2D"),
                           "", lbl)

def GBars(values, labels=None, label=""):
    from utils.evaluator import _sequence_values
    vals = [_finite_number(v, "GBars") for v in _sequence_values(values, "GBars")]
    lbl_series = label if isinstance(label, str) else _text_value(label, "GBars")
    if labels is None:
        return cas.make_bars(vals, [], lbl_series)
    strs = []
    for l in _sequence_values(labels, "GBars"):
        if isinstance(l, cas.TextExpr):
            strs.append(str(l))
        else:
            strs.append(_text_value(l, "GBars"))
    return cas.make_bars(vals, strs, lbl_series)

def GScatter(xs, ys, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GScatter") for v in _sequence_values(xs, "GScatter")]
    ysv = [_finite_number(v, "GScatter") for v in _sequence_values(ys, "GScatter")]
    if len(xsv) != len(ysv):
        raise ValueError("GScatter: xs y ys deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GScatter")
    return cas.make_scatter2d(xsv, ysv, lbl)

def GArea(expr, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("GArea requiere una Variable")
    if not isinstance(expr, cas.Arithmetics):
        raise ValueError("GArea requiere una expresion aritmetica")
    lbl = label if isinstance(label, str) else _text_value(label, "GArea")
    return cas.make_area2d(expr, var.__str__(),
                           _finite_number(limI, "GArea"),
                           _finite_number(limS, "GArea"), lbl)

def GBand(f_lo, f_hi, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("GBand requiere una Variable")
    if not isinstance(f_lo, cas.Arithmetics) or not isinstance(f_hi, cas.Arithmetics):
        raise ValueError("GBand requiere dos expresiones aritmeticas")
    lbl = label if isinstance(label, str) else _text_value(label, "GBand")
    return cas.make_band2d(f_lo, f_hi, var.__str__(),
                           _finite_number(limI, "GBand"),
                           _finite_number(limS, "GBand"), lbl)

def GStairs(expr, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("GStairs requiere una Variable")
    if not isinstance(expr, cas.Arithmetics):
        raise ValueError("GStairs requiere una expresion aritmetica")
    lbl = label if isinstance(label, str) else _text_value(label, "GStairs")
    return cas.make_stairs2d(expr, var.__str__(),
                             _finite_number(limI, "GStairs"),
                             _finite_number(limS, "GStairs"), lbl)

def GParametric2D(fx, fy, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("GParametric2D requiere una Variable")
    if not isinstance(fx, cas.Arithmetics) or not isinstance(fy, cas.Arithmetics):
        raise ValueError("GParametric2D requiere dos expresiones aritmeticas")
    lbl = label if isinstance(label, str) else _text_value(label, "GParametric2D")
    return cas.make_parametric2d(fx, fy, var.__str__(),
                                 _finite_number(limI, "GParametric2D"),
                                 _finite_number(limS, "GParametric2D"), lbl)

def GLines(xs, ys, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GLines") for v in _sequence_values(xs, "GLines")]
    ysv = [_finite_number(v, "GLines") for v in _sequence_values(ys, "GLines")]
    if len(xsv) != len(ysv):
        raise ValueError("GLines: xs y ys deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GLines")
    return cas.make_lines2d(xsv, ysv, lbl)

def GStems(xs, ys, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GStems") for v in _sequence_values(xs, "GStems")]
    ysv = [_finite_number(v, "GStems") for v in _sequence_values(ys, "GStems")]
    if len(xsv) != len(ysv):
        raise ValueError("GStems: xs y ys deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GStems")
    return cas.make_stems(xsv, ysv, lbl)

def GHistogram(values, bins=30, label=""):
    from utils.evaluator import _sequence_values
    vals = [_finite_number(v, "GHistogram") for v in _sequence_values(values, "GHistogram")]
    lbl = label if isinstance(label, str) else _text_value(label, "GHistogram")
    return cas.make_histogram(vals, _finite_integer(bins, "GHistogram"), lbl)

def GErrorBars(xs, ys, errs, axis="y", label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GErrorBars") for v in _sequence_values(xs, "GErrorBars")]
    ysv = [_finite_number(v, "GErrorBars") for v in _sequence_values(ys, "GErrorBars")]
    esv = [_finite_number(v, "GErrorBars") for v in _sequence_values(errs, "GErrorBars")]
    ax = axis if isinstance(axis, str) else _text_value(axis, "GErrorBars")
    if ax not in ("x", "y"):
        raise ValueError("GErrorBars: axis debe ser 'x' o 'y'")
    lbl = label if isinstance(label, str) else _text_value(label, "GErrorBars")
    return cas.make_error_bars(xsv, ysv, esv, ax, lbl)

def GMatrix(matrix, paint=None, label=""):
    if not isinstance(matrix, cas.TupleExpr):
        raise TypeError("GMatrix requiere una matriz (tupla de tuplas)")
    if paint is None:
        paint = cas.FiniteSet([])
    if not isinstance(paint, cas.FiniteSet):
        raise TypeError("GMatrix: paint debe ser un conjunto")
    lbl = label if isinstance(label, str) else _text_value(label, "GMatrix")
    return cas.make_matrix(matrix, paint, lbl)

def GHeatmap(matrix, xmin, xmax, ymin, ymax, label=""):
    if not isinstance(matrix, cas.TupleExpr):
        raise TypeError("GHeatmap requiere una matriz")
    lbl = label if isinstance(label, str) else _text_value(label, "GHeatmap")
    return cas.make_heatmap(matrix,
                            _finite_number(xmin, "GHeatmap"),
                            _finite_number(xmax, "GHeatmap"),
                            _finite_number(ymin, "GHeatmap"),
                            _finite_number(ymax, "GHeatmap"), lbl)

def GSparseMatrix(vals, rows, cols, label=""):
    from utils.evaluator import _sequence_values
    v = [_finite_number(x, "GSparseMatrix") for x in _sequence_values(vals, "GSparseMatrix")]
    r = [_finite_integer(x, "GSparseMatrix") for x in _sequence_values(rows, "GSparseMatrix")]
    c = [_finite_integer(x, "GSparseMatrix") for x in _sequence_values(cols, "GSparseMatrix")]
    if len(v) != len(r) or len(v) != len(c):
        raise ValueError("GSparseMatrix: vals/rows/cols deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GSparseMatrix")
    return cas.make_sparse_matrix(v, r, c, lbl)

def GContour(f, var1, lim1_i, lim1_s, var2, lim2_i, lim2_s, n=100, levels=12, label=""):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("GContour requiere una expresion aritmetica")
    if not isinstance(var1, cas.Variable) or not isinstance(var2, cas.Variable):
        raise ValueError("GContour requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GContour")
    return cas.make_contour(f, var1.__str__(), var2.__str__(),
                            _finite_number(lim1_i, "GContour"),
                            _finite_number(lim1_s, "GContour"),
                            _finite_number(lim2_i, "GContour"),
                            _finite_number(lim2_s, "GContour"),
                            _finite_integer(n, "GContour"),
                            _finite_integer(levels, "GContour"), lbl)

def GLine3D(xs, ys, zs, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GLine3D") for v in _sequence_values(xs, "GLine3D")]
    ysv = [_finite_number(v, "GLine3D") for v in _sequence_values(ys, "GLine3D")]
    zsv = [_finite_number(v, "GLine3D") for v in _sequence_values(zs, "GLine3D")]
    lbl = label if isinstance(label, str) else _text_value(label, "GLine3D")
    return cas.make_line3d(xsv, ysv, zsv, lbl)

def GScatter3D(xs, ys, zs, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GScatter3D") for v in _sequence_values(xs, "GScatter3D")]
    ysv = [_finite_number(v, "GScatter3D") for v in _sequence_values(ys, "GScatter3D")]
    zsv = [_finite_number(v, "GScatter3D") for v in _sequence_values(zs, "GScatter3D")]
    lbl = label if isinstance(label, str) else _text_value(label, "GScatter3D")
    return cas.make_scatter3d(xsv, ysv, zsv, lbl)

def GSurface3D(xs, ys, zs, n_cols, n_rows, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GSurface3D") for v in _sequence_values(xs, "GSurface3D")]
    ysv = [_finite_number(v, "GSurface3D") for v in _sequence_values(ys, "GSurface3D")]
    zsv = [_finite_number(v, "GSurface3D") for v in _sequence_values(zs, "GSurface3D")]
    lbl = label if isinstance(label, str) else _text_value(label, "GSurface3D")
    return cas.make_surface3d(xsv, ysv, zsv,
                              _finite_integer(n_cols, "GSurface3D"),
                              _finite_integer(n_rows, "GSurface3D"), lbl)

def GParametric3D(fx, fy, fz, var, limI, limS, label=""):
    if not isinstance(var, cas.Variable):
        raise ValueError("GParametric3D requiere una Variable")
    for f in (fx, fy, fz):
        if not isinstance(f, cas.Arithmetics):
            raise ValueError("GParametric3D requiere tres expresiones")
    lbl = label if isinstance(label, str) else _text_value(label, "GParametric3D")
    return cas.make_parametric3d(fx, fy, fz, var.__str__(),
                                 _finite_number(limI, "GParametric3D"),
                                 _finite_number(limS, "GParametric3D"), lbl)

def GSurfaceFn3D(f, x, limX_i, limX_s, y, limY_i, limY_s, n=40, label=""):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("GSurfaceFn3D requiere una expresion")
    if not isinstance(x, cas.Variable) or not isinstance(y, cas.Variable):
        raise ValueError("GSurfaceFn3D requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GSurfaceFn3D")
    return cas.make_surface_fn3d(f, x.__str__(), y.__str__(),
                                 _finite_number(limX_i, "GSurfaceFn3D"),
                                 _finite_number(limX_s, "GSurfaceFn3D"),
                                 _finite_number(limY_i, "GSurfaceFn3D"),
                                 _finite_number(limY_s, "GSurfaceFn3D"),
                                 _finite_integer(n, "GSurfaceFn3D"), lbl)

def GVectorField(xs, ys, us, vs, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GVectorField") for v in _sequence_values(xs, "GVectorField")]
    ysv = [_finite_number(v, "GVectorField") for v in _sequence_values(ys, "GVectorField")]
    usv = [_finite_number(v, "GVectorField") for v in _sequence_values(us, "GVectorField")]
    vsv = [_finite_number(v, "GVectorField") for v in _sequence_values(vs, "GVectorField")]
    lbl = label if isinstance(label, str) else _text_value(label, "GVectorField")
    return cas.make_vector_field(xsv, ysv, usv, vsv, lbl)

def GNetwork(src, tgt, vals, n_cols, label=""):
    from utils.evaluator import _sequence_values
    s = [_finite_integer(v, "GNetwork") for v in _sequence_values(src, "GNetwork")]
    t = [_finite_integer(v, "GNetwork") for v in _sequence_values(tgt, "GNetwork")]
    v = [_finite_number(x, "GNetwork") for x in _sequence_values(vals, "GNetwork")]
    if len(s) != len(t) or len(s) != len(v):
        raise ValueError("GNetwork: src/tgt/vals deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GNetwork")
    return cas.make_network(s, t, v, _finite_integer(n_cols, "GNetwork"), lbl)

def GPolar(r_expr, theta_var, limI, limS, label=""):
    if not isinstance(theta_var, cas.Variable):
        raise ValueError("GPolar requiere una Variable")
    if not isinstance(r_expr, cas.Arithmetics):
        raise ValueError("GPolar requiere una expresion aritmetica")
    lbl = label if isinstance(label, str) else _text_value(label, "GPolar")
    return cas.make_polar(r_expr, theta_var.__str__(),
                          _finite_number(limI, "GPolar"),
                          _finite_number(limS, "GPolar"), lbl)

def GContourFilled(f, var1, lim1_i, lim1_s, var2, lim2_i, lim2_s, n=100, levels=12, label=""):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("GContourFilled requiere una expresion aritmetica")
    if not isinstance(var1, cas.Variable) or not isinstance(var2, cas.Variable):
        raise ValueError("GContourFilled requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GContourFilled")
    return cas.make_contour_filled(f, var1.__str__(), var2.__str__(),
                                   _finite_number(lim1_i, "GContourFilled"),
                                   _finite_number(lim1_s, "GContourFilled"),
                                   _finite_number(lim2_i, "GContourFilled"),
                                   _finite_number(lim2_s, "GContourFilled"),
                                   _finite_integer(n, "GContourFilled"),
                                   _finite_integer(levels, "GContourFilled"), lbl)

def GBoxPlot(datasets, labels=None, label=""):
    from utils.evaluator import _sequence_values
    sets = []
    for s in _sequence_values(datasets, "GBoxPlot"):
        sets.append([_finite_number(v, "GBoxPlot") for v in _sequence_values(s, "GBoxPlot")])
    if not sets:
        raise ValueError("GBoxPlot: sin datasets")
    lbl_list = []
    if labels is not None:
        for l in _sequence_values(labels, "GBoxPlot"):
            if isinstance(l, cas.TextExpr):
                lbl_list.append(str(l))
            else:
                lbl_list.append(_text_value(l, "GBoxPlot"))
    lbl = label if isinstance(label, str) else _text_value(label, "GBoxPlot")
    return cas.make_boxplot(sets, lbl_list, lbl)

def GViolin(datasets, labels=None, label=""):
    from utils.evaluator import _sequence_values
    sets = []
    for s in _sequence_values(datasets, "GViolin"):
        sets.append([_finite_number(v, "GViolin") for v in _sequence_values(s, "GViolin")])
    if not sets:
        raise ValueError("GViolin: sin datasets")
    lbl_list = []
    if labels is not None:
        for l in _sequence_values(labels, "GViolin"):
            if isinstance(l, cas.TextExpr):
                lbl_list.append(str(l))
            else:
                lbl_list.append(_text_value(l, "GViolin"))
    lbl = label if isinstance(label, str) else _text_value(label, "GViolin")
    return cas.make_violin(sets, lbl_list, lbl)

def GHistogram2D(xs, ys, bins=30, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GHistogram2D") for v in _sequence_values(xs, "GHistogram2D")]
    ysv = [_finite_number(v, "GHistogram2D") for v in _sequence_values(ys, "GHistogram2D")]
    if len(xsv) != len(ysv):
        raise ValueError("GHistogram2D: xs y ys deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GHistogram2D")
    return cas.make_histogram2d(xsv, ysv, _finite_integer(bins, "GHistogram2D"), lbl)

def GAnnotated(xs, ys, texts, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GAnnotated") for v in _sequence_values(xs, "GAnnotated")]
    ysv = [_finite_number(v, "GAnnotated") for v in _sequence_values(ys, "GAnnotated")]
    tsv = []
    for t in _sequence_values(texts, "GAnnotated"):
        if isinstance(t, cas.TextExpr):
            tsv.append(str(t))
        else:
            tsv.append(_text_value(t, "GAnnotated"))
    if len(xsv) != len(ysv) or len(xsv) != len(tsv):
        raise ValueError("GAnnotated: xs, ys y texts deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GAnnotated")
    return cas.make_annotated(xsv, ysv, tsv, lbl)

def GPie(values, labels=None, label=""):
    from utils.evaluator import _sequence_values
    vals = [_finite_number(v, "GPie") for v in _sequence_values(values, "GPie")]
    lbl_list = []
    if labels is not None:
        for l in _sequence_values(labels, "GPie"):
            if isinstance(l, cas.TextExpr):
                lbl_list.append(str(l))
            else:
                lbl_list.append(_text_value(l, "GPie"))
    lbl = label if isinstance(label, str) else _text_value(label, "GPie")
    return cas.make_pie(vals, lbl_list, lbl)

def GImage(data, width, height, channels=cas.Number(4), label=""):
    from utils.evaluator import _sequence_values
    flat = [_finite_number(v, "GImage") for v in _sequence_values(data, "GImage")]
    w = _finite_integer(width, "GImage")
    h = _finite_integer(height, "GImage")
    ch = _finite_integer(channels, "GImage")
    # Default bounds: [-0.5, w-0.5] x [h-0.5, -0.5] (Y invertido, como imagen)
    xmn = -0.5
    xmx = (w - 0.5) 
    ymn = (h - 0.5)
    ymx = -0.5 
    lbl = label if isinstance(label, str) else _text_value(label, "GImage")
    return cas.make_image(flat, w, h, ch, xmn, xmx, ymn, ymx, lbl)

def GQuiverFromFn(fx, fy, x, limX_i, limX_s, y, limY_i, limY_s, n=20, label=""):
    if not isinstance(fx, cas.Arithmetics) or not isinstance(fy, cas.Arithmetics):
        raise ValueError("GQuiverFromFn requiere dos expresiones aritmeticas")
    if not isinstance(x, cas.Variable) or not isinstance(y, cas.Variable):
        raise ValueError("GQuiverFromFn requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GQuiverFromFn")
    return cas.make_quiver_from_fn(fx, fy,
                                   x.__str__(), _finite_number(limX_i, "GQuiverFromFn"),
                                   _finite_number(limX_s, "GQuiverFromFn"),
                                   y.__str__(), _finite_number(limY_i, "GQuiverFromFn"),
                                   _finite_number(limY_s, "GQuiverFromFn"),
                                   _finite_integer(n, "GQuiverFromFn"), lbl)

def GStreamlines(fx, fy, x, limX_i, limX_s, y, limY_i, limY_s,
                 n_seeds=40, n_steps=200, step=0.02, label=""):
    if not isinstance(fx, cas.Arithmetics) or not isinstance(fy, cas.Arithmetics):
        raise ValueError("GStreamlines requiere dos expresiones")
    if not isinstance(x, cas.Variable) or not isinstance(y, cas.Variable):
        raise ValueError("GStreamlines requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GStreamlines")
    return cas.make_streamlines(fx, fy,
                                x.__str__(), _finite_number(limX_i, "GStreamlines"),
                                _finite_number(limX_s, "GStreamlines"),
                                y.__str__(), _finite_number(limY_i, "GStreamlines"),
                                _finite_number(limY_s, "GStreamlines"),
                                _finite_integer(n_seeds, "GStreamlines"),
                                _finite_integer(n_steps, "GStreamlines"),
                                _finite_number(step, "GStreamlines"), lbl)

def GWireframe(xs, ys, zs, n_cols, n_rows, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GWireframe") for v in _sequence_values(xs, "GWireframe")]
    ysv = [_finite_number(v, "GWireframe") for v in _sequence_values(ys, "GWireframe")]
    zsv = [_finite_number(v, "GWireframe") for v in _sequence_values(zs, "GWireframe")]
    lbl = label if isinstance(label, str) else _text_value(label, "GWireframe")
    return cas.make_wireframe(xsv, ysv, zsv,
                              _finite_integer(n_cols, "GWireframe"),
                              _finite_integer(n_rows, "GWireframe"), lbl)

def GWireframeFn(f, x, limX_i, limX_s, y, limY_i, limY_s, n=40, label=""):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("GWireframeFn requiere una expresion")
    if not isinstance(x, cas.Variable) or not isinstance(y, cas.Variable):
        raise ValueError("GWireframeFn requiere dos variables")
    lbl = label if isinstance(label, str) else _text_value(label, "GWireframeFn")
    return cas.make_wireframe_fn(f, x.__str__(), y.__str__(),
                                 _finite_number(limX_i, "GWireframeFn"),
                                 _finite_number(limX_s, "GWireframeFn"),
                                 _finite_number(limY_i, "GWireframeFn"),
                                 _finite_number(limY_s, "GWireframeFn"),
                                 _finite_integer(n, "GWireframeFn"), lbl)

def GScatter3DColor(xs, ys, zs, cs, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GScatter3DColor") for v in _sequence_values(xs, "GScatter3DColor")]
    ysv = [_finite_number(v, "GScatter3DColor") for v in _sequence_values(ys, "GScatter3DColor")]
    zsv = [_finite_number(v, "GScatter3DColor") for v in _sequence_values(zs, "GScatter3DColor")]
    csv = [_finite_number(v, "GScatter3DColor") for v in _sequence_values(cs, "GScatter3DColor")]
    if len(xsv) != len(ysv) or len(xsv) != len(zsv) or len(xsv) != len(csv):
        raise ValueError("GScatter3DColor: xs/ys/zs/cs deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GScatter3DColor")
    return cas.make_scatter3d_color(xsv, ysv, zsv, csv, lbl)

def GBars3D(xs, ys, zs, label=""):
    from utils.evaluator import _sequence_values
    xsv = [_finite_number(v, "GBars3D") for v in _sequence_values(xs, "GBars3D")]
    ysv = [_finite_number(v, "GBars3D") for v in _sequence_values(ys, "GBars3D")]
    zsv = [_finite_number(v, "GBars3D") for v in _sequence_values(zs, "GBars3D")]
    if len(xsv) != len(ysv) or len(xsv) != len(zsv):
        raise ValueError("GBars3D: xs/ys/zs deben coincidir")
    lbl = label if isinstance(label, str) else _text_value(label, "GBars3D")
    return cas.make_bars3d(xsv, ysv, zsv, lbl)

def GPolarBars(values, labels=None, label=""):
    from utils.evaluator import _sequence_values
    vals = [_finite_number(v, "GPolarBars") for v in _sequence_values(values, "GPolarBars")]
    lbl_list = []
    if labels is not None:
        for l in _sequence_values(labels, "GPolarBars"):
            if isinstance(l, cas.TextExpr):
                lbl_list.append(str(l))
            else:
                lbl_list.append(_text_value(l, "GPolarBars"))
    lbl = label if isinstance(label, str) else _text_value(label, "GPolarBars")
    return cas.make_polar_bars(vals, lbl_list, lbl)

def GRefLine(values, axis="x", label="", color=""):
    from utils.evaluator import _sequence_values
    vals = [_finite_number(v, "GRefLine") for v in _sequence_values(values, "GRefLine")]
    ax = axis if isinstance(axis, str) else _text_value(axis, "GRefLine")
    if ax not in ("x", "y"):
        raise ValueError("GRefLine: axis debe ser 'x' o 'y'")
    lbl = label if isinstance(label, str) else _text_value(label, "GRefLine")
    clr = color if isinstance(color, str) else _text_value(color, "GRefLine")
    return cas.make_ref_line(vals, ax, lbl, clr)

def GRefRegion(x0, x1, y0, y1, alpha=0.15, label="", color=""):
    def to_bound(v, is_min):
        if isinstance(v, cas.NullExpr):
            return float('-inf') if is_min else float('inf')
        return _finite_number(v, "GRefRegion")
    x0v = to_bound(x0, True)
    x1v = to_bound(x1, False)
    y0v = to_bound(y0, True)
    y1v = to_bound(y1, False)
    lbl = label if isinstance(label, str) else _text_value(label, "GRefRegion")
    clr = color if isinstance(color, str) else _text_value(color, "GRefRegion")
    return cas.make_ref_region(x0v, x1v, y0v, y1v,
                               _finite_number(alpha, "GRefRegion"),
                               lbl, clr)

def on_y2(g):
    if not isinstance(g, cas.Graph):
        raise TypeError("on_y2 requiere un Graph")
    g.set_y_axis(2)
    return g


def _pair_to_py_tuple(pair_obj):
    """Convierte un par (key, value) de Heza o Python a tupla Python."""
    # Caso 1: ya es tupla Python (llamada desde Python directo)
    if isinstance(pair_obj, tuple):
        if len(pair_obj) != 2:
            raise ValueError(f"style: cada par debe tener 2 elementos, tiene {len(pair_obj)}")
        return pair_obj

    # Caso 2: es TupleExpr de Heza
    if isinstance(pair_obj, cas.TupleExpr):
        n = int(pair_obj.cardinality().to_double())
        if n != 2:
            raise ValueError(f"style: cada par debe tener 2 elementos, tiene {n}")
        k = pair_obj.extract(0)
        v = pair_obj.extract(1)
        if not isinstance(k, cas.TextExpr):
            raise TypeError(f"style: la clave debe ser texto, no {type(k).__name__}")
        key = str(k)
        if isinstance(v, cas.TextExpr):
            val = str(v)
        elif isinstance(v, cas.BoolExpr):
            val = bool(v)
        else:
            raise TypeError(f"style: el valor debe ser texto o bool, no {type(v).__name__}")
        return (key, val)

    raise TypeError(f"style: par invalido: {type(pair_obj).__name__}")


def style(*pairs):
    from models import HezaList

    if len(pairs) == 1:
        p = pairs[0]
        if isinstance(p, HezaList):
            pairs = tuple(p.to_list())
        elif isinstance(p, cas.TupleExpr):
            n = int(p.cardinality().to_double())
            # Distinguir un par suelto de una coleccion de pares:
            # si el primer elemento es TupleExpr, es una coleccion
            if n > 0 and isinstance(p.extract(0), cas.TupleExpr):
                pairs = tuple(p.extract(i) for i in range(n))

    return cas.make_style([_pair_to_py_tuple(p) for p in pairs])

def _dispatch_extras(extras, context):
    controls = None
    style_obj = None
    for e in extras:
        if isinstance(e, cas.ControlList):
            if controls is not None:
                raise TypeError(f"{context}: mas de un controls() dado")
            controls = e
        elif isinstance(e, cas.Style):
            if style_obj is not None:
                raise TypeError(f"{context}: mas de un style() dado")
            style_obj = e
        else:
            raise TypeError(f"{context}: argumento inesperado: {type(e).__name__}")
    return controls, style_obj

def section(graphs, title="", *extras):
    from utils.evaluator import _sequence_values
    items = _sequence_values(graphs, "section")
    if not items:
        raise ValueError("section: al menos un graph")
    t = title if isinstance(title, str) else _text_value(title, "section")
    controls, sty = _dispatch_extras(extras, "section")
    return cas.Section(items, t, controls, sty)

def plot(items, *extras):
    from utils.evaluator import _sequence_values
    controls, sty = _dispatch_extras(extras, "plot")
    graphs_or_sections = _sequence_values(items, "plot")
    if not graphs_or_sections:
        raise ValueError("plot: al menos un graph o seccion")
    if isinstance(graphs_or_sections[0], cas.Section):
        if controls is not None:
            raise ValueError("plot: con secciones, controls va dentro de section()")
        cas.plot_sections(graphs_or_sections, style=sty)
    else:
        sec = cas.Section(graphs_or_sections, "", controls, sty)
        cas.plot_sections([sec], style=sty)
    return cas.NullExpr()

graph = plot

# Alias: los dos nombres abren ventana
graph = plot

class HezaBuiltint(BaseModel):
    name: str
    args: list[str]
    callee: Callable[..., object]
    docstring: str
    return_type: str


BUILTINT_DEFINITION: dict[str, HezaBuiltint] = {
    "max": HezaBuiltint(
        name="max",
        args=["values"],
        callee=max,
        docstring="Obtiene el maximo de la secuencia",
        return_type="any"
    ),

    "min": HezaBuiltint(
        name="min",
        args=["values"],
        callee=min,
        docstring="Obtiene el minimo de la secuencia",
        return_type="any"
    ),

    "sin": HezaBuiltint(
        name="sin",
        args=["theta"],
        callee=sin,
        docstring="",
        return_type="any"
    ),
    "cos": HezaBuiltint(
        name="cos",
        args=["theta"],
        callee=cos,
        docstring="",
        return_type="any"
    ),
    "tan": HezaBuiltint(
        name="tan",
        args=["theta"],
        callee=tan,
        docstring="",
        return_type="any"
    ),
    "cot": HezaBuiltint(
        name="cot",
        args=["theta"],
        callee=cot,
        docstring="",
        return_type="any"
    ),
    "sec": HezaBuiltint(
        name="sec",
        args=["theta"],
        callee=sec,
        docstring="",
        return_type="any"
    ),
    "csc": HezaBuiltint(
        name="csc",
        args=["theta"],
        callee=csc,
        docstring="",
        return_type="any"
    ),
    "arcsin": HezaBuiltint(
        name="arcsin",
        args=["theta"],
        callee=arcsin,
        docstring="",
        return_type="any"
    ),
    "arccos": HezaBuiltint(
        name="arccos",
        args=["theta"],
        callee=arccos,
        docstring="",
        return_type="any"
    ),
    "arctan": HezaBuiltint(
        name="arctan",
        args=["theta"],
        callee=arctan,
        docstring="",
        return_type="any"
    ),
    "arccot": HezaBuiltint(
        name="arccot",
        args=["theta"],
        callee=arccot,
        docstring="",
        return_type="any"
    ),
    "arcsec": HezaBuiltint(
        name="arcsec",
        args=["theta"],
        callee=arcsec,
        docstring="",
        return_type="any"
    ),
    "arccsc": HezaBuiltint(
        name="arccsc",
        args=["theta"],
        callee=arccsc,
        docstring="",
        return_type="any"
    ),
    "sinh": HezaBuiltint(
        name="sinh",
        args=["theta"],
        callee=sinh,
        docstring="",
        return_type="any"
    ),
    "cosh": HezaBuiltint(
        name="cosh",
        args=["theta"],
        callee=cosh,
        docstring="",
        return_type="any"
    ),
    "tanh": HezaBuiltint(
        name="tanh",
        args=["theta"],
        callee=tanh,
        docstring="",
        return_type="any"
    ),
    "coth": HezaBuiltint(
        name="coth",
        args=["theta"],
        callee=coth,
        docstring="",
        return_type="any"
    ),
    "sech": HezaBuiltint(
        name="sech",
        args=["theta"],
        callee=sech,
        docstring="",
        return_type="any"
    ),
    "csch": HezaBuiltint(
        name="csch",
        args=["theta"],
        callee=csch,
        docstring="",
        return_type="any"
    ),
    "arcsinh": HezaBuiltint(
        name="arcsinh",
        args=["theta"],
        callee=arcsinh,
        docstring="",
        return_type="any"
    ),
    "arccosh": HezaBuiltint(
        name="arccosh",
        args=["theta"],
        callee=arccosh,
        docstring="",
        return_type="any"
    ),
    "arctanh": HezaBuiltint(
        name="arctanh",
        args=["theta"],
        callee=arctanh,
        docstring="",
        return_type="any"
    ),
    "arccoth": HezaBuiltint(
        name="arccoth",
        args=["theta"],
        callee=arccoth,
        docstring="",
        return_type="any"
    ),
    "arcsech": HezaBuiltint(
        name="arcsech",
        args=["theta"],
        callee=arcsech,
        docstring="",
        return_type="any"
    ),
    "arccsch": HezaBuiltint(
        name="arccsch",
        args=["theta"],
        callee=arccsch,
        docstring="",
        return_type="any"
    ),

    "ln": HezaBuiltint(
        name="ln",
        args=["x"],
        callee=ln,
        docstring="",
        return_type="any"
    ),
    "exp": HezaBuiltint(
        name="exp",
        args=["x"],
        callee=exp,
        docstring="",
        return_type="any"
    ),
    "sqrt": HezaBuiltint(
        name="sqrt",
        args=["x"],
        callee=sqrt,
        docstring="",
        return_type="any"
    ),
    "floor": HezaBuiltint(
        name="floor",
        args=["x"],
        callee=floor,
        docstring="",
        return_type="any"
    ),
    "ceil": HezaBuiltint(
        name="ceil",
        args=["x"],
        callee=ceil,
        docstring="",
        return_type="any"
    ),
    "abs": HezaBuiltint(
        name="abs",
        args=["x"],
        callee=abs,
        docstring="",
        return_type="any"
    ),

    "round": HezaBuiltint(
        name="round",
        args=["x", "digits"],
        callee=round,
        docstring="",
        return_type="any"
    ),
    "trunc": HezaBuiltint(
        name="trunc",
        args=["x"],
        callee=trunc,
        docstring="",
        return_type="any"
    ),
    "sign": HezaBuiltint(
        name="sign",
        args=["x"],
        callee=sign,
        docstring="",
        return_type="any"
    ),
    "log": HezaBuiltint(
        name="log",
        args=["x", "base"],
        callee=log,
        docstring="",
        return_type="any"
    ),

    "degrees": HezaBuiltint(
        name="degrees",
        args=["theta"],
        callee=degrees,
        docstring="",
        return_type="any"
    ),
    "radians": HezaBuiltint(
        name="radians",
        args=["theta"],
        callee=radians,
        docstring="",
        return_type="any"
    ),

    "hypot": HezaBuiltint(
        name="hypot",
        args=["co", "ca"],
        callee=hypot,
        docstring="",
        return_type="any"
    ),
    "factorial": HezaBuiltint(
        name="factorial",
        args=["x"],
        callee=factorial,
        docstring="",
        return_type="any"
    ),
    "gcd": HezaBuiltint(
        name="gcd",
        args=["x1", "x2"],
        callee=gcd,
        docstring="",
        return_type="any"
    ),
    "lcm": HezaBuiltint(
        name="lcm",
        args=["x1", "x2"],
        callee=lcm,
        docstring="",
        return_type="any"
    ),

    "is_even": HezaBuiltint(
        name="is_even",
        args=["x"],
        callee=is_even,
        docstring="",
        return_type="any"
    ),
    "is_odd": HezaBuiltint(
        name="is_odd",
        args=["x"],
        callee=is_odd,
        docstring="",
        return_type="any"
    ),
    "length": HezaBuiltint(
        name="length",
        args=["object"],
        callee=length,
        docstring="",
        return_type="any"
    ),
    "char_at": HezaBuiltint(
        name="char_at",
        args=["text", "index"],
        callee=char_at,
        docstring="",
        return_type="any"
    ),
    "substring": HezaBuiltint(
        name="substring",
        args=["text", "start", "end"],
        callee=substring,
        docstring="",
        return_type="any"
    ),
    "contains": HezaBuiltint(
        name="contains",
        args=["text", "search"],
        callee=contains,
        docstring="",
        return_type="any"
    ),
    "starts_with": HezaBuiltint(
        name="starts_with",
        args=["text", "prefix"],
        callee=starts_with,
        docstring="",
        return_type="any"
    ),
    "ends_with": HezaBuiltint(
        name="ends_with",
        args=["text", "postfix"],
        callee=ends_with,
        docstring="",
        return_type="any"
    ),
    "upper": HezaBuiltint(
        name="upper",
        args=["text"],
        callee=upper,
        docstring="",
        return_type="any"
    ),
    "lower": HezaBuiltint(
        name="lower",
        args=["text"],
        callee=lower,
        docstring="",
        return_type="any"
    ),
    "trim": HezaBuiltint(
        name="trim",
        args=["text"],
        callee=trim,
        docstring="",
        return_type="any"
    ),
    "replace": HezaBuiltint(
        name="replace",
        args=["text", "old", "new"],
        callee=replace,
        docstring="",
        return_type="any"
    ),
    "split": HezaBuiltint(
        name="split",
        args=["text", "separator"],
        callee=split,
        docstring="",
        return_type="any"
    ),
    "join": HezaBuiltint(
        name="join",
        args=["separator", "text"],
        callee=join,
        docstring="",
        return_type="any"
    ),

    "randint": HezaBuiltint(
        name="randint",
        args=[],
        callee=rand_int,
        docstring="",
        return_type="any"
    ),
    "randfl": HezaBuiltint(
            name="randfl",
            args=[],
            callee=randunif,
            docstring="",
            return_type="any"
        ),
    "choice": HezaBuiltint(
        name="choice",
        args=["list"],
        callee=choice,
        docstring="",
        return_type="any"
    ),

    "det": HezaBuiltint(
        name="det",
        args=["matrix"],
        callee=det,
        docstring="",
        return_type="any"
    ),
    "simplify": HezaBuiltint(
        name="simplify",
        args=["expr"],
        callee=simplify,
        docstring="",
        return_type="any"
    ),

    "pressed": HezaBuiltint(
        name="pressed",
        args=["key"],
        callee=pressed,
        docstring="",
        return_type="any"
    ),
    "sleep": HezaBuiltint(
        name="sleep",
        args=["time"],
        callee=sleep,
        docstring="",
        return_type="any"
    ),
    "now": HezaBuiltint(
        name="now",
        args=[],
        callee=now_ns,
        docstring="",
        return_type="any"
    ),

    "slider": HezaBuiltint(
        name="slider", 
        args=["var", "min", "max", "default", "label="],
        callee=slider, 
        docstring="Control deslizante para un parametro", 
        return_type="control"
    ),
    "slider_int": HezaBuiltint(
        name="slider_int", 
        args=["var", "min", "max", "default", "label="],
        callee=slider_int, 
        docstring="Slider de enteros", 
        return_type="control"
    ),
    "check": HezaBuiltint(
        name="check", 
        args=["var", "default=false", "label="],
        callee=check, 
        docstring="Checkbox booleano", 
        return_type="control"
        ),
    "combo": HezaBuiltint(
        name="combo", 
        args=["var", "options", "default=0", "label="],
        callee=combo, 
        docstring="Combo de opciones", 
        return_type="control"
        ),
    "controls": HezaBuiltint(
        name="controls", 
        args=["..."],
        callee=controls, 
        docstring="Agrupa controles interactivos", 
        return_type="control"
        ),

    "solveSOR": HezaBuiltint(
        name="solveSOR",
        args=["neighbords", "b", "omega", "max_iter", "tol"],
        callee=solve_sor_heza,
        docstring="Resuelve el Laplaciano con Gauss-Seidel SOR.",
        return_type="tuple"
    ),
    "solveLinear": HezaBuiltint(
        name="solveLinear",
        args=["A", "b", "method"],
        callee=solveLinear,
        docstring="Resuelve Ax = b \n\n Method = lu | cholesky | bicgstab | cg | ",
        return_type="tuple"
    ),
    "transpose": HezaBuiltint(
        name="transpose",
        args=["matrix"],
        callee=transpose,
        docstring="Devuelve matrix traspuesta",
        return_type="tuple"
    ),
    "solveFlow": HezaBuiltint(
        name="solveFlow",
        args=["origins", "targets", "b", "n_nodes", "method=laplacian"],
        callee=solveFlow,
        docstring="Resuelve el flujo para (origins, targets) \n\nMethod = laplacian | lsqr | cg",
        return_type="tuple"
    ),

    "G2D": HezaBuiltint(
        name="G2D",
        args=["expr", "var", "limI", "limS", "label="],
        callee=G2D,
        docstring="Crea un graph 2D de una funcion de una variable",
        return_type="Graph"
    ),
    "GBars": HezaBuiltint(
        name="GBars",
        args=["values", "labels", "label="],
        callee=GBars,
        docstring="Crea un graph de barras (labels = categorias del eje X; label = leyenda)",
        return_type="Graph"
    ),
    "GScatter": HezaBuiltint(
        name="GScatter",
        args=["xs", "ys", "label="],
        callee=GScatter,
        docstring="Crea un graph de dispersion",
        return_type="Graph"
    ),
    "GArea": HezaBuiltint(
        name="GArea",
        args=["expr", "var", "limI", "limS", "label="],
        callee=GArea,
        docstring="Crea un graph de area bajo la curva (relleno hasta y=0)",
        return_type="Graph"
    ),
    "GBand": HezaBuiltint(
        name="GBand",
        args=["f_lo", "f_hi", "var", "limI", "limS", "label="],
        callee=GBand,
        docstring="Crea un graph de banda entre dos curvas (intervalo de confianza)",
        return_type="Graph"
    ),
    "GStairs": HezaBuiltint(
        name="GStairs",
        args=["expr", "var", "limI", "limS", "label="],
        callee=GStairs,
        docstring="Crea un graph escalonado",
        return_type="Graph"
    ),
    "GParametric2D": HezaBuiltint(
        name="GParametric2D",
        args=["fx", "fy", "var", "limI", "limS", "label="],
        callee=GParametric2D,
        docstring="Crea un graph de curva parametrica (fx(t), fy(t))",
        return_type="Graph"
    ),
    "GLines": HezaBuiltint(
        name="GLines",
        args=["xs", "ys", "label="],
        callee=GLines,
        docstring="Crea un graph de linea desde datos crudos",
        return_type="Graph"
    ),
    "GStems": HezaBuiltint(
        name="GStems",
        args=["xs", "ys", "label="],
        callee=GStems,
        docstring="Crea un graph de tallos (stem plot)",
        return_type="Graph"
    ),
    "GHistogram": HezaBuiltint(
        name="GHistogram",
        args=["values", "bins=30", "label="],
        callee=GHistogram,
        docstring="Crea un graph de histograma",
        return_type="Graph"
    ),
    "GErrorBars": HezaBuiltint(
        name="GErrorBars",
        args=["xs", "ys", "errs", "axis=y", "label="],
        callee=GErrorBars,
        docstring="Crea un graph de puntos con barras de error (axis='x' o 'y')",
        return_type="Graph"
    ),
    "GMatrix": HezaBuiltint(
        name="GMatrix",
        args=["matrix", "paint=None", "label="],
        callee=GMatrix,
        docstring="Crea un graph de matriz como heatmap con ejes de indice",
        return_type="Graph"
    ),
    "GHeatmap": HezaBuiltint(
        name="GHeatmap",
        args=["matrix", "xmin", "xmax", "ymin", "ymax", "label="],
        callee=GHeatmap,
        docstring="Crea un graph de matriz como heatmap con ejes reales",
        return_type="Graph"
    ),
    "GSparseMatrix": HezaBuiltint(
        name="GSparseMatrix",
        args=["vals", "rows", "cols", "label="],
        callee=GSparseMatrix,
        docstring="Crea un graph de matriz dispersa (spy plot)",
        return_type="Graph"
    ),
    "GContour": HezaBuiltint(
        name="GContour",
        args=["f", "var1", "lim1_i", "lim1_s", "var2", "lim2_i", "lim2_s", "n=100", "levels=12", "label="],
        callee=GContour,
        docstring="Crea un graph de curvas de nivel de f(var1, var2)",
        return_type="Graph"
    ),
    "GLine3D": HezaBuiltint(
        name="GLine3D",
        args=["xs", "ys", "zs", "label="],
        callee=GLine3D,
        docstring="Crea un graph de curva 3D desde datos crudos",
        return_type="Graph"
    ),
    "GScatter3D": HezaBuiltint(
        name="GScatter3D",
        args=["xs", "ys", "zs", "label="],
        callee=GScatter3D,
        docstring="Crea un graph de nube de puntos 3D",
        return_type="Graph"
    ),
    "GSurface3D": HezaBuiltint(
        name="GSurface3D",
        args=["xs", "ys", "zs", "n_cols", "n_rows", "label="],
        callee=GSurface3D,
        docstring="Crea un graph de superficie 3D desde grilla aplanada",
        return_type="Graph"
    ),
    "GParametric3D": HezaBuiltint(
        name="GParametric3D",
        args=["fx", "fy", "fz", "var", "limI", "limS", "label="],
        callee=GParametric3D,
        docstring="Crea un graph de curva parametrica 3D (fx(t), fy(t), fz(t))",
        return_type="Graph"
    ),
    "GSurfaceFn3D": HezaBuiltint(
        name="GSurfaceFn3D",
        args=["f", "x", "limX_i", "limX_s", "y", "limY_i", "limY_s", "n=40", "label="],
        callee=GSurfaceFn3D,
        docstring="Crea un graph de superficie 3D z = f(x, y)",
        return_type="Graph"
    ),
    "GVectorField": HezaBuiltint(
        name="GVectorField",
        args=["xs", "ys", "us", "vs", "label="],
        callee=GVectorField,
        docstring="Crea un graph de campo vectorial (flechas)",
        return_type="Graph"
    ),
    "GNetwork": HezaBuiltint(
        name="GNetwork",
        args=["src", "tgt", "vals", "n_cols", "label="],
        callee=GNetwork,
        docstring="Crea un graph de red con grosor/color por flujo",
        return_type="Graph"
    ),
    "GPolar": HezaBuiltint(
        name="GPolar",
        args=["r", "theta", "limI", "limS", "label="],
        callee=GPolar,
        docstring="Crea un graph de curva polar r(theta)",
        return_type="Graph"
    ),
    "GContourFilled": HezaBuiltint(
        name="GContourFilled",
        args=["f", "var1", "lim1_i", "lim1_s", "var2", "lim2_i", "lim2_s", "n=100", "levels=12", "label="],
        callee=GContourFilled,
        docstring="Crea un graph de contornos rellenos de f(var1, var2)",
        return_type="Graph"
    ),
    "GBoxPlot": HezaBuiltint(
        name="GBoxPlot",
        args=["datasets", "labels=None", "label="],
        callee=GBoxPlot,
        docstring="Crea un graph de box plot (varios datasets)",
        return_type="Graph"
    ),
    "GViolin": HezaBuiltint(
        name="GViolin",
        args=["datasets", "labels=None", "label="],
        callee=GViolin,
        docstring="Crea un graph de violin plot (varios datasets)",
        return_type="Graph"
    ),
    "GHistogram2D": HezaBuiltint(
        name="GHistogram2D",
        args=["xs", "ys", "bins=30", "label="],
        callee=GHistogram2D,
        docstring="Crea un graph de histograma 2D (densidad conjunta)",
        return_type="Graph"
    ),
    "GAnnotated": HezaBuiltint(
        name="GAnnotated",
        args=["xs", "ys", "texts", "label="],
        callee=GAnnotated,
        docstring="Crea un graph de puntos con etiquetas de texto",
        return_type="Graph"
    ),
    "GPie": HezaBuiltint(
        name="GPie",
        args=["values", "labels=None", "label="],
        callee=GPie,
        docstring="Crea un graph de pie chart",
        return_type="Graph"
    ),
    "GImage": HezaBuiltint(
        name="GImage",
        args=["data", "width", "height", "channels=4", "xmin=None", "xmax=None", "ymin=None", "ymax=None", "label="],
        callee=GImage,
        docstring="Crea un graph de imagen desde pixels RGB/RGBA",
        return_type="Graph"
    ),
    "GQuiverFromFn": HezaBuiltint(
        name="GQuiverFromFn",
        args=["fx", "fy", "x", "limX_i", "limX_s", "y", "limY_i", "limY_s", "n=20", "label="],
        callee=GQuiverFromFn,
        docstring="Crea un graph de campo vectorial desde funciones (fx, fy)",
        return_type="Graph"
    ),
    "GStreamlines": HezaBuiltint(
        name="GStreamlines",
        args=["fx", "fy", "x", "limX_i", "limX_s", "y", "limY_i", "limY_s", "n_seeds=40", "n_steps=200", "step=0.02", "label="],
        callee=GStreamlines,
        docstring="Crea un graph de lineas de corriente (RK4)",
        return_type="Graph"
    ),
    "GWireframe": HezaBuiltint(
        name="GWireframe",
        args=["xs", "ys", "zs", "n_cols", "n_rows", "label="],
        callee=GWireframe,
        docstring="Crea un graph de malla 3D sin relleno (solo lineas de la grilla)",
        return_type="Graph"
    ),
    "GWireframeFn": HezaBuiltint(
        name="GWireframeFn",
        args=["f", "x", "limX_i", "limX_s", "y", "limY_i", "limY_s", "n=40", "label="],
        callee=GWireframeFn,
        docstring="Crea un graph de malla 3D sin relleno desde f(x, y)",
        return_type="Graph"
    ),
    "GScatter3DColor": HezaBuiltint(
        name="GScatter3DColor",
        args=["xs", "ys", "zs", "cs", "label="],
        callee=GScatter3DColor,
        docstring="Crea un graph de nube 3D con color por punto segun cs (colormap)",
        return_type="Graph"
    ),
    "GBars3D": HezaBuiltint(
        name="GBars3D",
        args=["xs", "ys", "zs", "label="],
        callee=GBars3D,
        docstring="Crea un graph de barras 3D (base (x, y), altura z)",
        return_type="Graph"
    ),
    "GPolarBars": HezaBuiltint(
        name="GPolarBars",
        args=["values", "labels=None", "label="],
        callee=GPolarBars,
        docstring="Crea un graph de barras polares (rose chart / coxcomb)",
        return_type="Graph"
    ),
    "GRefLine": HezaBuiltint(
        name="GRefLine",
        args=["values", "axis=x", "label=", "color="],
        callee=GRefLine,
        docstring=(
            "Crea un graph de lineas de referencia.\n"
            "axis='x' -> verticales, axis='y' -> horizontales.\n"
            "color: hex '#rrggbb' o '#rgb', o nombre ('red', 'green', 'blue', 'yellow', "
            "'cyan', 'magenta', 'orange', 'gray', 'white', 'black'). Default 'red'."
        ),
        return_type="Graph"
    ),
    "GRefRegion": HezaBuiltint(
        name="GRefRegion",
        args=["x0", "x1", "y0", "y1", "alpha=0.15", "label=", "color="],
        callee=GRefRegion,
        docstring=(
            "Crea un graph de region sombreada (rectangulo).\n"
            "Cualquiera de x0, x1, y0, y1 puede ser null para 'sin limite'.\n"
            "Ej: GRefRegion(2, 5, null, null) = banda vertical entre x=2 y x=5.\n"
            "alpha en [0,1]. color como en GRefLine."
        ),
        return_type="Graph"
    ),
    "on_y2": HezaBuiltint(
        name="on_y2",
        args=["g"],
        callee=on_y2,
        docstring=(
            "Marca un graph para dibujarse en el eje Y secundario (Y2).\n"
            "Uso: plot([G2D(f1, ...), on_y2(G2D(f2, ...))], style((\"y2label\", \"T\")))"
        ),
        return_type="Graph"
    ),

    "style": HezaBuiltint(
        name="style",
        args=["..."],
        callee=style,
        docstring="""
Crea un objeto Style con pares (clave, valor).

Uso (variadic, consistente con controls(...)):
    style(("xlabel", "Tiempo"), ("ylabel", "Amplitud"))

Tambien acepta una lista/tupla de pares:
    style([("xlabel", "Tiempo"), ("ylabel", "Amplitud")])

Claves soportadas y sus valores:
    - "xlabel" (texto): etiqueta del eje X
    - "ylabel" (texto): etiqueta del eje Y
    - "zlabel" (texto): etiqueta del eje Z (solo graphs 3D)
    - "log_x"  (bool):  escala logaritmica en X
    - "log_y"  (bool):  escala logaritmica en Y
    - "log_z"  (bool):  escala logaritmica en Z (solo graphs 3D)
    - "grid_x" (bool):  mostrar lineas de rejilla verticales
    - "grid_y" (bool):  mostrar lineas de rejilla horizontales
    - "theme"  (texto): "dark" (default) o "light"
            """,
        return_type="Style"
    ),
    "section": HezaBuiltint(
        name="section",
        args=["graphs", "title=", "..."],
        callee=section,
        docstring="Agrupa graphs en una seccion. Extras: controls(...), style(...)",
        return_type="Section"
    ),
    "plot": HezaBuiltint(
        name="plot",
        args=["items", "..."],
        callee=plot,
        docstring="Abre una ventana. Extras: controls(...), style(...)",
        return_type="null"
    ),
}

BUILTIN_FUNCTIONS: dict[str, Callable[..., object]] = {bf.name : bf.callee for bf in BUILTINT_DEFINITION.values()}

class HezaSuperFunction(BaseModel):
    sup_index: str
    callee: Callable[..., object]
    return_type: str
    docstring: str


SUPERINDEX_DEFINITIONS: dict[str, HezaSuperFunction] = {
    "ᵀ": HezaSuperFunction(
        sup_index="ᵀ",
        callee=transpose,
        return_type="tuple",
        docstring="Calcula la matriz traspuesta"
    ),

    "ᴹ": HezaSuperFunction(
        sup_index="ᴹ",
        callee=max,
        return_type="any",
        docstring="Devuelve el elemento de mayor valor"
    ),
}

SUPERINDEX_FUNCTIONS: dict[str, Callable[..., object]] = {sif.sup_index : sif.callee for sif in SUPERINDEX_DEFINITIONS.values()}