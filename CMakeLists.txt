cmake_minimum_required(VERSION 3.10)
project(phonebook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Bibliothèque commune (tout sauf main.cpp)
file(GLOB_RECURSE LIB_SOURCES src/*.cpp)
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
add_library(phonebook_lib ${LIB_SOURCES})

# Programme principal
add_executable(phonebook src/main.cpp)
target_link_libraries(phonebook phonebook_lib)

# Tests
foreach(t test_validator test_storage test_phonebook)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} phonebook_lib)
endforeach()
