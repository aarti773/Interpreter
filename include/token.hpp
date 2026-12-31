#pragma once

#include <cstddef>
#include <string>

enum class TokenType {
    LeftParen, RightParen, LeftBrace, RightBrace, Semicolon, Comma,
    Plus, Minus, Star, Slash, Percent,
    Assign, Equal, Not, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    And, Or,
    Identifier, Number, String,
    Let, Print, If, Else, While, For, Break, Continue, True, False, Null,
    Fun, Return, LeftBracket, RightBracket,
    End
};

struct Token {
    TokenType type;
    std::string lexeme;
    std::size_t line;
    std::size_t column;
};
