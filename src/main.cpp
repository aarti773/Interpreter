#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <fstream>
#include <iostream>

namespace {
bool run(const std::vector<Token>& tokens, Environment& env) {
    try {
        execute(parseProgram(tokens), env, std::cout);
        return true;
    } catch (const ParseError& error) {
        std::cerr << "Syntax error: " << error.what() << '\n';
    } catch (const RuntimeError& error) {
        std::cerr << "Runtime error: " << error.what() << '\n';
    }
    return false;
}

int runFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open file: " << path << '\n';
        return 1;
    }
    std::string source;
    std::getline(file, source, '\0');
    if (file.bad() || !file.eof()) {
        std::cerr << "Cannot read source as text: " << path << '\n';
        return 1;
    }
    std::string_view text(source);
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    Environment env;
    try {
        return run(tokenize(text), env) ? 0 : 1;
    } catch (const LexerError& error) {
        std::cerr << "Lexical error: " << error.what() << '\n';
        return 1;
    }
}

bool needsMoreInput(const std::vector<Token>& tokens) {
    using T = TokenType;
    std::vector<T> expected;
    T previous = T::End;
    std::size_t forHeader = 0;
    for (const auto& token : tokens) {
        switch (token.type) {
            case T::LeftBrace: expected.push_back(T::RightBrace); break;
            case T::LeftBracket: expected.push_back(T::RightBracket); break;
            case T::LeftParen:
                expected.push_back(T::RightParen);
                if (previous == T::For) forHeader = expected.size();
                break;
            case T::RightBrace:
            case T::RightBracket:
            case T::RightParen:
                // Let the parser diagnose mismatches immediately.
                if (expected.empty() || expected.back() != token.type) return false;
                if (expected.size() == forHeader) forHeader = 0;
                expected.pop_back();
                break;
            case T::Semicolon:
                if (!expected.empty() && expected.back() != T::RightBrace &&
                    expected.size() != forHeader) return false;
                break;
            default: break;
        }
        previous = token.type;
    }
    return !expected.empty();
}

int repl() {
    Environment env;
    std::string pending;
    std::string line;
    std::cout << "Interpreter (type :quit to exit, :cancel to clear input)\n";
    while (true) {
        std::cout << (pending.empty() ? "> " : "... ");
        if (!std::getline(std::cin, line)) break;
        if (line == ":quit") return 0;
        if (line == ":cancel") {
            pending.clear();
            continue;
        }
        pending += line;
        try {
            auto tokens = tokenize(pending);
            if (needsMoreInput(tokens)) {
                pending += '\n';
                continue;
            }
            run(tokens, env);
        } catch (const LexerError& error) {
            std::cerr << "Lexical error: " << error.what() << '\n';
        }
        pending.clear();
    }
    if (!pending.empty()) {
        std::cerr << "Syntax error: unfinished input at end of session\n";
        return 1;
    }
    return 0;
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) return repl();
    if (argc == 2) return runFile(argv[1]);
    std::cerr << "Usage: interpreter [source-file]\n";
    return 2;
}
