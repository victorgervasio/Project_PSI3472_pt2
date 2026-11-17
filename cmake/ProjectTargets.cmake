include_guard(GLOBAL)

# Register an existing executable target for CMake-controlled execution.
# Usage (in any CMakeLists.txt):
#   add_executable(my_program main.cpp)
#   target_link_libraries(my_program PRIVATE flight_planner_core)
#   flight_planner_register_executable(my_program)
# This creates 'run-my_program' and enrolls it in the aggregate 'run' target.
function(flight_planner_register_executable target_name)
    if(NOT TARGET "${target_name}")
        message(FATAL_ERROR "Cannot register unknown executable target: ${target_name}")
    endif()

    get_target_property(target_type "${target_name}" TYPE)
    if(NOT target_type STREQUAL "EXECUTABLE")
        message(FATAL_ERROR "${target_name} is not an executable")
    endif()

    get_property(runnables GLOBAL PROPERTY FLIGHT_PLANNER_RUNNABLES)
    if("${target_name}" IN_LIST runnables)
        message(FATAL_ERROR "Executable ${target_name} was registered twice")
    endif()
    set_property(GLOBAL APPEND PROPERTY FLIGHT_PLANNER_RUNNABLES "${target_name}")

    # Support CLI strings such as '--seed 42 --output "my file.csv"'.
    separate_arguments(run_args NATIVE_COMMAND "${FLIGHT_PLANNER_RUN_ARGS}")

    add_custom_target("run-${target_name}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${FLIGHT_PLANNER_RESULTS_DIR}"
        COMMAND "${CMAKE_COMMAND}" -E env
                "FLIGHT_PLANNER_DATA_DIR=${FLIGHT_PLANNER_DATA_DIR}"
                "FLIGHT_PLANNER_RESULTS_DIR=${FLIGHT_PLANNER_RESULTS_DIR}"
                "$<TARGET_FILE:${target_name}>" ${run_args}
        DEPENDS "${target_name}"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        USES_TERMINAL
        VERBATIM
        COMMENT "Running ${target_name}")
endfunction()

# Called once, from the top-level CMakeLists.txt, after add_subdirectory(...).
function(flight_planner_finalize_targets)
    get_property(runnables GLOBAL PROPERTY FLIGHT_PLANNER_RUNNABLES)
    separate_arguments(run_args NATIVE_COMMAND "${FLIGHT_PLANNER_RUN_ARGS}")

    # Commands in the single aggregate target run one after another, rather
    # than launching multiple executables concurrently and racing on outputs.
    set(run_commands)
    foreach(target_name IN LISTS runnables)
        list(APPEND run_commands
            COMMAND "${CMAKE_COMMAND}" -E echo "==> Running ${target_name}"
            COMMAND "${CMAKE_COMMAND}" -E env
                    "FLIGHT_PLANNER_DATA_DIR=${FLIGHT_PLANNER_DATA_DIR}"
                    "FLIGHT_PLANNER_RESULTS_DIR=${FLIGHT_PLANNER_RESULTS_DIR}"
                    "$<TARGET_FILE:${target_name}>" ${run_args})
    endforeach()

    if(runnables)
        add_custom_target(run
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${FLIGHT_PLANNER_RESULTS_DIR}"
            ${run_commands}
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            USES_TERMINAL VERBATIM
            COMMENT "Running all registered executables (sequentially)")
        add_dependencies(run ${runnables})
    else()
        add_custom_target(run
            COMMAND "${CMAKE_COMMAND}" -E echo "No runnable executables registered"
            VERBATIM)
    endif()

    if(BUILD_TESTING)
        get_property(test_targets GLOBAL PROPERTY FLIGHT_PLANNER_TEST_TARGETS)
        add_custom_target(check
            COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}"
                    --output-on-failure -C "$<CONFIG>"
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL VERBATIM
            COMMENT "Running project tests with CTest")
        if(test_targets)
            add_dependencies(check ${test_targets})
        endif()
    else()
        add_custom_target(check
            COMMAND "${CMAKE_COMMAND}" -E echo
                    "Tests were disabled at configure time (BUILD_TESTING=OFF)"
            VERBATIM)
    endif()
endfunction()
