#pragma once

#include <heza/core/expr.hpp>

namespace heza::core {

    class InfiniteExpr;
    using InfiniteExprPtr = std::shared_ptr<const InfiniteExpr>;

    class InfiniteExpr : public Expr {
        int sign_;

    public:
        explicit InfiniteExpr(int sign = 1);
        int sign() const { return sign_; }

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
