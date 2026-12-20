#pragma once

#include "token.hpp"
#include "value.hpp"

#include <unordered_map>

class Environment {
public:
    void declare(const Token& name, Value value);
    Value& lookup(const Token& name);

private:
    std::unordered_map<std::string, Value> variables;
};
