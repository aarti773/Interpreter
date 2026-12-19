cmake_minimum_required(VERSION 3.14)
project(Interpreter LANGUAGES CXX)

add_executable(interpreter src/main.cpp)
add_library(lexer src/lexer.cpp)
target_include_directories(lexer PUBLIC include)
target_compile_features(lexer PUBLIC cxx_std_17)
add_library(parser src/parser.cpp)
target_link_libraries(parser PUBLIC lexer)
target_link_libraries(interpreter PRIVATE parser)
set_target_properties(interpreter lexer parser PROPERTIES CXX_EXTENSIONS OFF)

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

    add_test(NAME startup COMMAND interpreter)
    set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "Interpreter")
endif()
