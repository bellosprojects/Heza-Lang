#include <heza/core/indeterminate.hpp>

namespace heza::core {

    std::string IndeterminateExpr::to_str() const {
        return "∄";
    }

    std::u32string IndeterminateExpr::to_latex() const {
        return U"∄";
    }

    bool IndeterminateExpr::is_equal(const ExprPtr&) const {
        return false;
    }

    ExprPtr IndeterminateExpr::clone() const {
        return std::make_shared<IndeterminateExpr>();
    }

    ExprPtr IndeterminateExpr::simplify() const {
        return clone();
    }

    void IndeterminateExpr::accept(const VisitorPtr&) const {}

    size_t IndeterminateExpr::hash() const {
        return static_cast<size_t>(TypeId::INDETERMINATE);
    }

    int IndeterminateExpr::compare(const Expr& other) const {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id()) ? -1 : 1;
        }
        return 0;
    }

    TypeId IndeterminateExpr::get_type_id() const {
        return TypeId::INDETERMINATE;
    }

    ExprPtr IndeterminateExpr::subs(const Substitution&) const {
        return clone();
    }

    bool IndeterminateExpr::is_atomic() const {
        return true;
    }

}
