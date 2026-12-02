#include <heza/sets/abstractset.hpp>
#include <heza/core/expr.hpp>
#include <heza/utils/utf.hpp>
#include <heza/atomic/variable.hpp>
#include <heza/sets/finiteset.hpp>

#include <functional>
#include <stdexcept>

namespace heza::sets {

    std::string AbstractSetExpr::to_str() const {
        return name_;
    }

    std::u32string AbstractSetExpr::to_latex() const {
        return heza::utils::utf8_to_u32(name_);
    }

    bool AbstractSetExpr::is_equal(const heza::core::ExprPtr& other) const {
        auto other_set = std::dynamic_pointer_cast<const AbstractSetExpr>(other);
        return other_set && other_set->name_ == name_;
    }

    heza::core::ExprPtr AbstractSetExpr::clone() const {
        return std::make_shared<AbstractSetExpr>(name_);
    }

    heza::core::ExprPtr AbstractSetExpr::simplify() const {
        return clone();
    }

    void AbstractSetExpr::accept(const heza::core::VisitorPtr& visitor) const {
        
    }

    size_t AbstractSetExpr::hash() const {
        size_t result = static_cast<size_t>(get_type_id());
        result ^= std::hash<std::string>{}(name_) + 0x9e3779b97f4a7c15ULL
            + (result << 6) + (result >> 2);
        return result;
    }


    bool AbstractSetExpr::contains(heza::core::ExprPtr value) const {
        throw std::logic_error("La pertenencia a un conjunto abstracto no se puede decidir");
    }

    bool AbstractSetExpr::is_subset(const SetExprPtr& other) const {
        throw std::logic_error("La inclusion entre conjuntos abstractos no se puede decidir");
    }

    bool AbstractSetExpr::is_superset(const SetExprPtr& other) const {
        throw std::logic_error("La inclusion entre conjuntos abstractos no se puede decidir");
    }

    bool AbstractSetExpr::is_empty() const {
        throw std::logic_error("No se puede decidir si un conjunto abstracto esta vacio");
    }

    bool AbstractSetExpr::is_infinite() const {
        throw std::logic_error("No se puede decidir si un conjunto abstracto es infinito");
    }

    bool AbstractSetExpr::is_disjoint(const SetExprPtr& other) const {
        throw std::logic_error("La disjuncion entre conjuntos abstractos no se puede decidir");
    }

    heza::core::ArithmeticExprPtr AbstractSetExpr::cardinality() const {
        return std::make_shared<heza::atomic::VariableExpr>(
            U"|" + heza::utils::utf8_to_u32(name_) + U"|"
        );
    }

    SetExprPtr AbstractSetExpr::complement(const SetExprPtr& universal) const {
        return std::make_shared<AbstractSetExpr>(
            "(" + universal->to_str() + " \\ " + name_ + ")"
        );
    }

    SetExprPtr AbstractSetExpr::power_set() const {
        return std::make_shared<AbstractSetExpr>("P(" + name_ + ")");
    }

    SetExprPtr AbstractSetExpr::symetric_difference(const SetExprPtr& other) const {
        if (is_equal(other)) {
            return std::make_shared<FiniteSet>(
                std::vector<heza::core::ExprPtr>{}
            );
        }
        std::string left = name_;
        std::string right = other->to_str();
        if (right < left) std::swap(left, right);
        return std::make_shared<AbstractSetExpr>(
            "(" + left + " △ " + right + ")"
        );
    }

    SetExprPtr AbstractSetExpr::cartesian_product(const SetExprPtr& other) const {
        return std::make_shared<AbstractSetExpr>(
            "(" + name_ + " × " + other->to_str() + ")"
        );
    }

    heza::core::ExprPtr AbstractSetExpr::choose() const {
        return std::make_shared<heza::atomic::VariableExpr>(
            U"choose(" + heza::utils::utf8_to_u32(name_) + U")"
        );
    }


    int AbstractSetExpr::compare(const heza::core::Expr& other) const {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id())
                ? -1 : 1;
        }
        const auto& other_set = static_cast<const AbstractSetExpr&>(other);
        if (name_ < other_set.name_) return -1;
        if (name_ > other_set.name_) return 1;
        return 0;
    }

    heza::core::TypeId AbstractSetExpr::get_type_id() const {
        return heza::core::TypeId::ABSTRACTSET;
    }

    heza::core::ExprPtr AbstractSetExpr::subs(const heza::core::Substitution& subst) const {
        auto replacement = subst.find(name_);
        if (replacement != subst.end()) return replacement->second;
        return clone();
    }

    bool AbstractSetExpr::is_atomic() const {
        return true;
    }

};