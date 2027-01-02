qt_add_library(gcs_core STATIC)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(gcs_core
    URI MiniGcs
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/MiniGcs
    SOURCES
        core/EditHistory.h core/EditHistory.cpp
        core/GcsCore.h core/GcsCore.cpp
        core/GeoCoordinate.h
        core/Language.h core/Language.cpp
        core/LinkManager.h core/LinkManager.cpp
        core/LinkWorker.h core/LinkWorker.cpp
        core/MapProjection.h core/MapProjection.cpp
        core/MissionFile.h core/MissionFile.cpp
        core/MissionModel.h core/MissionModel.cpp
        core/MissionPlanner.h core/MissionPlanner.cpp
        core/MissionTransfer.h core/MissionTransfer.cpp
        core/PolygonModel.h core/PolygonModel.cpp
        core/TelemetryRecorder.h core/TelemetryRecorder.cpp
        core/TelemetryReplayer.h core/TelemetryReplayer.cpp
        core/VehicleState.h core/VehicleState.cpp
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/components/AnalysisChart.qml
        qml/components/ArtificialHorizon.qml
        qml/components/BatteryIndicator.qml
        qml/components/CommandBar.qml
        qml/components/MapView.qml
        qml/components/NumberBox.qml
        qml/components/PanelColumn.qml
        qml/components/SectionLabel.qml
        qml/components/ShortcutList.qml
        qml/components/SignalIndicator.qml
        qml/components/StatusBar.qml
        qml/components/TelemetryGrid.qml
        qml/components/Toast.qml
        qml/components/WaypointList.qml
        qml/components/WaypointSelection.qml
        qml/panels/EventLog.qml
        qml/panels/MissionPanel.qml
        qml/panels/ReplayPanel.qml
)

target_include_directories(gcs_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(gcs_core PUBLIC gcs_common Qt6::Core Qt6::Network Qt6::Quick)

# New texts get into the file with: cmake --build build --target update_translations
qt_add_translations(gcs_core
    SOURCE_TARGETS gcs_core gcs_common
    TS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/i18n/mini-gcs_tr.ts
    LUPDATE_OPTIONS -locations none -no-obsolete
)

qt_add_executable(mini-gcs main.cpp)
target_compile_definitions(mini-gcs PRIVATE MINIGCS_VERSION="${PROJECT_VERSION}")
target_link_libraries(mini-gcs PRIVATE gcs_core gcs_coreplugin Qt6::Gui Qt6::Quick Qt6::QuickControls2)

set_target_properties(mini-gcs PROPERTIES
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.minigcs
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    WIN32_EXECUTABLE ON
)
