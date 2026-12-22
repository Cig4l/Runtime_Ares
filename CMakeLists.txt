cmake_minimum_required(VERSION 3.25)

project(RuntimeAres LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

add_executable(runtime
    main.cpp
)
target_include_directories(runtime PRIVATE ${CMAKE_SOURCE_DIR})
target_include_directories(runtime SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/third_party)

enable_testing()

add_executable(runtime_tests
    tests/main.cpp
    tests/TestRunner.cpp
)
target_include_directories(runtime_tests PRIVATE ${CMAKE_SOURCE_DIR})
target_include_directories(runtime_tests SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/third_party)

add_test(NAME runtime_tests COMMAND runtime_tests)
