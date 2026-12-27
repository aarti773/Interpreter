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
    explicit Parser(const std::vector<Token>& input) : tokens(input) {
        if (tokens.empty() || tokens.back().type != T::End) {
            throw ParseError("Missing end token");
        }
    }

    ast::Program program() {
        ast::Program statements;
        while (current < tokens.size() - 1) {
            statements.push_back(statement());
        }
        return statements;
    }

    ast::ExprPtr parse() {
        auto result = assignment();
        if (current != tokens.size() - 1) {
            error("Unexpected token after expression");
        }
        return result;
    }

private:
    const std::vector<Token>& tokens;
    std::size_t current = 0;
    std::size_t loopDepth = 0;

    const Token& peek() const { return tokens[current]; }

    [[noreturn]] void error(const std::string& message) const {
        throw ParseError("Line " + std::to_string(peek().line) + ", column " +
                         std::to_string(peek().column) + ": " + message);
    }

    const Token& consume(T type, const char* message) {
        if (peek().type != type) error(message);
        return tokens[current++];
    }

    ast::StmtPtr body() {
        if (peek().type == T::Let) error("Use a block around a declaration");
        return statement();
    }

    ast::StmtPtr loopBody() {
        ++loopDepth;
        auto result = body();
        --loopDepth;
        return result;
    }

    ast::StmtPtr forStatement() {
        ++current;
        consume(T::LeftParen, "Expected '(' after for");
        ast::For loop;
        if (peek().type == T::Semicolon) {
            ++current;
        } else if (peek().type == T::Let) {
            loop.initializer = statement();
        } else {
            loop.initializer = expressionStatement();
        }
        if (peek().type != T::Semicolon) loop.condition = assignment();
        consume(T::Semicolon, "Expected ';' after loop condition");
        if (peek().type != T::RightParen) loop.update = assignment();
        consume(T::RightParen, "Expected ')' after for clauses");
        loop.body = loopBody();
        return std::make_unique<ast::Stmt>(std::move(loop));
    }

    ast::StmtPtr statement() {
        if (peek().type == T::For) return forStatement();
        if (peek().type == T::Break || peek().type == T::Continue) {
            if (loopDepth == 0) error("'" + peek().lexeme + "' outside loop");
            const auto keyword = tokens[current++].type;
            consume(T::Semicolon, "Expected ';' after loop control statement");
            if (keyword == T::Break) return std::make_unique<ast::Stmt>(ast::Break{});
            return std::make_unique<ast::Stmt>(ast::Continue{});
        }
        if (peek().type == T::If || peek().type == T::While) {
            const auto keyword = tokens[current++].type;
            consume(T::LeftParen, "Expected '(' before condition");
            auto condition = assignment();
            consume(T::RightParen, "Expected ')' after condition");
            if (keyword == T::While) {
                return std::make_unique<ast::Stmt>(
                    ast::While{std::move(condition), loopBody()});
            }
            auto first = body();
            ast::StmtPtr alternative;
            if (peek().type == T::Else) {
                ++current;
                alternative = body();
            }
            return std::make_unique<ast::Stmt>(ast::If{
                std::move(condition), std::move(first), std::move(alternative)});
        }
        if (peek().type == T::Else) error("Unexpected 'else' without matching 'if'");
        if (peek().type == T::LeftBrace) {
            ++current;
            ast::Block block;
            while (peek().type != T::RightBrace && peek().type != T::End) {
                block.statements.push_back(statement());
            }
            consume(T::RightBrace, "Expected '}' after block");
            return std::make_unique<ast::Stmt>(std::move(block));
        }
        if (peek().type == T::RightBrace) error("Unexpected '}'");
        if (peek().type == T::Let) {
            ++current;
            const auto& name = consume(T::Identifier, "Expected variable name");
            consume(T::Assign, "Expected '=' after variable name");
            auto value = assignment();
            consume(T::Semicolon, "Expected ';' after declaration");
            return std::make_unique<ast::Stmt>(ast::Let{name, std::move(value)});
        }
        if (peek().type == T::Print) {
            ++current;
            consume(T::LeftParen, "Expected '(' after print");
            auto value = assignment();
            consume(T::RightParen, "Expected ')' after print argument");
            consume(T::Semicolon, "Expected ';' after print");
            return std::make_unique<ast::Stmt>(ast::Print{std::move(value)});
        }
        return expressionStatement();
    }

    ast::StmtPtr expressionStatement() {
        auto value = assignment();
        consume(T::Semicolon, "Expected ';' after expression");
        return std::make_unique<ast::Stmt>(ast::Expression{std::move(value)});
    }

    ast::ExprPtr assignment() {
        auto target = binary(1);
        if (peek().type != T::Assign) return target;
        auto variable = std::get_if<ast::Variable>(&target->node);
        if (!variable) error("Invalid assignment target");
        ++current;
        return std::make_unique<ast::Expr>(ast::Assign{variable->name, assignment()});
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
                auto inner = assignment();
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

ast::Program parseProgram(const std::vector<Token>& tokens) {
    return Parser(tokens).program();
}
