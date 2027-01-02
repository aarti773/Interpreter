function(check_example name expected)
    set(input_args)
    if(ARGC GREATER 2)
        file(WRITE "${name}-input.txt" "${ARGV2}")
        set(input_args INPUT_FILE "${name}-input.txt")
    endif()
    execute_process(COMMAND "${CLI}" "${CMAKE_CURRENT_LIST_DIR}/../examples/${name}.txt"
        ${input_args} RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status EQUAL 0 OR NOT out STREQUAL expected OR err)
        message(FATAL_ERROR "${name} failed: ${out} ${err}")
    endif()
endfunction()

check_example(fibonacci "0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n")
check_example(factorial "120\n")
check_example(scopes "outer\ninner\nouter\nglobal\n")
check_example(greeting "What is your name?\nHello, Grace Hopper!\n" "Grace Hopper\n")
check_example(greeting "What is your name?\nHello, visitor!\n" "\n")
check_example(greeting "What is your name?\nHello, visitor!\n" "")
check_example(counter "1\n2\n11\n3\n")
check_example(arrays "[12, 20, 15]\nTotal: 47\n")
check_example(primes "2\n3\n5\n7\n11\n13\n17\n19\n23\n")
check_example(nested-loops "[1, 2, 3]\n[2, 4, 6]\n[3, 6, 9]\n")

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

file(WRITE multiline.txt [=[let values = [
    10, 20, // ]
    30
];
print(
    values[1] + values[2]
);
print([1, 2);
print(values[0]);
let bad = ; {
print(values[1]);
for (let i = 0;
     i < 2;
     i = i + 1) print(i);
]=])
execute_process(COMMAND "${CLI}" INPUT_FILE multiline.txt
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT status EQUAL 0 OR NOT out MATCHES " 50\n" OR NOT out MATCHES "> 10\n"
   OR NOT out MATCHES "> 20\n" OR NOT out MATCHES " 0\n1\n"
   OR NOT err MATCHES "Syntax error: Line 1, column 11"
   OR NOT err MATCHES "Syntax error: Line 1, column 12")
    message(FATAL_ERROR "Multiline recovery failed: ${out} ${err}")
endif()

file(WRITE unfinished.txt "print(\n42")
execute_process(COMMAND "${CLI}" INPUT_FILE unfinished.txt
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT status EQUAL 1 OR NOT err MATCHES "Syntax error: Line 2, column 3")
    message(FATAL_ERROR "Unexpected EOF diagnostic: ${status} ${err}")
endif()

file(WRITE read.txt "print(input()); print(input());")
file(WRITE names.txt "Grace Hopper\n")
execute_process(COMMAND "${CLI}" read.txt INPUT_FILE names.txt
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT status EQUAL 0 OR NOT out STREQUAL "Grace Hopper\nnull\n" OR err)
    message(FATAL_ERROR "File input failed: ${out} ${err}")
endif()
