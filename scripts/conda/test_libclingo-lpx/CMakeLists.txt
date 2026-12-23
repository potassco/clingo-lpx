# Test that the libclingo-lpx package is complete without the other packages.
cmake_minimum_required(VERSION 3.22)
project(test-libclingo-lpx NONE)

file(TO_CMAKE_PATH "$ENV{PREFIX}" prefix)
# NOTE: this also checks that the files of all exported targets exist
find_package(clingo-lpx REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${prefix}" "${prefix}/Library")

get_target_property(include_dirs clingo-lpx::clingo-lpx INTERFACE_INCLUDE_DIRECTORIES)
find_file(header clingo-lpx.h NO_DEFAULT_PATH PATHS ${include_dirs})
if(NOT header)
    message(FATAL_ERROR "the header is missing")
endif()
