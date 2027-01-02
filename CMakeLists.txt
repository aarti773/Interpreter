cmake_minimum_required(VERSION 3.14)
project(Interpreter LANGUAGES CXX)

add_executable(interpreter src/main.cpp)
add_library(lexer src/lexer.cpp)
target_include_directories(lexer PUBLIC include)
target_compile_features(lexer PUBLIC cxx_std_17)
add_library(parser src/parser.cpp)
target_link_libraries(parser PUBLIC lexer)
add_library(evaluator src/evaluator.cpp)
target_link_libraries(evaluator PUBLIC lexer)
target_link_libraries(interpreter PRIVATE parser evaluator)
if(MINGW)
    target_link_options(interpreter PRIVATE -static)
endif()
set_target_properties(interpreter lexer parser evaluator PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(lexer_tests tests/lexer_tests.cpp)
    target_link_libraries(lexer_tests PRIVATE lexer)
    add_test(NAME lexer_tests COMMAND lexer_tests)

    add_executable(ast_tests tests/ast_tests.cpp)
    target_link_libraries(ast_tests PRIVATE lexer)
    add_test(NAME ast_tests COMMAND ast_tests)

    add_executable(parser_tests tests/parser_tests.cpp)
    target_link_libraries(parser_tests PRIVATE parser)
    add_test(NAME parser_tests COMMAND parser_tests)

    add_executable(evaluator_tests tests/evaluator_tests.cpp)
    target_link_libraries(evaluator_tests PRIVATE parser evaluator)
    add_test(NAME evaluator_tests COMMAND evaluator_tests)

    add_executable(statement_tests tests/statement_tests.cpp)
    target_link_libraries(statement_tests PRIVATE parser evaluator)
    add_test(NAME statement_tests COMMAND statement_tests)
    set_tests_properties(statement_tests PROPERTIES TIMEOUT 10
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

    add_test(NAME cli_tests COMMAND ${CMAKE_COMMAND}
        -DCLI=$<TARGET_FILE:interpreter> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake)
    add_test(NAME error_tests COMMAND ${CMAKE_COMMAND}
        -DCLI=$<TARGET_FILE:interpreter> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/errors.cmake)
    set_tests_properties(cli_tests error_tests PROPERTIES TIMEOUT 15)
endif()
