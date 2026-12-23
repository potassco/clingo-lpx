# [[[source: src
set(ide_source_group "Source Files")
set(source-group
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cc")
source_group("${ide_source_group}" FILES ${source-group})
set(source
    ${source-group})
# ]]]

add_executable(clingo-lpx-app)
target_sources(clingo-lpx-app PRIVATE ${source})
clingolpx_target_properties(TARGETS clingo-lpx-app FOLDER exe TYPE default)
target_link_libraries(clingo-lpx-app PRIVATE clingo-lpx)
set_target_properties(clingo-lpx-app PROPERTIES OUTPUT_NAME clingo-lpx)

# NOTE: only available if clingo has been built with Python support
if(TARGET clingo::clingo-python)
    target_link_libraries(clingo-lpx-app PRIVATE clingo::clingo-python)
    target_compile_definitions(clingo-lpx-app PRIVATE CLINGOLPX_PYTHON_ENABLED)
endif()

if(CLINGOLPX_BUILD_TESTS)
    function(add_app_test name code output)
        add_test(NAME "test_app-${name}" COMMAND "${CMAKE_COMMAND}" "-DCODE=${code}" "-DOUTPUT=${output}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cmake" -- "$<TARGET_FILE:clingo-lpx-app>" ${ARGN})
    endfunction()
    set(tests "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    add_app_test(incmode 10 "x\\(3\\)=5.*Calls +: 4" "${tests}/incmode.lp")
    if(TARGET clingo::clingo-python)
        add_app_test(python 10 "x=9/2" "${tests}/python.lp")
        add_app_test(python-main 30 "^optimum 10[\r\n]+optimum 7[\r\n]+optimum 4[\r\n]+$"
            "${tests}/main.lp" 0 --objective=global --outf=3)
    endif()
endif()
