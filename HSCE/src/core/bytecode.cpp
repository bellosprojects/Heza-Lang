#include <heza/core/bytecode.hpp>
#include <heza/core/numeric_array.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <pybind11/stl.h>

namespace py = pybind11;

namespace heza::bytecode {

namespace {

inline bool is_truthy(double v) { return v != 0.0; }

inline double apply_op(int op, double a, double b) {
    switch (op) {
    case OP_ADD: return a + b;
    case OP_SUB: return a - b;
    case OP_MUL: return a * b;
    case OP_DIV: return b != 0.0 ? a / b : std::nan("");
    case OP_POW: return std::pow(a, b);
    case OP_MOD: return b != 0.0 ? std::fmod(a, b) : std::nan("");
    case OP_LT:  return a <  b ? 1.0 : 0.0;
    case OP_LE:  return a <= b ? 1.0 : 0.0;
    case OP_GT:  return a >  b ? 1.0 : 0.0;
    case OP_GE:  return a >= b ? 1.0 : 0.0;
    case OP_EQ:  return std::abs(a - b) < 1e-12 ? 1.0 : 0.0;
    case OP_NE:  return std::abs(a - b) >= 1e-12 ? 1.0 : 0.0;
    case OP_AND: return (is_truthy(a) && is_truthy(b)) ? 1.0 : 0.0;
    case OP_OR:  return (is_truthy(a) || is_truthy(b)) ? 1.0 : 0.0;
    default: throw std::runtime_error("apply_op: op binaria desconocida");
    }
}

template <typename Emit>
void execute(const std::vector<Instr>& code,
             const std::vector<double>& vars,
             const std::vector<double>& tuple_components,
             Emit&& emit)
{
    std::vector<double> stack;
    stack.reserve(16);

    for (const auto& ins : code) {
        switch (ins.op) {
        case OP_PUSH: stack.push_back(ins.val); break;
        case OP_LOAD: stack.push_back(vars[ins.arg]); break;
        case OP_LOAD_TUPLE: stack.push_back(tuple_components[ins.arg]); break;
        case OP_POP: stack.pop_back(); break;
        case OP_DUP: stack.push_back(stack.back()); break;

        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_POW: case OP_MOD:
        case OP_LT: case OP_LE: case OP_GT: case OP_GE: case OP_EQ: case OP_NE:
        case OP_AND: case OP_OR: {
            double b = stack.back(); stack.pop_back();
            stack.back() = apply_op(ins.op, stack.back(), b);
            break;
        }

        case OP_NEG: stack.back() = -stack.back(); break;
        case OP_ABS: stack.back() = std::abs(stack.back()); break;
        case OP_NOT: stack.back() = is_truthy(stack.back()) ? 0.0 : 1.0; break;

        case OP_HALT: {
            emit(stack);
            return;
        }
        default: throw std::runtime_error("opcode desconocido");
        }
    }
    // Si no hubo HALT explícito, emitimos igual
    emit(stack);
}

}  // namespace

double run_scalar(const std::vector<Instr>& code,
                  const std::vector<double>& vars,
                  const std::vector<double>& tuple_components)
{
    double result = 0.0;
    execute(code, vars, tuple_components,
            [&](const std::vector<double>& stack) {
                if (!stack.empty()) result = stack.back();
            });
    return result;
}

std::vector<double> run_tuple(const std::vector<Instr>& code,
                               const std::vector<double>& vars,
                               const std::vector<double>& tuple_components,
                               int tuple_size)
{
    std::vector<double> result(tuple_size, 0.0);
    execute(code, vars, tuple_components,
            [&](const std::vector<double>& stack) {
                const int n = static_cast<int>(stack.size());
                for (int i = 0; i < tuple_size; ++i) {
                    result[i] = stack[n - tuple_size + i];
                }
            });
    return result;
}

py::object run_comprehension(const std::vector<double>& values,
                            int component_count,
                            const std::vector<Instr>& body_code,
                            const std::vector<Instr>& filter_code,
                            int tuple_size,
                            bool dedupe,
                            bool return_numeric)
{
    if (component_count <= 0)
        throw std::invalid_argument("component_count debe ser > 0");

    const size_t n = values.size();
    if (n % static_cast<size_t>(component_count) != 0)
        throw std::invalid_argument("tamano de values incompatible con component_count");

    const size_t n_iter = n / static_cast<size_t>(component_count);
    std::vector<double> tuple_components(component_count);
    std::vector<double> vars;  // vacío: las variables se resuelven como componentes

    std::vector<std::vector<double>> results;
    results.reserve(n_iter);

    for (size_t iter = 0; iter < n_iter; ++iter) {
        for (int c = 0; c < component_count; ++c) {
            tuple_components[c] = values[iter * component_count + c];
        }

        if (!filter_code.empty()) {
            const double keep = run_scalar(filter_code, vars, tuple_components);
            if (!is_truthy(keep)) continue;
        }

        if (tuple_size == 1) {
            results.push_back({run_scalar(body_code, vars, tuple_components)});
        } else {
            results.push_back(run_tuple(body_code, vars, tuple_components, tuple_size));
        }
    }

    if (dedupe) {
        std::sort(results.begin(), results.end());
        results.erase(std::unique(results.begin(), results.end()), results.end());
    }

    if (return_numeric) {
        std::vector<double> flat;
        flat.reserve(results.size() * tuple_size);
        for (const auto& r : results) {
            for (double v : r) flat.push_back(v);
        }
        auto arr = std::make_shared<heza::core::NumericArray>(std::move(flat), tuple_size);
        return py::cast(arr);
    }

    py::list out;
    for (const auto& r : results) {
        if (tuple_size == 1) out.append(r[0]);
        else {
            py::tuple t(tuple_size);
            for (int i = 0; i < tuple_size; ++i) t[i] = r[i];
            out.append(t);
        }
    }
    return out;
}

void bind_bytecode(py::module_& m) {
    py::class_<Instr>(m, "_Instr")
        .def(py::init([](int op, double val, int arg) {
            return Instr{op, val, arg};
        }), py::arg("op"), py::arg("val") = 0.0, py::arg("arg") = 0);

    m.def("run_comprehension", &run_comprehension,
          py::arg("values"),
          py::arg("component_count"),
          py::arg("body_code"),
          py::arg("filter_code"),
          py::arg("tuple_size"),
          py::arg("dedupe") = false,
          py::arg("return_numeric") = true,
          R"pbdoc(
              Ejecuta una comprensión numérica en C++.
              Todos los argumentos son listas/valores primitivos: no hay
              py::object en el bucle interno, garantizando velocidad nativa.
          )pbdoc");

    // Constantes de opcode (para que el compilador Python las use por nombre)
    m.attr("OP_PUSH")       = static_cast<int>(OP_PUSH);
    m.attr("OP_LOAD")       = static_cast<int>(OP_LOAD);
    m.attr("OP_LOAD_TUPLE") = static_cast<int>(OP_LOAD_TUPLE);
    m.attr("OP_POP")        = static_cast<int>(OP_POP);
    m.attr("OP_DUP")        = static_cast<int>(OP_DUP);
    m.attr("OP_ADD")        = static_cast<int>(OP_ADD);
    m.attr("OP_SUB")        = static_cast<int>(OP_SUB);
    m.attr("OP_MUL")        = static_cast<int>(OP_MUL);
    m.attr("OP_DIV")        = static_cast<int>(OP_DIV);
    m.attr("OP_POW")        = static_cast<int>(OP_POW);
    m.attr("OP_MOD")        = static_cast<int>(OP_MOD);
    m.attr("OP_NEG")        = static_cast<int>(OP_NEG);
    m.attr("OP_ABS")        = static_cast<int>(OP_ABS);
    m.attr("OP_LT")         = static_cast<int>(OP_LT);
    m.attr("OP_LE")         = static_cast<int>(OP_LE);
    m.attr("OP_GT")         = static_cast<int>(OP_GT);
    m.attr("OP_GE")         = static_cast<int>(OP_GE);
    m.attr("OP_EQ")         = static_cast<int>(OP_EQ);
    m.attr("OP_NE")         = static_cast<int>(OP_NE);
    m.attr("OP_NOT")        = static_cast<int>(OP_NOT);
    m.attr("OP_AND")        = static_cast<int>(OP_AND);
    m.attr("OP_OR")         = static_cast<int>(OP_OR);
    m.attr("OP_HALT")       = static_cast<int>(OP_HALT);
}

}  // namespace heza::bytecode