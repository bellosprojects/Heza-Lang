#include <heza/sets/realsset.hpp>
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

    std::string RealsSetExpr::to_str() const {
        return "R";
    }

    std::u32string RealsSetExpr::to_latex() const {
        return U"R";
    }

    bool RealsSetExpr::is_equal(const heza::core::ExprPtr& other) const {
        auto other_set = std::dynamic_pointer_cast<const RealsSetExpr>(other);
        return other_set != NULL;
    }

    heza::core::ExprPtr RealsSetExpr::clone() const {
        return std::make_shared<RealsSetExpr>();
    }

    heza::core::ExprPtr RealsSetExpr::simplify() const {
        return clone();
    }

    void RealsSetExpr::accept(const heza::core::VisitorPtr& visitor) const {
        
    }

    size_t RealsSetExpr::hash() const {
        size_t result = static_cast<size_t>(get_type_id());
        result ^= std::hash<std::string>{}("R") + 0x9e3779b97f4a7c15ULL
            + (result << 6) + (result >> 2);
        return result;
    }


    bool RealsSetExpr::contains(heza::core::ExprPtr value) const {
        if (auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(value)) return true;
        return false;
    }

    bool RealsSetExpr::is_subset(const SetExprPtr& other) const {
        return false;
        // Solo es true si other son los numeros complejos
    }

    bool RealsSetExpr::is_superset(const SetExprPtr& other) const {
        return true;
    }

    bool RealsSetExpr::is_empty() const {
        return false;
    }

    bool RealsSetExpr::is_infinite() const {
        return false;
    }

    bool RealsSetExpr::is_disjoint(const SetExprPtr& other) const {
        throw std::logic_error("La disjuncion entre conjuntos abstractos no se puede decidir");
    }

    heza::core::ArithmeticExprPtr RealsSetExpr::cardinality() const {
        return heza::atomic::make_number(0);
    }

    SetExprPtr RealsSetExpr::complement(const SetExprPtr& universal) const {
        return std::make_shared<heza::sets::SetDifference>(
            expr_to_set(clone()),
            universal
        );
    }

    SetExprPtr RealsSetExpr::power_set() const {
        return expr_to_set(clone());
    }

    SetExprPtr RealsSetExpr::symetric_difference(const SetExprPtr& other) const {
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

    SetExprPtr RealsSetExpr::cartesian_product(const SetExprPtr& other) const {
        return expr_to_set(clone()); // Falta un nodo cartesian
    }

    heza::core::ExprPtr RealsSetExpr::choose() const {
        return heza::atomic::make_number(0.0);
    }


    int RealsSetExpr::compare(const heza::core::Expr& other) const {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id())
                ? -1 : 1;
        }
        return 0;
    }

    heza::core::TypeId RealsSetExpr::get_type_id() const {
        return heza::core::TypeId::REALS;
    }

    heza::core::ExprPtr RealsSetExpr::subs(const heza::core::Substitution& subst) const {
        return clone();
    }

    bool RealsSetExpr::is_atomic() const {
        return true;
    }

};