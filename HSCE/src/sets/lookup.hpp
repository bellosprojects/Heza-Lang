#pragma once

#include <heza/core/core.hpp>
#include <cstddef>
#include <unordered_map>
#include <vector>

namespace heza::sets::detail {

using ExprBuckets = std::unordered_map<std::size_t, std::vector<heza::core::ExprPtr>>;

inline ExprBuckets make_expr_index(const std::vector<heza::core::ExprPtr>& values) {
    ExprBuckets index;
    index.reserve(values.size());
    for (const auto& value : values) {
        index[value->hash()].push_back(value);
    }
    return index;
}

inline bool contains_expr(const ExprBuckets& index, const heza::core::ExprPtr& value) {
    const auto bucket = index.find(value->hash());
    if (bucket == index.end()) return false;
    for (const auto& candidate : bucket->second) {
        if (candidate->is_equal(value)) return true;
    }
    return false;
}

}
