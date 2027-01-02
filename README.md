# Interpreter

## 1. Introduction to the project

A C++17 tree-walk interpreter for a small, dynamically typed language. Run a
source file or enter statements in an interactive terminal. The lexer, parser
and evaluator use the C++ standard library without external parsing libraries.

The goal is to implement a language from scratch and make its execution
easy to follow. Two questions guide the design. How does the interpreter
decide which operation runs first? How can a function remember a variable
after the block that declared it has finished?

Declare variables with `let`, branch with `if` and `else`, and repeat statements
with `while` or `for`. Both loops support `break` and `continue`. Values include
numbers, strings, booleans, null, arrays and functions. Use `//` for comments.

The [language reference](docs/language.md) covers expressions, control flow,
functions and scope. See [arrays and built-ins](docs/arrays-and-builtins.md)
for indexing, input and conversions.

## 2. Approach and design decisions

- **Tree-walk execution.** The parser builds the tree once per submission.
  A loop reuses its condition and body on every iteration. This keeps the
  execution rules close to the syntax, at the cost of visiting the same
  nodes on each pass.
- **Ownership.** Most AST nodes own their children through `std::unique_ptr`.
  A function can survive the REPL entry that defined it, so its closure
  shares ownership of the declaration and the captured variable bindings.
- **Scope.** Each call creates fresh parameter bindings. Nested functions
  retain the local names visible at declaration time. Sharing the stored
  values lets two closures observe updates to the same variable.
- **Error recovery.** Files and REPL entries use the same parser and
  evaluator. The REPL keeps its environment between entries, so an error
  can end one entry without discarding earlier declarations.

## 3. Core implementation

~~~text
Source → Lexer → Tokens → Parser → Abstract syntax tree → Evaluator → Output
                                                             ↕
                                                        Environment
~~~

1. The [lexer](src/lexer.cpp) records the text, line and column of each token.
2. The [parser](src/parser.cpp) uses recursive descent and precedence climbing
   to build the [AST](include/ast.hpp). In `2 + 3 * 4`, multiplication becomes
   the right child of addition.
3. The [evaluator](src/evaluator.cpp) walks the tree, evaluates expressions
   and executes statements. Conditions determine which branches it visits.
4. An [environment](include/environment.hpp) maps names to mutable values.
   Blocks search outward for a binding. Closures retain shared bindings for
   the local names visible when the function was defined.

For example, consider `let total = 2 + 3 * 4;` followed by `print(total);`.
The parser builds a declaration with `+` at the root of its initializer.
The evaluator computes `3 * 4` first, adds 2 and stores 14 under `total`.
The print statement looks up that name and displays `14`.

## 4. Live demonstration

The video shows the interpreter running source files and interactive commands, including error recovery and the automated test results.

[![Watch the Interpreter demo on YouTube](https://i.ytimg.com/vi/B2COjwuXbhY/hqdefault.jpg)](https://youtu.be/B2COjwuXbhY)

**[Watch the Interpreter demo on YouTube](https://youtu.be/B2COjwuXbhY)**

## 5. Results, observations and limitations

### Results and observations

All seven CTest suites passed on Windows with GCC 16.2, including the
output checks for all eight examples.

| Program or check | Observed output | What it shows |
| --- | --- | --- |
| Fibonacci | `0 1 1 2 3 5 8 13 21 34` | The loop updates both variables in the correct order. |
| Factorial | `120` for `factorial(5)` | Each recursive call retains its own argument. |
| Counters | `1 2 11 3` | Calling the second counter leaves the first counter's state intact. |
| Scopes | `outer inner outer global` | Leaving each block restores access to the enclosing name. |
| REPL example above | Index error, then `12` | The array remains accessible after the failed read. |

### Limitations

- Calls are limited to 128 active user-function frames.
- Arrays have fixed length. String length counts bytes.
- There is no garbage collector. Cycles involving closures may retain memory
  until the session ends.
- A runtime error stops the current submission. Changes already made remain
  visible in the REPL.

## 6. Additional features

The `for` loop supports `break` and `continue`, including in nested loops.
Functions can call themselves, return other functions and share captured
variables. Arrays support nested indexing and assignment. The built-ins
include `input()`, `len()`, `abs()` and `str()`. Diagnostics include the
line and column of the token that triggered the error.
The automated tests cover language behavior and command-line execution.

---

## A first example

~~~text
fun makeCounter(start) {
    fun next() {
        start = start + 1;
        return start;
    }
    return next;
}

let count = makeCounter(10);
print(count()); // 11
print(count()); // 12
~~~

The returned function keeps access to `start` after `makeCounter` finishes.
The [counter example](examples/counter.txt) shows two independent counters.

## Build on Windows

Use a C++17 compiler, CMake 3.20 or later for the commands below, and
MinGW Make. The tested setup uses WinLibs GCC
16.2, MinGW Makefiles and CMake 4.4. The compiler needs floating-point
`std::from_chars` and `std::to_chars` support.

If you need the toolchain, the WinLibs bundle includes all three tools.

~~~powershell
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT --scope user
~~~

Clone the repository with Git or open an existing checkout in PowerShell.

~~~powershell
git clone https://github.com/aarti773/Interpreter.git
cd Interpreter
~~~

For a WinGet installation, select WinLibs for this terminal session.
Skip this step if the correct tools are already on PATH.

~~~powershell
$bin = (Get-Item "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_*\mingw64\bin\g++.exe" -ErrorAction Stop).DirectoryName
$env:Path = "$bin;$env:Path"
~~~

With `g++`, `mingw32-make` and `cmake` on PATH, configure and build.

~~~powershell
cmake -S . -B build-winlibs -G "MinGW Makefiles"
cmake --build build-winlibs --parallel 4
~~~

## Try it

Run the Fibonacci example from PowerShell.

~~~powershell
.\build-winlibs\interpreter.exe examples\fibonacci.txt
~~~

It prints `0 1 1 2 3 5 8 13 21 34`, one number per line.

Start the REPL by omitting the filename.

~~~powershell
.\build-winlibs\interpreter.exe
~~~

Enter these statements one at a time. The interpreter reports the invalid
index and still prints `12` on the next line.

~~~text
let scores = [12, 18, 15];
print(scores[9]);
print(scores[0]);
~~~

Variables persist until exit. Use `print` to see a result. Open braces,
brackets and parentheses allow multiline input. Enter `:cancel` to discard
unfinished input or `:quit` to exit. In a multiline conditional, put
`} else {` on one line so the REPL reads both branches together.

## Example programs

| Example | What to look for |
| --- | --- |
| [Fibonacci](examples/fibonacci.txt) | A while loop and a block-local temporary |
| [Prime numbers](examples/primes.txt) | Early return when a divisor is found |
| [Multiplication table](examples/nested-loops.txt) | Nested loops and array updates |
| [Factorial](examples/factorial.txt) | Recursive calls and a base case |
| [Counters](examples/counter.txt) | State shared across calls to a closure |
| [Scores](examples/arrays.txt) | Array traversal and string conversion |
| [Scopes](examples/scopes.txt) | How a nested declaration shadows an outer variable |
| [Greeting](examples/greeting.txt) | Reading a full name or pressing Enter for a default greeting |

## Repository layout

| Directory | Contents |
| --- | --- |
| `include/` | Token, AST, environment and runtime value definitions |
| `src/` | Lexer, parser, evaluator, environment and terminal entry point |
| `examples/` | Runnable programs |
| `tests/` | C++ tests and command-line checks run by CTest |
| `docs/` | Language reference and [implementation walkthrough](docs/PROJECT_EXPLANATION.md) |

## Tests

Run from the same PowerShell session used for the build.

~~~powershell
ctest --test-dir build-winlibs --output-on-failure
~~~

The seven suites cover tokens, AST ownership, parsing, evaluation, statements,
terminal behavior and file errors. The CLI suite checks all eight examples.

## Possible improvements

The parser currently stops at the first syntax error in a file. Recovering
at statement boundaries could help report several errors in one run.
Closures could also retain fewer values by capturing only the local names
their bodies use.

The tree-walk design draws on Robert Nystrom's [Crafting Interpreters](https://craftinginterpreters.com/).
