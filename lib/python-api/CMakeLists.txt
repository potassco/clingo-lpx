# [[[source: src
set(ide_source_group "Source Files")
set(source-group
    "src/clingolpx.cc")
source_group("${ide_source_group}" FILES ${source-group})
set(source
    ${source-group})
# ]]]

if(TARGET Python::SABIModule)
    set(pyclingolpx_sabi USE_SABI 3.11)
else()
    set(pyclingolpx_sabi)
endif()
Python_add_library(pyclingo-lpx MODULE WITH_SOABI ${pyclingolpx_sabi} "${source}")
# FindPython may pick the abi3t suffix for Python 3.15 and later but the
# module targets abi3, which is only compatible with GIL-enabled builds
get_target_property(pyclingolpx_suffix pyclingo-lpx SUFFIX)
if(pyclingolpx_sabi AND pyclingolpx_suffix AND NOT Python_FREE_THREADED)
    string(REPLACE ".abi3t" ".abi3" pyclingolpx_suffix "${pyclingolpx_suffix}")
    set_target_properties(pyclingo-lpx PROPERTIES SUFFIX "${pyclingolpx_suffix}")
endif()
potassco_target_properties(TARGETS pyclingo-lpx FOLDER "lib" SUBDIR "python")
set_target_properties(pyclingo-lpx PROPERTIES OUTPUT_NAME "clingolpx")
target_link_libraries(pyclingo-lpx PRIVATE clingo-lpx clingo::clingo-cxx-api)
if(WIN32)
    # rely on CMake for linking instead of the pragma in pyconfig.h (Python 3.14+)
    target_compile_definitions(pyclingo-lpx PRIVATE Py_NO_LINK_LIB)
endif()

if(DEFINED SKBUILD)
    install(TARGETS pyclingo-lpx LIBRARY DESTINATION ".")
    if(CLINGOLPX_BUILD_SHARED)
        if(APPLE)
            set_target_properties(pyclingo-lpx PROPERTIES
                INSTALL_NAME_DIR "@loader_path")
        elseif(UNIX)
            set_target_properties(pyclingo-lpx
                PROPERTIES INSTALL_RPATH "$ORIGIN"
                BUILD_WITH_INSTALL_RPATH TRUE)
        endif()
    endif()
elseif(CLINGOLPX_INSTALL)
    set(python_install_dir "${PYCLINGOLPX_INSTALL_DIR}")
    if(python_install_dir STREQUAL "")
        set(site_args)
        if(PYCLINGOLPX_INSTALL STREQUAL "user")
            set(site_args --user)
        elseif(PYCLINGOLPX_INSTALL STREQUAL "prefix")
            set(site_args --prefix "${CMAKE_INSTALL_PREFIX}")
        endif()
        execute_process(
            COMMAND "${Python_EXECUTABLE}" "${CLINGOLPX_SOURCE_DIR}/cmake/python-site.py" ${site_args}
            OUTPUT_VARIABLE python_install_dir
            OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY)
    endif()
    file(TO_CMAKE_PATH "${python_install_dir}" python_install_dir)
    cmake_path(ABSOLUTE_PATH python_install_dir BASE_DIRECTORY "${CMAKE_INSTALL_PREFIX}" NORMALIZE)
    message(STATUS "Python module path: ${python_install_dir}")
    # NOTE: relative paths keep the installation relocatable; they can only be
    # used if the module is installed below the prefix
    cmake_path(IS_PREFIX CMAKE_INSTALL_PREFIX "${python_install_dir}" NORMALIZE is_below_prefix)
    set(pyclingolpx_rpath "${CMAKE_INSTALL_FULL_LIBDIR}")
    if(is_below_prefix)
        file(RELATIVE_PATH pyclingolpx_rpath "${python_install_dir}" "${CMAKE_INSTALL_FULL_LIBDIR}")
        string(PREPEND pyclingolpx_rpath "${rpath_origin}/")
        cmake_path(RELATIVE_PATH python_install_dir BASE_DIRECTORY "${CMAKE_INSTALL_PREFIX}")
    endif()
    if(rpath_origin)
        set_target_properties(pyclingo-lpx PROPERTIES INSTALL_RPATH "${pyclingolpx_rpath}")
    endif()
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/INSTALLER" "pip\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/METADATA" "Metadata-Version: 1.1\nName: clingo-lpx\nVersion: ${CLINGOLPX_VERSION}\n")
    install(
        FILES "${CMAKE_CURRENT_BINARY_DIR}/INSTALLER" "${CMAKE_CURRENT_BINARY_DIR}/METADATA"
        DESTINATION "${python_install_dir}/clingo_lpx-${CLINGOLPX_VERSION}.dist-info")
    install(TARGETS pyclingo-lpx LIBRARY DESTINATION "${python_install_dir}")
endif()

if(CLINGOLPX_BUILD_TESTS)
    set(pyclingolpx_depends pyclingo-lpx)
    if(TARGET pyclingo)
        # clingo is part of the same project
        set(pyclingo_file "$<TARGET_FILE:pyclingo>")
        set(pyclingo_dir "$<TARGET_FILE_DIR:pyclingo>")
        list(APPEND pyclingolpx_depends pyclingo)
    else()
        # NOTE: clingo does not export its Python module; the one installed together
        # with the library is preferred
        execute_process(
            COMMAND "${Python_EXECUTABLE}" "${CLINGOLPX_SOURCE_DIR}/cmake/python-site.py" --prefix "${clingo_DIR}/../../.."
            OUTPUT_VARIABLE pyclingo_dir OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY)
        execute_process(
            COMMAND "${Python_EXECUTABLE}" -c
                "import sys; sys.path.insert(0, sys.argv[1]); import importlib.util; print(importlib.util.find_spec('clingo').origin)"
                "${pyclingo_dir}"
            OUTPUT_VARIABLE pyclingo_file OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY)
        cmake_path(CONVERT "${pyclingo_file}" TO_CMAKE_PATH_LIST pyclingo_file NORMALIZE)
        cmake_path(GET pyclingo_file PARENT_PATH pyclingo_dir)
    endif()
    # NOTE: the tests have to be discovered again if one of the files changes
    set(pyclingolpx_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_app.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_solve.py")
    if(WIN32)
        # NOTE: python from conda-forge with more than one element in the path fails for whatever reason
        set(python_subdir "${CMAKE_BINARY_DIR}/bin/python/")
        get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
        if(is_multi_config)
            set(python_subdir "${python_subdir}$<CONFIG>/")
        endif()
        if(TARGET pyclingo)
            add_dependencies(pyclingo-lpx pyclingo)
        endif()
        add_custom_command(
            TARGET pyclingo-lpx POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${python_subdir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:pyclingo-lpx>" "${python_subdir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${pyclingo_file}" "${python_subdir}")
        pytest_discover_tests(
            test_pyclingo
            PYTHON_PATH_PREPEND "${python_subdir}"
            WORKING_DIRECTORY "tests"
            DEPENDS ${pyclingolpx_depends} ${pyclingolpx_tests})
    else()
        pytest_discover_tests(
            test_pyclingo
            PYTHON_PATH_PREPEND "$<TARGET_FILE_DIR:pyclingo-lpx>" "${pyclingo_dir}"
            LIBRARY_PATH_PREPEND "$<TARGET_FILE_DIR:clingo-lpx>" "$<TARGET_FILE_DIR:clingo::clingo>"
            WORKING_DIRECTORY "tests"
            DEPENDS ${pyclingolpx_depends} ${pyclingolpx_tests})
    endif()
endif()
