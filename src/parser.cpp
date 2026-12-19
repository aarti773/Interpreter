#include "parser.hpp"

namespace {
using T = TokenType;

int precedence(T type) {
    switch (type) {
        case T::Or: return 1;
        case T::And: return 2;
        case T::Equal:
        case T::NotEqual: return 3;
        case T::Less:
        case T::LessEqual:
        case T::Greater:
        case T::GreaterEqual: return 4;
        case T::Plus:
        case T::Minus: return 5;
        case T::Star:
        case T::Slash:
        case T::Percent: return 6;
        default: return 0;
    }
}

class Parser {
public:
    explicit Parser(const std::vector<Token>& input) : tokens(input) {}

    ast::ExprPtr parse() {
        if (tokens.empty() || tokens.back().type != T::End) {
            throw ParseError("Missing end token");
        }
        auto result = binary(1);
        if (current != tokens.size() - 1) {
            error("Unexpected token after expression");
        }
        return result;
    }

private:
    const std::vector<Token>& tokens;
    std::size_t current = 0;

    const Token& peek() const { return tokens[current]; }

    [[noreturn]] void error(const std::string& message) const {
        throw ParseError("Line " + std::to_string(peek().line) + ", column " +
                         std::to_string(peek().column) + ": " + message);
    }

    ast::ExprPtr binary(int minimum) {
        auto left = unary();
        while (precedence(peek().type) >= minimum) {
            const auto& op = tokens[current++];
            // Only tighter operators belong on the right. Equal ones group left.
            auto right = binary(precedence(op.type) + 1);
            left = std::make_unique<ast::Expr>(
                ast::Binary{std::move(left), op, std::move(right)});
        }
        return left;
    }

    ast::ExprPtr unary() {
        if (peek().type == T::Minus || peek().type == T::Not) {
            const auto& op = tokens[current++];
            return std::make_unique<ast::Expr>(ast::Unary{op, unary()});
        }
        return primary();
    }

    ast::ExprPtr primary() {
        switch (peek().type) {
            case T::Number:
            case T::String:
            case T::True:
            case T::False:
            case T::Null:
                return std::make_unique<ast::Expr>(ast::Literal{tokens[current++]});
            case T::Identifier:
                return std::make_unique<ast::Expr>(ast::Variable{tokens[current++]});
            case T::LeftParen: {
                ++current;
                auto inner = binary(1);
                if (peek().type != T::RightParen) {
                    error("Expected ')' after expression");
                }
                ++current;
                return inner;
            }
            default: error("Expected expression");
        }
    }
};
} // namespace

ast::ExprPtr parseExpression(const std::vector<Token>& tokens) {
    return Parser(tokens).parse();
}
