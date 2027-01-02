# How Interpreter executes a program

An interpreter runs a program by applying the rules of its language. This
one builds a tree in memory and walks it directly. Files and interactive
input use the same lexer, parser and evaluator.

## Trace two statements

~~~text
let total = 2 + 3 * 4;
print(total);
~~~

In [lexer.cpp](../src/lexer.cpp), `tokenize` splits the first statement into
`let`, `total`, `=`, `2`, `+`, `3`, `*`, `4` and `;`. Each token stores its kind,
original text and starting line and column. For example, `total` is an
identifier at line 1, column 5. The lexer skips whitespace and comments.

In [parser.cpp](../src/parser.cpp), `statement` recognizes a declaration
and recursively parses its initializer. The `binary` method uses a minimum
precedence to decide which operators belong in the right operand.
Multiplication binds more tightly than addition, so the abstract syntax
tree (AST) looks like this.

~~~text
Let total             Print
    +                   Variable total
   / \
  2   *
     / \
    3   4
~~~

With `10 - 3 - 2` the operators have equal precedence. The first subtraction
groups on the left, giving `(10 - 3) - 2`. Assignment groups on the right,
so `a = b = 5` assigns 5 to `b` first.

[ast.hpp](../include/ast.hpp) uses `std::variant` for the different forms
of an expression or statement. Most child nodes have one owner, represented
by `std::unique_ptr`. Parentheses affect the shape of the tree and need no
separate node.

In [evaluator.cpp](../src/evaluator.cpp), `evaluate` computes the product
12, then the sum 14. `executeStatement` binds `total` to 14. The next
statement looks it up and prints `14`. Logical operators can skip a subtree.
For example, `false && (1 / 0)` returns false without evaluating the division.

## Scope and assignment

An [environment](../include/environment.hpp) maps names to shared storage
for [runtime values](../include/value.hpp). Each block creates a temporary
environment with a borrowed pointer to its enclosing scope. Lookup starts
locally and searches outward. Assignment updates the nearest existing name.

In [scopes.txt](../examples/scopes.txt), the innermost block prints `outer`
before declaring its own `level`. It then prints `inner`. After each block
ends, the enclosing binding becomes visible again, giving `outer` and
`global`. Duplicate declarations in one scope fail before the initializer
can change any values.

## Calls, recursion and closures

`Evaluator::call` checks the argument count and evaluates arguments in the
caller. Every call gets fresh parameters and a separate return value.
`Flow::Return` carries control out of nested blocks and loops. A loop
handles its own `break` and `continue`. A `for` loop still runs its update
after `continue`.

In [factorial.txt](../examples/factorial.txt), each recursive call has its
own `n`. The base case returns 1. The waiting multiplications produce
`2`, `6`, `24` and finally `120`. The interpreter limits active calls to 128.

In [counter.txt](../examples/counter.txt), `Environment::defineFunction`
records the local names visible when `next` is declared. It shares the
storage for those names. Later declarations cannot redirect an existing
capture, but updates to a captured value remain visible. Global names are
looked up at call time.

Each call to `makeCounter` creates a different `start`. Calls to `a` and `b`
therefore print `1, 2, 11, 3` in the example. A shared pointer keeps the
function declaration alive after the original REPL entry ends.

A captured variable can refer back to its closure. The root environment
tracks closures through weak pointers and clears surviving captures at
session exit. Such cycles can retain memory during a long session.

## Error handling and the REPL

[main.cpp](../src/main.cpp) parses the whole submission before execution.
A syntax error prevents it from running. A runtime error stops execution
but leaves earlier effects in place. The REPL keeps its environment
between submissions.

Enter these lines separately.

~~~text
let x = 7;
x = 1 / 0;
print(x);
~~~

The second line reports division by zero at column 7. The assignment
never receives a new value, so the third line prints `7`.

When parsing reaches the end inside open delimiters, `IncompleteInput`
lets the REPL request another line. A malformed token or expression reports
its location and clears pending input. Use `:cancel` to discard an unfinished
entry or `:quit` to exit.

The [CLI tests](../tests/cli.cmake) exercise the prompt and examples.
The [error tests](../tests/errors.cmake) check diagnostics and exit codes.
A successful file returns 0, a file or program error returns 1, and invalid
command-line usage returns 2.
