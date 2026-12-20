#include "evaluator.hpp"

#include <charconv>
#include <cmath>

namespace {
using T = TokenType;

[[noreturn]] void error(const Token& token, const std::string& message) {
    throw RuntimeError("Line " + std::to_string(token.line) + ", column " +
                       std::to_string(token.column) + ": " + message);
}

std::string decodeString(const Token& token) {
    const auto& text = token.lexeme;
    std::string result;
    for (std::size_t i = 1; i + 1 < text.size(); ++i) {
        if (text[i] != '\\') {
            result += text[i];
            continue;
        }
        switch (text[++i]) {
            case 'n': result += '\n'; break;
            case 'r': result += '\r'; break;
            case 't': result += '\t'; break;
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            default: error(token, "Invalid string escape");
        }
    }
    return result;
}

Value literal(const Token& token) {
    switch (token.type) {
        case T::Null: return std::monostate{};
        case T::True: return true;
        case T::False: return false;
        case T::String: return decodeString(token);
        case T::Number: {
            double value;
            const auto& text = token.lexeme;
            const auto end = text.data() + text.size();
            const auto parsed = std::from_chars(text.data(), end, value);
            if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value)) {
                error(token, "Invalid or out-of-range number");
            }
            return value;
        }
        default: error(token, "Invalid literal");
    }
}

bool truthy(const Value& value) {
    if (auto boolean = std::get_if<bool>(&value)) return *boolean;
    return !std::holds_alternative<std::monostate>(value);
}

double number(const Value& value, const Token& op) {
    if (auto n = std::get_if<double>(&value)) return *n;
    error(op, "Expected numeric operand for '" + op.lexeme + "'");
}

Value binary(const ast::Binary& expr) {
    const auto& op = expr.op;
    const Value left = evaluate(*expr.left);
    // Keep right-hand evaluation inside the short-circuit operators.
    if (op.type == T::And) return truthy(left) && truthy(evaluate(*expr.right));
    if (op.type == T::Or) return truthy(left) || truthy(evaluate(*expr.right));

    const Value right = evaluate(*expr.right);
    if (op.type == T::Equal) return left == right;
    if (op.type == T::NotEqual) return left != right;
    if (op.type == T::Plus) {
        auto a = std::get_if<std::string>(&left);
        auto b = std::get_if<std::string>(&right);
        if (a && b) return *a + *b;
        if (a || b) error(op, "Expected two numbers or two strings for '+'");
    }

    const double a = number(left, op);
    const double b = number(right, op);
    double result;
    switch (op.type) {
        case T::Less: return a < b;
        case T::LessEqual: return a <= b;
        case T::Greater: return a > b;
        case T::GreaterEqual: return a >= b;
        case T::Plus: result = a + b; break;
        case T::Minus: result = a - b; break;
        case T::Star: result = a * b; break;
        case T::Slash:
            if (b == 0) error(op, "Division by zero");
            result = a / b;
            break;
        case T::Percent:
            if (b == 0) error(op, "Remainder by zero");
            result = std::fmod(a, b);
            break;
        default: error(op, "Invalid binary operator");
    }
    if (!std::isfinite(result)) error(op, "Numeric overflow");
    return result;
}
} // namespace

Value evaluate(const ast::Expr& expression) {
    const auto& node = expression.node;
    if (auto value = std::get_if<ast::Literal>(&node)) return literal(value->value);
    if (auto expr = std::get_if<ast::Binary>(&node)) return binary(*expr);
    if (auto expr = std::get_if<ast::Unary>(&node)) {
        const Value operand = evaluate(*expr->operand);
        if (expr->op.type == T::Not) return !truthy(operand);
        if (expr->op.type == T::Minus) return -number(operand, expr->op);
        error(expr->op, "Invalid unary operator");
    }
    if (auto variable = std::get_if<ast::Variable>(&node)) {
        error(variable->name, "Undefined variable '" + variable->name.lexeme + "'");
    }
    error(std::get<ast::Assign>(node).name, "Assignment is not supported yet");
}
