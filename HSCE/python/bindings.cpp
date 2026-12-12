#define _USE_MATH_DEFINES
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/complex.h>
#include <pybind11/functional.h>
#include <pybind11/chrono.h>
#include <memory>
#include <vector>
#include <string>
#include <cmath>
#include <heza/heza.hpp>
#include <heza/utils/utf.hpp>
#include <heza/plotting/graph.hpp>
#include <heza/plotting/plot_controls.hpp>
#include <heza/linalg/linalg.hpp>
#include <heza/core/bytecode.hpp>
#include <heza/core/numeric_array.hpp>

namespace py = pybind11;

namespace {

class PythonValueExpr : public heza::core::Expr {
    py::object value_;

public:
    explicit PythonValueExpr(py::object value) : value_(std::move(value)) {}
    const py::object& value() const { return value_; }

    std::string to_str() const override {
        return py::str(value_).cast<std::string>();
    }

    std::u32string to_latex() const override {
        return heza::utils::utf8_to_u32(to_str());
    }

    bool is_equal(const heza::core::ExprPtr& other) const override {
        auto wrapped = std::dynamic_pointer_cast<const PythonValueExpr>(other);
        if (!wrapped) return false;
        const int equal = PyObject_RichCompareBool(value_.ptr(), wrapped->value_.ptr(), Py_EQ);
        if (equal < 0) throw py::error_already_set();
        return equal == 1;
    }

    heza::core::ExprPtr clone() const override {
        return std::make_shared<PythonValueExpr>(value_);
    }

    heza::core::ExprPtr simplify() const override { return clone(); }
    void accept(const heza::core::VisitorPtr&) const override {}
    size_t hash() const override { return 0; }

    int compare(const heza::core::Expr& other) const override {
        if (get_type_id() != other.get_type_id()) {
            return static_cast<int>(get_type_id()) < static_cast<int>(other.get_type_id()) ? -1 : 1;
        }
        const auto& wrapped = static_cast<const PythonValueExpr&>(other);
        const auto left = reinterpret_cast<std::uintptr_t>(value_.ptr());
        const auto right = reinterpret_cast<std::uintptr_t>(wrapped.value_.ptr());
        return left < right ? -1 : left > right ? 1 : 0;
    }

    heza::core::TypeId get_type_id() const override {
        return heza::core::TypeId::PYOBJECT;
    }

    heza::core::ExprPtr subs(const heza::core::Substitution&) const override {
        return clone();
    }

    bool is_atomic() const override { return true; }
};

heza::core::ExprPtr to_expr(py::handle value) {
    if (py::isinstance<heza::core::Expr>(value)) {
        return py::cast<heza::core::ExprPtr>(value);
    }
    return std::make_shared<PythonValueExpr>(py::reinterpret_borrow<py::object>(value));
}

py::object from_expr(const heza::core::ExprPtr& value) {
    auto wrapped = std::dynamic_pointer_cast<const PythonValueExpr>(value);
    return wrapped ? wrapped->value() : py::cast(value);
}

}

// ---- Módulo Python ----
PYBIND11_MODULE(HSCE, m) {
    m.doc() = R"pbdoc(
        HSCE (Heza Symbolic Calculation Engine)
        ---------------------------------------
        Un Motor de Cálculo Simbólico en C++ con enlaces optimizados para Python,
        diseñado para la manipulación de árboles de Expresiones algebraicas,
        coincidencia de patrones (pattern matching) y reescritura de reglas.
    )pbdoc";

    // ============================== GRAFICADOR =====================

    bind_plotting_2d(m);
    bind_plotting_scatter(m);
    bind_plotting_matrix(m);
    bind_plotting_vector(m);
    bind_plotting_network(m);
    bind_plotting_3d(m);
    heza::plotting::bind_plotting_controls(m);

    bind_linalg(m);

    heza::bytecode::bind_bytecode(m);
    heza::core::bind_numeric_array(m);

    // =========================== CLASE BASE ========================================================================================================================================= //

    py::class_<heza::core::Expr, std::shared_ptr<heza::core::Expr>>(m, "Expr", "Clase base abstracta para todas las expresiones.")
        .def("__str__", &heza::core::Expr::to_str)
        .def("__repr__", &heza::core::Expr::to_str)
        .def("to_str", &heza::core::Expr::to_str,
            "Convierte la expresion a un formato imprimible")
        .def("to_latex", [](const heza::core::Expr& expr) {
            return heza::utils::u32_to_utf8(expr.to_latex());
        },
            "Convierte la expresion al formato latex para renderizado")
        .def("is_equal", &heza::core::Expr::is_equal, py::arg("other"),
            "Verifica si dos expresiones son iguales")
        .def("clone", &heza::core::Expr::clone,
            "Obtiene una copia profunda de la expresion")
        .def("simplify", &heza::core::Expr::simplify,
            "Simplificacion la expresion usando reglas algebraicas")
        .def("subs", &heza::core::Expr::subs, py::arg("subst"),
            "Sustituye una mapa de variables en la expresion")
        .def("is_atomic", &heza::core::Expr::is_atomic,
            "Indica si es un nodo hoja");

    py::class_<PythonValueExpr, heza::core::Expr, std::shared_ptr<PythonValueExpr>>(m, "_PythonValueExpr");

    // =============================== NULL ===================================================================================== //

    py::class_<heza::core::NullExpr, heza::core::Expr, std::shared_ptr<heza::core::NullExpr>>(m, "NullExpr", "Valor nulo (Sin valor)")
        .def(py::init<>(), "Inicializa un objeto Null");

    // =============================== INFINITO ===================================================================================== //

    py::class_<heza::core::InfiniteExpr, heza::core::Expr, std::shared_ptr<heza::core::InfiniteExpr>>(m, "Infinite", "Infinito con signo")
        .def(py::init<int>(), py::arg("sign") = 1)
        .def_property_readonly("sign", &heza::core::InfiniteExpr::sign);

    // =============================== NAH ===================================================================================== //

    py::class_<heza::core::IndeterminateExpr, heza::core::Expr, std::shared_ptr<heza::core::IndeterminateExpr>>(m, "Indeterminate", "Valor indeterminado")
        .def(py::init<>());

    // =============================== TEXT ==================================================================================== //

    py::class_<heza::core::TextExpr, heza::core::Expr, std::shared_ptr<heza::core::TextExpr>>(m, "TextExpr", "Texto (string)")
        .def(py::init([](const std::string& value) {
            return std::make_shared<heza::core::TextExpr>(heza::utils::utf8_to_u32(value));
        }), py::arg("value"), "Inicializa un texto")
        .def("length", &heza::core::TextExpr::length, "Devuelve el tamaño de la cadena")
        .def("charAt", &heza::core::TextExpr::charAt, py::arg("index"), "Obtiene el caracter en la posicion index")
        .def("__add__", &heza::core::TextExpr::concat, py::arg("text"))
        .def("__radd__", &heza::core::TextExpr::concat, py::arg("text"))
        .def("__mul__", &heza::core::TextExpr::repeat, py::arg("multiplo"))
        .def("__rmul__", &heza::core::TextExpr::repeat, py::arg("multiplo"));

    // ======================== ARITMETICAS ========================================================================================================================================= //
            
    py::class_<heza::core::ArithmeticExpr, heza::core::Expr, std::shared_ptr<heza::core::ArithmeticExpr>>(m, "Arithmetics", "Clase base para las expresiones algebraicas y aritmeticas")
        .def("__add__", &heza::core::ArithmeticExpr::add, py::arg("other"))
        .def("__radd__", &heza::core::ArithmeticExpr::add, py::arg("other"))
        .def("__mul__", &heza::core::ArithmeticExpr::mul, py::arg("other"))
        .def("__rmul__", &heza::core::ArithmeticExpr::mul, py::arg("other"))
        .def("__pow__", &heza::core::ArithmeticExpr::pow, py::arg("other"))
        .def("diff", &heza::core::ArithmeticExpr::diff, py::arg("var"), 
            "Deriva con respecto a la variable")
        .def("__neg__", &heza::core::ArithmeticExpr::neg)
        .def("is_zero", &heza::core::ArithmeticExpr::is_zero,
            "Indica si el elemento representa un cero")
        .def("is_one", &heza::core::ArithmeticExpr::is_one,
            "Indica si representa un uno")
        .def("is_negative", &heza::core::ArithmeticExpr::is_negative,
            "Indica si la expresion es negativa")
        .def("is_numeric", &heza::core::ArithmeticExpr::is_numeric,
            "Indica si es una expresion numerica")
        .def("to_double", &heza::core::ArithmeticExpr::to_double,
            "devuelve el valor en flotante (Error si contiene variables)");

    py::class_<heza::atomic::NumberExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::atomic::NumberExpr>>(m, "Number", "Clase base de los numeros en HSCE")
        .def(py::init<double>(), py::arg("value"), "Inicializa un objeto Number");

    py::class_<heza::atomic::VariableExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::atomic::VariableExpr>>(m, "Variable", "Simbolo matematico para realizar expresiones")
        .def(py::init<std::u32string>(), py::arg("name"), "Inicializa una variable");

    py::class_<heza::algebra::LogExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::algebra::LogExpr>>(m, "LogExpr", "Logaritmo natural simbólico")
        .def(py::init<const heza::core::ArithmeticExprPtr&>(), py::arg("argument"));

    py::class_<heza::algebra::FunctionExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::algebra::FunctionExpr>>(m, "FunctionExpr", "Función elemental simbólica")
        .def(py::init<std::string, const heza::core::ArithmeticExprPtr&>(), py::arg("name"), py::arg("argument"));


    // ================================================== CONJUNTOS =========================================================================================================================================== //

    py::class_<heza::sets::SetExpr, heza::core::Expr, std::shared_ptr<heza::sets::SetExpr>>(m, "SetExpr", "Clase base para los conjuntos")
        .def("contains", [](const heza::sets::SetExpr& set, py::object value) {
            return set.contains(to_expr(value));
        },
            "Verifica si el conjunto contiene al elemento")
        .def("is_subset", &heza::sets::SetExpr::is_subset, py::arg("other"),
            "Verifica todos los elementos pertenecen a other")
        .def("is_superset", &heza::sets::SetExpr::is_superset, py::arg("other"),
            "Verifica si contiene todos los elementos de other")
        .def("is_empty", &heza::sets::SetExpr::is_empty, 
            "Verifica si el conjunto esta vacio")
        .def("is_infinite", &heza::sets::SetExpr::is_infinite, 
            "Verifica si el conjunto tiene cardinalidad infinita")
        .def("is_disjoint", &heza::sets::SetExpr::is_disjoint, py::arg("other"), 
            "Verifica si self y other son disjuntos")
        .def("cardinality", &heza::sets::SetExpr::cardinality, 
            "Devuelve la cardinalidad del conjunto")
        .def("complement", &heza::sets::SetExpr::complement, py::arg("other"),
            "Devuelve el conjunto complemento")
        .def("power_set", &heza::sets::SetExpr::power_set, 
            "Devuelve el conjunto potencia")
        .def("union", &heza::sets::SetExpr::set_union, py::arg("other"), 
            "Crea un conjunto union con other")
        .def("intersection", &heza::sets::SetExpr::intersect, py::arg("other"),
            "Crea un conjunto interseccion con other")
        .def("difference", &heza::sets::SetExpr::difference, py::arg("other"),
            "Crea un conjunto diferencia con other")
        .def("symetric_difference", &heza::sets::SetExpr::symetric_difference, py::arg("other"),
            "Crea un conjunto diferencia simetrica con other")
        .def("cartesian_product", &heza::sets::SetExpr::cartesian_product, py::arg("other"),
            "Crea un producto cartesiano con other")
        .def("choose", [](const heza::sets::SetExpr& set) {
            return from_expr(set.choose());
        },
            "Elije un elemento aleatorio");

    py::class_<heza::sets::AbstractSetExpr, heza::sets::SetExpr, std::shared_ptr<heza::sets::AbstractSetExpr>>(m, "AbstractSet", "Conjunto abstracto, util para realizar modelos y simplificaciones")
        .def(py::init<std::string>(), py::arg("name"), "Inicializa el conjunto abstracto");

    py::class_<heza::sets::FiniteSet, heza::sets::SetExpr, std::shared_ptr<heza::sets::FiniteSet>>(m, "FiniteSet", "Conjunto con una cantidad finita de elementos")
        .def(py::init([](py::iterable values) {
            std::vector<heza::core::ExprPtr> expressions;
            for (const auto& value : values) expressions.push_back(to_expr(value));
            return std::make_shared<heza::sets::FiniteSet>(expressions);
        }), py::arg("values"), "Inicializa un conjunto")
        .def("__iter__", [](const heza::sets::FiniteSet& set) {
            py::list values;
            for (const auto& value : set.get_iter()) {
                values.append(from_expr(value));
            }
            return values.attr("__iter__")();
        }, "Devuelve el iterador");

    py::class_<heza::sets::SetUnion, heza::sets::SetExpr, std::shared_ptr<heza::sets::SetUnion>>(m, "SetUnion", "Union de conjuntos")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::sets::SetExprPtr&>(), py::arg("left"), py::arg("right"), "Inicializa una union de conjuntos");

    py::class_<heza::sets::SetIntersection, heza::sets::SetExpr, std::shared_ptr<heza::sets::SetIntersection>>(m, "SetIntersection", "Interseccion de conjuntos")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::sets::SetExprPtr&>(), py::arg("left"), py::arg("right"), "Inicializa una interseccion de conjuntos");

    py::class_<heza::sets::SetDifference, heza::sets::SetExpr, std::shared_ptr<heza::sets::SetDifference>>(m, "SetDifference", "Diferencia de conjuntos")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::sets::SetExprPtr&>(), py::arg("left"), py::arg("right"), "Inicializa una diferencia de conjuntos");

    py::class_<heza::sets::RealsSetExpr, heza::sets::SetExpr, std::shared_ptr<heza::sets::RealsSetExpr>>(m, "RealsSet", "Conjunto de los numeros reales")
        .def(py::init<>(), "Crea el conjutno de los numeros reales");

    // ==================================================================== TUPLAS ====================================================================================================================================== //

    py::class_<heza::core::TupleExpr, heza::core::Expr, std::shared_ptr<heza::core::TupleExpr>>(m, "TupleExpr", "n-upla (conjunto de expresiones ordenadas)")
        .def(py::init([](py::iterable values) {
            std::vector<heza::core::ExprPtr> expressions;
            for (const auto& value : values) expressions.push_back(to_expr(value));
            return std::make_shared<heza::core::TupleExpr>(expressions);
        }), py::arg("values"), "Inicializa una n-upla")
        .def("extract", [](const heza::core::TupleExpr& tuple, int index) {
            return from_expr(tuple.extract(index));
        }, py::arg("index"),
            "Extrae el elemento en la posicion index")
        .def("cardinality", &heza::core::TupleExpr::cardinality,
            "Devuelve el tamaño de la tupla");

// =============================================================== ITERADORES ========================================================================================================================================= //
    py::class_<heza::calculus::SummationExpr, heza::core::Expr, std::shared_ptr<heza::calculus::SummationExpr>>(m, "Summation", "Aplica una funcion a los elementos de un conjunto y los suma")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::core::ExprPtr&, std::string>(), py::arg("dominio"), py::arg("expresion"), py::arg("var_name"), "Inicializa una sumatoria como nodo");

    py::class_<heza::calculus::ProductExpr, heza::core::Expr, std::shared_ptr<heza::calculus::ProductExpr>>(m, "Product", "Aplica una funcion a los elementos de un conjunto y los multiplica")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::core::ExprPtr&, std::string>(), py::arg("dominio"), py::arg("expresion"), py::arg("var_name"), "Inicializa una productoria como nodo");

    // =============================================================== LOGICA CUANTIFICADORES ========================================================================================================================================= //
    py::class_<heza::logic::LogicExpr, heza::core::Expr, std::shared_ptr<heza::logic::LogicExpr>>(m, "LogicExpr", "Expresion Logica")
        .def("andd", &heza::logic::LogicExpr::and_, py::arg("other"))
        .def("orr", &heza::logic::LogicExpr::or_, py::arg("other"))
        .def("nott", &heza::logic::LogicExpr::not_);

    py::class_<heza::logic::ForallExpr, heza::logic::LogicExpr, std::shared_ptr<heza::logic::ForallExpr>>(m, "Forall", "Cuantificador universal")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::logic::LogicExprPtr&, std::string>(), py::arg("dominio"), py::arg("expresion"), py::arg("var_name"), "Inicializa un Forall como nodo");

    py::class_<heza::logic::ExistsExpr, heza::logic::LogicExpr, std::shared_ptr<heza::logic::ExistsExpr>>(m, "Exists", "Cuantificador existencial")
        .def(py::init<const heza::sets::SetExprPtr&, const heza::logic::LogicExprPtr&, std::string>(), py::arg("dominio"), py::arg("expresion"), py::arg("var_name"), "Inicializa un Exists como nodo");
 
    // =============================================================== OPERADORES ========================================================================================================================================= //
    py::class_<heza::algebra::AddExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::algebra::AddExpr>>(m, "AddExpr", "Nodo suma");
    py::class_<heza::algebra::MulExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::algebra::MulExpr>>(m, "MulExpr", "Nodo multiplicacion");
    py::class_<heza::algebra::PowExpr, heza::core::ArithmeticExpr, std::shared_ptr<heza::algebra::PowExpr>>(m, "PowExpr", "Nodo potencia");

    // ============================================================== LOGICA (Bools) =========================================================================================================== //

    py::class_<heza::logic::BoolExpr,heza::logic::LogicExpr, std::shared_ptr<heza::logic::BoolExpr>>(m, "BoolExpr", "Valor Booleano Base `(true | false)`")
        .def(py::init<bool>(), py::arg("value"), "Inicializa un valor booleano base")
        .def("to_bool", &heza::logic::BoolExpr::get_value)
        .def("__bool__", &heza::logic::BoolExpr::get_value);

    py::class_<heza::logic::ABoolExpr, heza::logic::LogicExpr, std::shared_ptr<heza::logic::ABoolExpr>>(m, "ABoolExpr", "Valor logico abstracto")
        .def(py::init<std::string>(), py::arg("name"), "Inicializa un valor logico abstracto");

    py::class_<heza::logic::AndExpr, heza::logic::LogicExpr, std::shared_ptr<heza::logic::AndExpr>>(m, "AndExpr", "Conjuncion booleana")
        .def(py::init<std::vector<heza::logic::LogicExprPtr>>(), py::arg("exprs"), "Inicializa una conjuncion");

    py::class_<heza::logic::OrExpr, heza::logic::LogicExpr, std::shared_ptr<heza::logic::OrExpr>>(m, "OrExpr", "Disyuncion booleana")
        .def(py::init<std::vector<heza::logic::LogicExprPtr>>(), py::arg("exprs"), "Inicializa una disyuncion");

    m.def("make_and", &heza::logic::makeAnd, py::arg("exprs"), "Inicializa una conjuncion");
    m.def("make_or", &heza::logic::makeOr, py::arg("exprs"), "Inicializa una disyuncion");
    m.def("make_not", &heza::logic::makeNot, py::arg("expr"), "Niega una expresion logico");

    
}

    // // ==========================================
    // // CLASE BASE: heza::core::Expr
    // // ==========================================
    // py::class_<heza::core::ArithmeticExpr, heza::core::ArithmeticExprPtr>(m, "Arithmetic", "Clase base abstracta para todas las Expresiones simbólicas del árbol AST. ")
    //     .def("to_string", &heza::core::ArithmeticExpr::to_string, 
    //          "Convierte la Expresión a una cadena de texto sin simplificaciones forzosas de paréntesis.")
    //     .def("print", &heza::core::ArithmeticExpr::prints, 
    //          "Devuelve una representación textual limpia y simplificada de la Expresión.")
    //     .def("derivative", &heza::core::ArithmeticExpr::derivative, py::arg("var"),
    //          "Calcula la derivada analítica de la heza::core::Expresión con respecto a la variable especificada.")
    //     .def("simplify", &heza::core::ArithmeticExpr::simplify, 
    //          "Simplifica la heza::core::Expresión utilizando ordenamiento canónico, agrupación de términos y leyes de exponentes.")
    //     .def("evaluate", &heza::core::ArithmeticExpr::evaluate, py::arg("vars"),
    //          "Evalúa numéricamente la heza::core::Expresión sustituyendo las variables libres por los valores del diccionario proporcionado.")
    //     .def("symbols", &heza::core::ArithmeticExpr::symbols, 
    //          "Retorna un conjunto con los nombres de todas las variables libres contenidas en la heza::core::Expresión.")
    //     .def("number", &heza::core::ArithmeticExpr::number, 
    //          "Convierte el nodo a un valor de tipo float. Lanza un error si la heza::core::Expresión aún contiene variables sin evaluar.")
    //     .def("equals", &heza::core::ArithmeticExpr::is_equal, py::arg("other"),
    //          "Verifica si dos árboles de heza::core::Expresiones son estructural e idénticamente iguales usando comparación canónica.")
    //     .def("__str__", &heza::core::ArithmeticExpr::prints)
    //     .def("__repr__", &heza::core::ArithmeticExpr::prints)
    //     .def("__add__", &heza::core::ArithmeticExpr::add)
    //     .def("__add__", &heza::core::ArithmeticExpr::add_double)
    //     .def("__radd__", &heza::core::ArithmeticExpr::add_double)
    //     .def("__mul__", &heza::core::ArithmeticExpr::mul)
    //     .def("__mul__", &heza::core::ArithmeticExpr::mul_double)
    //     .def("__rmul__", &heza::core::ArithmeticExpr::mul_double)
    //     .def("__sub__", &heza::core::ArithmeticExpr::sub)
    //     .def("__sub__", &heza::core::ArithmeticExpr::sub_double)
    //     .def("__rsub__", &heza::core::ArithmeticExpr::rsub_double)
    //     .def("__truediv__", &heza::core::ArithmeticExpr::div)
    //     .def("__truediv__", &heza::core::ArithmeticExpr::div_double)
    //     .def("__rtruediv__", &heza::core::ArithmeticExpr::rdiv_double)
    //     .def("__pow__", &heza::core::ArithmeticExpr::pow)
    //     .def("__pow__", &heza::core::ArithmeticExpr::pow_double)
    //     .def("__rpow__", &heza::core::ArithmeticExpr::rpow_double);

    // // ==========================================
    // // NODOS HOJA Y PATRONES
    // // ==========================================
    // py::class_<heza::core::Number, heza::core::ArithmeticExpr, heza::core::NumberPtr>(m, "Number", "Nodo hoja que representa una constante numérica real.")
    //     .def(py::init<double>(), py::arg("value"), "Inicializa un número con un valor de tipo double.")
    //     .def("value", &heza::core::Number::value, "Retorna el valor numérico interno.");

    // py::class_<heza::core::Variable, heza::core::ArithmeticExpr, heza::core::VariablePtr>(m, "Variable", "Objeto simbólico que representa una variable matemática (ej. 'x', 'y').")
    //     .def(py::init<const std::string&>(), py::arg("name"), "Inicializa una variable con su respectivo nombre identificador.");

    // py::class_<heza::core::Wildcard, heza::core::ArithmeticExpr, std::shared_ptr<heza::core::Wildcard>>(m, "Wildcard", "Comodín para motores de búsqueda de patrones algebraicos.")
    //     .def(py::init<const std::string&>(), py::arg("name"), "Inicializa un comodín con una etiqueta de captura (ej. 'X').");

    // // ==========================================
    // // MOTOR DE REESCRITURA
    // // ==========================================
    // py::class_<heza::core::RewriteRule, std::shared_ptr<heza::core::RewriteRule>>(m, "RewriteRule", "Encapsula una regla de transformación algebraica basada en un patrón y un reemplazo.")
    //     .def(py::init<const heza::core::ArithmeticExprPtr&, const heza::core::ArithmeticExprPtr&>(), py::arg("pattern"), py::arg("replacement"), 
    //          "Crea una regla de reescritura que transforma un patrón encontrado en una estructura de reemplazo.")
    //     .def("apply", &heza::core::RewriteRule::apply, py::arg("heza::core::Expr"), 
    //          "Intenta aplicar la regla a una heza::core::Expresión objetivo; retorna la heza::core::Expresión transformada o None si no hay coincidencia.");

    // py::class_<heza::core::RewriteEngine, std::shared_ptr<heza::core::RewriteEngine>>(m, "RewriteEngine", "Motor inteligente encargado de aplicar un conjunto de reglas de reescritura de forma iterativa.")
    //     .def(py::init<std::vector<heza::core::RewriteRule>&>(), py::arg("rules"), 
    //          "Inicializa el motor con una lista de reglas de reescritura.")
    //     .def("add_rule", &heza::core::RewriteEngine::add_rule, py::arg("rule"), 
    //          "Agrega dinámicamente una nueva regla de reescritura al motor.")
    //     .def("simplify", &heza::core::RewriteEngine::simplify, py::arg("heza::core::Expr"), 
    //          "Ejecuta el bucle de punto fijo combinando simplificación canónica nativa y reglas del motor hasta estabilizar la heza::core::Expresión.");

    // // ==========================================
    // // FUNCIONES GLOBALES
    // // ==========================================
    // m.def("match_pattern", [](const heza::core::ArithmeticExprPtr& target, const heza::core::ArithmeticExprPtr& pattern) {
    //     heza::core::Substitution env;
    //     if (pattern->match(heza::core::expr_to_arithmetic(target->simplify()), env)){
    //         return env;
    //     }
    //     return heza::core::Substitution{};
    // }, py::arg("target"), py::arg("pattern"),
    //    R"pbdoc(
    //        Compara una heza::core::Expresión objetivo con un patrón que contiene comodines.
           
    //        Args:
    //            target: La heza::core::Expresión real del AST a evaluar.
    //            pattern: El patrón estructural con comodines (Wildcards).
               
    //        Returns:
    //            Un diccionario (Substitution) con las asignaciones clave-valor si hay coincidencia, 
    //            o un diccionario vacío si falla.
    //    )pbdoc");

    // m.def("factorize", &heza::core::factorize, py::arg("heza::core::Expr"), 
    // "Aplica el motor de reescritura con reglas de factorizacion algebraica a una heza::core::Expresion.");

    // m.def("expand", &heza::core::expand, py::arg("heza::core::Expr"), 
    // "Aplica el motor de reescritura con reglas de expansion algebraica a una heza::core::Expresion.");

    // // ==========================================
    // // FUNCIONES TRIGONOMÉTRICAS Y UNARIAS
    // // ==========================================
    // #define BIND_UNARY_NODE(ClassPython, ClassCpp) \
    //     py::class_<ClassCpp, heza::core::ArithmeticExpr, std::shared_ptr<ClassCpp>>(m, #ClassPython, "Nodo unario correspondiente a la función " #ClassPython ".") \
    //         .def(py::init<const heza::core::ArithmeticExprPtr&>(), py::arg("arg"), "Inicializa la función con un argumento interno.")

    // BIND_UNARY_NODE(Sin, heza::core::Sin);
    // BIND_UNARY_NODE(Cos, heza::core::Cos);
    // BIND_UNARY_NODE(Tan, heza::core::Tan);
    // BIND_UNARY_NODE(Sec, heza::core::Sec);
    // BIND_UNARY_NODE(Csc, heza::core::Csc);
    // BIND_UNARY_NODE(Cot, heza::core::Cot);
    // BIND_UNARY_NODE(Arcsin, heza::core::Arcsin);
    // BIND_UNARY_NODE(Arccos, heza::core::Arccos);
    // BIND_UNARY_NODE(Arctan, heza::core::Arctan);
    // BIND_UNARY_NODE(Arcsec, heza::core::Arcsec);
    // BIND_UNARY_NODE(Arccsc, heza::core::Arccsc);
    // BIND_UNARY_NODE(Arccot, heza::core::Arccot);
    
    // BIND_UNARY_NODE(Sinh, heza::core::Sinh);
    // BIND_UNARY_NODE(Cosh, heza::core::Cosh);
    // BIND_UNARY_NODE(Tanh, heza::core::Tanh);
    // BIND_UNARY_NODE(Sech, heza::core::Sech);
    // BIND_UNARY_NODE(Csch, heza::core::Csch);
    // BIND_UNARY_NODE(Coth, heza::core::Coth);
    // BIND_UNARY_NODE(Arcsinh, heza::core::Arcsinh);
    // BIND_UNARY_NODE(Arccosh, heza::core::Arccosh);
    // BIND_UNARY_NODE(Arctanh, heza::core::Arctanh);
    // BIND_UNARY_NODE(Arcsech, heza::core::Arcsech);
    // BIND_UNARY_NODE(Arccsch, heza::core::Arccsch);
    // BIND_UNARY_NODE(Arccoth, heza::core::Arccoth);

    // BIND_UNARY_NODE(Exp, heza::core::Exp);
    // BIND_UNARY_NODE(Log, heza::core::Log);
    // BIND_UNARY_NODE(Abs, heza::core::Abs);
    // BIND_UNARY_NODE(Sign, heza::core::Sign);
    // BIND_UNARY_NODE(Sqrt, heza::core::Sqrt);

    // // ==========================================
    // // NODOS BINARIOS ESPECIALES
    // // ==========================================
    // py::class_<heza::core::Root, heza::core::ArithmeticExpr, std::shared_ptr<heza::core::Root>>(m, "Root", "Representa una raíz de índice arbitrario (ej. raíz n-ésima).")
    //     .def(py::init<const heza::core::ArithmeticExprPtr&, const heza::core::ArithmeticExprPtr&>(), py::arg("index"), py::arg("arg"), 
    //         "Inicializa la raíz con su índice y el radicando.");

    // py::class_<heza::core::LogBase, heza::core::ArithmeticExpr, std::shared_ptr<heza::core::LogBase>>(m, "LogBase", "Representa un logaritmo con base arbitraria.")
    //     .def(py::init<const heza::core::ArithmeticExprPtr&, const heza::core::ArithmeticExprPtr&>(), py::arg("base"), py::arg("arg"), 
    //         "Inicializa el logaritmo con su base y su argumento.");

    // ==========================================
    // UTILIDADES Y CONSTANTES GLOBALES
    // ==========================================
    // m.def("make_number", &heza::core::make_number, py::arg("value"), "Crea y retorna un nodo constante numérico.");
    // m.def("make_symbol", &heza::core::make_variable, py::arg("name"), "Crea y retorna un nodo de variable simbólica.");
    
    // m.attr("pi") = heza::core::make_pi();
    // m.attr("e") = heza::core::make_e();
    // m.attr("inf") = heza::core::make_inf();
    // m.attr("i") = heza::core::make_i();

/*
Lista completa de Clases en C++

heza::core::Expr:
    heza::core::ExprPtr eval
    heza::core::ExprPtr diff
    heza::core::ExprPtr integrate
    heza::core::ExprPtr simplify
    heza::core::ExprPtr subs
    bool is_equal
    int compare
    hash
    to_str
    to_latex
    heza::core::ExprPtr clone
    bool is_atomic
    void accept

Visitor:
    visit(Integer)
    visit(Symbol)
    ...

Number - heza::core::Expr:
    Integer
    Rational
    Real
    Complex

Constant - Number

Symbol - heza::core::Expr
Boolean - heza::core::Expr
String - heza::core::Expr

N-Arias:
Add
Mul

Binarias
Pow
Log

Unarias
Exponential

Trigonometricas

Derivative
Integral
Limit
Sum
Product

Predicate:
    Equal
    NotEqual
    Less
    LessEqual
    Greater
    GreaterEqual
    Solve 

LogicalConnective
And
Or
Xor
Not

Quatifier
Forall
Exists

Set
FiniteSet
Interval
ConditionSet
ImageSet

Tuple
List

Vector
Matrix

InductionProof
    Predicate
    Symbol
    base_case
    step_condition

Assumptions

*/