import pytest

import src.engine.HSCE as cas

def test_aritmethics() -> None:

    x1 = cas.Number(4)
    x2 = cas.Number(9)
    x3 = cas.Number(6)
    x4 = cas.Number(8)
    x5 = cas.Number(3)

    assert (x1 + x2 + -(x3 + x4) * x5).is_equal(cas.Number(-29))

def test_vars_simplified() -> None:

    x = cas.Variable("x")
    y = cas.Variable("y")
    z = cas.Variable("z")

    expr1 = x * y + z ** cas.Number(2)
    expr2 = x * y * cas.Number(6)

    assert (expr1 + expr2 + - z ** cas.Number(2)).simplify().is_equal(x * y * cas.Number(7))


def test_native_number_text_boolean_tuple_and_special_values() -> None:
    number = cas.Number(2.5)
    assert number.to_double() == 2.5
    assert number.is_numeric()
    assert not number.is_zero()
    assert not number.is_one()
    assert not number.is_negative()
    assert (cas.Number(2) + cas.Number(3)).to_double() == 5
    assert (cas.Number(2) * cas.Number(3)).to_double() == 6
    assert (cas.Number(2) ** cas.Number(3)).to_double() == 8
    assert (-cas.Number(2)).to_double() == -2
    assert number.clone().is_equal(number)
    assert number.simplify().is_equal(number)

    text = cas.TextExpr("á🙂")
    assert text.length().to_double() == 2
    assert text.charAt(cas.Number(1)).to_str() == "🙂"
    assert (text + cas.TextExpr("!")).to_str() == "á🙂!"
    assert (text * cas.Number(2)).to_str() == "á🙂á🙂"
    assert (text * cas.Number(0)).to_str() == ""
    with pytest.raises(RuntimeError, match="fuera de rango"):
        text.charAt(cas.Number(2))
    with pytest.raises(ValueError, match="entero finito"):
        text * cas.Number(1.5)

    boolean = cas.BoolExpr(True)
    assert boolean.to_bool() is True
    assert bool(boolean) is True
    assert not bool(cas.BoolExpr(False))
    assert cas.NullExpr().to_str() == "null"
    assert cas.Infinite(1).to_str() == "∞"
    assert cas.Infinite(-1).to_str() == "-∞"
    assert cas.Indeterminate().to_str() == "∄"
    assert cas.NullExpr().clone().is_equal(cas.NullExpr())
    assert cas.Indeterminate().simplify().to_str() == "∄"
    with pytest.raises(ValueError, match="signo"):
        cas.Infinite(0)

    tuple_value = cas.TupleExpr([cas.Number(1), text])
    assert tuple_value.cardinality().to_double() == 2
    assert tuple_value.extract(0).to_double() == 1
    assert tuple_value.extract(1).to_str() == "á🙂"
    assert tuple_value.clone().is_equal(tuple_value)
    assert cas.TupleExpr([]).to_str() == "()"
    with pytest.raises(RuntimeError, match="bounds"):
        tuple_value.extract(-1)


def test_finite_set_native_operations() -> None:
    left = cas.FiniteSet([cas.Number(1), cas.Number(2), cas.Number(2)])
    right = cas.FiniteSet([cas.Number(2), cas.Number(3)])
    universe = cas.FiniteSet([cas.Number(1), cas.Number(2), cas.Number(3)])
    empty = cas.FiniteSet([])

    assert left.cardinality().to_double() == 2
    assert left.contains(cas.Number(1))
    assert not left.contains(cas.Number(4))
    assert left.is_subset(universe)
    assert universe.is_superset(left)
    assert not left.is_subset(right)
    assert not left.is_disjoint(right)
    assert left.is_disjoint(cas.FiniteSet([cas.Number(9)]))
    assert left.is_empty() is False
    assert empty.is_empty()
    assert left.is_infinite() is False

    union = left.union(right)
    intersection = left.intersection(right)
    difference = left.difference(right)
    symmetric_difference = left.symetric_difference(right)
    cartesian_product = cas.FiniteSet([cas.Number(1), cas.Number(2)]).cartesian_product(
        cas.FiniteSet([cas.Number(3), cas.Number(4)])
    )
    complement = left.complement(universe)
    power_set = cas.FiniteSet([cas.Number(1), cas.Number(2)]).power_set()

    assert union.cardinality().to_double() == 3
    assert intersection.cardinality().to_double() == 1
    assert intersection.contains(cas.Number(2))
    assert difference.cardinality().to_double() == 1
    assert difference.contains(cas.Number(1))
    assert symmetric_difference.cardinality().to_double() == 2
    assert symmetric_difference.contains(cas.Number(1))
    assert symmetric_difference.contains(cas.Number(3))
    assert cartesian_product.cardinality().to_double() == 4
    assert cartesian_product.contains(
        cas.TupleExpr([cas.Number(2), cas.Number(4)])
    )
    assert complement.cardinality().to_double() == 1
    assert complement.contains(cas.Number(3))
    assert power_set.cardinality().to_double() == 4
    assert power_set.contains(cas.FiniteSet([]))
    assert power_set.contains(cas.FiniteSet([cas.Number(1), cas.Number(2)]))
    assert left.choose().to_double() in (1, 2)
    assert empty.choose() is None
    assert left.clone().is_equal(left)
    assert left.simplify().is_equal(left)


def test_symbolic_logarithms_and_general_power_derivatives() -> None:
    x = cas.Variable("x")
    y = cas.Variable("y")
    logarithm = cas.LogExpr(x)

    assert logarithm.diff(x).simplify().is_equal(x ** cas.Number(-1))
    assert cas.LogExpr(cas.Number(1)).simplify().to_double() == 0
    with pytest.raises(ValueError, match="positivo"):
        cas.LogExpr(cas.Number(0)).simplify()

    derivative = (x ** x).diff(x).simplify()
    expected = (x ** x) * (cas.LogExpr(x) + cas.Number(1))
    assert derivative.is_equal(expected.simplify())
    assert (x ** y).diff(x).simplify().is_equal(
        (y * (x ** (y + cas.Number(-1)))).simplify()
    )
    assert not (cas.Number(0) ** x).simplify().is_equal(cas.Number(0))

def test_symbolic_elementary_function_derivatives() -> None:
    x = cas.Variable("x")

    assert cas.FunctionExpr("sin", x).diff(x).simplify().is_equal(
        cas.FunctionExpr("cos", x)
    )
    assert cas.FunctionExpr("cos", x).diff(x).simplify().is_equal(
        -cas.FunctionExpr("sin", x)
    )
    assert cas.FunctionExpr("exp", x).diff(x).simplify().is_equal(
        cas.FunctionExpr("exp", x)
    )
    assert cas.FunctionExpr("arctan", x).diff(x).simplify().is_equal(
        (cas.Number(1) + x ** cas.Number(2)) ** cas.Number(-1)
    )
    assert cas.FunctionExpr("sinh", x).diff(x).simplify().is_equal(
        cas.FunctionExpr("cosh", x)
    )
    assert cas.FunctionExpr("sin", cas.Number(0)).simplify().to_double() == 0
    assert cas.FunctionExpr("exp", cas.Number(0)).simplify().to_double() == 1
    with pytest.raises(ValueError, match="real finito"):
        cas.FunctionExpr("arcsin", cas.Number(2)).simplify()
    assert cas.FunctionExpr("arcsin", x).diff(x).simplify().is_equal(
        (cas.Number(1) + -(x ** cas.Number(2))) ** cas.Number(-0.5)
    )
    assert cas.FunctionExpr("arccosh", x).diff(x).simplify().is_equal(
        (
            (x + cas.Number(-1)) ** cas.Number(0.5)
            * (x + cas.Number(1)) ** cas.Number(0.5)
        ) ** cas.Number(-1)
    )
    assert cas.FunctionExpr("sin", x ** cas.Number(2)).diff(x).simplify().is_equal(
        cas.Number(2) * x * cas.FunctionExpr("cos", x ** cas.Number(2))
    )
    assert (
        cas.FunctionExpr("sin", x) ** cas.Number(2)
        + cas.FunctionExpr("cos", x) ** cas.Number(2)
    ).simplify().is_equal(cas.Number(1))
    assert cas.FunctionExpr(
        "exp", cas.LogExpr(x)
    ).simplify().is_equal(x)
    assert cas.LogExpr(cas.FunctionExpr("exp", x)).simplify().is_equal(x)

def test_elementary_derivative_rules_match_numeric_slopes() -> None:
    import math

    x = cas.Variable("x")
    cases = [
        ("exp", 0.3, math.exp),
        ("sin", 0.3, math.sin),
        ("cos", 0.3, math.cos),
        ("tan", 0.3, math.tan),
        ("cot", 0.6, lambda value: 1 / math.tan(value)),
        ("sec", 0.3, lambda value: 1 / math.cos(value)),
        ("csc", 0.6, lambda value: 1 / math.sin(value)),
        ("arcsin", 0.3, math.asin),
        ("arccos", 0.3, math.acos),
        ("arctan", 0.3, math.atan),
        ("arccot", 0.3, lambda value: math.atan2(1, value)),
        ("arcsec", 1.5, lambda value: math.acos(1 / value)),
        ("arccsc", 1.5, lambda value: math.asin(1 / value)),
        ("sinh", 0.3, math.sinh),
        ("cosh", 0.3, math.cosh),
        ("tanh", 0.3, math.tanh),
        ("coth", 0.6, lambda value: 1 / math.tanh(value)),
        ("sech", 0.3, lambda value: 1 / math.cosh(value)),
        ("csch", 0.6, lambda value: 1 / math.sinh(value)),
        ("arcsinh", 0.3, math.asinh),
        ("arccosh", 1.5, math.acosh),
        ("arctanh", 0.3, math.atanh),
        ("arccoth", 1.5, lambda value: math.atanh(1 / value)),
        ("arcsech", 0.5, lambda value: math.acosh(1 / value)),
        ("arccsch", 0.5, lambda value: math.asinh(1 / value)),
    ]

    for name, value, function in cases:
        derivative = cas.FunctionExpr(name, x).diff(x).simplify()
        actual = derivative.subs({"x": cas.Number(value)}).to_double()
        step = 1e-6
        expected = (function(value + step) - function(value - step)) / (2 * step)
        assert actual == pytest.approx(expected, rel=2e-5, abs=2e-5), name


def test_abstract_boolean_and_set_operations_remain_symbolic() -> None:
    a = cas.ABoolExpr("a")
    b = cas.ABoolExpr("b")
    assert cas.make_and([a, cas.make_not(a)]).simplify().to_str() == "false"
    assert cas.make_or([a, cas.make_not(a)]).simplify().to_str() == "true"
    assert cas.make_and([a, b]).is_equal(cas.make_and([b, a]))
    assert cas.FiniteSet([a, b, cas.ABoolExpr("a")]).cardinality().to_double() == 2

    left = cas.AbstractSet("A")
    right = cas.AbstractSet("B")
    union = left.union(right)
    assert union.to_str() == "(A ∪ B)"
    assert union.is_equal(right.union(left))
    assert left.intersection(left).is_equal(left)
    assert left.difference(left).is_empty()
    assert union.is_equal(cas.AbstractSet("(A ∪ B)"))
    assert cas.FiniteSet([left, right, cas.AbstractSet("A")]).cardinality().to_double() == 2
    assert left.cardinality().to_str() == "|A|"
    assert left.power_set().to_str() == "P(A)"
    assert left.symetric_difference(right).to_str() == "(A △ B)"
    assert left.symetric_difference(right).is_equal(right.symetric_difference(left))
    assert left.cartesian_product(right).to_str() == "(A × B)"
    finite = cas.FiniteSet([cas.Number(1)])
    assert left.symetric_difference(finite).is_equal(finite.symetric_difference(left))
    assert finite.cartesian_product(left).to_str() == "({1} × A)"
    assert left.choose().to_str() == "choose(A)"
    with pytest.raises(RuntimeError, match="no se puede decidir"):
        left.contains(cas.Number(1))


if __name__ == "__main__":
    test_aritmethics()
    test_vars_simplified()