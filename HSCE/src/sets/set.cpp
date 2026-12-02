#include <heza/sets/sets.hpp>
#include <heza/sets/finiteset.hpp>
#include <heza/sets/abstractset.hpp>
#include "lookup.hpp"
#include <algorithm>

namespace heza::sets {

    namespace {

        SetExprPtr make_abstract_operation(
            const SetExprPtr& left,
            const std::string& operation,
            const SetExprPtr& right,
            bool commutative
        ) {
            std::string left_text = left->to_str();
            std::string right_text = right->to_str();
            if (commutative && right_text < left_text) {
                std::swap(left_text, right_text);
            }
            return std::make_shared<AbstractSetExpr>(
                "(" + left_text + " " + operation + " " + right_text + ")"
            );
        }

    }

    SetExprPtr SetExpr::set_union(const SetExprPtr& other) const {
        auto self = std::static_pointer_cast<SetExpr>(
            std::const_pointer_cast<Expr>(shared_from_this())
        );
        auto left_finite = std::dynamic_pointer_cast<const FiniteSet>(self);
        auto right_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        if (left_finite && right_finite) {
            std::vector<heza::core::ExprPtr> values = left_finite->items_;
            values.reserve(left_finite->items_.size() + right_finite->items_.size());
            const auto left_index = detail::make_expr_index(left_finite->items_);
            for (const auto& value : right_finite->items_) {
                if (!detail::contains_expr(left_index, value)) values.push_back(value);
            }
            return std::make_shared<FiniteSet>(values);
        }
        if (std::dynamic_pointer_cast<const AbstractSetExpr>(self)
            || std::dynamic_pointer_cast<const AbstractSetExpr>(other)) {
            if (self->is_equal(other)) return self;
            return make_abstract_operation(self, "∪", other, true);
        }
        return std::make_shared<SetUnion>(self, other);
    };

    SetExprPtr SetExpr::intersect(const SetExprPtr& other) const {
        auto self = std::static_pointer_cast<SetExpr>(
            std::const_pointer_cast<Expr>(shared_from_this())
        );
        auto left_finite = std::dynamic_pointer_cast<const FiniteSet>(self);
        auto right_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        if (left_finite && right_finite) {
            std::vector<heza::core::ExprPtr> values;
            values.reserve(std::min(left_finite->items_.size(), right_finite->items_.size()));
            const auto right_index = detail::make_expr_index(right_finite->items_);
            for (const auto& value : left_finite->items_) {
                if (detail::contains_expr(right_index, value)) values.push_back(value);
            }
            return std::make_shared<FiniteSet>(values);
        }
        if (std::dynamic_pointer_cast<const AbstractSetExpr>(self)
            || std::dynamic_pointer_cast<const AbstractSetExpr>(other)) {
            if (self->is_equal(other)) return self;
            return make_abstract_operation(self, "∩", other, true);
        }
        return std::make_shared<SetIntersection>(self, other);
    };

    SetExprPtr SetExpr::difference(const SetExprPtr& other) const {
        auto self = std::static_pointer_cast<SetExpr>(
            std::const_pointer_cast<Expr>(shared_from_this())
        );
        auto left_finite = std::dynamic_pointer_cast<const FiniteSet>(self);
        auto right_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        if (left_finite && right_finite) {
            std::vector<heza::core::ExprPtr> values;
            values.reserve(left_finite->items_.size());
            const auto right_index = detail::make_expr_index(right_finite->items_);
            for (const auto& value : left_finite->items_) {
                if (!detail::contains_expr(right_index, value)) values.push_back(value);
            }
            return std::make_shared<FiniteSet>(values);
        }
        if (std::dynamic_pointer_cast<const AbstractSetExpr>(self)
            || std::dynamic_pointer_cast<const AbstractSetExpr>(other)) {
            if (self->is_equal(other)) {
                return std::make_shared<FiniteSet>(
                    std::vector<heza::core::ExprPtr>{}
                );
            }
            return make_abstract_operation(self, "\\", other, false);
        }
        return std::make_shared<SetDifference>(self, other);
    };

    SetExprPtr expr_to_set(const heza::core::ExprPtr& expr){
        return std::static_pointer_cast<const SetExpr>(expr);
    }

}