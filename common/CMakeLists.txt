qt_add_library(gcs_common STATIC
    protocol/Packet.h protocol/Packet.cpp
    protocol/Messages.h protocol/Messages.cpp
    geo/GeoUtils.h geo/GeoUtils.cpp
)

target_include_directories(gcs_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gcs_common PUBLIC Qt6::Core)
