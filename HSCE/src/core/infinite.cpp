#include <heza/core/infinite.hpp>
#include <stdexcept>

namespace heza::core {

    InfiniteExpr::InfiniteExpr(int sign) : sign_(sign) {
        if (sign != 1 && sign != -1) {
            throw std::invalid_argument("El signo del infinito debe ser 1 o -1");
        }
    }

    std::string InfiniteExpr::to_str() const {
        return sign_ < 0 ? "-∞" : "∞";
    }

    std::u32string InfiniteExpr::to_latex() const {
        return sign_ < 0 ? U"-∞" : U"∞";
    }

    bool InfiniteExpr::is_equal(const ExprPtr& other) const {
        auto infinite = std::dynamic_pointer_cast<const InfiniteExpr>(other);
        return infinite && infinite->sign_ == sign_;
    }

    ExprPtr InfiniteExpr::clone() const {
        return std::make_shared<InfiniteExpr>(sign_);
    }

    ExprPtr InfiniteExpr::simplify() const {
        return clone();
    }

    void InfiniteExpr::accept(const VisitorPtr&) const {}

    size_t InfiniteExpr::hash() const {
        return std::hash<int>{}(sign_) ^ static_cast<size_t>(TypeId::INFINITE);
    }

    int InfiniteExpr::compare(const Expr& other) const {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id()) ? -1 : 1;
        }
        const auto& infinite = static_cast<const InfiniteExpr&>(other);
        return sign_ < infinite.sign_ ? -1 : sign_ > infinite.sign_ ? 1 : 0;
    }

    TypeId InfiniteExpr::get_type_id() const {
        return TypeId::INFINITE;
    }

    ExprPtr InfiniteExpr::subs(const Substitution&) const {
        return clone();
    }

    bool InfiniteExpr::is_atomic() const {
        return true;
    }

}
