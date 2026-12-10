#include <heza/core/numeric_array.hpp>
#include <heza/atomic/atomic.hpp>
#include <pybind11/stl.h>

namespace py = pybind11;
using namespace heza::core;

void heza::core::bind_numeric_array(py::module_& m) {
    py::class_<NumericArray, NumericArrayPtr>(m, "NumericArray",
        "Array numérico plano. Component count = 1 para escalares, K para tuplas de K.")
        .def(py::init([](std::vector<double> data, int comp) {
            return std::make_shared<NumericArray>(std::move(data), comp);
        }), py::arg("data"), py::arg("component_count") = 1)
        .def("__len__", &NumericArray::size)
        .def("size", &NumericArray::size)
        .def("component_count", &NumericArray::component_count)
        .def("__getitem__", [](const NumericArray& a, int i) {
            int n = a.size();
            if (i < 0) i += n;
            if (i < 0 || i >= n) throw py::index_error("indice fuera de rango");
            return a.materialize(i);
        }, py::arg("i"))
        .def("__iter__", [](const NumericArray& a) {
            py::list out;
            for (int i = 0; i < a.size(); ++i) out.append(a.materialize(i));
            return out.attr("__iter__")();
        })
        .def("__add__", [](const NumericArray& a, const NumericArray& b) {
            return a.concat(b);
        })
        .def("difference", [](const NumericArray& self, const NumericArray& other) {
            return self.difference(other);
        }, py::arg("other"))
        .def("__mul__", [](const NumericArray& a, int n) {
            return a.repeat(n);
        })
        .def("__rmul__", [](const NumericArray& a, int n) {
            return a.repeat(n);
        })
        .def("to_tuple_expr", [](const NumericArray& a) {
            return a.materialize_all();
        }, "Materializa el array como TupleExpr de Expr")
        .def("to_list", [](const NumericArray& a) {
            py::list out;
            for (int i = 0; i < a.size(); ++i) out.append(a.materialize(i));
            return out;
        }, "Materializa el array como lista Python de Expr")
        .def("data", [](const NumericArray& a) {
            return a.data();
        }, "Retorna el vector plano de doubles (copia)");

    m.def("cartesian_numeric",
    [](const std::vector<double>& left, const std::vector<double>& right) {
        std::vector<double> data;
        data.reserve(left.size() * right.size() * 2);
        for (double a : left) {
            for (double b : right) {
                data.push_back(a);
                data.push_back(b);
            }
        }
        return std::make_shared<NumericArray>(std::move(data), 2);
    },
    py::arg("left"), py::arg("right"),
    R"pbdoc(
        Construye el producto cartesiano de dos vectores como NumericArray
        de 2 componentes. Equivalente a [(a, b) for a in left for b in right],
        pero sin materializar objetos Python intermedios.
    )pbdoc");
}