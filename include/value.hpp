#pragma once

#include <memory>
#include <string>
#include <variant>

namespace ast { struct Function; }
using FunctionPtr = std::shared_ptr<const ast::Function>;

// The default alternative represents the language's null value.
using Value = std::variant<std::monostate, double, std::string, bool, FunctionPtr>;
