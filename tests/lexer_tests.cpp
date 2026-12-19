#include "lexer.hpp"

#include <initializer_list>
#include <iostream>

namespace {
using T = TokenType;

void check(bool passed, std::string_view context) {
    if (!passed) {
        throw std::runtime_error("Failed: " + std::string(context));
    }
}

void expectTypes(std::string_view source, std::initializer_list<T> expected) {
    const auto tokens = tokenize(source);
    check(tokens.size() == expected.size() + 1, source);
    std::size_t i = 0;
    for (auto type : expected) {
        check(tokens[i++].type == type, source);
    }
    check(tokens.back().type == T::End && tokens.back().lexeme.empty(), source);
}

void expectError(std::string_view source, std::string_view expected) {
    try {
        tokenize(source);
    } catch (const LexerError& error) {
        check(error.what() == expected, source);
        return;
    }
    throw std::runtime_error("Expected lexer error for " + std::string(source));
}
} // namespace

int main() try {
    expectTypes("", {});
    expectTypes(" \t// comment", {});
    expectTypes("let a = 0;", {T::Let, T::Identifier, T::Assign, T::Number, T::Semicolon});
    expectTypes("while(i<10){print(i);}", {
        T::While, T::LeftParen, T::Identifier, T::Less, T::Number, T::RightParen,
        T::LeftBrace, T::Print, T::LeftParen, T::Identifier, T::RightParen,
        T::Semicolon, T::RightBrace
    });
    expectTypes("if else true false null let2 _x9 Print", {
        T::If, T::Else, T::True, T::False, T::Null, T::Identifier, T::Identifier, T::Identifier
    });
    expectTypes("+, - * / % = == ! != < <= > >= && ||", {
        T::Plus, T::Comma, T::Minus, T::Star, T::Slash, T::Percent, T::Assign,
        T::Equal, T::Not, T::NotEqual, T::Less, T::LessEqual, T::Greater,
        T::GreaterEqual, T::And, T::Or
    });
    expectTypes(R"("" "a\"b\\c\n//")", {T::String, T::String});
    const auto tokens = tokenize(std::string("// skip\r\n  _x=12.50\n\"ok\""));
    check(tokens.size() == 5, "token count");
    check(tokens[0].lexeme == "_x" && tokens[0].line == 2 && tokens[0].column == 3, "CRLF");
    check(tokens[2].type == T::Number && tokens[2].lexeme == "12.50" &&
          tokens[2].column == 6, "decimal");
    check(tokens[3].lexeme == "\"ok\"" && tokens[3].line == 3, "quoted string");
    check(tokens[4].column == 5, "end position");
    expectError("\n  @", "Line 2, column 3: Unexpected character '@'");
    expectError("1.2.3", "Line 1, column 4: Unexpected character '.'");
    expectError("&", "Line 1, column 1: Expected '&&'");
    expectError("|", "Line 1, column 1: Expected '||'");
    expectError("\"abc", "Line 1, column 1: Unterminated string");
    expectError("\"a\nb\"", "Line 1, column 1: Unterminated string");
    expectError("\"\\q\"", "Line 1, column 1: Invalid string escape");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
