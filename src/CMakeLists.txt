# Core C++ sources only. Application entry points live in src/apps/<app>/.
# This prevents a second main.cpp from accidentally entering the core library.
file(GLOB_RECURSE FLIGHT_PLANNER_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cxx")

if(FLIGHT_PLANNER_CORE_SOURCES)
    add_library(flight_planner_core STATIC ${FLIGHT_PLANNER_CORE_SOURCES})
    target_include_directories(flight_planner_core PUBLIC "${PROJECT_SOURCE_DIR}/include")
    target_link_libraries(flight_planner_core PUBLIC gapp::gapp)
    target_compile_features(flight_planner_core PUBLIC cxx_std_20)
else()
    # The scaffold contains no core implementation files yet.
    add_library(flight_planner_core INTERFACE)
    target_include_directories(flight_planner_core INTERFACE "${PROJECT_SOURCE_DIR}/include")
    target_link_libraries(flight_planner_core INTERFACE gapp::gapp)
    target_compile_features(flight_planner_core INTERFACE cxx_std_20)
endif()

add_subdirectory(apps)
