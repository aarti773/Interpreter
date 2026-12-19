#include "ast.hpp"
#include "lexer.hpp"

#include <type_traits>

using namespace ast;

static_assert(!std::is_copy_constructible_v<Expr>);
static_assert(!std::is_copy_constructible_v<Stmt>);

Program buildExample() {
    const auto tokens = tokenize("let x = 2 + 3 * 4;\nprint(x);");
    auto number = [&](std::size_t index) {
        return std::make_unique<Expr>(Literal{tokens.at(index)});
    };
    auto product = std::make_unique<Expr>(Binary{number(5), tokens.at(6), number(7)});
    auto sum = std::make_unique<Expr>(Binary{number(3), tokens.at(4), std::move(product)});

    Program program;
    program.push_back(std::make_unique<Stmt>(Let{tokens.at(1), std::move(sum)}));
    auto variable = std::make_unique<Expr>(Variable{tokens.at(11)});
    program.push_back(std::make_unique<Stmt>(Print{std::move(variable)}));
    return program;
}

int main() {
    // The original token vector has already been destroyed.
    const auto program = buildExample();
    const auto& declaration = std::get<Let>(program.at(0)->node);
    const auto& sum = std::get<Binary>(declaration.initializer->node);
    const auto& product = std::get<Binary>(sum.right->node);
    const auto& print = std::get<Print>(program.at(1)->node);
    const auto& reference = std::get<Variable>(print.expression->node);
    if (declaration.name.lexeme != "x" || reference.name.lexeme != "x" ||
        reference.name.line != 2 || reference.name.column != 7) {
        return 1;
    }
    if (sum.op.type != TokenType::Plus || product.op.type != TokenType::Star ||
        std::get<Literal>(sum.left->node).value.lexeme != "2" ||
        std::get<Literal>(product.left->node).value.lexeme != "3" ||
        std::get<Literal>(product.right->node).value.lexeme != "4") {
        return 1;
    }
    return 0;
}
