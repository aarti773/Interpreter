function(check_failure source expected)
    file(WRITE invalid.txt "${source}")
    execute_process(COMMAND "${CLI}" invalid.txt
        RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status STREQUAL "1" OR NOT out STREQUAL "" OR NOT err STREQUAL "${expected}\n")
        message(FATAL_ERROR "Unexpected result for ${source}: ${status} ${out} ${err}")
    endif()
endfunction()

# Parsing must finish before any statement in the file runs.
check_failure("print(1);\nlet n = ;" "Syntax error: Line 2, column 9: Expected expression")
check_failure("if (true) {" "Syntax error: Line 1, column 12: Expected '}' after block")
check_failure("print(1 / 0); print(2);" "Runtime error: Line 1, column 9: Division by zero")
check_failure("let a = [];\nprint(a[0]);" "Runtime error: Line 2, column 8: Index out of bounds")
check_failure("fun f(x) { return x; }\nf();" "Runtime error: Line 2, column 2: Expected 1 arguments, got 0")

execute_process(COMMAND "${CLI}" one two RESULT_VARIABLE status ERROR_VARIABLE err)
if(NOT status STREQUAL "2" OR NOT err MATCHES "Usage: interpreter")
    message(FATAL_ERROR "Unexpected command-line usage result: ${status} ${err}")
endif()
