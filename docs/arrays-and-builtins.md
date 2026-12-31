# Arrays and built-in functions

Arrays hold values of any type, including other arrays. Indexes start at zero.
Reading or writing outside the array, using a fractional or nonnumeric index,
or creating a circular array reference raises a runtime error.

Assigning an array to a variable or passing it to a function shares the same
array. Equality checks whether both values refer to the same array.

~~~text
let scores = [12, 18, 15];
let copy = scores;
copy[1] = 20;
print(scores[1]); // 20
~~~

| Call | Result |
| --- | --- |
| input() | Reads one line from standard input without its newline. Returns null at end of input. |
| len(value) | Number of elements in an array or bytes in a string. |
| abs(number) | Absolute value of a number. |
| str(value) | Text that print would display, without the final newline. |

In the REPL, enter the statement first, then type the input on the next line.
The input line needs no quotes or semicolon.
