#include <heza/calculus/product.hpp>
#include <heza/utils/utf.hpp>
#include <heza/atomic/number.hpp>
#include <heza/sets/finiteset.hpp>
#include <heza/algebra/mul.hpp>

namespace heza::calculus {

    std::string    ProductExpr::to_str()   const {
        return "\\prod_{" + var_name_ + " \\in {" + domain_->to_str() + "}}{" + expr_->to_str() + "}";
    }

    std::u32string ProductExpr::to_latex() const {
        return U"∏(" + heza::utils::utf8_to_u32(var_name_) + U"∈" + domain_->to_latex() + U", " + expr_->to_latex() + U")";
    }

    bool ProductExpr::is_equal(const heza::core::ExprPtr& other) const {
        if(get_type_id() != other->get_type_id()) return false;
        auto other_prod = std::static_pointer_cast<const ProductExpr>(other);
        return domain_->is_equal(other_prod->domain_) && expr_->is_equal(other_prod->expr_) && var_name_ == other_prod->var_name_;
    }

    heza::core::ExprPtr ProductExpr::clone()    const {
        return std::make_shared<ProductExpr>(
            heza::sets::expr_to_set(domain_->clone()),
            expr_->clone(),
            var_name_
        );
    }

    heza::core::ExprPtr ProductExpr::simplify() const {
        auto simplified_domain = domain_->simplify();
        auto simplified_expr = expr_->simplify();

        if (auto finite = std::dynamic_pointer_cast<const heza::sets::FiniteSet>(simplified_domain)) {
            std::vector<heza::core::ArithmeticExprPtr> result;
            for(auto item : finite->items_){
                heza::core::Substitution env;
                env.insert({var_name_, item});
                auto inner = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(expr_->subs(env));
                if (!inner) throw std::runtime_error("Expresion invalida en Product");
                result.push_back(inner);
            }
            return std::make_shared<heza::algebra::MulExpr>(result)->simplify();
        }
        return std::make_shared<ProductExpr>(heza::sets::expr_to_set(simplified_domain), simplified_expr, var_name_);
    }

    void ProductExpr::accept(const heza::core::VisitorPtr& visitor) const {}
    size_t ProductExpr::hash() const { return 0; }
    int ProductExpr::compare(const Expr& other) const { return -1; }
    heza::core::TypeId ProductExpr::get_type_id() const { return heza::core::TypeId::PRODUCTION; }
    heza::core::ExprPtr ProductExpr::subs(const heza::core::Substitution& subst) const { return clone(); }
    bool ProductExpr::is_atomic() const { return false; }
}
