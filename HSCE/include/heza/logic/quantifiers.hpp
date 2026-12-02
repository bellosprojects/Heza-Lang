#pragma once
#include <heza/logic/logic.hpp>
#include <heza/sets/set.hpp>

namespace heza::logic {

    class ForallExpr : public LogicExpr {
        heza::sets::SetExprPtr domain_;
        LogicExprPtr expr_;
        std::string var_name_;
    public:
        ForallExpr(const heza::sets::SetExprPtr& domain, const LogicExprPtr& expr, std::string var) : 
            domain_(domain), expr_(expr), var_name_(var) {}

        std::string to_str() const override { return "\\forall " + var_name_ + " \\in " + domain_->to_str() + ": " + expr_->to_str(); }
        std::u32string to_latex() const override { return U"∀"; }
        heza::core::ExprPtr clone() const override { return std::make_shared<ForallExpr>(domain_, expr_, var_name_); }
        heza::core::ExprPtr simplify() const override;
        void accept(const heza::core::VisitorPtr& visitor) const override {}
        size_t hash() const override { return 0; }
        int compare(const heza::core::Expr& other) const override { return -1; }
        heza::core::TypeId get_type_id() const override { return heza::core::TypeId::FORALL; }
        heza::core::ExprPtr subs(const heza::core::Substitution& subst) const override { return clone(); }
        bool is_atomic() const override { return false; }
    };

    class ExistsExpr : public LogicExpr {
        heza::sets::SetExprPtr domain_;
        LogicExprPtr expr_;
        std::string var_name_;
    public:
        ExistsExpr(const heza::sets::SetExprPtr& domain, const LogicExprPtr& expr, std::string var) : 
            domain_(domain), expr_(expr), var_name_(var) {}

        std::string to_str() const override { return "\\exists " + var_name_ + " \\in " + domain_->to_str() + ": " + expr_->to_str(); }
        std::u32string to_latex() const override { return U"∃"; }
        heza::core::ExprPtr clone() const override { return std::make_shared<ExistsExpr>(domain_, expr_, var_name_); }
        heza::core::ExprPtr simplify() const override;
        void accept(const heza::core::VisitorPtr& visitor) const override {}
        size_t hash() const override { return 0; }
        int compare(const heza::core::Expr& other) const override { return -1; }
        heza::core::TypeId get_type_id() const override { return heza::core::TypeId::EXISTS; }
        heza::core::ExprPtr subs(const heza::core::Substitution& subst) const override { return clone(); }
        bool is_atomic() const override { return false; }
    };
}
