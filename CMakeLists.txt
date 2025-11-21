cmake_minimum_required(VERSION 3.14)

project(laba_3 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(run
    src/main.c
)

add_executable(child1
    src/child1.c
)

add_executable(child2
    src/child2.c
)