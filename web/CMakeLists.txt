# [[[source: .
set(ide_source_group "Source Files")
set(source-group
    "main.cc")
source_group("${ide_source_group}" FILES ${source-group})
set(source
    ${source-group})
# ]]]

add_executable(clingo-lpx-web)
target_sources(clingo-lpx-web PRIVATE ${source})
potassco_target_properties(TARGETS clingo-lpx-web FOLDER exe SUBDIR web)
set_target_properties(clingo-lpx-web PROPERTIES OUTPUT_NAME clingo-lpx)
target_include_directories(clingo-lpx-web PRIVATE "${CLINGOLPX_SOURCE_DIR}/app/src")
target_link_libraries(clingo-lpx-web PRIVATE clingo-lpx clingo::clingo-cxx-api embind)
# NOTE: the default stack size of 64KB is too small for nested terms
target_link_options(clingo-lpx-web PRIVATE
    -sSTACK_SIZE=8MB
    -sMODULARIZE=1
    -sFORCE_FILESYSTEM=1
    -sEXPORTED_RUNTIME_METHODS=FS)

if(CLINGOLPX_BUILD_TESTS)
    add_test(NAME test_web COMMAND ${CMAKE_CROSSCOMPILING_EMULATOR}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cjs" "$<TARGET_FILE:clingo-lpx-web>" "${CLINGOLPX_SOURCE_DIR}/examples")
endif()
