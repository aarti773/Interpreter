#pragma once

#include <memory>
#include <string>
#include <variant>

struct Closure;
using FunctionPtr = std::shared_ptr<Closure>;

// The default alternative represents the language's null value.
using Value = std::variant<std::monostate, double, std::string, bool, FunctionPtr>;
