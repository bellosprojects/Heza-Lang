#include <heza/sets/powerset.hpp>
#include <heza/core/expr.hpp>
#include <heza/utils/utf.hpp>
#include <heza/atomic/variable.hpp>
#include <heza/sets/finiteset.hpp>
#include <heza/sets/difference.hpp>
#include <heza/sets/intersection.hpp>
#include <heza/sets/union.hpp>
#include <heza/core/arithmetic.hpp>

#include <functional>
#include <stdexcept>

namespace heza::sets {

    std::string PowerSetExpr::to_str() const {
        return "P(" + _inner->to_str()  + ")";
    }

    std::u32string PowerSetExpr::to_latex() const {
        return U"P(" + _inner->to_latex()  + U")";
    }

    bool PowerSetExpr::is_equal(const heza::core::ExprPtr& other) const {
        auto other_set = std::dynamic_pointer_cast<const PowerSetExpr>(other);
        return _inner->is_equal(other_set->_inner);
    }

    heza::core::ExprPtr PowerSetExpr::clone() const {
        return std::make_shared<PowerSetExpr>(expr_to_set(_inner->clone()));
    }

    heza::core::ExprPtr PowerSetExpr::simplify() const {
        return clone();
    }

    void PowerSetExpr::accept(const heza::core::VisitorPtr& visitor) const {
        
    }

    size_t PowerSetExpr::hash() const {
        size_t result = static_cast<size_t>(get_type_id());
        result ^= std::hash<std::string>{}("P") + 0x9e3779b97f4a7c15ULL
            + (result << 6) + (result >> 2);
        return result;
    }


    bool PowerSetExpr::contains(heza::core::ExprPtr value) const {
        if (auto val_set = std::dynamic_pointer_cast<const FiniteSet>(value)) {
            for (auto v : val_set->items_)
            {
                if (!contains(v)) return false;
            }
            
            return true;
        }

        return _inner->contains(value);
    }

    bool PowerSetExpr::is_subset(const SetExprPtr& other) const {
        return false;
        // Solo es true si other son los numeros complejos
    }

    bool PowerSetExpr::is_superset(const SetExprPtr& other) const {
        return true;
    }

    bool PowerSetExpr::is_empty() const {
        return false;
    }

    bool PowerSetExpr::is_infinite() const {
        return false;
    }

    bool PowerSetExpr::is_disjoint(const SetExprPtr& other) const {
        throw std::logic_error("La disjuncion entre conjuntos abstractos no se puede decidir");
    }

    heza::core::ArithmeticExprPtr PowerSetExpr::cardinality() const {
        return heza::atomic::make_number(0);
    }

    SetExprPtr PowerSetExpr::complement(const SetExprPtr& universal) const {
        return std::make_shared<heza::sets::SetDifference>(
            universal,
            expr_to_set(clone())
        );
    }

    SetExprPtr PowerSetExpr::power_set() const {
        return expr_to_set(clone());
    }

    SetExprPtr PowerSetExpr::symetric_difference(const SetExprPtr& other) const {
        if (is_equal(other)) {
            return std::make_shared<FiniteSet>(
                std::vector<heza::core::ExprPtr>{}
            );
        }
        const auto self = expr_to_set(clone());

        return std::make_shared<heza::sets::SetDifference>(
            std::make_shared<heza::sets::SetUnion>(self, other),
            std::make_shared<heza::sets::SetIntersection>(self, other)
        );
    }

    SetExprPtr PowerSetExpr::cartesian_product(const SetExprPtr& other) const {
        return expr_to_set(clone()); // Falta un nodo cartesian
    }

    heza::core::ExprPtr PowerSetExpr::choose() const {
        return std::make_shared<FiniteSet>(std::vector<heza::core::ExprPtr>{});
    }


    int PowerSetExpr::compare(const heza::core::Expr& other) const {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id())
                ? -1 : 1;
        }
        return _inner->compare(other);
    }

    heza::core::TypeId PowerSetExpr::get_type_id() const {
        return heza::core::TypeId::POWERSET;
    }

    heza::core::ExprPtr PowerSetExpr::subs(const heza::core::Substitution& subst) const {
        return std::make_shared<PowerSetExpr>(expr_to_set(_inner->subs(subst)));
    }

    bool PowerSetExpr::is_atomic() const {
        return false;
    }

};