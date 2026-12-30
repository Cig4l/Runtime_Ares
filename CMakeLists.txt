cmake_minimum_required(VERSION 3.25)

project(RuntimeAres LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(runtime_core STATIC
    infra/ConfigLoader.cpp
    infra/EventLoop.cpp
    infra/FileDescriptor.cpp
    infra/LineBuffer.cpp
    infra/Signals.cpp
    ports/outbounds/Logger.cpp
    adapter/outbounds/FileLogger.cpp
    adapter/outbounds/MemoryLogger.cpp
)
target_include_directories(runtime_core PUBLIC ${CMAKE_SOURCE_DIR})
target_include_directories(runtime_core SYSTEM PUBLIC ${CMAKE_SOURCE_DIR}/third_party)

add_executable(runtime
    main.cpp
)
target_link_libraries(runtime PRIVATE runtime_core)

enable_testing()

add_executable(runtime_tests
    tests/main.cpp
    tests/TestPipe.cpp
    tests/TestRunner.cpp
    tests/JsonLibraryTests.cpp
    tests/ConfigLoaderTests.cpp
    tests/LoggerTests.cpp
    tests/FileDescriptorTests.cpp
    tests/LineBufferTests.cpp
    tests/EventLoopTests.cpp
)
target_link_libraries(runtime_tests PRIVATE runtime_core)

add_test(NAME runtime_tests COMMAND runtime_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(runtime_tests PROPERTIES TIMEOUT 60)
