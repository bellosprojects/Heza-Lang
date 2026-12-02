#include <heza/sets/finiteset.hpp>
#include <heza/sets/abstractset.hpp>
#include "lookup.hpp"
#include <heza/atomic/number.hpp>
#include <heza/core/tuple.hpp>
#include <algorithm>
#include <functional>
#include <set>
#include <stdexcept>
#include <unordered_map>

namespace heza::sets {

    FiniteSet::FiniteSet(const std::vector<heza::core::ExprPtr>& items) {
        std::unordered_map<size_t, std::vector<heza::core::ExprPtr>> buckets;
        buckets.reserve(items.size());
        items_.reserve(items.size());
        for (const auto& item : items) {
            if (!item) throw std::invalid_argument("Un conjunto no puede contener una expresion nula");
            auto& bucket = buckets[item->hash()];
            if (std::none_of(bucket.begin(), bucket.end(), [&](const auto& current) {
                return current->is_equal(item);
            })) {
                bucket.push_back(item);
                items_.push_back(item);
            }
        }
    }

    std::string FiniteSet::to_str() const {
        std::string result = "{";
        for(auto i : items_){
            result.append(i->to_str());
            result.append(", ");
        }
        if (items_.empty()) return "{}";
        result.pop_back();
        result.pop_back();
        result.append("}");
        return result;
    }

    std::u32string FiniteSet::to_latex() const {
        std::u32string result = U"{";
        for(auto i : items_){
            result.append(i->to_latex());
            result.append(U", ");
        }
        if (items_.empty()) return U"{}";
        result.pop_back();
        result.pop_back();
        result.append(U"}");
        return result;
    }

    bool FiniteSet::is_equal(const heza::core::ExprPtr& other) const {

        auto other_set = std::dynamic_pointer_cast<const FiniteSet>(other);
        if(!other_set) return false;

        if(!cardinality()->is_equal(other_set->cardinality())) return false;

        const auto other_index = detail::make_expr_index(other_set->items_);
        for(const auto& item : items_){
            if(!detail::contains_expr(other_index, item)) return false;
        }

        return true;
    };

    heza::core::ExprPtr FiniteSet::clone() const {
        auto new_set = std::vector<heza::core::ExprPtr>();
        for(auto i : items_){
            new_set.push_back(i->clone());
        }
        return std::make_shared<FiniteSet>(new_set);
    };

    heza::core::ExprPtr FiniteSet::simplify() const {
        auto simplified_set = std::vector<heza::core::ExprPtr>();
        for(auto i : items_){
            simplified_set.push_back(i->simplify());
        }
        return std::make_shared<FiniteSet>(simplified_set);
    };

    void FiniteSet::accept(const heza::core::VisitorPtr& visitor) const {

    };

    size_t FiniteSet::hash() const {
        size_t elements_hash = 0;
        for (const auto& item : items_) {
            elements_hash += std::hash<size_t>{}(item->hash());
        }
        size_t result = static_cast<size_t>(heza::core::TypeId::FINITESET);
        result ^= items_.size() + 0x9e3779b97f4a7c15ULL + (result << 6) + (result >> 2);
        result ^= elements_hash + 0x9e3779b97f4a7c15ULL + (result << 6) + (result >> 2);
        return result;
    };

    bool FiniteSet::contains(heza::core::ExprPtr value) const {
        for(auto i : items_){
            if(i->is_equal(value)) return true;
        }
        return false;
    };

    bool FiniteSet::is_subset(const SetExprPtr& other) const {
        const auto other_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        const auto other_index = other_finite ? detail::make_expr_index(other_finite->items_) : detail::ExprBuckets{};
        for(const auto& item : items_){
            if (other_finite ? !detail::contains_expr(other_index, item) : !other->contains(item)) return false;
        }
        return true;
    };

    bool FiniteSet::is_superset(const SetExprPtr& other) const {
        return other->is_subset(std::static_pointer_cast<SetExpr>(
            std::const_pointer_cast<heza::core::Expr>(shared_from_this())));
    };

    bool FiniteSet::is_empty() const {
        return items_.size() == 0;
    };

    bool FiniteSet::is_infinite() const {
        return false;
    };

    bool FiniteSet::is_disjoint(const SetExprPtr& other) const {
        const auto other_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        const auto other_index = other_finite ? detail::make_expr_index(other_finite->items_) : detail::ExprBuckets{};
        for(const auto& item : items_){
            if (other_finite ? detail::contains_expr(other_index, item) : other->contains(item)) return false;
        }
        return true;
    };

    heza::core::ArithmeticExprPtr FiniteSet::cardinality() const {
        return heza::atomic::make_number(items_.size());
    };

    SetExprPtr FiniteSet::power_set() const {
        std::vector<heza::core::ExprPtr> subsets;
        std::vector<heza::core::ExprPtr> current;
        std::function<void(size_t)> generate = [&](size_t index) {
            if (index == items_.size()) {
                subsets.push_back(std::make_shared<FiniteSet>(current));
                return;
            }
            generate(index + 1);
            current.push_back(items_[index]);
            generate(index + 1);
            current.pop_back();
        };
        generate(0);
        return std::make_shared<FiniteSet>(subsets);
    }

    // ... (rest of the existing methods) ...

    SetExprPtr FiniteSet::symetric_difference(const SetExprPtr& other) const {
        auto other_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        if (!other_finite) {
            std::string left = to_str();
            std::string right = other->to_str();
            if (right < left) std::swap(left, right);
            return std::make_shared<AbstractSetExpr>(
                "(" + left + " △ " + right + ")"
            );
        }

        std::vector<heza::core::ExprPtr> result;
        result.reserve(items_.size() + other_finite->items_.size());
        const auto this_index = detail::make_expr_index(items_);
        const auto other_index = detail::make_expr_index(other_finite->items_);

        // Elementos en este pero no en el otro
        for(const auto& item : items_) {
            if(!detail::contains_expr(other_index, item)) result.push_back(item);
        }

        // Elementos en el otro pero no en este
        for(const auto& item : other_finite->items_) {
            if(!detail::contains_expr(this_index, item)) result.push_back(item);
        }

        return std::make_shared<FiniteSet>(result);
    };

    SetExprPtr FiniteSet::cartesian_product(const SetExprPtr& other) const {
        auto other_finite = std::dynamic_pointer_cast<const FiniteSet>(other);
        if (!other_finite) {
            return std::make_shared<AbstractSetExpr>(
                "(" + to_str() + " × " + other->to_str() + ")"
            );
        }

        std::vector<heza::core::ExprPtr> result;

        for(auto a : items_) {
            for(auto b : other_finite->items_) {
                std::vector<heza::core::ExprPtr> tuple_items;

                if(auto tuple_a = std::dynamic_pointer_cast<const heza::core::TupleExpr>(a)) {
                    for (int i = 0; i < tuple_a->cardinality()->to_double(); ++i) {
                        tuple_items.push_back(tuple_a->extract(i));
                    }
                } else {
                    tuple_items.push_back(a);
                }

                if(auto tuple_b = std::dynamic_pointer_cast<const heza::core::TupleExpr>(b)) {
                    for (int i = 0; i < tuple_b->cardinality()->to_double(); ++i) {
                        tuple_items.push_back(tuple_b->extract(i));
                    }
                } else {
                    tuple_items.push_back(b);
                }

                result.push_back(std::make_shared<heza::core::TupleExpr>(tuple_items));
            }
        }

        return std::make_shared<FiniteSet>(result);
    };

    SetExprPtr FiniteSet::complement(const SetExprPtr& universal) const {
        // Implementacion basica: elementos en universal que no estan en este conjunto
        return universal->difference(std::static_pointer_cast<SetExpr>(
            std::const_pointer_cast<heza::core::Expr>(shared_from_this())));
    };

    heza::core::ExprPtr FiniteSet::choose() const {
        if (items_.empty()) return nullptr;
        return items_[0];
    };

    // ... (keep rest of the file)

    int FiniteSet::compare(const heza::core::Expr& other) const {

        return 1;

    }

    heza::core::TypeId FiniteSet::get_type_id() const {
        return heza::core::TypeId::FINITESET;
    }

    heza::core::ExprPtr FiniteSet::subs(const heza::core::Substitution& subst) const {
        
        std::vector<heza::core::ExprPtr> sustituted;
        
        for(auto item : items_){
            sustituted.push_back(item->subs(subst));
        }

        return std::make_shared<FiniteSet>(sustituted);
    }

    bool FiniteSet::is_atomic() const {
        return false;
    }

    std::vector<heza::core::ExprPtr> FiniteSet::get_iter() const {
        return items_;
    }


};