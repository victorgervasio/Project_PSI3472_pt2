add_executable(flight_planner main.cpp)
target_link_libraries(flight_planner PRIVATE flight_planner_core)

target_compile_options(flight_planner PRIVATE
    "$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>")

# CMake creates run-flight_planner and adds this program to the 'run' target.
flight_planner_register_executable(flight_planner)
