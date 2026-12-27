if(CLINGOLPX_MATH_LIBRARY STREQUAL "imath" OR DEFINED SKBUILD OR EMSCRIPTEN)
    set(_CLINGOLPX_MATH_LIBRARY "imath")
elseif(CLINGOLPX_MATH_LIBRARY STREQUAL "auto")
    find_package(FLINT)
    if(FLINT_FOUND)
        set(_CLINGOLPX_MATH_LIBRARY "flint")
    else()
        set(_CLINGOLPX_MATH_LIBRARY "imath")
    endif()
elseif(CLINGOLPX_MATH_LIBRARY STREQUAL "flint")
    find_package(FLINT REQUIRED)
    set(_CLINGOLPX_MATH_LIBRARY "flint")
else()
    message(FATAL_ERROR "unknown math library")
endif()

add_library(clingo-lpx-math INTERFACE)
potassco_target_properties(TARGETS clingo-lpx-math TYPE extra)
if(_CLINGOLPX_MATH_LIBRARY STREQUAL "imath")
    # NOTE: A static clingo also contains imath. To link both statically into
    # one program, keep this copy at the same version and configuration (e.g.,
    # USE_32BIT_WORDS) as clingo's; the linker picks one copy for both.
    # The name imath is already taken if clingo is part of the same project.
    add_library(clingo-lpx-imath STATIC)
    potassco_target_properties(TARGETS clingo-lpx-imath TYPE extra)
    target_sources(clingo-lpx-imath PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/imath/imath.c
        ${CMAKE_CURRENT_SOURCE_DIR}/imath/imrat.c)
    target_include_directories(clingo-lpx-imath PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/imath>")
    set_target_properties(clingo-lpx-imath PROPERTIES
        POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(clingo-lpx-math INTERFACE clingo-lpx-imath)
    target_compile_definitions(clingo-lpx-math INTERFACE CLINGOLPX_USE_IMATH)
else()
    target_link_libraries(clingo-lpx-math INTERFACE FLINT::FLINT)
    target_compile_definitions(clingo-lpx-math INTERFACE CLINGOLPX_USE_FLINT)
    if(CLINGOLPX_INSTALL AND NOT CLINGOLPX_BUILD_SHARED)
        install(FILES "${PROJECT_SOURCE_DIR}/cmake/FindFLINT.cmake"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/clingo-lpx")
        set(CLINGOLPX_CONFIG_FLINT ON PARENT_SCOPE)
    endif()
endif()
add_library(math::math ALIAS clingo-lpx-math)

if(CLINGOLPX_BUILD_TESTS)
    if(NOT TARGET Catch2::Catch2WithMain)
        if(CLINGOLPX_USE_LOCAL_CATCH)
            set(CATCH_BUILD_STATIC_LIBRARY ON CACHE INTERNAL "" FORCE)
            add_subdirectory(catch)
        else()
            find_package(Catch2 3.1 REQUIRED)
        endif()
        include(CTest)
        include(Catch)
    endif()
    if(CLINGOLPX_BUILD_PYTHON)
        list(APPEND CMAKE_MODULE_PATH
            "${CMAKE_CURRENT_SOURCE_DIR}/pytest-cmake/cmake")
        find_package(Pytest 8.0.0 REQUIRED)
    endif()
endif()
