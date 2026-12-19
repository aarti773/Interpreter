#include "lexer.hpp"
#include "parser.hpp"

#include <iostream>

namespace {
std::string shape(const ast::Expr& expr) {
    if (auto literal = std::get_if<ast::Literal>(&expr.node)) {
        return literal->value.lexeme;
    }
    if (auto variable = std::get_if<ast::Variable>(&expr.node)) {
        return variable->name.lexeme;
    }
    if (auto unary = std::get_if<ast::Unary>(&expr.node)) {
        return "(" + unary->op.lexeme + " " + shape(*unary->operand) + ")";
    }
    const auto& op = std::get<ast::Binary>(expr.node);
    return "(" + op.op.lexeme + " " + shape(*op.left) + " " + shape(*op.right) + ")";
}

void expectTree(const std::string& source, const std::string& expected) {
    auto tree = parseExpression(tokenize(source));
    const auto actual = shape(*tree);
    if (actual != expected) {
        throw std::runtime_error(source + ": expected " + expected + ", got " + actual);
    }
}

void expectError(const std::string& source, const std::string& expected) {
    try {
        parseExpression(tokenize(source));
    } catch (const ParseError& error) {
        if (error.what() == expected) return;
        throw;
    }
    throw std::runtime_error("Unexpectedly accepted: " + source);
}
} // namespace

int main() try {
    expectTree("2 + 3 * 4", "(+ 2 (* 3 4))");
    expectTree("(2 + 3) * 4", "(* (+ 2 3) 4)");
    expectTree("10-3-2", "(- (- 10 3) 2)");
    expectTree("20/5%3", "(% (/ 20 5) 3)");
    expectTree("!!false || -x * 2 + 1 <= 4 == true && y != null",
               "(|| (! (! false)) (&& (== (<= (+ (* (- x) 2) 1) 4) true) (!= y null)))");
    expectTree("a < b || c > d && e >= f", "(|| (< a b) (&& (> c d) (>= e f)))");
    expectTree("-(1 + (-2))", "(- (+ 1 (- 2)))");
    expectTree("\"hi\" + // comment\n name", "(+ \"hi\" name)");
    expectError("", "Line 1, column 1: Expected expression");
    expectError("()", "Line 1, column 2: Expected expression");
    expectError("1 +", "Line 1, column 4: Expected expression");
    expectError("1 +\n * 3", "Line 2, column 2: Expected expression");
    expectError("(1+2", "Line 1, column 5: Expected ')' after expression");
    expectError("1 2", "Line 1, column 3: Unexpected token after expression");
    expectError("1)", "Line 1, column 2: Unexpected token after expression");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
