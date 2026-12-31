# Language reference

## Values and names

Names are case-sensitive. Use ASCII letters, digits and underscores, starting
with a letter or underscore. A `//` comment runs to the end of the line.

| Value | Examples |
| --- | --- |
| Number | `42`, `3.5`, `-2` |
| String | `"hello"`, `"line\nbreak"` |
| Boolean | `true`, `false` |
| Null | `null` |
| Array | `[]`, `[1, "two", null]` |
| Function | `fun square(x) { return x * x; }` |

Numbers use double precision. Decimal points require digits on both sides.
Strings use double quotes and support `\n`, `\r`, `\t`, `\"` and `\\`.

## Statements and scope

~~~text
let price = 10;
{
    let price = 5;
    print(price); // 5
}
price = price + 2;
print(price); // 12
~~~

A declaration requires an initializer. A block creates a scope. Declaring
the same name twice in one scope is an error. Assignment updates the nearest
existing binding and returns the assigned value. A variable can change type.
End declarations, expression statements, print statements, loop jumps and
returns with a semicolon.

## Operators

From highest to lowest precedence, with parentheses available for grouping.

| Operators | Meaning |
| --- | --- |
| `f(x)`, `a[i]` | Call, zero-based indexing |
| `!`, unary `-` | Logical negation, numeric negation |
| `* / %` | Multiply, divide, floating-point remainder |
| `+ -` | Add, concatenate two strings, subtract |
| `< <= > >=` | Numeric comparisons |
| `== !=` | Equality, inequality |
| `&&` | Logical AND |
| `\|\|` | Logical OR |
| `=` | Assignment to a variable or array element |

Assignment and unary operators group from the right. Other binary operators
group from the left. Only `false` and `null` are falsey. Logical operators
return booleans and skip the right operand when the left decides the result.

Different types compare unequal. Arrays and functions compare by identity.
Arithmetic requires numbers except for string concatenation. Division and
remainder by zero raise runtime errors.

## Control flow

~~~text
for (let i = 0; i < 5; i = i + 1) {
    if (i == 1) continue;
    if (i == 4) break;
    print(i);
}
~~~

This prints 0, 2 and 3. Each `for` clause is optional. An omitted condition
acts as true. The initializer's variables are local to the loop.
`continue` runs the update before checking the condition again.
In `while (condition) { ... }` it goes straight to the condition.
`break` exits the innermost loop.

An `if` or loop body can be a block or a single statement. Use a block
for declarations. An optional `else` belongs to the nearest unmatched `if`.

## Functions

~~~text
fun multiplyBy(factor) {
    fun scale(x) { return x * factor; }
    return scale;
}
let doubleIt = multiplyBy(2);
print(doubleIt(6)); // 12
~~~

Functions accept exactly the declared number of arguments. Each call creates
fresh parameter bindings. A nested function keeps access to the local names
visible at its declaration, including later updates to those bindings.
Global names are looked up at call time. A bare `return;` or reaching the end
of a function returns `null`.

For array mutation and `input`, `len`, `abs` and `str`, see the
[built-in reference](arrays-and-builtins.md).
