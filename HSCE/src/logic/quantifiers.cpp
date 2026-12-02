#include <heza/logic/quantifiers.hpp>
#include <heza/sets/finiteset.hpp>
#include <heza/logic/bool.hpp>

namespace heza::logic {

    heza::core::ExprPtr ForallExpr::simplify() const {
        auto finite = std::dynamic_pointer_cast<const heza::sets::FiniteSet>(domain_);
        if(!finite) return clone();
        std::vector<LogicExprPtr> results;
        for(auto item : finite->items_) {
            heza::core::Substitution sub; sub[var_name_] = item;
            results.push_back(std::static_pointer_cast<const LogicExpr>(expr_->subs(sub)));
        }
        return makeAnd(results)->simplify();
    }

    heza::core::ExprPtr ExistsExpr::simplify() const {
        auto finite = std::dynamic_pointer_cast<const heza::sets::FiniteSet>(domain_);
        if(!finite) return clone();
        std::vector<LogicExprPtr> results;
        for(auto item : finite->items_) {
            heza::core::Substitution sub; sub[var_name_] = item;
            results.push_back(std::static_pointer_cast<const LogicExpr>(expr_->subs(sub)));
        }
        return makeOr(results)->simplify();
    }
}
