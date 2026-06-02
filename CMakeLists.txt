cmake_minimum_required(VERSION 3.15)
project(DocGenerator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(doc_generator ${SOURCES})

if (MSVC)
    target_compile_options(doc_generator PRIVATE /W4)
else()
    target_compile_options(doc_generator PRIVATE -Wall -Wextra -Wpedantic)
endif()
