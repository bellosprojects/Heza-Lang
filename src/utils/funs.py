# utils/funs.py
import math
import random
import keyboard
import engine.HSCE as cas

def rand(a: cas.Arithmetics, b: cas.Arithmetics) -> cas.Number:
    return cas.Number(random.randint(int(a.to_double()), int(b.to_double())))

def cos(x: cas.Arithmetics) -> cas.Number:
    return cas.Number(math.cos(x.to_double()))

def sin(x: cas.Arithmetics) -> cas.Number:
    return cas.Number(math.sin(x.to_double()))

def tan(x: cas.Arithmetics) -> cas.Number:
    return cas.Number(math.tan(x.to_double()))

def ln(x: cas.Arithmetics) -> cas.Number:
    return cas.Number(math.log(x.to_double()))

def exp(x: cas.Arithmetics) -> cas.Number:
    return cas.Number(math.exp(x.to_double()))

def pressed(key: object) -> cas.BoolExpr:
    return cas.BoolExpr(keyboard.is_pressed(str(key)))

def sleep(ms: cas.Arithmetics) -> cas.NullExpr:
    import time
    time.sleep(ms.to_double() / 1000.0)
    return cas.NullExpr()