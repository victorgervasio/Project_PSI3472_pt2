include_guard(GLOBAL)

# Register executable, optionally with an all-fitness runner.
# No run target is exposed for any individual fitness criterion.
function(flight_planner_register_executable target_name)
    if(NOT TARGET "${target_name}")
        message(FATAL_ERROR "Unknown executable: ${target_name}")
    endif()
    get_target_property(kind "${target_name}" TYPE)
    if(NOT kind STREQUAL "EXECUTABLE")
        message(FATAL_ERROR "${target_name} is not an executable")
    endif()

    get_property(already GLOBAL PROPERTY FLIGHT_PLANNER_RUNNABLES)
    if("${target_name}" IN_LIST already)
        message(FATAL_ERROR "${target_name} was registered twice")
    endif()
    set_property(GLOBAL APPEND PROPERTY FLIGHT_PLANNER_RUNNABLES "${target_name}")

    # The application can override this default by defining run-<app> first.
    # It is then guaranteed that the aggregate run target invokes that runner.
    if(NOT TARGET "run-${target_name}")
        separate_arguments(extra_args NATIVE_COMMAND "${FLIGHT_PLANNER_RUN_ARGS}")
        add_custom_target("run-${target_name}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${FLIGHT_PLANNER_RESULTS_DIR}"
            COMMAND "${CMAKE_COMMAND}" -E env
                    "FLIGHT_PLANNER_DATA_DIR=${FLIGHT_PLANNER_DATA_DIR}"
                    "FLIGHT_PLANNER_RESULTS_DIR=${FLIGHT_PLANNER_RESULTS_DIR}"
                    "$<TARGET_FILE:${target_name}>" ${extra_args}
            DEPENDS "${target_name}"
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            USES_TERMINAL VERBATIM
            COMMENT "Running ${target_name}")
    endif()
endfunction()

function(flight_planner_finalize_targets)
    get_property(runnables GLOBAL PROPERTY FLIGHT_PLANNER_RUNNABLES)
    if(runnables)
        set(run_targets)
        foreach(t IN LISTS runnables)
            list(APPEND run_targets "run-${t}")
        endforeach()
        add_custom_target(run DEPENDS ${run_targets})
    else()
        add_custom_target(run
            COMMAND "${CMAKE_COMMAND}" -E echo "No registered applications"
            VERBATIM)
    endif()

    if(BUILD_TESTING)
        get_property(test_targets GLOBAL PROPERTY FLIGHT_PLANNER_TEST_TARGETS)
        add_custom_target(check
            COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_BINARY_DIR}"
                    --output-on-failure -C "$<CONFIG>"
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL VERBATIM
            COMMENT "Running CTest")
        if(test_targets)
            add_dependencies(check ${test_targets})
        endif()
    else()
        add_custom_target(check
            COMMAND "${CMAKE_COMMAND}" -E echo "Tests disabled (BUILD_TESTING=OFF)"
            VERBATIM)
    endif()
endfunction()
