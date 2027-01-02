#pragma once

#include "ast.hpp"

#include <stdexcept>
#include <vector>

class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class IncompleteInput : public ParseError {
public:
    using ParseError::ParseError;
};

// Parse one expression followed by the lexer's End token.
ast::ExprPtr parseExpression(const std::vector<Token>& tokens);
ast::Program parseProgram(const std::vector<Token>& tokens);
