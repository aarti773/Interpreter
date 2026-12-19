cmake_minimum_required(VERSION 3.14)
project(Interpreter LANGUAGES CXX)

add_executable(interpreter src/main.cpp)
target_compile_features(interpreter PRIVATE cxx_std_17)
set_target_properties(interpreter PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME startup COMMAND interpreter)
    set_tests_properties(startup PROPERTIES PASS_REGULAR_EXPRESSION "Interpreter")
endif()
