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


def _reciprocal_trig(
    function: Callable[[float], float], value: object, name: str
) -> object:
    result = function(_finite_number(value, name))
    if abs(result) <= 1e-15:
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
    if abs(math.cos(number)) <= 1e-15:
        return cas.Indeterminate()
    return cas.Number(math.tan(number))


def cot(value: object) -> object:
    number = _finite_number(value, "cot")
    sine = math.sin(number)
    if abs(sine) <= 1e-15:
        return cas.Indeterminate()
    cosine = math.cos(number)
    if abs(cosine) <= 1e-15:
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
    if abs(number) < 1:
        raise ValueError("arcsec requiere un argumento con valor absoluto mayor o igual a 1")
    return cas.Number(math.acos(1 / number))


def arccsc(value: object) -> cas.Number:
    number = _finite_number(value, "arccsc")
    if abs(number) < 1:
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
    if abs(number) <= 1:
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
    "simplify": simplify,
    "pressed": pressed,
    "sleep": sleep,
}
