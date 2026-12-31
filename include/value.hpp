#pragma once

#include <memory>
#include <string>
#include <variant>
#include <vector>

struct Closure;
using FunctionPtr = std::shared_ptr<Closure>;

struct Array;
using ArrayPtr = std::shared_ptr<Array>;
enum class Builtin { Input, Len, Abs, Str };

// The default alternative represents the language's null value.
using Value = std::variant<std::monostate, double, std::string, bool, FunctionPtr, ArrayPtr, Builtin>;

struct Array {
    std::vector<Value> elements;
};
