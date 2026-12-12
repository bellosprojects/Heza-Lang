#include <heza/linalg/linalg.hpp>
#include <heza/core/core.hpp>
#include <heza/atomic/atomic.hpp>
#include <heza/core/extract.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <Eigen/Dense>
#include <Eigen/Sparse>
#include <Eigen/IterativeLinearSolvers>

#include <stdexcept>
#include <string>
#include <vector>
#include <math.h>

namespace py = pybind11;

namespace {

Eigen::MatrixXd tuple_to_matrix(const heza::core::TupleExpr& A) {
    const int n = static_cast<int>(A.cardinality()->to_double());
    if (n == 0) throw std::invalid_argument("matriz vacia");

    Eigen::MatrixXd M;
    int m = -1;
    for (int i = 0; i < n; ++i) {
        auto row = std::dynamic_pointer_cast<const heza::core::TupleExpr>(A.extract(i));
        if (!row) throw std::invalid_argument("cada fila debe ser tupla");

        const int cols = static_cast<int>(row->cardinality()->to_double());
        if (m < 0) { m = cols; M.resize(n, m); }
        else if (cols != m) throw std::invalid_argument("filas de distinto tamano");

        for (int j = 0; j < m; ++j) {
            auto cell = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(row->extract(j));
            if (!cell) throw std::invalid_argument("celda no aritmetica");
            M(i, j) = cell->to_double();
        }
    }
    return M;
}

Eigen::VectorXd tuple_to_vector(const heza::core::TupleExpr& b) {
    const int n = static_cast<int>(b.cardinality()->to_double());
    Eigen::VectorXd v(n);
    for (int i = 0; i < n; ++i) {
        auto cell = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(b.extract(i));
        if (!cell) throw std::invalid_argument("vector no aritmetico");
        v(i) = cell->to_double();
    }
    return v;
}

std::string pick_method(const Eigen::MatrixXd& A, const std::string& requested) {
    if (requested != "auto") return requested;

    const double scale = A.cwiseAbs().maxCoeff();
    if ((A - A.transpose()).cwiseAbs().maxCoeff() < 1e-9 * scale) {
        Eigen::LLT<Eigen::MatrixXd> llt(A);
        if (llt.info() == Eigen::Success) return "cholesky";
        return "ldlt";
    }
    return "lu";
}

Eigen::VectorXd solve_impl(
    const Eigen::MatrixXd& A, const Eigen::VectorXd& b, const std::string& method)
{
    const std::string m = pick_method(A, method);

    if (m == "lu") {
        return Eigen::PartialPivLU<Eigen::MatrixXd>(A).solve(b);
    }
    if (m == "cholesky") {
        Eigen::LLT<Eigen::MatrixXd> llt(A);
        if (llt.info() != Eigen::Success)
            throw std::runtime_error("Cholesky fallo: matriz no SPD");
        return llt.solve(b);
    }
    if (m == "ldlt") {
        return Eigen::LDLT<Eigen::MatrixXd>(A).solve(b);
    }
    if (m == "cg") {
        Eigen::ConjugateGradient<Eigen::MatrixXd> cg(A);
        cg.setTolerance(1e-10);
        cg.setMaxIterations(10 * A.rows());
        Eigen::VectorXd x = cg.solve(b);
        if (cg.info() != Eigen::Success)
            throw std::runtime_error("CG no convergio");
        return x;
    }
    if (m == "bicgstab") {
        Eigen::BiCGSTAB<Eigen::MatrixXd> s(A);
        s.setTolerance(1e-10);
        s.setMaxIterations(10 * A.rows());
        Eigen::VectorXd x = s.solve(b);
        if (s.info() != Eigen::Success)
            throw std::runtime_error("BiCGSTAB no convergio");
        return x;
    }
    if (m == "lsqr") {
        Eigen::LeastSquaresConjugateGradient<Eigen::MatrixXd> lscg(A);
        lscg.setTolerance(1e-10);
        lscg.setMaxIterations(10 * A.cols());
        return lscg.solve(b);
    }
    throw std::invalid_argument("metodo desconocido: " + m);
}

heza::core::TupleExprPtr solve_linear(
    const heza::core::TupleExpr& A,
    const heza::core::TupleExpr& b,
    const std::string& method)
{
    auto A_eig = tuple_to_matrix(A);
    auto b_eig = tuple_to_vector(b);
    if (A_eig.rows() != b_eig.size())
        throw std::invalid_argument("dimensiones incompatibles");

    auto x = solve_impl(A_eig, b_eig, method);

    std::vector<heza::core::ExprPtr> out(x.size());
    for (int i = 0; i < x.size(); ++i)
        out[i] = std::make_shared<heza::atomic::NumberExpr>(x(i));
    return std::make_shared<heza::core::TupleExpr>(out);
}

heza::core::TupleExprPtr transpose_impl(const heza::core::TupleExpr& A) {
    auto M = tuple_to_matrix(A);
    Eigen::MatrixXd T = M.transpose();
    std::vector<heza::core::ExprPtr> rows(T.rows());
    for (int i = 0; i < T.rows(); ++i) {
        std::vector<heza::core::ExprPtr> cols(T.cols());
        for (int j = 0; j < T.cols(); ++j)
            cols[j] = std::make_shared<heza::atomic::NumberExpr>(T(i, j));
        rows[i] = std::make_shared<heza::core::TupleExpr>(cols);
    }
    return std::make_shared<heza::core::TupleExpr>(rows);
}

heza::core::TupleExprPtr solve_flow_impl(
    py::handle origins_h,
    py::handle targets_h,
    py::handle b_h,
    int n_nodes,
    const std::string& method)
{
    auto origins = heza::extract::ints(origins_h);
    auto targets = heza::extract::ints(targets_h);
    auto b       = heza::extract::doubles(b_h);

    const int m = static_cast<int>(origins.size());
    if (static_cast<int>(targets.size()) != m)
        throw std::invalid_argument("solve_flow: origins y targets deben coincidir");
    if (static_cast<int>(b.size()) != n_nodes)
        throw std::invalid_argument("solve_flow: b debe tener n_nodes elementos");

    std::vector<Eigen::Triplet<double>> triplets;
    triplets.reserve(2 * m);

    for (int k = 0; k < m; ++k) {
        const int u = origins[k], v = targets[k];
        if (u < 0 || v < 0 || u >= n_nodes || v >= n_nodes)
            throw std::invalid_argument("solve_flow: nodo fuera de rango");
        triplets.emplace_back(v, k,  1.0);
        triplets.emplace_back(u, k, -1.0);
    }

    Eigen::SparseMatrix<double> A(n_nodes, m);
    A.setFromTriplets(triplets.begin(), triplets.end());

    Eigen::VectorXd b_eig(n_nodes);
    for (int i = 0; i < n_nodes; ++i) b_eig(i) = b[i];

    Eigen::VectorXd x;
    if (method == "lsqr") {
        // Método actual (baseline para comparar)
        Eigen::LeastSquaresConjugateGradient<Eigen::SparseMatrix<double>> lscg(A);
        lscg.setTolerance(1e-10);
        lscg.setMaxIterations(10000);
        x = lscg.solve(b_eig);
        if (lscg.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: LSQR no convergio");
    }
    else if (method == "laplacian") {
        // Opción A: resolver L y = b, luego x = A^T y
        Eigen::SparseMatrix<double> L = A * A.transpose();
        // Regularización mínima para que CG funcione (SPD singular)
        L.diagonal().array() += 1e-10;

        Eigen::ConjugateGradient<Eigen::SparseMatrix<double>,
                                Eigen::Lower | Eigen::Upper> cg;
        cg.setTolerance(1e-10);
        cg.setMaxIterations(20000);
        cg.compute(L);
        if (cg.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: factorizacion Laplaciano fallo");

        Eigen::VectorXd y = cg.solve(b_eig);
        if (cg.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: CG-Laplaciano no convergio");

        x = A.transpose() * y;
    }
    else if (method == "bicgstab") {
        // Opción B: BiCGSTAB + ILU(0) sobre A^T A
        Eigen::SparseMatrix<double> AtA = A.transpose() * A;
        AtA.diagonal().array() += 1e-10;
        Eigen::VectorXd Atb = A.transpose() * b_eig;

        Eigen::BiCGSTAB<Eigen::SparseMatrix<double>,
                        Eigen::IncompleteLUT<double>> solver;
        solver.setTolerance(1e-8);
        solver.setMaxIterations(2000);
        solver.compute(AtA);
        if (solver.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: ILU factorization fallo");

        x = solver.solve(Atb);
        if (solver.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: BiCGSTAB-ILU no convergio");
    }
    else if (method == "cg") {
        // Actual (CG sobre A^T A sin precondicionador)
        Eigen::SparseMatrix<double> AtA = A.transpose() * A;
        Eigen::VectorXd Atb = A.transpose() * b_eig;
        Eigen::ConjugateGradient<Eigen::SparseMatrix<double>> cg(AtA);
        cg.setTolerance(1e-10);
        cg.setMaxIterations(10000);
        x = cg.solve(Atb);
        if (cg.info() != Eigen::Success)
            throw std::runtime_error("solve_flow: CG no convergio");
    }
    else {
        throw std::invalid_argument("solve_flow: metodo desconocido: " + method);
    }

    std::vector<heza::core::ExprPtr> out(m);
    for (int i = 0; i < m; ++i)
        out[i] = std::make_shared<heza::atomic::NumberExpr>(x(i));
    return std::make_shared<heza::core::TupleExpr>(out);
}

std::vector<double> solve_sor_cpp(
    const std::vector<std::vector<int>>& neighbors,
    const std::vector<double>& b,
    double omega, int max_iter, double tol)
{
    const int n = static_cast<int>(b.size());
    std::vector<double> y(n, 0.0);

    for (int iter = 0; iter < max_iter; ++iter) {
        double diff = 0.0;
        for (int i = 1; i < n; ++i) {
            if (neighbors[i].empty()) continue;
            double sum = 0.0;
            for (int v : neighbors[i]) sum += y[v];
            const double nuevo = (b[i] + sum) / (double)neighbors[i].size();
            const double old = y[i];
            y[i] = old + omega * (nuevo - old);
            const double delta = std::abs(y[i] - old);
            if (delta > diff) diff = delta;
        }
        if (diff < tol) break;
    }
    return y;
}

}  // namespace

void bind_linalg(py::module_& m) {

    m.def("solve_linear", &solve_linear,
          py::arg("A"), py::arg("b"), py::arg("method") = "auto",
          R"pbdoc(
              Resuelve Ax = b en C++ puro (Eigen).

              Metodos: "auto" (default), "lu", "cholesky", "ldlt | lsqr",
                       "cg", "bicgstab", "lsqr".
          )pbdoc");

    m.def("transpose", &transpose_impl, py::arg("A"));

    m.def("solve_flow", &solve_flow_impl,
      py::arg("origins"), py::arg("targets"), py::arg("b"),
      py::arg("n_nodes"), py::arg("method") = "lsqr",
      R"pbdoc(
          Construye la matriz de incidencia dispersa A desde las aristas
          y resuelve min ||Ax - b||^2.

          Parameters
          ----------
          origins, targets : TupleExpr
              Nodos origen y destino de cada arista (mismas dimensiones).
          b : TupleExpr
              Vector de fuentes/sumideros (n_nodes elementos).
          n_nodes : int
              Numero de nodos de la red.
          method : str
              "lsqr" (default, mas rapido) o "cg" (sobre A^T A).
      )pbdoc");

    m.def("solve_sor", &solve_sor_cpp,
      py::arg("neighbors"), py::arg("b"),
      py::arg("omega"), py::arg("max_iter"), py::arg("tol"),
      R"pbdoc(
          Resuelve el Laplaciano con Gauss-Seidel SOR.

          Parameters
          ----------
          neighbors : list[list[int]]
              Vecinos de cada nodo.
          b : list[float]
              Vector de fuentes/sumideros.
          omega : float
              Factor de sobrerrelajación (1 < omega < 2).
          max_iter : int
              Máximo de iteraciones.
          tol : float
              Tolerancia para convergencia.

          Returns
          -------
          list[float]
              Vector de potenciales y.
      )pbdoc");
}