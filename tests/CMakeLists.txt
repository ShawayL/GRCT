add_executable(grid_connectivity_tests
    grid_connectivity_test.cpp
)

target_link_libraries(grid_connectivity_tests
    PRIVATE
        grct
        gtest_main
)

if(MSVC)
    target_compile_options(grid_connectivity_tests PRIVATE /utf-8)
endif()

add_test(NAME grid_connectivity_tests COMMAND grid_connectivity_tests)
