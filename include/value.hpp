#pragma once

#include <string>
#include <variant>

// The default alternative represents the language's null value.
using Value = std::variant<std::monostate, double, std::string, bool>;
