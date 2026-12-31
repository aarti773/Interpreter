#include "lexer.hpp"

#include <unordered_map>

namespace {
using T = TokenType;

const std::unordered_map<std::string_view, T> keywords{
    {"let", T::Let}, {"print", T::Print}, {"if", T::If}, {"else", T::Else},
    {"fun", T::Fun}, {"return", T::Return},
    {"for", T::For}, {"break", T::Break}, {"continue", T::Continue},
    {"while", T::While}, {"true", T::True}, {"false", T::False}, {"null", T::Null}
};

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

class Lexer {
public:
    explicit Lexer(std::string_view text) : source(text) {}

    std::vector<Token> scan() {
        std::vector<Token> tokens;
        while (pos < source.size()) {
            if (peek() == ' ' || peek() == '\t') {
                ++pos;
            } else if (atNewline()) {
                if (source[pos++] == '\r') {
                    match('\n');
                }
                ++line;
                lineStart = pos;
            } else if (peek() == '/' && peek(1) == '/') {
                while (pos < source.size() && !atNewline()) {
                    ++pos;
                }
            } else {
                start = pos;
                const auto type = scanToken();
                tokens.push_back({type, std::string(source.substr(start, pos - start)),
                                  line, start - lineStart + 1});
            }
        }
        tokens.push_back({T::End, "", line, pos - lineStart + 1});
        return tokens;
    }

private:
    std::string_view source;
    std::size_t pos = 0;
    std::size_t start = 0;
    std::size_t line = 1;
    std::size_t lineStart = 0;

    char peek(std::size_t offset = 0) const {
        return pos + offset < source.size() ? source[pos + offset] : '\0';
    }

    bool atNewline() const {
        return peek() == '\r' || peek() == '\n';
    }

    bool match(char expected) {
        if (peek() != expected) {
            return false;
        }
        ++pos;
        return true;
    }

    [[noreturn]] void error(const std::string& message) const {
        throw LexerError("Line " + std::to_string(line) + ", column " +
                         std::to_string(start - lineStart + 1) + ": " + message);
    }

    T scanToken() {
        const char c = source[pos++];
        if (isLetter(c)) {
            while (isLetter(peek()) || isDigit(peek())) {
                ++pos;
            }
            const auto word = source.substr(start, pos - start);
            const auto it = keywords.find(word);
            return it == keywords.end() ? T::Identifier : it->second;
        }
        if (isDigit(c)) {
            while (isDigit(peek())) {
                ++pos;
            }
            if (peek() == '.' && isDigit(peek(1))) {
                ++pos;
                while (isDigit(peek())) {
                    ++pos;
                }
            }
            return T::Number;
        }
        switch (c) {
            case '"': return scanString();
            case '[': return T::LeftBracket;
            case ']': return T::RightBracket;
            case '(': return T::LeftParen;
            case ')': return T::RightParen;
            case '{': return T::LeftBrace;
            case '}': return T::RightBrace;
            case ';': return T::Semicolon;
            case ',': return T::Comma;
            case '+': return T::Plus;
            case '-': return T::Minus;
            case '*': return T::Star;
            case '/': return T::Slash;
            case '%': return T::Percent;
            case '=': return match('=') ? T::Equal : T::Assign;
            case '!': return match('=') ? T::NotEqual : T::Not;
            case '<': return match('=') ? T::LessEqual : T::Less;
            case '>': return match('=') ? T::GreaterEqual : T::Greater;
            case '&':
                if (match('&')) return T::And;
                error("Expected '&&'");
            case '|':
                if (match('|')) return T::Or;
                error("Expected '||'");
            default: error(std::string("Unexpected character '") + c + "'");
        }
    }

    T scanString() {
        while (pos < source.size() && !atNewline()) {
            if (match('"')) return T::String;
            if (match('\\')) {
                if (pos == source.size() || atNewline()) break;
                if (std::string_view("\\\"nrt").find(peek()) == std::string_view::npos) {
                    error("Invalid string escape");
                }
            }
            ++pos;
        }
        error("Unterminated string");
    }
};
} // namespace

std::vector<Token> tokenize(std::string_view source) {
    return Lexer(source).scan();
}
