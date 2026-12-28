#!/usr/bin/env bash
# Interstellar Console Mac ネイティブ版（SwiftPM）の .app バンドル組み立て・DMG 生成スクリプト
# macOS 14 以降での実行を前提とする。途中生成物は一時ディレクトリに置き、DMG 以外を作業ツリーに残さない。

set -euo pipefail

# 既存の Interstellar Console（Tcl/Tk 版）と共存できるよう、バンドル名・表示名・
# 実行ファイル名・Bundle Identifier はすべて Native 付きの別名にする。
readonly APP_NAME="Interstellar Console Native"
readonly DISPLAY_NAME="Interstellar Console Native"
readonly EXECUTABLE_NAME="InterstellarConsoleNative"
# SwiftPM のターゲット名・製品名は内部名のため変更しない。ビルド成果物はこの名前で生成され、
# バンドル内へ EXECUTABLE_NAME の名前で配置する。
readonly SWIFT_PRODUCT_NAME="InterstellarConsole"
# 配布物（DMG）ファイル名は従来どおり変更しない
readonly DMG_BASENAME="InterstellarConsole"
readonly MIN_MACOS_VERSION="14.0"

# CFBundleIdentifier の既定値。
# ISCInfoServer.swift 内の DispatchQueue ラベル（jp.misato.interstellar-console-native.info-server）と
# 逆ドメイン表記を揃えている。別組織・別ドメインで配布する場合は環境変数 BUNDLE_IDENTIFIER または
# オプション --bundle-id で上書きすること。
readonly DEFAULT_BUNDLE_IDENTIFIER="jp.misato.interstellar-console-native"
readonly DEFAULT_VERSION="0.1.0"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PACKAGE_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
WORK_DIR=""

usage() {
    cat <<EOF
使い方: $(basename "$0") [オプション] [バージョン]

SwiftPM のリリースビルドから ${APP_NAME}.app を組み立て、配布用 DMG を生成します。

オプション:
  -v, --version <ver>     アプリバージョン（既定: ${DEFAULT_VERSION}、環境変数 VERSION でも指定可）
                          先頭に "v" が付く場合は自動的に取り除きます（例: v0.1.0 -> 0.1.0）
      --universal         arm64 と x86_64 の両方をビルドし、lipo で Universal バイナリ化
  -o, --output-dir <dir>  DMG の出力先ディレクトリ（既定: mac-native/dist、環境変数 OUTPUT_DIR）
      --bundle-id <id>    CFBundleIdentifier（既定: ${DEFAULT_BUNDLE_IDENTIFIER}、
                          環境変数 BUNDLE_IDENTIFIER でも指定可）
  -h, --help              このヘルプを表示して終了

主な環境変数:
  VERSION             アプリバージョン（--version 指定時はオプションを優先）
  BUILD_NUMBER        CFBundleVersion（既定: VERSION と同じ）
  CODESIGN_IDENTITY   Developer ID 証明書名。設定時は hardened runtime 付きで署名し、
                      未設定時は ad-hoc 署名（codesign --sign -）を行う
  NOTARY_PROFILE      xcrun notarytool store-credentials で登録したキーチェーンプロファイル名。
                      設定時のみ公証（notarytool submit --wait）と stapler を実行する
  NOTARY_KEYCHAIN     任意。CI の一時キーチェーン等を使う場合に --keychain として渡すパス
  APP_ICON_PATH       任意。組み込む .icns ファイルのパス（既定: packaging/AppIcon.icns）
  SWIFT_SCRATCH_PATH  任意。SwiftPM ビルドキャッシュの置き場所（既定: 一時ディレクトリ配下）
EOF
}

log() {
    printf '[build-dmg] %s\n' "$*"
}

warn() {
    printf '[build-dmg][警告] %s\n' "$*" >&2
}

die() {
    printf '[build-dmg][エラー] %s\n' "$*" >&2
    exit 1
}

cleanup() {
    if [[ -n "${WORK_DIR}" && -d "${WORK_DIR}" ]]; then
        rm -rf "${WORK_DIR}"
    fi
}

# XML のテキストノード向けに最小限のエスケープを行う
xml_escape() {
    local value="$1"
    value="${value//&/&amp;}"
    value="${value//</&lt;}"
    value="${value//>/&gt;}"
    value="${value//\"/&quot;}"
    value="${value//\'/&apos;}"
    printf '%s' "${value}"
}

# バージョン文字列の先頭 "v" を取り除く
normalize_version() {
    local raw="$1"
    printf '%s' "${raw#v}"
}

# Info.plist を生成する（Linux での単体検証から直接呼び出せるよう独立関数にしている）
# 引数:
#   $1: 出力ファイルパス
#   $2: CFBundleIdentifier
#   $3: CFBundleShortVersionString
#   $4: CFBundleVersion
#   $5: CFBundleIconFile（拡張子 .icns なしのベース名。アイコン無しなら空文字）
generate_info_plist() {
    local output_path="$1"
    local bundle_id="$2"
    local short_version="$3"
    local build_version="$4"
    local icon_name="${5:-}"

    local esc_display_name
    local esc_executable
    local esc_bundle_id
    local esc_short_version
    local esc_build_version
    local esc_min_macos
    local esc_icon_name

    esc_display_name="$(xml_escape "${DISPLAY_NAME}")"
    esc_executable="$(xml_escape "${EXECUTABLE_NAME}")"
    esc_bundle_id="$(xml_escape "${bundle_id}")"
    esc_short_version="$(xml_escape "${short_version}")"
    esc_build_version="$(xml_escape "${build_version}")"
    esc_min_macos="$(xml_escape "${MIN_MACOS_VERSION}")"

    local icon_entry=""
    if [[ -n "${icon_name}" ]]; then
        esc_icon_name="$(xml_escape "${icon_name}")"
        icon_entry="    <key>CFBundleIconFile</key>
    <string>${esc_icon_name}</string>
"
    fi

    cat >"${output_path}" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleDevelopmentRegion</key>
    <string>ja</string>
    <key>CFBundleDisplayName</key>
    <string>${esc_display_name}</string>
    <key>CFBundleExecutable</key>
    <string>${esc_executable}</string>
    <key>CFBundleIdentifier</key>
    <string>${esc_bundle_id}</string>
    <key>CFBundleInfoDictionaryVersion</key>
    <string>6.0</string>
    <key>CFBundleName</key>
    <string>${esc_display_name}</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>${esc_short_version}</string>
    <key>CFBundleVersion</key>
    <string>${esc_build_version}</string>
${icon_entry}    <key>LSApplicationCategoryType</key>
    <string>public.app-category.utilities</string>
    <key>LSMinimumSystemVersion</key>
    <string>${esc_min_macos}</string>
    <key>NSHighResolutionCapable</key>
    <true/>
    <key>NSPrincipalClass</key>
    <string>NSApplication</string>
    <!-- Stellarium RemoteControl（8090）や Remote モードの LAN 内 HTTP 通信を許可する -->
    <key>NSAppTransportSecurity</key>
    <dict>
        <key>NSAllowsLocalNetworking</key>
        <true/>
    </dict>
</dict>
</plist>
EOF
}

require_command() {
    local cmd="$1"
    command -v "${cmd}" >/dev/null 2>&1 || die "必要なコマンドが見つかりません: ${cmd}"
}

build_binary() {
    local universal="$1"
    local scratch_dir="$2"
    local dest_binary="$3"

    if [[ "${universal}" == "true" ]]; then
        log "Universal バイナリ（arm64 + x86_64）をビルドします..."

        swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}/arm64" \
            -c release \
            --arch arm64
        local arm64_bin_dir
        arm64_bin_dir="$(swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}/arm64" \
            -c release \
            --arch arm64 \
            --show-bin-path)"

        swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}/x86_64" \
            -c release \
            --arch x86_64
        local x86_64_bin_dir
        x86_64_bin_dir="$(swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}/x86_64" \
            -c release \
            --arch x86_64 \
            --show-bin-path)"

        local arm64_bin="${arm64_bin_dir}/${SWIFT_PRODUCT_NAME}"
        local x86_64_bin="${x86_64_bin_dir}/${SWIFT_PRODUCT_NAME}"
        [[ -f "${arm64_bin}" ]] || die "arm64 ビルド成果物が見つかりません: ${arm64_bin}"
        [[ -f "${x86_64_bin}" ]] || die "x86_64 ビルド成果物が見つかりません: ${x86_64_bin}"

        lipo -create "${arm64_bin}" "${x86_64_bin}" -output "${dest_binary}"
        log "Universal バイナリ結合完了: $(lipo -info "${dest_binary}")"
    else
        log "Apple Silicon（arm64）向けリリースビルドを実行します..."

        swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}" \
            -c release \
            --arch arm64
        local bin_dir
        bin_dir="$(swift build \
            --package-path "${PACKAGE_DIR}" \
            --scratch-path "${scratch_dir}" \
            -c release \
            --arch arm64 \
            --show-bin-path)"

        local built_bin="${bin_dir}/${SWIFT_PRODUCT_NAME}"
        [[ -f "${built_bin}" ]] || die "ビルド成果物が見つかりません: ${built_bin}"
        cp "${built_bin}" "${dest_binary}"
    fi

    chmod 755 "${dest_binary}"
}

sign_app_bundle() {
    local app_bundle="$1"
    local identity="${2:-}"

    if [[ -n "${identity}" ]]; then
        log "Developer ID 署名（hardened runtime 有効）を適用します..."
        codesign \
            --force \
            --deep \
            --options runtime \
            --timestamp \
            --sign "${identity}" \
            "${app_bundle}"
        codesign --verify --deep --strict --verbose=2 "${app_bundle}"
    else
        log "CODESIGN_IDENTITY が未設定のため ad-hoc 署名を適用します..."
        codesign --force --deep --sign - "${app_bundle}"
        codesign --verify --deep --strict "${app_bundle}"
    fi
}

notarize_and_staple_dmg() {
    local dmg_path="$1"
    local profile="${2:-}"
    local keychain="${3:-}"

    if [[ -z "${profile}" ]]; then
        log "NOTARY_PROFILE が未設定のため公証（notarization）をスキップします。"
        cat <<EOF
[build-dmg] 公証を行う場合は、事前に以下を実行してプロファイルを作成してください:
  xcrun notarytool store-credentials "<プロファイル名>" \\
    --apple-id "<Apple ID>" \\
    --team-id "<Team ID>" \\
    --password "<App 用パスワード>"
[build-dmg] その後、以下のように署名 ID とプロファイル名を指定して再実行してください:
  CODESIGN_IDENTITY="Developer ID Application: <名前> (<Team ID>)" \\
  NOTARY_PROFILE="<プロファイル名>" \\
  ./packaging/build-dmg.sh
EOF
        return 0
    fi

    log "Apple 公証サービスへ DMG を送信します（プロファイル: ${profile}）..."
    local notary_args=(
        submit "${dmg_path}"
        --keychain-profile "${profile}"
        --wait
    )
    if [[ -n "${keychain}" ]]; then
        notary_args+=(--keychain "${keychain}")
    fi

    xcrun notarytool "${notary_args[@]}"

    log "公証チケットを DMG へステープルします..."
    xcrun stapler staple "${dmg_path}"
    xcrun stapler validate "${dmg_path}"
}

main() {
    local version="${VERSION:-${DEFAULT_VERSION}}"
    local bundle_id="${BUNDLE_IDENTIFIER:-${DEFAULT_BUNDLE_IDENTIFIER}}"
    local output_dir="${OUTPUT_DIR:-${PACKAGE_DIR}/dist}"
    local universal="false"
    local positional_version=""

    while [[ $# -gt 0 ]]; do
        case "$1" in
            -v|--version)
                [[ $# -ge 2 ]] || die "$1 にはバージョン文字列を指定してください。"
                version="$2"
                shift 2
                ;;
            --universal)
                universal="true"
                shift
                ;;
            -o|--output-dir)
                [[ $# -ge 2 ]] || die "$1 には出力先ディレクトリを指定してください。"
                output_dir="$2"
                shift 2
                ;;
            --bundle-id)
                [[ $# -ge 2 ]] || die "$1 には Bundle Identifier を指定してください。"
                bundle_id="$2"
                shift 2
                ;;
            -h|--help)
                usage
                exit 0
                ;;
            --)
                shift
                break
                ;;
            -*)
                die "不明なオプションです: $1（--help で使い方を確認できます）"
                ;;
            *)
                if [[ -n "${positional_version}" ]]; then
                    die "位置引数（バージョン）は 1 つだけ指定できます: $1"
                fi
                positional_version="$1"
                shift
                ;;
        esac
    done

    if [[ -n "${positional_version}" ]]; then
        version="${positional_version}"
    fi

    version="$(normalize_version "${version}")"
    [[ -n "${version}" ]] || die "バージョン文字列が空です。"

    local build_number="${BUILD_NUMBER:-${version}}"
    local codesign_identity="${CODESIGN_IDENTITY:-}"
    local notary_profile="${NOTARY_PROFILE:-}"
    local notary_keychain="${NOTARY_KEYCHAIN:-}"
    local icon_path="${APP_ICON_PATH:-${SCRIPT_DIR}/AppIcon.icns}"

    # 以降の処理は macOS 専用
    if [[ "$(uname -s)" != "Darwin" ]]; then
        die "このスクリプトは macOS 専用です（現在の OS: $(uname -s)）。swift build / codesign / hdiutil が利用できる macOS 環境で実行してください。"
    fi

    require_command swift
    require_command codesign
    require_command hdiutil
    if [[ "${universal}" == "true" ]]; then
        require_command lipo
    fi
    if [[ -n "${notary_profile}" ]]; then
        require_command xcrun
        if [[ -z "${codesign_identity}" ]]; then
            die "NOTARY_PROFILE を指定する場合は CODESIGN_IDENTITY（Developer ID Application 証明書）の設定が必須です。ad-hoc 署名では Apple 公証を通過できません。"
        fi
    fi

    WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/isc-dmg.XXXXXX")"
    trap cleanup EXIT

    local scratch_dir="${SWIFT_SCRATCH_PATH:-${WORK_DIR}/swift-build}"
    local dmg_root="${WORK_DIR}/dmg-root"
    local app_bundle="${dmg_root}/${APP_NAME}.app"
    local contents_dir="${app_bundle}/Contents"
    local macos_dir="${contents_dir}/MacOS"
    local resources_dir="${contents_dir}/Resources"
    local info_plist="${contents_dir}/Info.plist"
    local dmg_name="${DMG_BASENAME}-${version}-macos.dmg"
    local tmp_dmg_path="${WORK_DIR}/${dmg_name}"
    local final_dmg_path="${output_dir}/${dmg_name}"

    log "ビルド設定: version=${version}, build=${build_number}, bundle_id=${bundle_id}, universal=${universal}"

    mkdir -p "${macos_dir}" "${resources_dir}"

    # 1. SwiftPM リリースビルドと実行ファイル配置
    build_binary "${universal}" "${scratch_dir}" "${macos_dir}/${EXECUTABLE_NAME}"

    # 2. PkgInfo とアプリアイコンの配置
    printf 'APPL????' >"${contents_dir}/PkgInfo"

    local icon_base_name=""
    if [[ -f "${icon_path}" ]]; then
        log "アプリアイコンを組み込みます: ${icon_path}"
        cp "${icon_path}" "${resources_dir}/AppIcon.icns"
        icon_base_name="AppIcon"
    else
        # 現行リポジトリには .icns アセットが未配置のため、アイコン無しで成立させる（将来課題）
        log "アプリアイコン（${icon_path}）が見つからないため、アイコン無しでバンドルを組み立てます（将来課題）。"
    fi

    # 3. Info.plist 生成と構文確認
    generate_info_plist "${info_plist}" "${bundle_id}" "${version}" "${build_number}" "${icon_base_name}"
    if command -v plutil >/dev/null 2>&1; then
        plutil -lint "${info_plist}" >/dev/null
        log "Info.plist の構文検証に成功しました。"
    fi

    # 4. コード署名
    sign_app_bundle "${app_bundle}" "${codesign_identity}"

    # 5. DMG ステージング（/Applications へのシンボリックリンク同梱）と生成
    ln -s /Applications "${dmg_root}/Applications"

    log "DMG を生成します: ${dmg_name}"
    hdiutil create \
        -volname "${DISPLAY_NAME} ${version}" \
        -srcfolder "${dmg_root}" \
        -ov \
        -format UDZO \
        -imagekey zlib-level=9 \
        "${tmp_dmg_path}"

    if [[ -n "${codesign_identity}" ]]; then
        log "DMG 自体にも Developer ID 署名を適用します..."
        codesign --force --timestamp --sign "${codesign_identity}" "${tmp_dmg_path}"
    fi

    mkdir -p "${output_dir}"
    mv -f "${tmp_dmg_path}" "${final_dmg_path}"

    # 6. 公証とステープル（NOTARY_PROFILE 設定時のみ）
    notarize_and_staple_dmg "${final_dmg_path}" "${notary_profile}" "${notary_keychain}"

    # 7. 成果物情報の表示
    local size_bytes
    local size_human
    size_bytes="$(wc -c <"${final_dmg_path}" | tr -d ' ')"
    size_human="$(du -h "${final_dmg_path}" | awk '{print $1}')"

    log "DMG の生成が完了しました。"
    log "出力パス: ${final_dmg_path}"
    log "ファイルサイズ: ${size_human} (${size_bytes} bytes)"
}

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
    main "$@"
fi
