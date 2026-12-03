#include <heza/algebra/log.hpp>
#include <heza/algebra/add.hpp>
#include <heza/algebra/function.hpp>
#include <heza/algebra/mul.hpp>
#include <heza/algebra/pow.hpp>
#include <heza/atomic/number.hpp>
#include <heza/atomic/variable.hpp>

#include <cmath>
#include <stdexcept>

namespace heza::algebra {

using heza::core::ArithmeticExprPtr;
using heza::core::ExprPtr;
using heza::core::Substitution;
using heza::core::TypeId;
using heza::atomic::make_number;

std::string LogExpr::to_str() const {
    return "ln(" + argument_->to_str() + ")";
}

std::u32string LogExpr::to_latex() const {
    return U"\\ln\\left(" + argument_->to_latex() + U"\\right)";
}

bool LogExpr::is_equal(const ExprPtr& other) const {
    auto logarithm = std::dynamic_pointer_cast<const LogExpr>(other);
    return logarithm && argument_->is_equal(logarithm->argument_);
}

ExprPtr LogExpr::clone() const {
    return std::make_shared<LogExpr>(argument_);
}

ExprPtr LogExpr::simplify() const {
    auto argument = argument_->simplify_arith();
    if (argument->is_one()) return make_number(0);
    auto exponential = std::dynamic_pointer_cast<const FunctionExpr>(argument);
    if (exponential && exponential->name() == "exp") {
        return exponential->argument()->simplify_arith();
    }
    if (argument->is_numeric()) {
        const double value = argument->to_double();
        if (value <= 0.0) {
            throw std::domain_error("El logaritmo natural requiere un argumento positivo");
        }
        return make_number(std::log(value));
    }
    return std::make_shared<LogExpr>(argument);
}

void LogExpr::accept(const heza::core::VisitorPtr&) const {}

size_t LogExpr::hash() const {
    size_t result = static_cast<size_t>(get_type_id());
    result ^= argument_->hash() + 0x9e3779b97f4a7c15ULL
        + (result << 6) + (result >> 2);
    return result;
}

int LogExpr::compare(const heza::core::Expr& other) const {
    if (get_type_id() != other.get_type_id()) {
        return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id())
            ? -1 : 1;
    }
    const auto& logarithm = static_cast<const LogExpr&>(other);
    return argument_->compare(*logarithm.argument_);
}

TypeId LogExpr::get_type_id() const {
    return TypeId::LOG;
}

ExprPtr LogExpr::subs(const Substitution& substitution) const {
    auto argument = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(
        argument_->subs(substitution)
    );
    if (!argument) throw std::runtime_error("Log::subs: argumento no aritmético");
    return std::make_shared<LogExpr>(argument)->simplify();
}

bool LogExpr::is_atomic() const {
    return false;
}

ArithmeticExprPtr LogExpr::add(const ArithmeticExprPtr& other) const {
    return std::make_shared<AddExpr>(
        std::vector<ArithmeticExprPtr>{shared_arith(), other}
    )->simplify_arith();
}

ArithmeticExprPtr LogExpr::mul(const ArithmeticExprPtr& other) const {
    return std::make_shared<MulExpr>(
        std::vector<ArithmeticExprPtr>{shared_arith(), other}
    )->simplify_arith();
}

ArithmeticExprPtr LogExpr::pow(const ArithmeticExprPtr& other) const {
    return std::make_shared<PowExpr>(shared_arith(), other)->simplify_arith();
}

ArithmeticExprPtr LogExpr::neg() const {
    return std::make_shared<MulExpr>(
        std::vector<ArithmeticExprPtr>{make_number(-1), shared_arith()}
    )->simplify_arith();
}

ArithmeticExprPtr LogExpr::diff(
    const heza::atomic::VariableExprPtr& variable
) const {
    auto reciprocal = std::make_shared<PowExpr>(
        argument_, make_number(-1)
    )->simplify_arith();
    return argument_->diff(variable)->mul(reciprocal)->simplify_arith();
}

bool LogExpr::is_zero() const {
    return is_numeric() && to_double() == 0.0;
}

bool LogExpr::is_one() const {
    return is_numeric() && to_double() == 1.0;
}

bool LogExpr::is_negative() const {
    return is_numeric() && to_double() < 0.0;
}

bool LogExpr::is_positive() const {
    return is_numeric() && to_double() > 0.0;
}

bool LogExpr::is_numeric() const {
    return argument_->is_numeric();
}

double LogExpr::to_double() const {
    const double value = argument_->to_double();
    if (value <= 0.0) {
        throw std::domain_error("El logaritmo natural requiere un argumento positivo");
    }
    return std::log(value);
}

} // namespace heza::algebra