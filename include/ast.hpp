#pragma once

#include "token.hpp"

#include <memory>
#include <utility>
#include <variant>
#include <vector>

namespace ast {

struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Literal { Token value; };
struct Variable { Token name; };

struct Unary {
    Token op;
    ExprPtr operand;
};

struct Binary {
    ExprPtr left;
    Token op;
    ExprPtr right;
};

struct Call {
    ExprPtr callee;
    Token paren;
    std::vector<ExprPtr> arguments;
};

struct ArrayLiteral { std::vector<ExprPtr> elements; };

struct Index {
    ExprPtr object;
    Token bracket;
    ExprPtr index;
    ExprPtr replacement; // Empty for reads.
};

struct Assign {
    Token name;
    ExprPtr value;
};

// Parentheses are represented by the nesting of the expression nodes.
struct Expr {
    using Node = std::variant<Literal, Variable, Unary, Binary, Assign, Call, ArrayLiteral, Index>;
    explicit Expr(Node value) : node(std::move(value)) {}
    Node node;
};

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;
using Program = std::vector<StmtPtr>;

struct Let {
    Token name;
    ExprPtr initializer;
};

struct Expression { ExprPtr expression; };
struct Print { ExprPtr expression; };
struct Block { Program statements; };

struct If {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch; // Null when the source has no else clause.
};

struct While {
    ExprPtr condition;
    StmtPtr body;
};

struct For {
    StmtPtr initializer;
    ExprPtr condition;
    ExprPtr update;
    StmtPtr body;
};

struct Break {};
struct Continue {};

struct Function {
    Token name;
    std::vector<Token> parameters;
    Program body;
};

struct Return { ExprPtr value; };

struct Stmt {
    using Node = std::variant<Let, Expression, Print, Block, If, While, For, Break, Continue,
                              std::shared_ptr<const Function>, Return>;
    explicit Stmt(Node value) : node(std::move(value)) {}
    Node node;
};

} // namespace ast
