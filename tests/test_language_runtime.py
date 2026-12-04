import math
import sys
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path

import pytest

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "src"))

import src.engine as engine_package
from src.engine import HSCE as cas

sys.modules.setdefault("engine", engine_package)
sys.modules.setdefault("engine.HSCE", cas)

from interpreter import Interpreter
from lexer import Lexer
from parser import Parser
from models import Reference
from models.scope import Scope
from models.sys import Sys


def run_program(source: str) -> Scope:
    ast = Parser(Lexer(source).tokenize()).parse_program()
    interpreter = Interpreter(ast)
    interpreter.run()
    return interpreter.scope


def number(scope: Scope, name: str) -> float:
    return scope.get_value(name, None).to_double()


def test_scope_is_block_here_checks_parent() -> None:
    parent = Scope()
    child = Scope(parent)
    parent.add_block("named", [], [])

    assert child.is_block_here("named") is True
    assert child.is_block_here("missing") is False


def test_hsce_python_bindings_support_finite_values() -> None:
    values = cas.FiniteSet([cas.Number(1), cas.Number(2)])
    text = cas.TextExpr("á🙂")
    empty_set = cas.FiniteSet([])
    empty_tuple = cas.TupleExpr([])

    assert [value.to_double() for value in values] == [1, 2]
    assert text.to_str() == "á🙂"
    assert text.length().to_double() == 2
    assert empty_set.to_str() == "{}"
    assert empty_tuple.to_str() == "()"
    assert not empty_tuple.is_equal(cas.Number(0))
    duplicate_texts = cas.FiniteSet([cas.TextExpr("same"), cas.TextExpr("same")])
    duplicate_tuples = cas.FiniteSet([
        cas.TupleExpr([cas.Number(1), cas.Number(2)]),
        cas.TupleExpr([cas.Number(1), cas.Number(2)]),
    ])
    assert duplicate_texts.cardinality().to_double() == 1
    assert duplicate_tuples.cardinality().to_double() == 1


def test_large_cartesian_product_comprehension() -> None:
    scope = run_program(
        'A = 1..100\n'
        'B = 100..200\n'
        'C = {(x,y) ∈ A ⨉ B : x + y > 50}\n'
    )
    result = scope.get_value("C", None)
    assert result.cardinality().to_double() == 10100
    assert result.contains(cas.TupleExpr([cas.Number(1), cas.Number(100)]))


def test_finite_values_sets_tuples_and_comprehensions() -> None:
    scope = run_program(
        'A = {1, 2, 2}\n'
        'B = A \\ {2}\n'
        'C = A ∪ {3}\n'
        'inside = 2 ∈ C\n'
        'subset = A ⊂ C\n'
        'T = ("á", 7)\n'
        'letter = T[0]\n'
        'repeated = "ha" * 3\n'
        'R = 1..4\n'
        'squares = {x ^ 2 | x ∈ R : x > 2}\n'
    )

    assert scope.get_value("A", None).cardinality().to_double() == 2
    assert scope.get_value("B", None).contains(cas.Number(1))
    assert not scope.get_value("B", None).contains(cas.Number(2))
    assert scope.get_value("C", None).contains(cas.Number(3))
    assert bool(scope.get_value("inside", None))
    assert bool(scope.get_value("subset", None))
    assert scope.get_value("letter", None).to_str() == "á"
    assert scope.get_value("repeated", None).to_str() == "hahaha"
    assert scope.get_value("squares", None).contains(cas.Number(9))
    assert scope.get_value("squares", None).contains(cas.Number(16))
    assert not scope.get_value("squares", None).contains(cas.Number(4))


def test_control_flow_functions_and_set_addition() -> None:
    scope = run_program(
        'values = {1, 2}\n'
        'values ← 3\n'
        'sum = 0\n'
        '∀ x ∈ values do { sum = sum + x }\n'
        'index = 0\n'
        'while index < 3 do { index = index + 1 }\n'
        'selected = 0\n'
        'if 0 { selected = 1 } else { selected = 2 }\n'
        'twice(x) = x * 2\n'
        'answer = twice(5)\n'
    )

    assert scope.get_value("values", None).cardinality().to_double() == 3
    assert number(scope, "sum") == 6
    assert number(scope, "index") == 3
    assert number(scope, "selected") == 2
    assert number(scope, "answer") == 10


def test_finite_set_operators_and_tuple_destructuring() -> None:
    scope = run_program(
        'A = {1, 2, 3}\n'
        'B = {2, 4}\n'
        'difference = A - B\n'
        'symmetric = A ∆ B\n'
        'product = {1, 2} ⨉ {3, 4}\n'
        'power = {1, 2} ^ 2\n'
        'right_associative = 2 ^ 3 ^ 2\n'
        'pairs = {(1, 2), (3, 4)}\n'
        'sum = 0\n'
        '∀ (x, y) ∈ pairs do { sum = sum + x + y }\n'
    )

    assert scope.get_value("difference", None).cardinality().to_double() == 2
    assert not scope.get_value("difference", None).contains(cas.Number(2))
    assert scope.get_value("symmetric", None).cardinality().to_double() == 3
    assert scope.get_value("product", None).cardinality().to_double() == 4
    assert scope.get_value("power", None).cardinality().to_double() == 4
    assert number(scope, "right_associative") == 512
    assert number(scope, "sum") == 10


def test_tuple_dot_product() -> None:
    scope = run_program('dot = (1, 2, 3) ∙ (4, 5, 6)\n')
    assert number(scope, "dot") == 32


def test_tuple_vector_and_matrix_algebra() -> None:
    scope = run_program(
        "added = (1, 2) + (3, 4)\n"
        "subtracted = (5, 8) - (2, 3)\n"
        "scaled = 3 * (1, 2)\n"
        "dot = (1, 2) ∙ (3, 4)\n"
        "cross = (1, 0, 0) ⨉ (0, 1, 0)\n"
        "matrix_product = ((1, 2), (3, 4)) ⨉ ((5, 6), (7, 8))\n"
        "matrix_vector = ((1, 2), (3, 4)) ⨉ (5, 6)\n"
        "vector_matrix = (1, 2) ⨉ ((3, 4), (5, 6))\n"
    )

    added = scope.get_value("added", None)
    subtracted = scope.get_value("subtracted", None)
    scaled = scope.get_value("scaled", None)
    cross = scope.get_value("cross", None)
    matrix_product = scope.get_value("matrix_product", None)
    matrix_vector = scope.get_value("matrix_vector", None)
    vector_matrix = scope.get_value("vector_matrix", None)
    assert [added.extract(i).to_double() for i in range(2)] == [4, 6]
    assert [subtracted.extract(i).to_double() for i in range(2)] == [3, 5]
    assert [scaled.extract(i).to_double() for i in range(2)] == [3, 6]
    assert number(scope, "dot") == 11
    assert [cross.extract(i).to_double() for i in range(3)] == [0, 0, 1]
    assert [matrix_product.extract(0).extract(i).to_double() for i in range(2)] == [19, 22]
    assert [matrix_product.extract(1).extract(i).to_double() for i in range(2)] == [43, 50]
    assert [matrix_vector.extract(i).to_double() for i in range(2)] == [17, 39]
    assert [vector_matrix.extract(i).to_double() for i in range(2)] == [13, 16]

    with pytest.raises(ValueError, match="igual forma"):
        run_program("bad = (1, 2) + (3, 4, 5)\n")
    with pytest.raises(ValueError, match="dimensiones"):
        run_program("bad = ((1, 2), (3, 4)) ⨉ ((1, 2), (3, 4), (5, 6))\n")


def test_empty_cartesian_power_is_singleton_empty_tuple() -> None:
    scope = run_program("power = {1, 2} ^ 0\n")
    power = scope.get_value("power", None)
    assert power.cardinality().to_double() == 1
    assert power.contains(cas.TupleExpr([]))


def test_nabla_gradient_and_divergence() -> None:
    scope = run_program(
        "x = @Scalar\n"
        "y = @Scalar\n"
        "expr = x^2 + y^2\n"
        "gradient = ∇(expr, (x, y))\n"
        "field = (x^2, x*y)\n"
        "divergence = ∇(field, (x, y))\n"
    )
    gradient = scope.get_value("gradient", None)
    x = scope.get_value("x", None)
    y = scope.get_value("y", None)
    assert gradient.extract(0).is_equal(cas.Number(2) * x)
    assert gradient.extract(1).is_equal(cas.Number(2) * y)
    assert scope.get_value("divergence", None).is_equal(cas.Number(3) * x)


def test_numeric_text_and_random_builtins() -> None:
    scope = run_program(
        "absolute = abs(-4)\n"
        "rounded = round(3.14159, 2)\n"
        "truncated = trunc(-3.8)\n"
        "sign_value = sign(-12)\n"
        "logarithm = log(8, 2)\n"
        "angle = degrees(pi)\n"
        "distance = hypot(3, 4)\n"
        "factorial_value = factorial(5)\n"
        "divisor = gcd(18, 24)\n"
        "multiple = lcm(6, 8)\n"
        "even = is_even(12)\n"
        'text = upper(trim("  Heza lang  "))\n'
        'parts = split("red,green", ",")\n'
        'joined = join(" / ", parts)\n'
        'fragment = substring("á🙂abc", 1, 3)\n'
        'first_char = char_at("á🙂", 1)\n'
        'replaced = replace("a-b-a", "-", "+")\n'
        'has = contains("mathematics", "math")\n'
        'starts = starts_with("Heza", "He")\n'
        'ends = ends_with("Heza", "za")\n'
        'random_value = random()\n'
        'selected = choice((7, 9))\n'
    )
    assert number(scope, "absolute") == 4
    assert number(scope, "rounded") == pytest.approx(3.14)
    assert number(scope, "truncated") == -3
    assert number(scope, "sign_value") == -1
    assert number(scope, "logarithm") == 3
    assert number(scope, "angle") == pytest.approx(180)
    assert number(scope, "distance") == 5
    assert number(scope, "factorial_value") == 120
    assert number(scope, "divisor") == 6
    assert number(scope, "multiple") == 24
    assert bool(scope.get_value("even", None))
    assert scope.get_value("text", None).to_str() == "HEZA LANG"
    assert scope.get_value("joined", None).to_str() == "red / green"
    assert scope.get_value("fragment", None).to_str() == "🙂a"
    assert scope.get_value("first_char", None).to_str() == "🙂"
    assert scope.get_value("replaced", None).to_str() == "a+b+a"
    assert bool(scope.get_value("has", None))
    assert bool(scope.get_value("starts", None))
    assert bool(scope.get_value("ends", None))
    assert 0 <= number(scope, "random_value") < 1
    assert number(scope, "selected") in (7, 9)

    with pytest.raises(ValueError, match="entero"):
        run_program("bad = factorial(2.5)\n")
    with pytest.raises(ValueError, match="colección vacía"):
        run_program("bad = choice([])\n")



@pytest.mark.parametrize(
    ("source", "error", "message"),
    [
        ('dot = (1, 2) ∙ (3, 4, 5)\n', ValueError, "igual longitud"),
        ('dot = (1, 2) ∙ {3, 4}\n', TypeError, "dos tuplas"),
        ('dot = (1, "x") ∙ (3, 4)\n', TypeError, "valor"),
    ],
)
def test_tuple_dot_product_rejects_invalid_operands(
    source: str, error: type[Exception], message: str
) -> None:
    with pytest.raises(error, match=message):
        run_program(source)


def test_sys_print_uses_separator_without_trailing_space() -> None:
    system = Sys()
    system.print_separator = " | "
    output = StringIO()
    with redirect_stdout(output):
        system.print([cas.TextExpr("value"), cas.Number(2)], None)
    assert output.getvalue() == "value | 2\n"


def test_objects_piecewise_functions_and_text_conversion() -> None:
    scope = run_program(
        'object Point { x = 0, y = 0 }\n'
        'point = Point{x = 2, y = 3}\n'
        'point.x = 8\n'
        'coordinate = point.x\n'
        'absolute(x) = { x if x > 0, -x }\n'
        'magnitude = absolute(-4)\n'
        'message = 3 + " apples"\n'
    )

    assert number(scope, "coordinate") == 8
    assert number(scope, "magnitude") == 4
    assert scope.get_value("message", None).to_str() == "3 apples"


def test_destructuring_and_tuple_index_assignment() -> None:
    scope = run_program(
        'first, second = {4, 5}\n'
        'pair = (8, 9)\n'
        'pair[0] = 2\n'
        'value = pair[0]\n'
    )

    assert number(scope, "first") == 4
    assert number(scope, "second") == 5
    assert number(scope, "value") == 2


def test_finite_cardinality_absolute_value_and_null_arithmetic() -> None:
    scope = run_program(
        'set_size = |{1, 2, 3}|\n'
        'tuple_size = |(1, 2)|\n'
        'null_sum = null + 5\n'
        'null_product = null * 8\n'
        'null_difference = null - null\n'
        'negative_null = -null\n'
        'null_power = 8 ^ null\n'
        'empty_set = ∅\n'
    )

    assert number(scope, "set_size") == 3
    assert number(scope, "tuple_size") == 2
    assert number(scope, "null_sum") == 5
    assert str(scope.get_value("null_product", None)) == "null"
    assert str(scope.get_value("null_difference", None)) == "null"
    assert str(scope.get_value("negative_null", None)) == "null"
    assert number(scope, "null_power") == 1
    assert scope.get_value("empty_set", None).to_str() == "{}"


def test_vector_norm_and_matrix_determinants() -> None:
    scope = run_program(
        "vector = (3, 4)\n"
        "vector_norm = ||vector||\n"
        "x = @Scalar\n"
        "y = @Scalar\n"
        "symbolic_vector = @Tuple(x, y)\n"
        "symbolic_norm = ||symbolic_vector||\n"
        "matrix_2 = ((1, 2), (3, 4))\n"
        "determinant_2 = det(matrix_2)\n"
        "determinant_3 = det(((1, 2, 3), (0, 4, 5), (1, 0, 6)))\n"
        "symbolic_determinant = det(((x, 0), (0, y)))\n"
        "absolute = | -3 |\n"
    )

    assert number(scope, "vector_norm") == 5
    assert scope.get_value("symbolic_norm", None).is_equal(
        (scope.get_value("x", None) ** cas.Number(2)
         + scope.get_value("y", None) ** cas.Number(2)) ** cas.Number(0.5)
    )
    assert number(scope, "determinant_2") == -2
    assert number(scope, "determinant_3") == 22
    assert scope.get_value("symbolic_determinant", None).is_equal(
        scope.get_value("x", None) * scope.get_value("y", None)
    )
    assert number(scope, "absolute") == 3

    with pytest.raises(ValueError, match="matriz cuadrada"):
        run_program("value = det(((1, 2, 3), (4, 5, 6)))\n")
    with pytest.raises(TypeError, match="solo está definida aquí para vectores"):
        run_program("matrix = ((1, 2), (3, 4))\nvalue = ||matrix||\n")


def test_special_values_and_zero_division() -> None:
    scope = run_program(
        'null_value = null\n'
        'empty_set = ∅\n'
        'positive_infinity = ∞\n'
        'negative_infinity = -∞\n'
        'division_by_zero = 5 / 0\n'
        'zero_by_zero = 0 / 0\n'
        'null_by_zero = null / 0\n'
        'opposite_infinities = ∞ + -∞\n'
        'infinite_product = -∞ * 3\n'
        'infinite_power = ∞ ^ 2\n'
        'finite_plus_infinity = 2 + ∞\n'
        'finite_over_infinity = 2 / ∞\n'
        'infinite_comparison = ∞ > 1000\n'
        'negative_infinity_comparison = -∞ < 0\n'
        'propagated_indeterminate = (5 / 0) + 1\n'
        'as_infinite = 2 >> Inf\n'
        'as_text = null >> Text\n'
        'values = {null, ∅, ∞, ∄}\n'
    )

    assert str(scope.get_value("null_value", None)) == "null"
    assert scope.get_value("empty_set", None).to_str() == "{}"
    assert str(scope.get_value("positive_infinity", None)) == "∞"
    assert str(scope.get_value("negative_infinity", None)) == "-∞"
    assert str(scope.get_value("division_by_zero", None)) == "∄"
    assert str(scope.get_value("zero_by_zero", None)) == "∄"
    assert str(scope.get_value("null_by_zero", None)) == "∄"
    assert str(scope.get_value("opposite_infinities", None)) == "∄"
    assert str(scope.get_value("infinite_product", None)) == "-∞"
    assert str(scope.get_value("infinite_power", None)) == "∞"
    assert str(scope.get_value("finite_plus_infinity", None)) == "∞"
    assert str(scope.get_value("finite_over_infinity", None)) == "null"
    assert bool(scope.get_value("infinite_comparison", None))
    assert bool(scope.get_value("negative_infinity_comparison", None))
    assert str(scope.get_value("propagated_indeterminate", None)) == "∄"
    assert str(scope.get_value("as_infinite", None)) == "∞"
    assert str(scope.get_value("as_text", None)) == "null"
    values = scope.get_value("values", None)
    assert values.contains(cas.NullExpr())
    assert values.contains(cas.FiniteSet([]))
    assert values.contains(cas.Infinite())
    assert values.cardinality().to_double() == 4
    assert any(isinstance(value, cas.Indeterminate) for value in values)


def test_objects_references_and_functions_are_container_values() -> None:
    scope = run_program(
        'identity(x) = x\n'
        'double(x) = x * 2\n'
        'object Box { value = null, transform = identity }\n'
        'box = Box{value = 7, transform = double}\n'
        'alias = double\n'
        'function_result = alias(6)\n'
        'object_function_result = box.transform(8)\n'
        'tuple = (box, double)\n'
        'tuple_object = tuple[0]\n'
        'tuple_result = tuple[1](5)\n'
        'objects = {box, Box{value = 7, transform = double}}\n'
        'functions = {double, alias}\n'
        'object_membership = box ∈ objects\n'
        'function_membership = double ∈ functions\n'
        'x = 3\n'
        'reference = &(x)\n'
        'x = 9\n'
        'reference_result = reference + 1\n'
        'references = {&(x)}\n'
        'reference_tuple = (&(x), null)\n'
        'reference_tuple_result = reference_tuple[0] + 1\n'
    )

    assert number(scope, "function_result") == 12
    assert number(scope, "object_function_result") == 16
    assert number(scope, "tuple_result") == 10
    assert scope.get_value("tuple_object", None) == scope.get_value("box", None)
    assert scope.get_value("objects", None).cardinality().to_double() == 1
    assert scope.get_value("functions", None).cardinality().to_double() == 1
    assert bool(scope.get_value("object_membership", None))
    assert bool(scope.get_value("function_membership", None))
    assert number(scope, "reference_result") == 10
    assert number(scope, "reference_tuple_result") == 10
    assert isinstance(list(scope.get_value("references", None))[0], Reference)
    box = scope.get_value("box", None)
    assert repr(box) == (
        "Box{value = 7, transform = Fun(x)}"
    )
    assert "object at" not in str(box)
    functions = scope.get_value("functions", None)
    assert all("object at" not in repr(function) for function in functions)


def test_blocks_are_callable_but_not_runtime_values() -> None:
    scope = run_program(
        'fun increment(x) { return x + 1 }\n'
        'result = increment(4)\n'
    )
    assert number(scope, "result") == 5

    symbolic_scope = run_program(
        "a = @Scalar\n"
        "fun square(x) { return x^2 }\n"
        "direct = a ^ 2\n"
        "through_block = square(a)\n"
    )
    assert symbolic_scope.get_value("through_block", None).is_equal(
        symbolic_scope.get_value("direct", None)
    )

    with pytest.raises(TypeError, match="bloques"):
        run_program('fun increment(x) { return x + 1 }\nvalue = increment\n')

    with pytest.raises(TypeError, match="bloques"):
        run_program(
            'fun increment(x) { return x + 1 }\n'
            'fun get_block() { return increment }\n'
            'value = get_block()\n'
        )


def test_cyclic_references_are_reported() -> None:
    with pytest.raises(ValueError, match="cíclica"):
        run_program('reference = &(reference)\nvalue = reference\n')


def test_loop_stop_and_command_blocks() -> None:
    scope = run_program(
        'total = 0\n'
        '∀ x ∈ 1..5 do {\n'
        '  if x == 3 { stop }\n'
        '  total = total + x\n'
        '}\n'
        'list_total = 0\n'
        '∀ x ∈ [1, 2, 3] do { list_total = list_total + x }\n'
        'pairs = [(1, 2), (3, 4)]\n'
        'pair_total = 0\n'
        '∀ (x, y) ∈ pairs do { pair_total = pair_total + x + y }\n'
        'fun doubled(x) { return x * 2 }\n'
        'result = doubled(6)\n'
        'fun noop() { }\n'
        'empty = noop()\n'
    )

    assert number(scope, "total") == 3
    assert number(scope, "list_total") == 6
    assert number(scope, "pair_total") == 10
    assert number(scope, "result") == 12
    assert isinstance(scope.get_value("empty", None), cas.NullExpr)


@pytest.mark.parametrize(
    ("source", "error"),
    [
        ("value = 0 ^ -1\n", ZeroDivisionError),
        ("value = (-2) ^ 0.5\n", ValueError),
    ],
)
def test_numeric_power_rejects_non_real_results(
    source: str, error: type[Exception]
) -> None:
    with pytest.raises(error):
        run_program(source)


@pytest.mark.parametrize(
    ("expression", "expected"),
    [
        ("7 + 3", 10),
        ("7 - 3", 4),
        ("7 * 3", 21),
        ("7 / 2", 3.5),
        ("7 % 3", 1),
        ("2 ^ 3", 8),
        ("2 ^ 3 ^ 2", 512),
    ],
)
def test_numeric_binary_operator_table(expression: str, expected: float) -> None:
    scope = run_program(f"result = {expression}\n")
    assert number(scope, "result") == pytest.approx(expected)


@pytest.mark.parametrize(
    ("expression", "expected"),
    [
        ("true ∧ false", False),
        ("true ∨ false", True),
        ("true → false", False),
        ("false → true", True),
        ("¬false", True),
        ("+4", 4),
        ("-4", -4),
        ("!5", 120),
        ("√81", 9),
    ],
)
def test_logical_and_unary_operator_table(
    expression: str, expected: bool | float
) -> None:
    scope = run_program(f"result = {expression}\n")
    value = scope.get_value("result", None)
    if isinstance(expected, bool):
        assert bool(value) is expected
    else:
        assert value.to_double() == pytest.approx(expected)


@pytest.mark.parametrize(
    ("expression", "expected"),
    [
        ("2 == 2", True),
        ("2 ≠ 3", True),
        ("3 > 2", True),
        ("2 >= 2", True),
        ("1 < 2", True),
        ("2 <= 2", True),
        ('"a" == "a"', True),
        ('"a" ≠ "b"', True),
    ],
)
def test_relational_operator_table(expression: str, expected: bool) -> None:
    scope = run_program(f"result = {expression}\n")
    assert bool(scope.get_value("result", None)) is expected


def test_all_finite_set_operators_and_membership() -> None:
    scope = run_program(
        "union = {1, 2} ∪ {2, 3}\n"
        "intersection = {1, 2} ⋂ {2, 3}\n"
        "difference = {1, 2} - {2}\n"
        "backslash = {1, 2} \\ {2}\n"
        "symmetric = {1, 2} ∆ {2, 3}\n"
        "product = {1, 2} ⨉ {3, 4}\n"
        "subset = {1, 2} ⊂ {1, 2, 3}\n"
        "not_subset = {1, 4} ⊂ {1, 2, 3}\n"
        "member = 2 ∈ {1, 2}\n"
        "not_member = 3 ∉ {1, 2}\n"
    )

    assert scope.get_value("union", None).cardinality().to_double() == 3
    assert scope.get_value("intersection", None).contains(cas.Number(2))
    assert scope.get_value("difference", None).contains(cas.Number(1))
    assert scope.get_value("backslash", None).contains(cas.Number(1))
    assert scope.get_value("symmetric", None).cardinality().to_double() == 2
    assert scope.get_value("product", None).cardinality().to_double() == 4
    assert bool(scope.get_value("subset", None))
    assert not bool(scope.get_value("not_subset", None))
    assert bool(scope.get_value("member", None))
    assert bool(scope.get_value("not_member", None))


def test_text_operations_and_conversions() -> None:
    scope = run_program(
        'left_repeat = "ha" * 3\n'
        'right_repeat = 3 * "ho"\n'
        'left_concat = "item " + 2\n'
        'right_concat = 2 + " items"\n'
        'number = "12.5" >> Number\n'
        'text = 12 >> Text\n'
        'boolean = 0 >> Bool\n'
        'set = (1, 2) >> Set\n'
        'null_value = 9 >> Null\n'
        'infinite = 0 >> Inf\n'
        'indeterminate = 9 >> Nah\n'
    )

    assert scope.get_value("left_repeat", None).to_str() == "hahaha"
    assert scope.get_value("right_repeat", None).to_str() == "hohoho"
    assert scope.get_value("left_concat", None).to_str() == "item 2"
    assert scope.get_value("right_concat", None).to_str() == "2 items"
    assert number(scope, "number") == pytest.approx(12.5)
    assert scope.get_value("text", None).to_str() == "12"
    assert not bool(scope.get_value("boolean", None))
    assert scope.get_value("set", None).cardinality().to_double() == 2
    assert str(scope.get_value("null_value", None)) == "null"
    assert str(scope.get_value("infinite", None)) == "∞"
    assert str(scope.get_value("indeterminate", None)) == "∄"


def test_ranges_iterators_and_expression_conditionals() -> None:
    scope = run_program(
        "ascending = 1..5:2\n"
        "descending = 5..1:-2\n"
        "all_positive = ∀x ∈ {1, 2, 3}: x > 0\n"
        "exists_two = ∃x ∈ {1, 2, 3}: x == 2\n"
        "sum = ∑(x ∈ {1, 2, 3}, x)\n"
        "product = ∏(x ∈ {1, 2, 3}, x)\n"
        "filtered = {x ∈ {1, 2, 3, 4}: x % 2 == 0}\n"
        "mapped = {x ^ 2 | x ∈ {1, 2, 3} : x > 1}\n"
        "selected = if false 1 else 2\n"
    )

    assert [value.to_double() for value in scope.get_value("ascending", None)] == [1, 3, 5]
    assert [value.to_double() for value in scope.get_value("descending", None)] == [5, 3, 1]
    assert bool(scope.get_value("all_positive", None))
    assert bool(scope.get_value("exists_two", None))
    assert number(scope, "sum") == 6
    assert number(scope, "product") == 6
    assert scope.get_value("filtered", None).cardinality().to_double() == 2
    assert scope.get_value("mapped", None).cardinality().to_double() == 2
    assert number(scope, "selected") == 2


@pytest.mark.parametrize(
    ("source", "error"),
    [
        ("result = 1..5:0\n", ValueError),
        ("result = 1..5:-1\n", ValueError),
        ('result = "x" >> Number\n', ValueError),
        ("result = ∄ < 2\n", TypeError),
        ("result = 1 ∈ 2\n", TypeError),
    ],
)
def test_invalid_finite_operations_fail_explicitly(
    source: str, error: type[Exception]
) -> None:
    with pytest.raises(error):
        run_program(source)


def test_input_copy_module_import_and_selective_import(
    monkeypatch: pytest.MonkeyPatch, tmp_path: Path
) -> None:
    answers = iter(("hello", "world"))
    monkeypatch.setattr("builtins.input", lambda _prompt="": next(answers))
    input_scope = run_program(
        "Sys.in >> first, second\n"
        'combined = first + " " + second\n'
    )
    assert input_scope.get_value("combined", None).to_str() == "hello world"

    (tmp_path / "library.hz").write_text(
        "answer = 40\n"
        "increment(x) = x + 1\n",
        encoding="utf-8",
    )
    monkeypatch.chdir(tmp_path)
    imported = run_program(
        'use "library" as library\n'
        "answer = library.answer + library.increment(1)\n"
    )
    assert number(imported, "answer") == 42

    selected = run_program(
        'use {answer, increment} from "library"\n'
        "result = increment(answer)\n"
    )
    assert number(selected, "result") == 41


def test_copy_sys_set_clear_and_multiple_return(monkeypatch: pytest.MonkeyPatch) -> None:
    output = StringIO()
    monkeypatch.setattr("sys.stdout", output)
    scope = run_program(
        "value = 1\n"
        "fun local_value() { copy value value = 2 return value }\n"
        "local = local_value()\n"
        "fun pair() { return 3, 4 }\n"
        "pair_value = pair()\n"
        'Sys.set("print_separator", " | ")\n'
        'Sys.set("out_new_line", false)\n'
        "Sys.out << 1, 2\n"
        "Sys.clear\n"
    )
    assert number(scope, "value") == 1
    assert number(scope, "local") == 2
    assert scope.get_value("pair_value", None).to_str() == "(3, 4)"
    assert output.getvalue() == "1 | 2\033[2J\033[H"


def test_builtin_functions_are_callable(monkeypatch: pytest.MonkeyPatch) -> None:
    import time
    from utils import funs

    sleep_calls: list[float] = []
    monkeypatch.setattr(funs.random, "randint", lambda lower, upper: upper)
    monkeypatch.setattr(funs.keyboard, "is_pressed", lambda _key: True)
    monkeypatch.setattr(time, "sleep", sleep_calls.append)
    scope = run_program(
        "random_value = rand(1, 4)\n"
        "cosine = cos(0)\n"
        "sine = sin(0)\n"
        "tangent = tan(0)\n"
        "logarithm = ln(1)\n"
        "exponential = exp(0)\n"
        "root = sqrt(9)\n"
        "rounded_down = floor(2.9)\n"
        "rounded_up = ceil(2.1)\n"
        'pressed_key = pressed("space")\n'
        "slept = sleep(250)\n"
    )

    assert number(scope, "random_value") == 4
    assert number(scope, "cosine") == pytest.approx(1)
    assert number(scope, "sine") == pytest.approx(0)
    assert number(scope, "tangent") == pytest.approx(0)
    assert number(scope, "logarithm") == pytest.approx(0)
    assert number(scope, "exponential") == pytest.approx(1)
    assert number(scope, "root") == 3
    assert number(scope, "rounded_down") == 2
    assert number(scope, "rounded_up") == 3
    assert bool(scope.get_value("pressed_key", None))
    assert str(scope.get_value("slept", None)) == "null"
    assert sleep_calls == [0.25]


def test_mutable_lists_indexing_iteration_and_range_literals() -> None:
    scope = run_program(
        'empty = []\n'
        'items = [1, "two", true]\n'
        'items[1] = "changed"\n'
        'items ← 4\n'
        'items ← "tail"\n'
        'first = items[0]\n'
        'last = items[4]\n'
        'list_size = |items|\n'
        'joined = [1, 2] + [3]\n'
        'repeated = [1, 2] * 2\n'
        'squares = {x ^ 2 | x ∈ [1, 2, 3]}\n'
        'sum_list = ∑(x ∈ [1, 2, 3], x)\n'
        'range = 1..5\n'
        'stepped = 1..5:2\n'
        'descending = 5..1:-2\n'
    )

    empty = scope.get_value("empty", None)
    items = scope.get_value("items", None)
    assert str(empty) == "[]"
    assert [str(value) for value in items.to_list()] == [
        "1", "changed", "true", "4", "tail"
    ]
    assert number(scope, "first") == 1
    assert str(scope.get_value("last", None)) == "tail"
    assert number(scope, "list_size") == 5
    assert str(scope.get_value("joined", None)) == "[1, 2, 3]"
    assert str(scope.get_value("repeated", None)) == "[1, 2, 1, 2]"
    assert number(scope, "sum_list") == 6
    assert scope.get_value("squares", None).cardinality().to_double() == 3
    assert [value.to_double() for value in scope.get_value("range", None)] == [1, 2, 3, 4, 5]
    assert [value.to_double() for value in scope.get_value("stepped", None)] == [1, 3, 5]
    assert [value.to_double() for value in scope.get_value("descending", None)] == [5, 3, 1]


@pytest.mark.parametrize(
    ("source", "error"),
    [
        ("result = [1][1]\n", IndexError),
        ("items = [1]\nitems[1] = 2\n", IndexError),
        ("items = [1]\nitems[0.5]\n", IndexError),
    ],
)
def test_invalid_list_indices_and_append_values(
    source: str, error: type[Exception]
) -> None:
    with pytest.raises(error):
        run_program(source)


def test_min_max_rand_and_first_class_trigonometric_functions(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    from utils import funs

    monkeypatch.setattr(funs.random, "randint", lambda lower, upper: upper)
    scope = run_program(
        "largest_set = max({1, 9, 3})\n"
        "smallest_list = min([4, -2, 8])\n"
        "largest_tuple = max((2, 7, 5))\n"
        "random_value = rand(2, 7)\n"
        "saved_sine = sin\n"
        "sine_value = saved_sine(0)\n"
        "functions = [sin, cos, tan, cot, sec, csc, arcsin, arccos, arctan, arccot, arcsec, arccsc, "
        "sinh, cosh, tanh, coth, sech, csch, arcsinh, arccosh, arctanh, arccoth, arcsech, arccsch]\n"
        "results = [sin(0), cos(0), tan(0), cot(pi / 4), sec(0), csc(pi / 2), "
        "arcsin(1), arccos(1), arctan(1), arccot(1), arcsec(1), arccsc(1), "
        "sinh(0), cosh(0), tanh(0), coth(1), sech(0), csch(1), "
        "arcsinh(0), arccosh(1), arctanh(0), arccoth(2), arcsech(1), arccsch(1)]\n"
    )

    assert number(scope, "largest_set") == 9
    assert number(scope, "smallest_list") == -2
    assert number(scope, "largest_tuple") == 7
    assert number(scope, "random_value") == 7
    assert number(scope, "sine_value") == pytest.approx(0)
    assert len(scope.get_value("functions", None).to_list()) == 24
    results = scope.get_value("results", None).to_list()
    expected = [
        0, 1, 0, 1, 1, 1,
        pytest.approx(1.57079632679), 0, pytest.approx(0.78539816339),
        pytest.approx(0.78539816339), 0, pytest.approx(1.57079632679),
        0, 1, 0, pytest.approx(1.3130352855), 1, pytest.approx(0.8509181282),
        0, 0, 0, pytest.approx(0.5493061443), 0, pytest.approx(0.881373587),
    ]
    for result, target in zip(results, expected):
        assert result.to_double() == pytest.approx(target)


@pytest.mark.parametrize(
    ("source", "error"),
    [
        ("value = max([])\n", ValueError),
        ("value = min({})\n", ValueError),
        ('value = max([1, "x"])\n', TypeError),
        ("value = rand(1.5, 3)\n", ValueError),
        ("value = rand(4, 1)\n", ValueError),
        ("value = arccoth(1)\n", ValueError),
        ("value = arcsec(0)\n", ValueError),
        ("value = arccsc(0)\n", ValueError),
        ("value = arcsech(0)\n", ValueError),
        ("value = arccsch(0)\n", ValueError),
    ],
)
def test_invalid_builtin_arguments_fail_explicitly(
    source: str, error: type[Exception]
) -> None:
    with pytest.raises(error):
        run_program(source)


def test_trigonometric_poles_produce_indeterminate() -> None:
    scope = run_program(
        "tangent_pole = tan(pi / 2)\n"
        "cotangent_pole = cot(pi)\n"
        "secant_pole = sec(pi / 2)\n"
        "cosecant_pole = csc(pi)\n"
        "cotangent_zero = cot(pi / 2)\n"
    )
    for name in (
        "tangent_pole",
        "cotangent_pole",
        "secant_pole",
        "cosecant_pole",
    ):
        assert isinstance(scope.get_value(name, None), cas.Indeterminate)
    assert number(scope, "cotangent_zero") == 0


def test_symbolic_variables_derivatives_booleans_and_sets() -> None:
    scope = run_program(
        "x = @Scalar\n"
        "y = @Scalar\n"
        "expression = 'x^2 + 2*x + 1'\n"
        "derivative = d(expression)/dx\n"
        "general_power_derivative = d('x^x')/dx\n"
        "logarithm_derivative = d('ln(x)')/dx\n"
        "sine_derivative = d('sin(x)')/dx\n"
        "square_root_derivative = d('√x')/dx\n"
        "absolute_derivative = d('|x|')/dx\n"
        "log_base_derivative = d('log(x, 2)')/dx\n"
        "trigonometric_identity = simplify('sin(x)^2 + cos(x)^2')\n"
        "substituted = eval(expression, x=3)\n"
        "total = eval('2 + 3')\n"
        "simplified = simplify('x + x')\n"
        "a = @Bool\n"
        "b = @Bool\n"
        "contradiction = a ∧ ¬a\n"
        "tautology = a ∨ ¬a\n"
        "unknown_order = x > 0\n"
        "A = @Set\n"
        "B = @Set\n"
        "union = A ∪ B\n"
        "intersection = A ⋂ B\n"
        "difference = A \\ B\n"
        "empty_difference = A \\ A\n"
        "symmetric_difference = A Δ B\n"
        "product = A ⨉ B\n"
        "membership = x ∈ A\n"
        "subset = A ⊂ B\n"
        "cardinality = |A|\n"
    )

    assert str(scope.get_value("x", None)) == "x"
    assert scope.get_value("derivative", None).is_equal(
        cas.Number(2) * scope.get_value("x", None) + cas.Number(2)
    )
    assert "ln(x)" in str(scope.get_value("general_power_derivative", None))
    assert scope.get_value("logarithm_derivative", None).is_equal(
        scope.get_value("x", None) ** cas.Number(-1)
    )
    assert scope.get_value("sine_derivative", None).is_equal(
        cas.FunctionExpr("cos", scope.get_value("x", None))
    )
    assert "x" in str(scope.get_value("square_root_derivative", None))
    assert "x" in str(scope.get_value("absolute_derivative", None))
    assert scope.get_value("log_base_derivative", None).subs(
        {"x": cas.Number(2)}
    ).to_double() == pytest.approx(1 / (2 * math.log(2)))
    assert scope.get_value("trigonometric_identity", None).is_equal(cas.Number(1))
    assert number(scope, "substituted") == 16
    assert number(scope, "total") == 5
    assert scope.get_value("simplified", None).is_equal(
        cas.Number(2) * scope.get_value("x", None)
    )
    assert str(scope.get_value("contradiction", None)) == "false"
    assert str(scope.get_value("tautology", None)) == "true"
    assert isinstance(scope.get_value("unknown_order", None), cas.ABoolExpr)
    assert str(scope.get_value("union", None)) == "(A ∪ B)"
    assert str(scope.get_value("intersection", None)) == "(A ∩ B)"
    assert str(scope.get_value("difference", None)) == "(A \\ B)"
    assert str(scope.get_value("empty_difference", None)) == "{}"
    assert str(scope.get_value("symmetric_difference", None)) == "(A △ B)"
    assert str(scope.get_value("product", None)) == "(A × B)"
    assert isinstance(scope.get_value("membership", None), cas.ABoolExpr)
    assert isinstance(scope.get_value("subset", None), cas.ABoolExpr)
    assert str(scope.get_value("cardinality", None)) == "|A|"

    with pytest.raises(TypeError, match="valor de verdad conocido"):
        run_program("p = @Bool\nif p == true { outcome = 1 }\n")


def test_eval_accepts_multiple_and_nested_symbolic_substitutions() -> None:
    scope = run_program(
        "x = @Scalar\n"
        "y = @Scalar\n"
        "expression = 'x^2 + x*y + y^2'\n"
        "multiple = eval(expression, x=2, y=3)\n"
        "nested = eval(eval(expression, x=2), y=3)\n"
        "gradient = d('x^2*y')/dx\n"
        "gradient_value = eval(gradient, x=2, y=3)\n"
        "nested_gradient = eval(eval(gradient, x=2), y=3)\n"
    )

    assert number(scope, "multiple") == 19
    assert number(scope, "nested") == 19
    assert number(scope, "gradient_value") == 12
    assert number(scope, "nested_gradient") == 12


def test_user_functions_accept_symbolic_arguments() -> None:
    scope = run_program(
        "a = @Scalar\n"
        "f(x) = x ^ 2\n"
        "direct = a ^ 2\n"
        "through_function = f(a)\n"
    )

    assert scope.get_value("through_function", None).is_equal(
        scope.get_value("direct", None)
    )


def test_abstract_values_require_symbolic_context() -> None:
    scope = run_program(
        "symbol = @Scalar\n"
        "values = @Tuple(x, y)\n"
    )
    assert str(scope.get_value("symbol", None)) == "symbol"
    value = scope.get_value("values", None)
    assert value.extract(0).to_str() == "x"
    assert value.extract(1).to_str() == "y"
