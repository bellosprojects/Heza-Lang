#pragma once

#include <heza/core/arithmetic.hpp>

namespace heza::algebra {

class LogExpr;
using LogExprPtr = std::shared_ptr<const LogExpr>;

class LogExpr : public heza::core::ArithmeticExpr {
public:
    explicit LogExpr(const heza::core::ArithmeticExprPtr& argument)
        : argument_(argument) {}

    std::string to_str() const override;
    std::u32string to_latex() const override;
    bool is_equal(const heza::core::ExprPtr& other) const override;
    heza::core::ExprPtr clone() const override;
    heza::core::ExprPtr simplify() const override;
    void accept(const heza::core::VisitorPtr& visitor) const override;
    size_t hash() const override;

    int compare(const heza::core::Expr& other) const override;
    heza::core::TypeId get_type_id() const override;
    heza::core::ExprPtr subs(
        const heza::core::Substitution& substitution
    ) const override;
    bool is_atomic() const override;

    heza::core::ArithmeticExprPtr add(
        const heza::core::ArithmeticExprPtr& other
    ) const override;
    heza::core::ArithmeticExprPtr mul(
        const heza::core::ArithmeticExprPtr& other
    ) const override;
    heza::core::ArithmeticExprPtr pow(
        const heza::core::ArithmeticExprPtr& other
    ) const override;
    heza::core::ArithmeticExprPtr neg() const override;
    heza::core::ArithmeticExprPtr diff(
        const heza::atomic::VariableExprPtr& variable
    ) const override;

    bool is_zero() const override;
    bool is_one() const override;
    bool is_negative() const override;
    bool is_positive() const override;
    bool is_numeric() const override;
    double to_double() const override;

    const heza::core::ArithmeticExprPtr& argument() const { return argument_; }

private:
    heza::core::ArithmeticExprPtr argument_;
};

} // namespace heza::algebra