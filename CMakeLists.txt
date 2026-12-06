cmake_minimum_required(VERSION 3.21)
project(psi3472_flight_planner VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds are disabled. Use: cmake -S . -B build/Release")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Runtime configuration belongs to CMake, not the Makefile's executable recipes.
set(FLIGHT_PLANNER_DATA_DIR "${PROJECT_SOURCE_DIR}/data"
    CACHE PATH "Flight planner input data directory")
set(FLIGHT_PLANNER_RESULTS_DIR "${CMAKE_BINARY_DIR}/results"
    CACHE PATH "Flight planner output directory")
set(FLIGHT_PLANNER_RUN_ARGS ""
    CACHE STRING "Optional legacy positional arguments: population generations seed [results_dir] [individual]")

# Parameters are shared by all SIX independent single-objective GA runs.
# They can be overridden with CMAKE_FLAGS="-DFLIGHT_PLANNER_GA_...=...".
set(FLIGHT_PLANNER_GA_POPULATION 64 CACHE STRING "Population size for each fitness")
set(FLIGHT_PLANNER_GA_GENERATIONS 200 CACHE STRING "Generation count for each fitness")
set(FLIGHT_PLANNER_GA_SEED 42 CACHE STRING "Common PRNG seed for the six fitness runs")
set(FLIGHT_PLANNER_GA_PROCESSES 6 CACHE STRING "Maximum simultaneous GA processes (1 through 6)")
set(FLIGHT_PLANNER_GA_INDIVIDUAL OFF CACHE BOOL "Export individual passenger itineraries")

find_package(Python3 COMPONENTS Interpreter REQUIRED)

# Names of runnable targets are registered in src/.../CMakeLists.txt, never Make.
include("${PROJECT_SOURCE_DIR}/cmake/ProjectTargets.cmake")

# GAPP is built and installed by the Makefile's ensure-gapp prerequisite.
# Consume that exact prefix, never an unrelated system-wide GAPP package.
set(GAPP_INSTALL_DIR "${PROJECT_SOURCE_DIR}/build/lib/cpp/gapp/install/${CMAKE_BUILD_TYPE}"
    CACHE PATH "Prefix containing the locally installed GAPP CMake package")

find_package(gapp CONFIG QUIET
    PATHS "${GAPP_INSTALL_DIR}"
    NO_DEFAULT_PATH)
if(NOT gapp_FOUND OR NOT TARGET gapp::gapp)
    message(FATAL_ERROR
        "An installed GAPP package was not found under ${GAPP_INSTALL_DIR}.\n"
        "Run 'make' or 'make ensure-gapp' to prepare it first,\n"
        "or pass -DGAPP_INSTALL_DIR=/path/to/an/existing/gapp/install.")
endif()

# CTest is always managed from the root; GAPP's tests remain switched off.
include(CTest)

add_subdirectory(src)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# Aggregate CMake 'run' and 'check' targets are finalized only after all
# subdirectories have declared and registered their executable targets.
flight_planner_finalize_targets()

# 'make plot' only plots, and discovers results/fitness_1 through fitness_6.
add_custom_target(plot
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/plot_results.py"
            --dir "${FLIGHT_PLANNER_RESULTS_DIR}"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    USES_TERMINAL VERBATIM
    COMMENT "Plotting existing flight-planner results for all six fitnesses")

message(STATUS "Application build configuration: ${CMAKE_BUILD_TYPE}")
message(STATUS "GAPP installation: ${GAPP_INSTALL_DIR}")
message(STATUS "Six-fitness output root: ${FLIGHT_PLANNER_RESULTS_DIR}")
message(STATUS "Parallel experiment processes: ${FLIGHT_PLANNER_GA_PROCESSES}")
