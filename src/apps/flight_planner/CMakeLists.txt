add_executable(flight_planner main.cpp)
target_link_libraries(flight_planner PRIVATE flight_planner_ga)

target_compile_options(flight_planner PRIVATE
    "$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>")

# The executable accepts one fitness criterion; this ONLY CMake runner
# launches it six times, in independent OS processes and output directories.
# There are NO per-criterion build/run targets.
add_custom_target(run-flight_planner
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/run_all_fitness.py"
            --executable "$<TARGET_FILE:flight_planner>"
            --results-dir "${FLIGHT_PLANNER_RESULTS_DIR}"
            --population "${FLIGHT_PLANNER_GA_POPULATION}"
            --generations "${FLIGHT_PLANNER_GA_GENERATIONS}"
            --seed "${FLIGHT_PLANNER_GA_SEED}"
            --jobs "${FLIGHT_PLANNER_GA_PROCESSES}"
            --individual "${FLIGHT_PLANNER_GA_INDIVIDUAL}"
            --run-args "${FLIGHT_PLANNER_RUN_ARGS}"
            --plot-script "${PROJECT_SOURCE_DIR}/scripts/plot_results.py"
            --python "${Python3_EXECUTABLE}"
    DEPENDS flight_planner
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL VERBATIM
    COMMENT "Running ALL six independent fitness criteria (parallel processes)")


# CMake creates run-flight_planner and adds this program to the 'run' target.
flight_planner_register_executable(flight_planner)
