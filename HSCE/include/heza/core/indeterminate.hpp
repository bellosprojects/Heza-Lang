#pragma once

#include <heza/core/expr.hpp>

namespace heza::core {

    class IndeterminateExpr;
    using IndeterminateExprPtr = std::shared_ptr<const IndeterminateExpr>;

    class IndeterminateExpr : public Expr {
    public:
        std::string to_str() const override;
        std::u32string to_latex() const override;
        bool is_equal(const ExprPtr& other) const override;
        ExprPtr clone() const override;
        ExprPtr simplify() const override;
        void accept(const VisitorPtr& visitor) const override;
        size_t hash() const override;
        int compare(const Expr& other) const override;
        TypeId get_type_id() const override;
        ExprPtr subs(const Substitution& subst) const override;
        bool is_atomic() const override;
    };

}
