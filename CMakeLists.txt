cmake_minimum_required(VERSION 3.14)
project(lab3)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(lab3
    main.cpp
    main.h
    Structures.h
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(googletest-main)

enable_testing()

add_executable(test_lab3
    test.cpp
    main.h
    Structures.h
)

target_link_libraries(test_lab3 PRIVATE gtest)

add_test(NAME AllTests COMMAND test_lab3)