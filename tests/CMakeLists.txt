# Unit tests are their own CMake executable targets; they are not included
# among runnable APPLICATIONS. Add tests/test_*.cpp as they are implemented.
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp")

foreach(test_source IN LISTS TEST_SOURCES)
    get_filename_component(test_name "${test_source}" NAME_WE)
    add_executable("${test_name}" "${test_source}")
    target_link_libraries("${test_name}" PRIVATE flight_planner_core)
    add_test(NAME "${test_name}" COMMAND "${test_name}")
    set_property(GLOBAL APPEND PROPERTY FLIGHT_PLANNER_TEST_TARGETS "${test_name}")
endforeach()
