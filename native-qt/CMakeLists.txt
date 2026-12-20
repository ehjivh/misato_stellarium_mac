cmake_minimum_required(VERSION 3.21)

project(InterstellarConsoleQt VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 本プロジェクトでは .ui / .qrc を使わないため AUTOMOC のみ有効化する
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Network)

# コア層（GUI 非依存：起動引数、設定、HTTP クライアント、内蔵 HTTP サーバ）
add_library(isc_core STATIC
    src/core/LaunchMode.h
    src/core/LaunchMode.cpp
    src/core/AppSettings.h
    src/core/AppSettings.cpp
    src/network/StellariumClient.h
    src/network/StellariumClient.cpp
    src/server/IscInfoServer.h
    src/server/IscInfoServer.cpp
)
target_include_directories(isc_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(isc_core PUBLIC Qt6::Core Qt6::Network)

if(MSVC)
    target_compile_options(isc_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(isc_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# UI 層（Qt Widgets）
add_library(isc_ui STATIC
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/PanelHelpers.h
    src/ui/PanelHelpers.cpp
    src/ui/GeneralPanel.h
    src/ui/GeneralPanel.cpp
    src/ui/ConstellationPanel.h
    src/ui/ConstellationPanel.cpp
    src/ui/SeasonalPanels.h
    src/ui/SeasonalPanels.cpp
    src/ui/SolarSystemPanel.h
    src/ui/SolarSystemPanel.cpp
    src/ui/ObjectsPanels.h
    src/ui/ObjectsPanels.cpp
    src/ui/GridLinesPanel.h
    src/ui/GridLinesPanel.cpp
    src/ui/ObjectInfoPanel.h
    src/ui/ObjectInfoPanel.cpp
    src/ui/ConfigPanel.h
    src/ui/ConfigPanel.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)
target_include_directories(isc_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(isc_ui PUBLIC isc_core Qt6::Widgets)

if(MSVC)
    target_compile_options(isc_ui PRIVATE /W4 /utf-8)
else()
    target_compile_options(isc_ui PRIVATE -Wall -Wextra -Wpedantic)
endif()

# アプリ本体（Windows では WIN32 実行ファイル、macOS では .app バンドル）
add_executable(interstellar-console WIN32 MACOSX_BUNDLE
    src/main.cpp
)
target_link_libraries(interstellar-console PRIVATE isc_ui)

if(MSVC)
    target_compile_options(interstellar-console PRIVATE /W4 /utf-8)
else()
    target_compile_options(interstellar-console PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(interstellar-console PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Interstellar Console"
    MACOSX_BUNDLE_GUI_IDENTIFIER "jp.misato.interstellar-console"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
)

# テスト
include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)

    add_executable(test_stellarium_client tests/test_stellarium_client.cpp)
    target_link_libraries(test_stellarium_client PRIVATE isc_core Qt6::Test)
    add_test(NAME test_stellarium_client COMMAND test_stellarium_client)

    add_executable(test_isc_info_server tests/test_isc_info_server.cpp)
    target_link_libraries(test_isc_info_server PRIVATE isc_core Qt6::Test)
    add_test(NAME test_isc_info_server COMMAND test_isc_info_server)

    add_executable(test_launch_mode tests/test_launch_mode.cpp)
    target_link_libraries(test_launch_mode PRIVATE isc_core Qt6::Test)
    add_test(NAME test_launch_mode COMMAND test_launch_mode)

    add_executable(test_mainwindow_smoke tests/test_mainwindow_smoke.cpp)
    target_link_libraries(test_mainwindow_smoke PRIVATE isc_ui Qt6::Test)
    add_test(NAME test_mainwindow_smoke COMMAND test_mainwindow_smoke)
    set_tests_properties(test_mainwindow_smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
