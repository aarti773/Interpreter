#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <iostream>
#include <sstream>

namespace {
std::string run(const std::string& source, Environment& env) {
    std::ostringstream output;
    execute(parseProgram(tokenize(source)), env, output);
    return output.str();
}

void expect(Environment& env, const std::string& source, const std::string& expected) {
    const auto actual = run(source, env);
    if (actual != expected) throw std::runtime_error(source + " produced: " + actual);
}

template<class Error>
void reject(Environment& env, const std::string& source, const std::string& message) {
    try {
        run(source, env);
    } catch (const Error& e) {
        if (message == e.what()) return;
        throw;
    }
    throw std::runtime_error("Unexpectedly accepted: " + source);
}
} // namespace

int main() try {
    Environment env;
    expect(env, "// empty", "");
    expect(env, "let x = 2; x + 7; x = x * 3; print(x);", "6\n");
    expect(env, "let y = x; x = y = 2.5; print(x + y);", "5\n");
    expect(env, "false && (x = 99); print(x);", "2.5\n");
    expect(env, R"(y = "hi"; print(y + "!"); print(null); print(x > 1); print(false);)",
           "hi!\nnull\ntrue\nfalse\n");
    reject<RuntimeError>(env, "let x = 0;", "Line 1, column 5: Duplicate declaration 'x'");
    reject<RuntimeError>(env, "x = 1/0;", "Line 1, column 6: Division by zero");
    expect(env, "print(x);", "2.5\n");
    reject<RuntimeError>(env, "z = 2;", "Line 1, column 1: Undefined variable 'z'");
    reject<RuntimeError>(env, "print(z);", "Line 1, column 7: Undefined variable 'z'");
    reject<ParseError>(env, "let a;", "Line 1, column 6: Expected '=' after variable name");
    reject<ParseError>(env, "x+1 = 2;", "Line 1, column 5: Invalid assignment target");
    reject<ParseError>(env, "print x;", "Line 1, column 7: Expected '(' after print");
    reject<ParseError>(env, "x = 3", "Line 1, column 6: Expected ';' after expression");
    expect(env, "{} {{}}", "");
    expect(env, "let a = 1; { let a = a + 1; { a = a + 3; } print(a); } print(a);",
           "5\n1\n");
    expect(env, "{{ a = 9; }} print(a);", "9\n");
    expect(env, "{ let b = 1; } { let b = 2; print(b); }", "2\n");
    reject<RuntimeError>(env, "print(b);", "Line 1, column 7: Undefined variable 'b'");
    reject<RuntimeError>(env, "{ let a = 4; let a = 5; }",
                         "Line 1, column 18: Duplicate declaration 'a'");
    expect(env, "print(a);", "9\n");
    reject<ParseError>(env, "{\n{}", "Line 2, column 3: Expected '}' after block");
    reject<ParseError>(env, "}", "Line 1, column 1: Unexpected '}'");
    Environment separate;
    reject<RuntimeError>(separate, "x;", "Line 1, column 1: Undefined variable 'x'");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
