#include "plot_common.hpp"

#include <heza/atomic/atomic.hpp>
#include <heza/utils/utf.hpp>

#include <limits>
#include <stdexcept>

namespace heza::plotting {

std::vector<double> evaluate_series(
    const heza::core::ArithmeticExprPtr& expr,
    const std::string& var_name,
    const std::string& dep_var_name,
    double lim_i, double lim_s, size_t n)
{
    std::vector<double> ys;
    ys.reserve(n);

    const double nan  = std::numeric_limits<double>::quiet_NaN();
    const double step = (lim_s - lim_i) / static_cast<double>(n - 1);

    std::shared_ptr<heza::atomic::VariableExpr> dep_var;
    std::shared_ptr<heza::atomic::NumberExpr>   one;
    if (!dep_var_name.empty()) {
        dep_var = std::make_shared<heza::atomic::VariableExpr>(
            heza::utils::utf8_to_u32(dep_var_name));
        one = std::make_shared<heza::atomic::NumberExpr>(1.0);
    }

    for (size_t k = 0; k < n; ++k) {
        const double x = lim_i + k * step;
        heza::core::Substitution sub;
        sub[var_name] = std::make_shared<heza::atomic::NumberExpr>(x);
        if (dep_var) sub[dep_var_name] = one;

        try {
            auto result = expr->subs(sub);
            auto arith  = std::dynamic_pointer_cast<const heza::core::ArithmeticExpr>(result);
            ys.push_back(arith ? arith->to_double() : nan);
        } catch (...) {
            ys.push_back(nan);
        }
    }
    return ys;
}

}  // namespace heza::plotting