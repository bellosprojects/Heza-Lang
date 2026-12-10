#pragma once

#include <pybind11/pybind11.h>
#include <vector>
#include <string>

namespace heza::bytecode {

enum OpCode {
    OP_PUSH,
    OP_LOAD,
    OP_LOAD_TUPLE,
    OP_POP,
    OP_DUP,

    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_POW, OP_MOD
    , OP_NEG, OP_ABS

    , OP_LT, OP_LE, OP_GT, OP_GE, OP_EQ, OP_NE

    , OP_NOT, OP_AND, OP_OR

    , OP_HALT
};


struct Instr {
    int op;
    double val;
    int arg;
};

double run_scalar(const std::vector<Instr>& code, const std::vector<double>& vars, const std::vector<double>& tuple_components);

std::vector<double> run_tuple(const std::vector<Instr>& code, const std::vector<double>& vars, const std::vector<double>& tuple_components, int tuple_size);

pybind11::object run_comprehension(
    const std::vector<double>& values,
    int component_count,
    const std::vector<Instr>& body_code,
    const std::vector<Instr>& filter_code,
    int tuple_size,
    bool dedupe,
    bool return_numeric
);

void bind_bytecode(pybind11::module_& m);

}