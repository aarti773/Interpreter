#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <fstream>
#include <iostream>

namespace {
enum class Result { Success, Error, Incomplete };

Result run(std::string_view source, Environment& env, bool interactive = false) {
    try {
        execute(parseProgram(tokenize(source)), env, std::cout);
        return Result::Success;
    } catch (const LexerError& error) {
        std::cerr << "Lexical error: " << error.what() << '\n';
    } catch (const IncompleteInput& error) {
        if (interactive) return Result::Incomplete;
        std::cerr << "Syntax error: " << error.what() << '\n';
    } catch (const ParseError& error) {
        std::cerr << "Syntax error: " << error.what() << '\n';
    } catch (const RuntimeError& error) {
        std::cerr << "Runtime error: " << error.what() << '\n';
    }
    return Result::Error;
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
    return run(text, env) == Result::Success ? 0 : 1;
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
        if (!pending.empty()) pending += '\n';
        pending += line;
        if (run(pending, env, true) != Result::Incomplete) pending.clear();
    }
    if (!pending.empty()) {
        run(pending, env);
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
