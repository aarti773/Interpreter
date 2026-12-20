#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <iostream>

namespace {
Value run(const std::string& source) {
    return evaluate(*parseExpression(tokenize(source)));
}

void expect(const std::string& source, const Value& expected) {
    if (run(source) != expected) throw std::runtime_error("Wrong value: " + source);
}

void expectError(const std::string& source, const std::string& expected) {
    try {
        run(source);
    } catch (const RuntimeError& error) {
        if (error.what() == expected) return;
        throw;
    }
    throw std::runtime_error("Expected runtime error: " + source);
}
} // namespace

int main() try {
    expect("2 + 3 * 4", 14.0);
    expect("-(2 + 3) / 2", -2.5);
    expect("9 - 4 - 1", 4.0);
    expect("5.5 % 2", 1.5);
    expect("1 < 2 && 2 <= 2 && 4 > 3 && 5 >= 5", true);
    expect("3 < 2 || 4 >= 5", false);
    expect("null", std::monostate{});
    expect("null == null && null != false && true != 1", true);
    expect(R"("a" + "b" == "ab")", true);
    expect(R"("a\n\r\t\"\\")", std::string("a\n\r\t\"\\"));
    expect(R"(!null && !false && 0 && "")", true);
    expect("false && (1 / 0)", false);
    expect("true || missing", true);
    expectError("true &&\n 1 / -0", "Line 2, column 4: Division by zero");
    expectError("false || 3 % 0", "Line 1, column 12: Remainder by zero");
    expectError("1 + \"2\"", "Line 1, column 3: Expected two numbers or two strings for '+'");
    expectError("-true", "Line 1, column 1: Expected numeric operand for '-'");
    expectError("null < 1", "Line 1, column 6: Expected numeric operand for '<'");
    expectError("missing", "Line 1, column 1: Undefined variable 'missing'");
    expectError(std::string(400, '9'), "Line 1, column 1: Invalid or out-of-range number");
    expectError(std::string(308, '9') + "*2", "Line 1, column 309: Numeric overflow");
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
