cmake_minimum_required(VERSION 3.21)

# macOS の最小対応バージョンを project() より前に既定設定する
if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "最小対応 macOS バージョン")
endif()

project(InterstellarConsoleQt VERSION 0.1.0 LANGUAGES CXX)

if(APPLE)
    set(ISC_MACOS_MIN_VERSION "${CMAKE_OSX_DEPLOYMENT_TARGET}")
else()
    set(ISC_MACOS_MIN_VERSION "12.0")
endif()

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
    MACOSX_BUNDLE_COPYRIGHT "Copyright Misato Observatory"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in"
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

# ------------------------------------------------------------------------------
# インストールルールと CPack パッケージ設定
# 注意: CPack 単体では Qt 本体の DLL / framework / プラグインは同梱されない。
#       Windows は windeployqt、macOS は macdeployqt を先に実行してから
#       cpack を呼ぶ前提（packaging/ 配下のスクリプトを参照）。
# ------------------------------------------------------------------------------
if(APPLE)
    install(TARGETS interstellar-console
        BUNDLE DESTINATION .
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION .
    )
elseif(WIN32)
    install(TARGETS interstellar-console
        RUNTIME DESTINATION bin
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION .
    )
    set(ISC_WINDEPLOY_DIR "${CMAKE_BINARY_DIR}/windeploy"
        CACHE PATH "windeployqt の出力先ディレクトリ（存在する場合のみ CPack へ同梱）")
    # windeployqt 実行前でも configure / テストが通るよう OPTIONAL とする
    install(DIRECTORY "${ISC_WINDEPLOY_DIR}/"
        DESTINATION bin
        OPTIONAL
    )
else()
    install(TARGETS interstellar-console
        RUNTIME DESTINATION bin
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION share/doc/interstellar-console
    )
endif()

set(CPACK_PACKAGE_NAME "InterstellarConsole")
set(CPACK_PACKAGE_VENDOR "Misato Observatory")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Interstellar Console (Qt 6) - Misato Observatory")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "InterstellarConsole")
# CMake 3.23+ / macOS 12+ における hdiutil udifrez 非推奨警告・エラーを回避する
set(CPACK_DMG_SLA_USE_RESOURCE_FILE_LICENSE OFF)

if(WIN32)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$")
        set(ISC_WIN_ARCH "arm64")
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(ISC_WIN_ARCH "x64")
    else()
        set(ISC_WIN_ARCH "x86")
    endif()
    set(CPACK_PACKAGE_FILE_NAME "InterstellarConsole-${PROJECT_VERSION}-windows-${ISC_WIN_ARCH}")

    find_program(ISC_MAKENSIS_EXECUTABLE NAMES makensis)
    if(ISC_MAKENSIS_EXECUTABLE)
        set(CPACK_GENERATOR "NSIS")
    else()
        message(STATUS "makensis が見つからないため、既定の CPack ジェネレータを ZIP に設定します（NSIS 導入後に cpack -G NSIS を利用可能）。")
        set(CPACK_GENERATOR "ZIP")
    endif()

    # NSIS 設定（makensis 未導入時でも定義しておき、cpack -G NSIS 明示指定時に適用する）
    # CPack 標準の NSIS.template.in には MUI_LANGUAGE "English" と "Japanese" の両方が
    # 組み込まれており、Windows の表示言語に応じて英語／日本語が自動選択される。
    set(CPACK_NSIS_PACKAGE_NAME "Interstellar Console")
    set(CPACK_NSIS_DISPLAY_NAME "Interstellar Console")
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_NSIS_EXECUTABLES_DIRECTORY "bin")
    set(CPACK_PACKAGE_EXECUTABLES "interstellar-console" "Interstellar Console")
    # 任意のデスクトップショートカット（NSIS.InstallOptions.ini のチェックボックスで切替）
    set(CPACK_CREATE_DESKTOP_LINKS "interstellar-console")
    # InstallOptions ページを表示してデスクトップショートカット選択を有効化する
    # （PATH 追加ラジオボタンの既定値は「追加しない」）
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_UNINSTALL_NAME "Uninstall")
    set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
    set(CPACK_NSIS_MUI_FINISHPAGE_RUN "interstellar-console.exe")
    set(CPACK_NSIS_MENU_LINKS
        "README.md" "README"
        "LICENSE.Qt.txt" "Qt License Notice"
    )
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt")
    # CPack 既定の NSIS テンプレートは ANSI モードで処理されるため、UTF-8 日本語の
    # ライセンス画面表示での文字化けを避け、同梱ファイルとスタートメニューで参照する
    set(CPACK_NSIS_IGNORE_LICENSE_PAGE ON)
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_PACKAGE_FILE_NAME "InterstellarConsole-${PROJECT_VERSION}-macos")
    set(CPACK_DMG_VOLUME_NAME "Interstellar Console")
    set(CPACK_DMG_FORMAT "UDZO")
    set(CPACK_DMG_DISABLE_APPLICATIONS_SYMLINK OFF)
else()
    set(CPACK_GENERATOR "TGZ")
    set(CPACK_PACKAGE_FILE_NAME "InterstellarConsole-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}")
endif()

# ------------------------------------------------------------------------------
# Windows MSIX マニフェスト雛形設定
# 注意:
#   - ISC_MSIX_PUBLISHER は署名証明書の Subject と完全一致が必須。
#   - ISC_MSIX_VERSION は MSIX 仕様上 4 桁（Major.Minor.Build.Revision）が必須。
#   - 非 Windows 環境でも XML 妥当性検証ができるよう、ここで展開ファイルを生成する。
# ------------------------------------------------------------------------------
if(WIN32)
    set(_ISC_DEFAULT_MSIX_ARCH "${ISC_WIN_ARCH}")
else()
    set(_ISC_DEFAULT_MSIX_ARCH "x64")
endif()

set(ISC_MSIX_IDENTITY_NAME "MisatoObservatory.InterstellarConsole"
    CACHE STRING "MSIX Identity の Name（Store 提出時は Partner Center 割当値に合わせる）")
set(ISC_MSIX_PUBLISHER "CN=Misato Observatory"
    CACHE STRING "MSIX Identity の Publisher（署名証明書の Subject と完全一致が必須）")
set(ISC_MSIX_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}.0"
    CACHE STRING "MSIX Identity の Version（Major.Minor.Build.Revision の 4 桁形式）")
set(ISC_MSIX_PROCESSOR_ARCHITECTURE "${_ISC_DEFAULT_MSIX_ARCH}"
    CACHE STRING "MSIX Identity の ProcessorArchitecture（x64 / arm64 / x86）")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/msix/AppxManifest.xml.in"
    "${CMAKE_BINARY_DIR}/packaging/msix/AppxManifest.xml"
    @ONLY
)

include(CPack)
