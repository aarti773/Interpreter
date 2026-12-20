#pragma once

#include "ast.hpp"
#include "value.hpp"

#include <stdexcept>

class RuntimeError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

Value evaluate(const ast::Expr& expression);
