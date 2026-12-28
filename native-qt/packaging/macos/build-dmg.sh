#!/usr/bin/env bash
# Interstellar Console Qt (Qt 6) macOS DMG 生成スクリプト
#
# 使い方:
#   ./packaging/macos/build-dmg.sh /opt/homebrew/opt/qt
#   QT_DIR="$HOME/Qt/6.8.1/macos" ./packaging/macos/build-dmg.sh
#
# 前提ツール:
#   - CMake 3.21 以上（cpack を含む）
#   - Qt 6.4 以上（bin/macdeployqt を含む）
#   - Xcode Command Line Tools（Apple Clang / hdiutil）
#
# アイコンアセット（配置済み）:
#   packaging/macos/AppIcon.icns は配置済みであり、CMakeLists.txt
#   （MACOSX_BUNDLE_ICON_FILE / MACOSX_PACKAGE_LOCATION Resources）により
#   Interstellar Console Qt.app へ自動的に組み込まれます。
#
# macdeployqt と CPack DragNDrop の使い分け理由:
#   macdeployqt に -dmg を付けて実行し、さらに cpack -G DragNDrop を呼ぶと
#   DMG が二重生成されてしまう。本スクリプトでは macdeployqt を「-dmg なし」で
#   .app バンドルへの Qt framework / プラグイン同梱にのみ使い、DMG 作成は
#   cpack -G DragNDrop に一本化する。理由は以下の通り。
#     1. /Applications シンボリックリンク、README.md、LICENSE.Qt.txt を
#        DMG 直下にまとめて配置できる。
#     2. パッケージ名（InterstellarConsole-<version>-macos.dmg）と
#        ボリューム名を CMakeLists.txt で一元管理できる。
#     3. 将来的にコード署名（codesign）を macdeployqt と DMG 化の間に
#        差し込みやすい。

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NATIVE_QT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"

QT_DIR_INPUT="${1:-${QT_DIR:-}}"
if [[ -z "${QT_DIR_INPUT}" ]]; then
    echo "エラー: Qt のインストールパスを引数または環境変数 QT_DIR で指定してください。" >&2
    echo "例: $0 /opt/homebrew/opt/qt" >&2
    echo "例: QT_DIR=\"\$HOME/Qt/6.8.1/macos\" $0" >&2
    exit 1
fi

if [[ ! -d "${QT_DIR_INPUT}" ]]; then
    echo "エラー: 指定された Qt ディレクトリが存在しません: ${QT_DIR_INPUT}" >&2
    exit 1
fi
QT_DIR_ABS="$(cd "${QT_DIR_INPUT}" && pwd)"

MACDEPLOYQT="${QT_DIR_ABS}/bin/macdeployqt"
if [[ ! -x "${MACDEPLOYQT}" ]]; then
    echo "エラー: macdeployqt が見つかりません: ${MACDEPLOYQT}" >&2
    exit 1
fi

for cmd in cmake cpack; do
    if ! command -v "${cmd}" >/dev/null 2>&1; then
        echo "エラー: ${cmd} が PATH に見つかりません。" >&2
        exit 1
    fi
done

LICENSE_QT="${NATIVE_QT_DIR}/packaging/LICENSE.Qt.txt"
if [[ ! -f "${LICENSE_QT}" ]]; then
    echo "エラー: Qt ライセンス案内ファイルが見つかりません: ${LICENSE_QT}" >&2
    exit 1
fi

APP_ICON="${NATIVE_QT_DIR}/packaging/macos/AppIcon.icns"
if [[ ! -f "${APP_ICON}" ]]; then
    echo "エラー: macOS アプリアイコンが見つかりません: ${APP_ICON}" >&2
    exit 1
fi

BUILD_DIR="${NATIVE_QT_DIR}/build/macos"
APP_BUNDLE="${BUILD_DIR}/Interstellar Console Qt.app"

echo "[1/4] CMake configure（macos プリセット）..."
cmake -S "${NATIVE_QT_DIR}" --preset macos -DCMAKE_PREFIX_PATH="${QT_DIR_ABS}"

echo "[2/4] CMake build（macos プリセット）..."
cmake --build --preset macos

if [[ ! -d "${APP_BUNDLE}" ]]; then
    echo "エラー: .app バンドルが生成されませんでした: ${APP_BUNDLE}" >&2
    exit 1
fi

echo "[3/4] macdeployqt 実行（-dmg なし、Qt framework・プラグインを .app に同梱）..."
"${MACDEPLOYQT}" "${APP_BUNDLE}" -always-overwrite

echo "[4/4] CPack DragNDrop で DMG を生成（README.md / LICENSE.Qt.txt を同梱）..."
(
    cd "${BUILD_DIR}"
    cpack -G DragNDrop
)

DMG_FILE="$(find "${BUILD_DIR}" -maxdepth 1 -name 'InterstellarConsole-*-macos.dmg' | sort | tail -n 1)"
if [[ -z "${DMG_FILE}" || ! -f "${DMG_FILE}" ]]; then
    echo "エラー: 生成された DMG ファイルが見つかりません（${BUILD_DIR}）。" >&2
    exit 1
fi

SIZE_BYTES="$(wc -c < "${DMG_FILE}" | tr -d '[:space:]')"
SIZE_MB="$(awk -v b="${SIZE_BYTES}" 'BEGIN { printf "%.2f", b / 1048576 }')"

echo ""
echo "DMG の生成が完了しました:"
echo "  パス  : ${DMG_FILE}"
echo "  サイズ: ${SIZE_MB} MB (${SIZE_BYTES} bytes)"
echo "  同梱物: Interstellar Console Qt.app（AppIcon.icns 同梱）, Applications リンク, README.md, LICENSE.Qt.txt"
