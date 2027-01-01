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
    src/core/StellariumCommands.h
    src/core/StellariumCommands.cpp
    src/core/DateMediaCommands.h
    src/core/DateMediaCommands.cpp
    src/core/Phase4Commands.h
    src/core/Phase4Commands.cpp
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
    src/ui/Phase4Services.h
    src/ui/Phase4Services.cpp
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
    src/ui/DatePanel.h
    src/ui/DatePanel.cpp
    src/ui/MediaPanel.h
    src/ui/MediaPanel.cpp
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
set(ISC_APP_SOURCES
    src/main.cpp
)
if(WIN32)
    # Windows 実行ファイルへアイコン（Navigator: icon48_b.ico 由来）を埋め込む
    # アイコン素材が未配置の間は、アイコンなしでビルドを通す
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/appicon.ico")
        list(APPEND ISC_APP_SOURCES packaging/windows/appicon.rc)
    else()
        message(WARNING "appicon.ico が未配置のため、アイコンなしでビルドします")
    endif()
elseif(APPLE)
    # macOS .app バンドルの Contents/Resources/ へアイコンを配置する
    # アイコン素材が未配置の間は、アイコンなしでビルドを通す
    set(ISC_MACOS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/AppIcon.icns")
    if(EXISTS "${ISC_MACOS_ICON}")
        set_source_files_properties("${ISC_MACOS_ICON}" PROPERTIES
            MACOSX_PACKAGE_LOCATION "Resources"
        )
        list(APPEND ISC_APP_SOURCES "${ISC_MACOS_ICON}")
        set(ISC_MACOS_ICON_FILE "AppIcon.icns")
    else()
        message(WARNING "AppIcon.icns が未配置のため、アイコンなしでビルドします: ${ISC_MACOS_ICON}")
        set(ISC_MACOS_ICON_FILE "")
    endif()
endif()

add_executable(interstellar-console-qt WIN32 MACOSX_BUNDLE
    ${ISC_APP_SOURCES}
)
target_link_libraries(interstellar-console-qt PRIVATE isc_ui)

# .rc コンパイル時に C++ 用フラグ（/W4 /utf-8 や -Wall 等）が rc.exe / windres へ渡らないよう限定する
if(MSVC)
    target_compile_options(interstellar-console-qt PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4;/utf-8>)
else()
    target_compile_options(interstellar-console-qt PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>)
endif()

# 既存の Interstellar Console（Tcl/Tk 版）および Mac ネイティブ版と共存できるよう、
# 実行ファイル名・バンドル名・Bundle Identifier はすべて Qt 付きの別名にする。
set_target_properties(interstellar-console-qt PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Interstellar Console Qt"
    MACOSX_BUNDLE_GUI_IDENTIFIER "jp.misato.interstellar-console-qt"
    MACOSX_BUNDLE_ICON_FILE "${ISC_MACOS_ICON_FILE}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "Copyright Misato Observatory"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in"
)

if(APPLE)
    # .app バンドルのフォルダ名も表示名に合わせる（実行ファイル名は CFBundleExecutable へ自動反映）
    set_target_properties(interstellar-console-qt PROPERTIES
        OUTPUT_NAME "Interstellar Console Qt"
    )
endif()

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

    add_executable(test_phase2_commands tests/test_phase2_commands.cpp)
    target_link_libraries(test_phase2_commands PRIVATE isc_core Qt6::Test)
    add_test(NAME test_phase2_commands COMMAND test_phase2_commands)

    add_executable(test_phase3_commands tests/test_phase3_commands.cpp)
    target_link_libraries(test_phase3_commands PRIVATE isc_core Qt6::Test)
    add_test(NAME test_phase3_commands COMMAND test_phase3_commands)

    add_executable(test_phase4_commands tests/test_phase4_commands.cpp)
    target_link_libraries(test_phase4_commands PRIVATE isc_core Qt6::Test)
    add_test(NAME test_phase4_commands COMMAND test_phase4_commands)

    # テスト側の日本語文字列リテラルをUTF-8として解釈させる（MSVC既定のコードページ解釈で化けるため）
    foreach(isc_test_target
            test_stellarium_client test_isc_info_server test_launch_mode
            test_mainwindow_smoke test_phase2_commands test_phase3_commands
            test_phase4_commands)
        if(MSVC)
            target_compile_options(${isc_test_target} PRIVATE /utf-8)
        endif()
    endforeach()
endif()

# ------------------------------------------------------------------------------
# インストールルールと CPack パッケージ設定
# 注意: CPack 単体では Qt 本体の DLL / framework / プラグインは同梱されない。
#       Windows は windeployqt、macOS は macdeployqt を先に実行してから
#       cpack を呼ぶ前提（packaging/ 配下のスクリプトを参照）。
# ------------------------------------------------------------------------------
if(APPLE)
    install(TARGETS interstellar-console-qt
        BUNDLE DESTINATION .
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION .
    )
elseif(WIN32)
    install(TARGETS interstellar-console-qt
        RUNTIME DESTINATION bin
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION .
    )
    # 起動モード別ショートカットおよびインストーラ表示用のアイコン（青・金・銀・桃）
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_b.ico"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_g.ico"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_s.ico"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_p.ico"
        DESTINATION icons
    )
    set(ISC_WINDEPLOY_DIR "${CMAKE_BINARY_DIR}/windeploy"
        CACHE PATH "windeployqt の出力先ディレクトリ（存在する場合のみ CPack へ同梱）")
    # windeployqt 実行前でも configure / テストが通るよう OPTIONAL とする
    install(DIRECTORY "${ISC_WINDEPLOY_DIR}/"
        DESTINATION bin
        OPTIONAL
    )
else()
    install(TARGETS interstellar-console-qt
        RUNTIME DESTINATION bin
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt"
        DESTINATION share/doc/interstellar-console-qt
    )
endif()

set(CPACK_PACKAGE_NAME "InterstellarConsoleQt")
set(CPACK_PACKAGE_VENDOR "Misato Observatory")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Interstellar Console Qt (Qt 6) - Misato Observatory")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "InterstellarConsoleQt")
# CPackConfig.cmake 書き出し時に \ や $ や " を自動エスケープさせ、
# ブラケット引数 [[...]] の NSIS スクリプトをそのまま project.nsi へ展開する
set(CPACK_VERBATIM_VARIABLES YES)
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
    set(CPACK_NSIS_PACKAGE_NAME "Interstellar Console Qt")
    set(CPACK_NSIS_DISPLAY_NAME "Interstellar Console Qt")
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_NSIS_EXECUTABLES_DIRECTORY "bin")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_b.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icons/icon48_b.ico")
    set(CPACK_NSIS_INSTALLED_ICON_NAME [[icons\icon48_b.ico]])
    set(CPACK_NSIS_CONTACT "Misato Observatory")
    # 従来の CPACK_PACKAGE_EXECUTABLES / CPACK_CREATE_DESKTOP_LINKS / CPACK_NSIS_MODIFY_PATH は
    # 単一ショートカット生成が下の CPACK_NSIS_EXTRA_INSTALL_COMMANDS で作成する
    # 4 モード別ショートカット（isc_qt_navigator / isc_qt_dome / isc_qt_gui / isc_qt_remote）と
    # 重複するため整理・削除し、モード別ショートカットに一本化している。
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_UNINSTALL_NAME "Uninstall")
    set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
    set(CPACK_NSIS_MUI_FINISHPAGE_RUN "interstellar-console-qt.exe")
    set(CPACK_NSIS_MENU_LINKS
        "README.md" "README"
        "LICENSE.Qt.txt" "Qt License Notice"
    )
    # 日本語メッセージを文字化けなく扱うため Unicode インストーラを有効化し、
    # 完了画面にみさと天文台への連絡案内（日英併記）を表示する。
    set(CPACK_NSIS_DEFINES [[
  Unicode true
  !define MUI_FINISHPAGE_TEXT "インストールが完了しました。$\r$\nわからない事や不具合があれば、遠慮せずに みさと天文台へご連絡ください。$\r$\n$\r$\nSetup complete!$\r$\nIf you have any questions or encounter any problems, please do not hesitate to contact Misato Observatory."
]])
    # セミコロン区切りリスト（"INPUTCHARSET;UTF8"）にすると CPack が 2 要素目の UTF8 にも
    # オプション記号 / を自動付与して /INPUTCHARSET /UTF8 に壊れてしまうため単一文字列で指定する。
    set(CPACK_NSIS_EXECUTABLE_PRE_ARGUMENTS "/INPUTCHARSET UTF8")
    # インストール前の前提条件チェック（日英併記）:
    #   (a) Windows 10（ビルド 10240）未満ならエラー表示して中止する。
    #   (b) C:\Program Files\Stellarium が無い場合は警告のみ表示（Yes=続行 / No=中止）。
    #       ネイティブ版は Stellarium の scripts 配下へ配置しないため中止を強制しない。
    set(CPACK_NSIS_EXTRA_PREINSTALL_COMMANDS [[
  ; Windows 10 (build 10240) 未満のチェック（64bit レジストリビューを参照）
  SetRegView 64
  ClearErrors
  ReadRegStr $R0 HKLM "SOFTWARE\Microsoft\Windows NT\CurrentVersion" "CurrentBuildNumber"
  SetRegView 32
  IfErrors isc_winver_ok
  StrCmp $R0 "" isc_winver_ok
  IntCmp $R0 10240 isc_winver_ok isc_winver_too_old isc_winver_ok
isc_winver_too_old:
  MessageBox MB_OK|MB_ICONSTOP "このソフトウェアは Windows 10 以降が必要です。セットアップを中止します。$\r$\n$\r$\nWindows 10 or later is required. Setup will be aborted." /SD IDOK
  Abort
isc_winver_ok:

  ; Stellarium 前提条件（25.4-qt5 / 全ユーザー / 既定インストール先）の警告確認
  IfFileExists "C:\Program Files\Stellarium\*.*" isc_stel_ok
  MessageBox MB_YESNO|MB_ICONEXCLAMATION "Stellarium が既定のインストール先 (C:\Program Files\Stellarium) に見つかりませんでした。$\r$\nInterstellar Console Qt は Stellarium (25.4-qt5 / For all users / 既定のインストール先) の利用を前提としています。$\r$\nこのままインストールを続行しますか？$\r$\n$\r$\nStellarium was not found in the default folder (C:\Program Files\Stellarium).$\r$\nInterstellar Console Qt assumes Stellarium (25.4-qt5 / For all users / default path).$\r$\nDo you want to continue installation?" /SD IDYES IDYES isc_stel_ok
  Abort
isc_stel_ok:
]])
    # デスクトップとスタートメニューに 4 モード別のショートカットを作成する（アイコンは本家準拠、名称は Tcl 版ランチャーと衝突しない Qt 付き）
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS [[
  SetOutPath "$INSTDIR\bin"
  CreateDirectory "$SMPROGRAMS\Interstellar Console Qt"
  CreateShortCut "$DESKTOP\isc_qt_navigator.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode navi" "$INSTDIR\icons\icon48_b.ico" 0
  CreateShortCut "$DESKTOP\isc_qt_dome.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode dome" "$INSTDIR\icons\icon48_g.ico" 0
  CreateShortCut "$DESKTOP\isc_qt_gui.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode gui" "$INSTDIR\icons\icon48_s.ico" 0
  CreateShortCut "$DESKTOP\isc_qt_remote.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode remote" "$INSTDIR\icons\icon48_p.ico" 0
  CreateShortCut "$SMPROGRAMS\Interstellar Console Qt\isc_qt_navigator.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode navi" "$INSTDIR\icons\icon48_b.ico" 0
  CreateShortCut "$SMPROGRAMS\Interstellar Console Qt\isc_qt_dome.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode dome" "$INSTDIR\icons\icon48_g.ico" 0
  CreateShortCut "$SMPROGRAMS\Interstellar Console Qt\isc_qt_gui.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode gui" "$INSTDIR\icons\icon48_s.ico" 0
  CreateShortCut "$SMPROGRAMS\Interstellar Console Qt\isc_qt_remote.lnk" "$INSTDIR\bin\interstellar-console-qt.exe" "--mode remote" "$INSTDIR\icons\icon48_p.ico" 0
  SetOutPath "$INSTDIR"
]])
    # アンインストール時に 4 モード別のショートカットおよびフォルダを削除する
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS [[
  Delete "$DESKTOP\isc_qt_navigator.lnk"
  Delete "$DESKTOP\isc_qt_dome.lnk"
  Delete "$DESKTOP\isc_qt_gui.lnk"
  Delete "$DESKTOP\isc_qt_remote.lnk"
  Delete "$SMPROGRAMS\Interstellar Console Qt\isc_qt_navigator.lnk"
  Delete "$SMPROGRAMS\Interstellar Console Qt\isc_qt_dome.lnk"
  Delete "$SMPROGRAMS\Interstellar Console Qt\isc_qt_gui.lnk"
  Delete "$SMPROGRAMS\Interstellar Console Qt\isc_qt_remote.lnk"
  RMDir "$SMPROGRAMS\Interstellar Console Qt"
]])
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/packaging/LICENSE.Qt.txt")
    # LICENSE.Qt.txt は BOM なし UTF-8 のため、ライセンス画面表示での文字化けを避け、
    # ライセンス画面を省略して同梱ファイルとスタートメニューのリンクで参照する
    set(CPACK_NSIS_IGNORE_LICENSE_PAGE ON)
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_PACKAGE_FILE_NAME "InterstellarConsole-${PROJECT_VERSION}-macos")
    set(CPACK_DMG_VOLUME_NAME "Interstellar Console Qt")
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

set(ISC_MSIX_IDENTITY_NAME "MisatoObservatory.InterstellarConsoleQt"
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
