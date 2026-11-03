qt_add_library(uav_sim_core STATIC
    VehicleSim.h VehicleSim.cpp
    SimLink.h SimLink.cpp
)

target_include_directories(uav_sim_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(uav_sim_core PUBLIC gcs_common Qt6::Core Qt6::Network)

qt_add_executable(uav-sim main.cpp)
target_compile_definitions(uav-sim PRIVATE MINIGCS_VERSION="${PROJECT_VERSION}")
target_link_libraries(uav-sim PRIVATE uav_sim_core)
