execute_process(COMMAND "${CLI}" "${CMAKE_CURRENT_LIST_DIR}/../examples/fibonacci.txt"
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT status EQUAL 0 OR NOT out STREQUAL "0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n" OR err)
    message(FATAL_ERROR "Fibonacci failed: ${out} ${err}")
endif()

execute_process(COMMAND "${CLI}" missing-source.txt RESULT_VARIABLE status ERROR_VARIABLE err)
if(NOT status EQUAL 1 OR NOT err MATCHES "Cannot open file")
    message(FATAL_ERROR "Missing file: ${err}")
endif()

file(WRITE session.txt [=[let x = 3;
{
@
x = ;
x = 1 / 0;
{
:cancel
while (x < 5) {
    x = x + 1;
}
print(x);
let name = input();
Ada Lovelace
print("Hello " + name);
:quit
print(99);
]=])
execute_process(COMMAND "${CLI}" INPUT_FILE session.txt
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT status EQUAL 0 OR NOT out MATCHES "> 5\n" OR out MATCHES "99"
   OR NOT out MATCHES "Hello Ada Lovelace"
   OR NOT err MATCHES "Lexical error: Line 2, column 1"
   OR NOT err MATCHES "Syntax error: Line 1, column 5"
   OR NOT err MATCHES "Runtime error: Line 1, column 7")
    message(FATAL_ERROR "REPL recovery failed: ${out} ${err}")
endif()

execute_process(COMMAND "${CLI}" session.txt RESULT_VARIABLE status ERROR_VARIABLE err)
if(NOT status EQUAL 1 OR NOT err MATCHES "Lexical error: Line 3, column 1")
    message(FATAL_ERROR "Invalid file: ${err}")
endif()
