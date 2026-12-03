#include <heza/algebra/function.hpp>
#include <heza/algebra/add.hpp>
#include <heza/algebra/log.hpp>
#include <heza/algebra/mul.hpp>
#include <heza/algebra/pow.hpp>
#include <heza/atomic/number.hpp>
#include <heza/utils/utf.hpp>

#include <cmath>
#include <stdexcept>

namespace heza::algebra {

using core::ArithmeticExprPtr;
using core::ExprPtr;
using core::Substitution;
using core::TypeId;
using atomic::make_number;

namespace {

TypeId function_type(const std::string& name) {
    if (name == "exp") return TypeId::EXP;
    if (name == "sin") return TypeId::SIN;
    if (name == "cos") return TypeId::COS;
    if (name == "tan") return TypeId::TAN;
    if (name == "cot") return TypeId::COT;
    if (name == "sec") return TypeId::SEC;
    if (name == "csc") return TypeId::CSC;
    if (name == "arcsin") return TypeId::ARCSIN;
    if (name == "arccos") return TypeId::ARCCOS;
    if (name == "arctan") return TypeId::ARCTAN;
    if (name == "arccot") return TypeId::ARCCOT;
    if (name == "arcsec") return TypeId::ARCSEC;
    if (name == "arccsc") return TypeId::ARCCSC;
    if (name == "sinh") return TypeId::SINH;
    if (name == "cosh") return TypeId::COSH;
    if (name == "tanh") return TypeId::TANH;
    if (name == "coth") return TypeId::COTH;
    if (name == "sech") return TypeId::SECH;
    if (name == "csch") return TypeId::CSCH;
    if (name == "arcsinh") return TypeId::ARCSINH;
    if (name == "arccosh") return TypeId::ARCCOSH;
    if (name == "arctanh") return TypeId::ARCTANH;
    if (name == "arccoth") return TypeId::ARCCOTH;
    if (name == "arcsech") return TypeId::ARCSECH;
    if (name == "arccsch") return TypeId::ARCCSCH;
    throw std::invalid_argument("Función simbólica desconocida: " + name);
}

double evaluate(const std::string& name, double value) {
    if (name == "exp") return std::exp(value);
    if (name == "sin") return std::sin(value);
    if (name == "cos") return std::cos(value);
    if (name == "tan") return std::tan(value);
    if (name == "cot") return std::cos(value) / std::sin(value);
    if (name == "sec") return 1.0 / std::cos(value);
    if (name == "csc") return 1.0 / std::sin(value);
    if (name == "arcsin") return std::asin(value);
    if (name == "arccos") return std::acos(value);
    if (name == "arctan") return std::atan(value);
    if (name == "arccot") return std::atan2(1.0, value);
    if (name == "arcsec") return std::acos(1.0 / value);
    if (name == "arccsc") return std::asin(1.0 / value);
    if (name == "sinh") return std::sinh(value);
    if (name == "cosh") return std::cosh(value);
    if (name == "tanh") return std::tanh(value);
    if (name == "coth") return 1.0 / std::tanh(value);
    if (name == "sech") return 1.0 / std::cosh(value);
    if (name == "csch") return 1.0 / std::sinh(value);
    if (name == "arcsinh") return std::asinh(value);
    if (name == "arccosh") return std::acosh(value);
    if (name == "arctanh") return std::atanh(value);
    if (name == "arccoth") return std::atanh(1.0 / value);
    if (name == "arcsech") return std::acosh(1.0 / value);
    if (name == "arccsch") return std::asinh(1.0 / value);
    throw std::invalid_argument("Función simbólica desconocida: " + name);
}

double evaluate_finite(const std::string& name, double value) {
    const double result = evaluate(name, value);
    if (!std::isfinite(result)) {
        throw std::domain_error(name + " no produce un valor real finito");
    }
    return result;
}

ArithmeticExprPtr add(const ArithmeticExprPtr& left, const ArithmeticExprPtr& right) {
    return left->add(right)->simplify_arith();
}

ArithmeticExprPtr multiply(const ArithmeticExprPtr& left, const ArithmeticExprPtr& right) {
    return left->mul(right)->simplify_arith();
}

ArithmeticExprPtr power(const ArithmeticExprPtr& base, double exponent) {
    return base->pow(make_number(exponent))->simplify_arith();
}

ArithmeticExprPtr function(const std::string& name, const ArithmeticExprPtr& argument) {
    return std::make_shared<FunctionExpr>(name, argument);
}

ArithmeticExprPtr derivative_factor(
    const std::string& name,
    const ArithmeticExprPtr& value
) {
    auto one = make_number(1);
    auto square = power(value, 2);
    auto negative_one = make_number(-1);
    auto reciprocal = [](const ArithmeticExprPtr& expression) {
        return power(expression, -1);
    };

    if (name == "exp") return function("exp", value);
    if (name == "sin") return function("cos", value);
    if (name == "cos") return function("sin", value)->neg()->simplify_arith();
    if (name == "tan") return power(function("cos", value), -2);
    if (name == "cot") return power(function("sin", value), -2)->neg()->simplify_arith();
    if (name == "sec") {
        return multiply(function("sec", value), function("tan", value));
    }
    if (name == "csc") {
        return multiply(function("csc", value), function("cot", value))->neg()->simplify_arith();
    }
    if (name == "arcsin") {
        return power(add(one, square->neg()->simplify_arith()), -0.5);
    }
    if (name == "arccos") {
        return power(add(one, square->neg()->simplify_arith()), -0.5)->neg()->simplify_arith();
    }
    if (name == "arctan") return reciprocal(add(one, square));
    if (name == "arccot") return reciprocal(add(one, square))->neg()->simplify_arith();
    if (name == "arcsec") {
        auto denominator = multiply(
            power(add(square, negative_one), 0.5),
            power(square, 0.5)
        );
        return reciprocal(denominator);
    }
    if (name == "arccsc") {
        auto denominator = multiply(
            power(add(square, negative_one), 0.5),
            power(square, 0.5)
        );
        return reciprocal(denominator)->neg()->simplify_arith();
    }
    if (name == "sinh") return function("cosh", value);
    if (name == "cosh") return function("sinh", value);
    if (name == "tanh") return power(function("cosh", value), -2);
    if (name == "coth") return power(function("sinh", value), -2)->neg()->simplify_arith();
    if (name == "sech") {
        return multiply(function("sech", value), function("tanh", value))->neg()->simplify_arith();
    }
    if (name == "csch") {
        return multiply(function("csch", value), function("coth", value))->neg()->simplify_arith();
    }
    if (name == "arcsinh") return power(add(one, square), -0.5);
    if (name == "arccosh") {
        auto lower = add(value, make_number(-1));
        auto upper = add(value, one);
        return reciprocal(multiply(power(lower, 0.5), power(upper, 0.5)));
    }
    if (name == "arctanh" || name == "arccoth") {
        return reciprocal(add(one, square->neg()->simplify_arith()));
    }
    if (name == "arcsech") {
        auto denominator = multiply(value, power(add(one, square->neg()->simplify_arith()), 0.5));
        return reciprocal(denominator)->neg()->simplify_arith();
    }
    if (name == "arccsch") {
        auto denominator = multiply(
            power(square, 0.5),
            power(add(one, square), 0.5)
        );
        return reciprocal(denominator)->neg()->simplify_arith();
    }
    throw std::invalid_argument("No hay regla de derivación para: " + name);
}

} // namespace

FunctionExpr::FunctionExpr(std::string name, const ArithmeticExprPtr& argument)
    : name_(std::move(name)), argument_(argument) {
    if (!argument_) throw std::invalid_argument("La función requiere un argumento");
    function_type(name_);
}

std::string FunctionExpr::to_str() const {
    return name_ + "(" + argument_->to_str() + ")";
}

std::u32string FunctionExpr::to_latex() const {
    return heza::utils::utf8_to_u32(name_ + "\\left(")
        + argument_->to_latex()
        + U"\\right)";
}

bool FunctionExpr::is_equal(const ExprPtr& other) const {
    auto value = std::dynamic_pointer_cast<const FunctionExpr>(other);
    return value && name_ == value->name_ && argument_->is_equal(value->argument_);
}

ExprPtr FunctionExpr::clone() const {
    return std::make_shared<FunctionExpr>(name_, argument_);
}

ExprPtr FunctionExpr::simplify() const {
    auto argument = argument_->simplify_arith();
    if (name_ == "exp") {
        auto logarithm = std::dynamic_pointer_cast<const LogExpr>(argument);
        if (logarithm) return logarithm->argument()->simplify_arith();
    }
    if (argument->is_numeric()) {
        return make_number(evaluate_finite(name_, argument->to_double()));
    }
    if (name_ == "exp" && argument->is_zero()) return make_number(1);
    if (name_ == "sin" && argument->is_zero()) return make_number(0);
    if (name_ == "cos" && argument->is_zero()) return make_number(1);
    return std::make_shared<FunctionExpr>(name_, argument);
}

void FunctionExpr::accept(const core::VisitorPtr&) const {}

size_t FunctionExpr::hash() const {
    size_t result = static_cast<size_t>(get_type_id());
    result ^= std::hash<std::string>{}(name_) + 0x9e3779b97f4a7c15ULL
        + (result << 6) + (result >> 2);
    result ^= argument_->hash() + 0x9e3779b97f4a7c15ULL
        + (result << 6) + (result >> 2);
    return result;
}

int FunctionExpr::compare(const core::Expr& other) const {
    if (get_type_id() != other.get_type_id()) {
        return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id()) ? -1 : 1;
    }
    const auto& value = static_cast<const FunctionExpr&>(other);
    if (name_ < value.name_) return -1;
    if (name_ > value.name_) return 1;
    return argument_->compare(*value.argument_);
}

TypeId FunctionExpr::get_type_id() const {
    return function_type(name_);
}

ExprPtr FunctionExpr::subs(const Substitution& substitution) const {
    auto argument = std::dynamic_pointer_cast<const core::ArithmeticExpr>(
        argument_->subs(substitution)
    );
    if (!argument) throw std::runtime_error("Function::subs: argumento no aritmético");
    return std::make_shared<FunctionExpr>(name_, argument)->simplify();
}

bool FunctionExpr::is_atomic() const { return false; }

ArithmeticExprPtr FunctionExpr::add(const ArithmeticExprPtr& other) const {
    return std::make_shared<AddExpr>(
        std::vector<ArithmeticExprPtr>{shared_arith(), other}
    )->simplify_arith();
}

ArithmeticExprPtr FunctionExpr::mul(const ArithmeticExprPtr& other) const {
    return std::make_shared<MulExpr>(
        std::vector<ArithmeticExprPtr>{shared_arith(), other}
    )->simplify_arith();
}

ArithmeticExprPtr FunctionExpr::pow(const ArithmeticExprPtr& other) const {
    return std::make_shared<PowExpr>(shared_arith(), other)->simplify_arith();
}

ArithmeticExprPtr FunctionExpr::neg() const {
    return std::make_shared<MulExpr>(
        std::vector<ArithmeticExprPtr>{make_number(-1), shared_arith()}
    )->simplify_arith();
}

ArithmeticExprPtr FunctionExpr::diff(const atomic::VariableExprPtr& variable) const {
    auto outer = derivative_factor(name_, argument_);
    return multiply(outer, argument_->diff(variable));
}

bool FunctionExpr::is_zero() const { return is_numeric() && to_double() == 0.0; }
bool FunctionExpr::is_one() const { return is_numeric() && to_double() == 1.0; }
bool FunctionExpr::is_negative() const { return is_numeric() && to_double() < 0.0; }
bool FunctionExpr::is_positive() const { return is_numeric() && to_double() > 0.0; }
bool FunctionExpr::is_numeric() const { return argument_->is_numeric(); }

double FunctionExpr::to_double() const {
    return evaluate_finite(name_, argument_->to_double());
}

} // namespace heza::algebra
