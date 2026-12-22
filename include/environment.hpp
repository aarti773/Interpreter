#pragma once

#include "token.hpp"
#include "value.hpp"

#include <unordered_map>

class Environment {
public:
    explicit Environment(Environment* enclosing = nullptr) : parent(enclosing) {}

    void declare(const Token& name, Value value);
    Value& lookup(const Token& name);

private:
    Environment* parent; // Borrowed from the enclosing block, which outlives this one.
    std::unordered_map<std::string, Value> variables;
};
