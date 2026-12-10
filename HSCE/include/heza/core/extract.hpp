#pragma once

#include <heza/core/core.hpp>
#include <heza/atomic/atomic.hpp>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <heza/core/numeric_array.hpp>

#include <cmath>
#include <stdexcept>
#include <vector>

namespace py = pybind11;

namespace heza::extract {

inline double expr_to_double(const heza::core::ExprPtr& expr) {
    auto arith = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(expr);
    if (!arith) throw std::invalid_argument("elemento no aritmetico");
    return arith->to_double();
}

inline std::vector<double> doubles(py::handle obj) {
    std::vector<double> out;

    if (py::isinstance<heza::core::NumericArray>(obj)){
        return obj.cast<heza::core::NumericArrayPtr>()->data();
    }

    if (py::isinstance<heza::core::TupleExpr>(obj)) {
        auto tup = obj.cast<heza::core::TupleExpr>();
        const int n = static_cast<int>(tup.cardinality()->to_double());
        out.reserve(n);
        for (int i = 0; i < n; ++i)
            out.push_back(expr_to_double(tup.extract(i)));
        return out;
    }

    if (py::isinstance<py::iterable>(obj)) {
        for (auto item : obj) {
            if (py::isinstance<heza::core::Expr>(item)) {
                out.push_back(expr_to_double(item.cast<heza::core::ExprPtr>()));
            } else if (py::isinstance<py::float_>(item)) {
                out.push_back(item.cast<double>());
            } else if (py::isinstance<py::int_>(item)) {
                out.push_back(static_cast<double>(item.cast<long long>()));
            } else {
                throw std::invalid_argument("elemento no numerico en iterable");
            }
        }
        return out;
    }
    throw std::invalid_argument("se esperaba TupleExpr o iterable");
}

inline std::vector<int> ints(py::handle obj) {

    if (py::isinstance<heza::core::NumericArray>(obj)) {
        auto arr = obj.cast<heza::core::NumericArrayPtr>();
        const auto& d = arr->data();
        std::vector<int> out(d.size());
        for (size_t i = 0; i < d.size(); ++i) {
            if (std::floor(d[i]) != d[i])
                throw std::invalid_argument("se esperaba entero");
            out[i] = static_cast<int>(d[i]);
        }
        return out;
    }

    auto d = doubles(obj);
    std::vector<int> out(d.size());
    for (size_t i = 0; i < d.size(); ++i) {
        if (std::floor(d[i]) != d[i])
            throw std::invalid_argument("se esperaba entero");
        out[i] = static_cast<int>(d[i]);
    }
    return out;
}

inline std::vector<std::vector<int>> int_matrix(py::handle obj) {
    std::vector<std::vector<int>> out;
    if (!py::isinstance<py::iterable>(obj))
        throw std::invalid_argument("se esperaba iterable de iterables");
    for (auto row : obj)
        out.push_back(ints(row));
    return out;
}

}  // namespace heza::extract