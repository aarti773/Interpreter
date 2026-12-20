#pragma once

#include "ast.hpp"
#include "environment.hpp"

#include <ostream>
#include <stdexcept>

class RuntimeError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

Value evaluate(const ast::Expr& expression);
Value evaluate(const ast::Expr& expression, Environment& env);
void execute(const ast::Program& program, Environment& env, std::ostream& output);
