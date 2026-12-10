#pragma once

#include <heza/core/core.hpp>
#include <heza/atomic/atomic.hpp>
#include <pybind11/pybind11.h>
#include <vector>
#include <memory>
#include <stdexcept>
#include <functional>
#include <unordered_set>

namespace heza::core {

// Array numérico plano. Component count = 1 para escalares, K para tuplas de K.
// Representa N elementos como N*K doubles contiguos.
class NumericArray : public std::enable_shared_from_this<NumericArray> {
public:
    NumericArray() : component_count_(1) {}

    NumericArray(std::vector<double> data, int component_count)
        : data_(std::move(data)), component_count_(component_count)
    {
        if (component_count_ <= 0)
            throw std::invalid_argument("NumericArray: component_count > 0");
        if (data_.size() % static_cast<size_t>(component_count_) != 0)
            throw std::invalid_argument("NumericArray: tamano incompatible con component_count");
    }

    int size() const {
        return static_cast<int>(data_.size() / static_cast<size_t>(component_count_));
    }
    int component_count() const { return component_count_; }
    const std::vector<double>& data() const { return data_; }
    std::vector<double>& data() { return data_; }

    // Acceso a componente j del elemento i
    double at(int i, int c = 0) const {
        return data_[static_cast<size_t>(i) * component_count_ + c];
    }

    // Materializa el elemento i como Expr (Number o TupleExpr)
    ExprPtr materialize(int i) const {
        if (component_count_ == 1) {
            return std::make_shared<heza::atomic::NumberExpr>(at(i));
        }
        std::vector<ExprPtr> comps;
        comps.reserve(component_count_);
        for (int c = 0; c < component_count_; ++c) {
            comps.push_back(std::make_shared<heza::atomic::NumberExpr>(at(i, c)));
        }
        return std::make_shared<TupleExpr>(comps);
    }

    // Materializa el array entero como TupleExpr de Expr
    TupleExprPtr materialize_all() const {
        std::vector<ExprPtr> out;
        out.reserve(size());
        for (int i = 0; i < size(); ++i) out.push_back(materialize(i));
        return std::make_shared<TupleExpr>(out);
    }

    // Concatenar dos NumericArray (deben tener el mismo component_count)
    std::shared_ptr<NumericArray> concat(const NumericArray& other) const {
        if (component_count_ != other.component_count_)
            throw std::invalid_argument("NumericArray::concat: component_count incompatible");
        std::vector<double> combined = data_;
        combined.insert(combined.end(), other.data_.begin(), other.data_.end());
        return std::make_shared<NumericArray>(std::move(combined), component_count_);
    }

    // Repetir n veces
    std::shared_ptr<NumericArray> repeat(int n) const {
        if (n < 0) throw std::invalid_argument("NumericArray::repeat: n >= 0");
        std::vector<double> out;
        out.reserve(data_.size() * static_cast<size_t>(n));
        for (int k = 0; k < n; ++k) out.insert(out.end(), data_.begin(), data_.end());
        return std::make_shared<NumericArray>(std::move(out), component_count_);
    }

    std::shared_ptr<NumericArray> difference(const NumericArray& other) const {
    if (component_count_ != other.component_count_)
        throw std::invalid_argument("difference: component_count incompatible");
    
    std::unordered_set<size_t> to_remove;
    to_remove.reserve(other.size());
    for (int i = 0; i < other.size(); ++i) {
        size_t h = 0;
        for (int c = 0; c < component_count_; ++c) {
            h ^= std::hash<double>{}(other.at(i, c)) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        to_remove.insert(h);
    }
    
    std::vector<double> out;
    out.reserve(data_.size());
    for (int i = 0; i < size(); ++i) {
        size_t h = 0;
        for (int c = 0; c < component_count_; ++c) {
            h ^= std::hash<double>{}(at(i, c)) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        if (to_remove.find(h) == to_remove.end()) {
            for (int c = 0; c < component_count_; ++c)
                out.push_back(at(i, c));
        }
    }
    return std::make_shared<NumericArray>(std::move(out), component_count_);
}

private:
    std::vector<double> data_;
    int component_count_;
};

using NumericArrayPtr = std::shared_ptr<NumericArray>;

void bind_numeric_array(pybind11::module_& m);

}  // namespace heza::core