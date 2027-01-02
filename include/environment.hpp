#pragma once

#include "token.hpp"
#include "value.hpp"

#include <unordered_map>
#include <vector>

namespace ast { struct Function; }
using Bindings = std::unordered_map<std::string, std::shared_ptr<Value>>;

struct Closure {
    std::shared_ptr<const ast::Function> declaration;
    Bindings captured;
};

class Environment {
public:
    Environment();
    explicit Environment(Environment* enclosing) : parent(enclosing) {}
    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;
    ~Environment();

    void checkDeclaration(const Token& name) const;
    void declare(const Token& name, Value value);
    void defineFunction(std::shared_ptr<const ast::Function> declaration);
    void importCaptures(const FunctionPtr& fn);
    Value& lookup(const Token& name);

private:
    Environment* parent; // Borrowed from the enclosing block, which outlives this one.
    Bindings variables;
    std::vector<std::weak_ptr<Closure>> closures;
};
