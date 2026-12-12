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

def pltSeries(exprs, var, limI, limS, controls=None):
    from .evaluator import _sequence_values
    if not isinstance(var, cas.Variable):
        raise ValueError("graphSeries requiere una Variable")
    cas.plot_series(
        cas.TupleExpr(_sequence_values(exprs, "graphSeries")),
        var.__str__(),
        _finite_number(limI, "graphSeries"),
        _finite_number(limS, "graphSeries"),
        0.0, controls)
    return cas.NullExpr()

def pltScatter(xs: object, ys: object) -> cas.NullExpr:
    cas.plot_scatter(xs, ys)
    return cas.NullExpr()

def pltBars(values: object, labels: object = None) -> cas.NullExpr:
    cas.plot_bars(values, labels)
    return cas.NullExpr()

def pltVectorField(xs: object, ys: object, us: object, vs: object) -> cas.NullExpr:
    cas.plot_vector_field(xs, ys, us, vs)
    return cas.NullExpr()

def plt3dLine(xs: object, ys: object, zs: object, label: object = "line") -> cas.NullExpr:
    lbl = label if isinstance(label, str) else _text_value(label, "graph3d")
    cas.plot_3d_line(xs, ys, zs, lbl)
    return cas.NullExpr()

def plt3dScatter(xs: object, ys: object, zs: object, label: object = "points") -> cas.NullExpr:
    lbl = label if isinstance(label, str) else _text_value(label, "graphScatter3D")
    cas.plot_3d_scatter(xs, ys, zs, lbl)
    return cas.NullExpr()

def plt3dSurface(xs: object, ys: object, zs: object,
                 x_count: object, y_count: object, label: object = "surface") -> cas.NullExpr:
    lbl = label if isinstance(label, str) else _text_value(label, "graphSurface")
    cas.plot_3d_surface(xs, ys, zs,
                        _finite_integer(x_count, "graphSurface"),
                        _finite_integer(y_count, "graphSurface"), lbl)
    return cas.NullExpr()

def plt3dParametric(fx, fy, fz, var, limI, limS, controls=None):
    if not isinstance(var, cas.Variable):
        raise ValueError("graph3d requiere una Variable")
    for f in (fx, fy, fz):
        if not isinstance(f, cas.Arithmetics):
            raise ValueError("graph3d requiere tres expresiones aritmeticas")
    cas.plot_3d_parametric(fx, fy, fz, var.__str__(),
                           _finite_number(limI), _finite_number(limS),
                           0.0, "line", controls)
    return cas.NullExpr()

def plt3dSurfaceFn(f, x, limX_i, limX_s, y, limY_i, limY_s,
                    n=40, controls=None):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("graphSurfaceFn requiere una expresion")
    if not isinstance(x, cas.Variable) or not isinstance(y, cas.Variable):
        raise ValueError("graphSurfaceFn requiere dos variables")
    cas.plot_3d_surface_fn(f, x.__str__(), y.__str__(),
                           _finite_number(limX_i), _finite_number(limX_s),
                           _finite_number(limY_i), _finite_number(limY_s),
                           _finite_integer(n, "graph3dSurfaceFn"), "surface", controls)
    return cas.NullExpr()

def plt2dLines(xs: object, ys: object, label: object = "line") -> cas.NullExpr:
    lbl = label if isinstance(label, str) else _text_value(label, "graph2dLines")
    cas.plot_2d_lines(xs, ys, lbl)
    return cas.NullExpr()

def _require_var(v, name):
    if not isinstance(v, cas.Variable):
        raise ValueError(f"{name} requiere una Variable como segundo argumento")
    return v.__str__()

def pltArea(expr, var, limI, limS):
    cas.plot_area(expr, _require_var(var, "graphArea"),
                  _finite_number(limI, "graphArea"), _finite_number(limS, "graphArea"))
    return cas.NullExpr()

def pltBand(f_lo, f_hi, var, limI, limS):
    cas.plot_band(f_lo, f_hi, _require_var(var, "graphBand"),
                  _finite_number(limI), _finite_number(limS))
    return cas.NullExpr()

def pltStairs(expr, var, limI, limS):
    cas.plot_stairs(expr, _require_var(var, "graphStairs"),
                    _finite_number(limI), _finite_number(limS))
    return cas.NullExpr()

def pltParametric2D(fx, fy, var, limI, limS, label="curve"):
    lbl = label if isinstance(label, str) else _text_value(label, "graphParametric2D")
    cas.plot_parametric2d(fx, fy, _require_var(var, "graphParametric2D"),
                          _finite_number(limI), _finite_number(limS), 0.0, lbl)
    return cas.NullExpr()

def pltLogLog(expr, var, limI, limS):
    cas.plot_loglog(expr, _require_var(var, "graphLogLog"),
                    _finite_number(limI), _finite_number(limS))
    return cas.NullExpr()

def pltSemilogX(expr, var, limI, limS):
    cas.plot_semilog_x(expr, _require_var(var, "graphSemilogX"),
                       _finite_number(limI), _finite_number(limS))
    return cas.NullExpr()

def pltSemilogY(expr, var, limI, limS):
    cas.plot_semilog_y(expr, _require_var(var, "graphSemilogY"),
                       _finite_number(limI), _finite_number(limS))
    return cas.NullExpr()

def pltDual(f1, f2, var, limI, limS, label1="f1", label2="f2"):
    l1 = label1 if isinstance(label1, str) else _text_value(label1, "graphDual")
    l2 = label2 if isinstance(label2, str) else _text_value(label2, "graphDual")
    cas.plot_dual(f1, f2, _require_var(var, "graphDual"),
                  _finite_number(limI), _finite_number(limS), l1, l2)
    return cas.NullExpr()

def pltStems(xs, ys, label="stems", ref=cas.Number(0.0)) -> cas.NullExpr:
    lbl = label if isinstance(label, str) else _text_value(label, "graphStems")
    cas.plot_stems(xs, ys, lbl, _finite_number(ref, "graphStems"))
    return cas.NullExpr()

def pltHistogram(values, bins=cas.Number(30), bar_scale=cas.Number(1.0)) -> cas.NullExpr:
    cas.plot_histogram(values, _finite_integer(bins, "graphHistogram"),
                       _finite_number(bar_scale, "graphHistogram"))
    return cas.NullExpr()

def pltErrorBars(xs, ys, errs, axis="y", label="data") -> cas.NullExpr:
    ax = axis if isinstance(axis, str) else _text_value(axis, "graphErrorBars")
    if ax not in ("x", "y"):
        raise ValueError("graphErrorBars: axis debe ser 'x' o 'y'")
    lbl = label if isinstance(label, str) else _text_value(label, "graphErrorBars")
    cas.plot_error_bars(xs, ys, errs, ax, lbl)
    return cas.NullExpr()

def pltHeatmap(matrix, xmin, xmax, ymin, ymax) -> cas.NullExpr:
    if not isinstance(matrix, cas.TupleExpr):
        raise TypeError("graphHeatmap requiere una matriz (tupla de tuplas)")
    cas.plot_heatmap(matrix,
                     _finite_number(xmin, "graphHeatmap"),
                     _finite_number(xmax, "graphHeatmap"),
                     _finite_number(ymin, "graphHeatmap"),
                     _finite_number(ymax, "graphHeatmap"))
    return cas.NullExpr()

def pltContour(f, var1, lim1_i, lim1_s, var2, lim2_i, lim2_s,
                n=100, levels=12, controls=None):
    if not isinstance(f, cas.Arithmetics):
        raise ValueError("graphContour requiere una expresion")
    if not isinstance(var1, cas.Variable) or not isinstance(var2, cas.Variable):
        raise ValueError("graphContour requiere dos variables")
    cas.plot_contour(f, var1.__str__(), var2.__str__(),
                     _finite_number(lim1_i), _finite_number(lim1_s),
                     _finite_number(lim2_i), _finite_number(lim2_s),
                     _finite_integer(n, "graphContour"), _finite_integer(levels, "graphContour"), controls)
    return cas.NullExpr()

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

def plt2d(expr, var, limI, limS, *extra, step=0.0, dependent_var="", controls=None):
    if not isinstance(var, cas.Variable):
        raise ValueError("graph2d requiere una Variable como segundo argumento")
    for a in extra:
        if isinstance(a, cas.ControlList):
            controls = a
        elif isinstance(a, (int, float)):
            step = float(a)
        elif isinstance(a, str):
            dependent_var = a
    cas.plot_2d(expr, var.__str__(),
                _finite_number(limI, "graph2d"),
                _finite_number(limS, "graph2d"),
                float(step), dependent_var, controls)
    return cas.NullExpr()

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

    "random": HezaBuiltint(
        name="random",
        args=[],
        callee=rand,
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

    "graph2d": HezaBuiltint(
        name="graph2d",
        args=["expr", "var", "limI", "limS", "controls=null"],
        callee=plt2d,
        docstring="",
        return_type="any"
    ),
    "graph2dLines": HezaBuiltint(
        name="graph2dLines",
        args=["xs", "ys", "label=null"],
        callee=plt2dLines,
        docstring="",
        return_type="any"
    ),
    "graphMatrix": HezaBuiltint(
        name="graphMatrix",
        args=["matrix", "paint = {}"],
        callee=pltMatrix,
        docstring="",
        return_type="any"
    ),
    "graphSparseMatrix": HezaBuiltint(
        name="graphSparseMatrix",
        args=["vals", "rows", "cols"],
        callee=pltSparseMatrix,
        docstring="",
        return_type="any"
    ),
    "graphFlow": HezaBuiltint(
        name="graphFlow",
        args=["sources", "targets", "values", "kappa"],
        callee=pltFlow,
        docstring="",
        return_type="any"
    ),
    "graphSeries": HezaBuiltint(
        name="graphSeries",
        args=["[exprs]", "var", "limI", "limS", "controls = null"],
        callee=pltSeries,
        docstring="",
        return_type="any"
    ),
    "graphScatter": HezaBuiltint(
        name="graphScatter",
        args=["xs", "ys"],
        callee=pltScatter,
        docstring="",
        return_type="any"
    ),
    "graphBars": HezaBuiltint(
        name="graphBars",
        args=["values", "labels"],
        callee=pltBars,
        docstring="",
        return_type="any"
    ),
    "graphVectorField": HezaBuiltint(
        name="graphVectorField",
        args=["xs", "ys", "us", "vs"],
        callee=pltVectorField,
        docstring="",
        return_type="any"
    ),
    "graph3d": HezaBuiltint(
        name="graph3d",
        args=["fx", "fy", "fz", "var", "limI", "limS", "label=null", "controls=null"],
        callee=plt3dParametric,
        docstring="",
        return_type="any"
    ),
    "graph3dLine": HezaBuiltint(
        name="graph3dLine",
        args=["xs", "ys", "zs", "label=null"],
        callee=plt3dLine,
        docstring="",
        return_type="any"
    ),
    "graphScatter3D": HezaBuiltint(
        name="graphScatter3D",
        args=["xs", "ys", "zs", "label=points"],
        callee=plt3dScatter,
        docstring="",
        return_type="any"
    ),
    "graphSurface": HezaBuiltint(
        name="graphSurface",
        args=["xs", "ys", "zs", "x_count", "y_count", "label=surface"],
        callee=plt3dSurface,
        docstring="",
        return_type="any"
    ),
    "graphSurfaceFn": HezaBuiltint(
        name="graphSurfaceFn",
        args=["f1", "var1", "limI1", "limS1", "f2", "var2", "limI2", "limS2", "n=40", "label=null", "controls=null"],
        callee=plt3dSurfaceFn,
        docstring="",
        return_type="any"
    ),
    "graphArea": HezaBuiltint(
        name="graphArea",
        args=["expr", "var", "limI", "limS"],
        callee=pltArea,
        docstring="",
        return_type=""
    ),
    "graphBand": HezaBuiltint(
        name="graphBand",
        args=["f_lo", "f_hi", "var", "limI", "limS"],
        callee=pltBand,
        docstring="",
        return_type=""
    ),
    "graphStairs": HezaBuiltint(
        name="graphStairs",
        args=["expr", "var", "limI", "limS"],
        callee=pltStairs,
        docstring="",
        return_type=""
    ),
    "graphParametric2D": HezaBuiltint(
        name="graphParametric2D",
        args=["fx", "fy", "var", "limI", "limS", "label=null"],
        callee=pltParametric2D,
        docstring="",
        return_type=""
    ),
    "graphLogLog": HezaBuiltint(
        name="graphLogLog",
        args=["expr", "var", "limI", "limS"],
        callee=pltLogLog,
        docstring="",
        return_type=""
    ),
    "graphSemilogX": HezaBuiltint(
        name="graphSemilogX",
        args=["expr", "var", "limI", "limS"],
        callee=pltSemilogX,
        docstring="",
        return_type=""
    ),
    "graphSemilogY": HezaBuiltint(
        name="graphSemilogY",
        args=["expr", "var", "limI", "limS"],
        callee=pltSemilogY,
        docstring="",
        return_type=""
    ),
    "graphDual": HezaBuiltint(
        name="graphDual",
        args=["f1", "f2", "var", "limI", "limS", "label1=f1", "label2=f2"],
        callee=pltDual,
        docstring="Grafica f1 y f2 desde limI hasta limS",
        return_type="null"
    ),
    "graphStems": HezaBuiltint(
        name="graphStems",
        args=["xs", "ys", "label=stems", "ref=0"],
        callee=pltStems,
        docstring="Tallos verticales desde y=ref hasta cada punto (xs[i], ys[i])",
        return_type="null"
    ),
    "graphHistogram": HezaBuiltint(
        name="graphHistogram",
        args=["values", "bins=30", "bar_scale=1"],
        callee=pltHistogram,
        docstring="Histograma de los datos con el numero de bins dado",
        return_type="null"
    ),
    "graphErrorBars": HezaBuiltint(
        name="graphErrorBars",
        args=["xs", "ys", "errs", "axis=y", "label=data"],
        callee=pltErrorBars,
        docstring="Puntos con barras de error simetricas (axis='x' o 'y')",
        return_type="null"
    ),
    "graphHeatmap": HezaBuiltint(
        name="graphHeatmap",
        args=["matrix", "xmin", "xmax", "ymin", "ymax"],
        callee=pltHeatmap,
        docstring="Heatmap de una matriz con ejes reales (no indices)",
        return_type="null"
    ),
    "graphContour": HezaBuiltint(
        name="graphContour",
        args=["f", "var1", "lim1_i", "lim1_s", "var2", "lim2_i", "lim2_s", "n=100", "levels=12", "controls=null"],
        callee=pltContour,
        docstring="Curvas de nivel de f(var1, var2) sobre grilla n x n",
        return_type="null"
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