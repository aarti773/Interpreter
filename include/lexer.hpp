#pragma once

#include "token.hpp"

#include <stdexcept>
#include <string_view>
#include <vector>

class LexerError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Tokens own their text and remain valid after the source is destroyed.
std::vector<Token> tokenize(std::string_view source);
