#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

#include <fstream>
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
    Environment arrays;
    expect(arrays, R"(
        let data = [[1, 2], true, null, "hello"];
        let alias = data;
        alias[0][1] = abs(-7);
        print(data);
        print("size=" + str(len(data)));
        print(len(data[3]) + len([]));
        fun first(a) { return a[0]; }
        print(first(data)[1]);
    )", "[[1, 7], true, null, hello]\nsize=4\n5\n7\n");
    reject<RuntimeError>(arrays, "data[-1];", "Line 1, column 5: Index out of bounds");
    reject<RuntimeError>(arrays, "data[4] = 1;", "Line 1, column 5: Index out of bounds");
    reject<RuntimeError>(arrays, "data[0.5];", "Line 1, column 5: Expected an integer index");
    reject<RuntimeError>(arrays, "data[true];", "Line 1, column 5: Expected an integer index");
    reject<RuntimeError>(arrays, "1[0];", "Line 1, column 2: Expected an array");
    reject<RuntimeError>(arrays, "data[0][1] = data;", "Line 1, column 8: Circular array reference");
    reject<RuntimeError>(arrays, "len(1);", "Line 1, column 4: len expects an array or string");
    reject<RuntimeError>(arrays, "abs();", "Line 1, column 4: Expected one argument");
    reject<ParseError>(arrays, "data[1;", "Line 1, column 7: Expected ']' after index");
    expect(arrays, "print(data[0][1]);", "7\n");

    Environment closures;
    expect(closures, R"(
        fun counter(n) {
            fun next() { n = n + 1; return n; }
            return next;
        }
        let a = counter(0);
        let b = counter(10);
    )", "");
    expect(closures, "print(a()); print(a()); print(b()); print(a());", "1\n2\n11\n3\n");
    expect(closures, R"(
        let read = null;
        let write = null;
        {
            let value = 4;
            fun get() { return value; }
            fun set(x) { value = x; }
            read = get;
            write = set;
        }
        write(9);
        print(read());
        let name = "outer";
        {
            fun show() { print(name); }
            let name = "inner";
            show();
        }
    )", "9\nouter\n");
    expect(closures, R"(
        fun make(base) {
            fun sum(n) { if (n == 0) return base; return n + sum(n - 1); }
            return sum;
        }
        print(make(5)(3));
    )", "11\n");
    reject<ParseError>(closures, "while (true) { fun bad() { break; } }",
                       "Line 1, column 28: 'break' outside loop");
    std::weak_ptr<Closure> released;
    {
        Environment session;
        run("let data = [42]; fun wrap(a) { fun get() { return a[0]; } return get; }", session);
        std::weak_ptr<Array> captured = std::get<ArrayPtr>(
            evaluate(*parseExpression(tokenize("data")), session));
        run("let read = wrap(data); data = null; let alias = read; read = null;", session);
        if (captured.expired()) throw std::runtime_error("Captured array released too early");
        expect(session, "print(alias());", "42\n");
        run("alias = null;", session);
        if (!captured.expired()) throw std::runtime_error("Array outlived its last closure");
    }
    {
        Environment session;
        run("let saved = null; { let x = null; fun f() { return x; } x = f; saved = f; }", session);
        released = std::get<FunctionPtr>(evaluate(*parseExpression(tokenize("saved")), session));
    }
    if (!released.expired()) throw std::runtime_error("Closure cycle survived session");
    std::weak_ptr<Array> releasedArray;
    {
        Environment session;
        run("let saved = null; { let a = [null]; fun get() { return a; } a[0] = get; saved = a; }", session);
        releasedArray = std::get<ArrayPtr>(evaluate(*parseExpression(tokenize("saved")), session));
    }
    if (!releasedArray.expired()) throw std::runtime_error("Array and closure cycle survived session");

    Environment functions;
    expect(functions, "fun fact(n) { if (n <= 1) return 1; return n * fact(n - 1); }", "");
    expect(functions, "print(fact(5)); print(fact(0));", "120\n1\n");
    expect(functions, R"(
        let x = 7;
        fun readX() { return x; }
        fun add(x, y) { return x + y; }
        fun early(x) { for (;;) { while (true) return readX(); } }
        fun log(n) { print(n); }
        fun empty() { return; print(99); }
        print(add(early(3), fact(3)));
        print(log(4));
        print(empty());
    )", "13\n4\nnull\nnull\n");
    reject<ParseError>(functions, "return 1;", "Line 1, column 1: 'return' outside function");
    reject<ParseError>(functions, "fun f(a,a) {}", "Line 1, column 9: Duplicate parameter 'a'");
    reject<RuntimeError>(functions, "fact();", "Line 1, column 5: Expected 1 arguments, got 0");
    reject<RuntimeError>(functions, "x();", "Line 1, column 2: Expected a function");
    expect(functions, "fun again() { again(); }", "");
    reject<RuntimeError>(functions, "again();", "Line 1, column 20: Maximum call depth exceeded");
    expect(functions, "print(fact(3));", "6\n");

    Environment loops;
    expect(loops, R"(
        for (let i = 0; i < 3; i = i + 1) {
            if (i == 1) continue;
            let j = 0;
            while (true) {
                j = j + 1;
                if (j == 1) { continue; }
                if (j == 3) break;
                print(i * 10 + j);
            }
        }
    )", "2\n22\n");
    reject<RuntimeError>(loops, "print(i);", "Line 1, column 7: Undefined variable 'i'");
    expect(loops, "let n = 9; for (n = 0; ; n = n + 1) if (n == 2) break; print(n);", "2\n");
    expect(loops, "for (;;) { print(n); break; } for (; false; ) print(99);", "2\n");
    expect(loops, "for (let n = 0; n < 1; n = n + 1) print(n); print(n);", "0\n2\n");
    reject<ParseError>(loops, "while (false) {} \nbreak;", "Line 2, column 1: 'break' outside loop");
    reject<ParseError>(loops, "if (false) continue;", "Line 1, column 12: 'continue' outside loop");
    reject<ParseError>(loops, "for (; true) {}", "Line 1, column 12: Expected ';' after loop condition");

    Environment flow;
    expect(flow, "if (false) print(1/0); else print(2);", "2\n");
    expect(flow, "if (true) if (null) print(1); else print(3);", "3\n");
    expect(flow, "if (0) { print(4); } else print(missing);", "4\n");
    expect(flow, "if (false) print(0); while (false) print(1/0);", "");
    expect(flow, R"(
        let row = 0;
        while (row < 2) {
            let col = 0;
            while (col < 3) {
                if (col != 1) print(row * 10 + col);
                col = col + 1;
            }
            row = row + 1;
        }
    )", "0\n2\n10\n12\n");
    reject<ParseError>(flow, "else print(1);", "Line 1, column 1: Unexpected 'else' without matching 'if'");
    reject<ParseError>(flow, "if true {}", "Line 1, column 4: Expected '(' before condition");
    reject<ParseError>(flow, "while (true {}", "Line 1, column 13: Expected ')' after condition");
    reject<ParseError>(flow, "if (true) let x = 1;", "Line 1, column 11: Use a block around a declaration");

    std::ifstream file("examples/fibonacci.txt");
    if (!file) throw std::runtime_error("Cannot open Fibonacci example");
    std::ostringstream source;
    source << file.rdbuf();
    expect(flow, source.str(), "0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n");
    reject<RuntimeError>(flow, "temp;", "Line 1, column 1: Undefined variable 'temp'");

    Environment env;
    expect(env, "// empty", "");
    expect(env, "let x = 2; x + 7; x = x * 3; print(x);", "6\n");
    expect(env, "let y = x; x = y = 2.5; print(x + y);", "5\n");
    expect(env, "false && (x = 99); print(x);", "2.5\n");
    expect(env, R"(y = "hi"; print(y + "!"); print(null); print(x > 1); print(false);)",
           "hi!\nnull\ntrue\nfalse\n");
    reject<RuntimeError>(env, "let x = 0;", "Line 1, column 5: Duplicate declaration 'x'");
    reject<RuntimeError>(env, "let x = (x = 99);", "Line 1, column 5: Duplicate declaration 'x'");
    reject<RuntimeError>(env, "let x = 1 / 0;", "Line 1, column 5: Duplicate declaration 'x'");
    reject<RuntimeError>(env, "{ let y = 1; let y = (x = 8); }",
                         "Line 1, column 18: Duplicate declaration 'y'");
    expect(env, "print(x);", "2.5\n");
    reject<RuntimeError>(env, "let retry = 1/0;", "Line 1, column 14: Division by zero");
    expect(env, "let retry = 4; print(retry);", "4\n");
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
