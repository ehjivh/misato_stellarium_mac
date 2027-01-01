import Foundation

/// initialSettings.isc.txt から読み込む config.ini 準備用パラメータ
struct InitialSettingsValues: Equatable, Sendable {
    var appLanguage: String = "system"
    var flagSaveAppLanguage: Bool = false
    var skyCulture: String = "japanese_misato-art"
}

/// config.ini 変換結果
struct ConfigIniPrepareResult: Equatable, Sendable {
    var outputText: String
    var changed: Bool = false
    var stellariumVersion: String = "unknown"
    var stellariumMajorVersion: Int = -1
    var appendedItems: [String] = []
}

/// black-mask "w,h,x,y" のパース結果
struct BlackMaskSpec: Equatable, Sendable {
    var valid: Bool = false
    var width: Int = 0
    var height: Int = 0
    var x: Int = 0
    var y: Int = 0
    var errorMessage: String = ""
}

/// date-monitor_conf.txt の設定値（既定値は date-monitor.tcl 準拠）
struct DateMonitorConfig: Equatable, Sendable {
    var fontSize: Int = 24
    var radiusForPlacingChars: Double = 1630.0
    var angleBetweenTwoChars: Double = 1.2
    var radiusForShadow: Double = 1.5
    var angleForShadow: Double = 0.07
    var orientationA: Int = -1
    var posXScreenA: Int = 50
    var posYScreenA: Int = 100
    var orientationB: Int = -1
    var posXScreenB: Int = 50
    var posYScreenB: Int = 100
    var ignoredSourceLines: [String] = []
}

/// list_host.txt の 1 エントリ
struct RemoteHostEntry: Identifiable, Equatable, Sendable {
    let id: Int
    var hostname: String
    var port0: UInt16 = 8090
    var port1: UInt16 = 8091
    var description: String = ""
}

/// list_host.txt のパース結果
struct HostListParseResult: Equatable, Sendable {
    var entries: [RemoteHostEntry] = []
    var invalidLineCount: Int = 0
}

/// Dome 方角切替コマンド生成結果
struct DomeAzimuthCommandResult: Equatable, Sendable {
    var valid: Bool = false
    var command: String = ""
    var normalizedAzimuth: Double = 0.0
    var errorMessage: String = ""
}

/// 時計オーバーレイの動作モード
enum ClockMode: String, CaseIterable, Equatable, Sendable {
    case off
    case a
    case b
    case ab
    case grid
}

/// ウィンドウ制御アクション
enum WindowAction: Equatable, Sendable {
    case maximize
    case minimize
    case restore
}

/// 外部プロセス実行用のコマンド仕様（実行自体は行わない）
struct CommandSpec: Equatable, Sendable {
    var program: String = ""
    var arguments: [String] = []
    var errorMessage: String = ""

    var isValid: Bool {
        !program.isEmpty && errorMessage.isEmpty
    }
}

/// フェーズ4の純粋関数群（Foundation のみ依存・副作用なし）
enum Phase4Commands {
    static let defaultAzChangeDuration: Int = 5
    static let defaultStellariumExecutablePath: String = "/Applications/Stellarium.app/Contents/MacOS/stellarium"

    private struct OrbitColorEntry {
        let key: String
        let formattedLine: String
        let expectedValue: String
    }

    /// isc-prepare.tcl 準拠の軌道色 9 件（major < 25 のみ追記）
    private static let orbitColorEntries: [OrbitColorEntry] = [
        OrbitColorEntry(key: "earth_orbit_color",   formattedLine: "earth_orbit_color   = 0.0,0.5,1.0", expectedValue: "0.0,0.5,1.0"),
        OrbitColorEntry(key: "jupiter_orbit_color", formattedLine: "jupiter_orbit_color = 0.3,0.2,0.0", expectedValue: "0.3,0.2,0.0"),
        OrbitColorEntry(key: "mars_orbit_color",    formattedLine: "mars_orbit_color    = 0.4,0.1,0.1", expectedValue: "0.4,0.1,0.1"),
        OrbitColorEntry(key: "mercury_orbit_color", formattedLine: "mercury_orbit_color = 0.3,0.7,1.0", expectedValue: "0.3,0.7,1.0"),
        OrbitColorEntry(key: "moon_orbits_color",   formattedLine: "moon_orbits_color   = 0.5,0.5,0.5", expectedValue: "0.5,0.5,0.5"),
        OrbitColorEntry(key: "neptune_orbit_color", formattedLine: "neptune_orbit_color = 0.0,0.0,0.8", expectedValue: "0.0,0.0,0.8"),
        OrbitColorEntry(key: "saturn_orbit_color",  formattedLine: "saturn_orbit_color  = 0.3,0.3,0.2", expectedValue: "0.3,0.3,0.2"),
        OrbitColorEntry(key: "uranus_orbit_color",  formattedLine: "uranus_orbit_color  = 0.0,0.1,0.7", expectedValue: "0.0,0.1,0.7"),
        OrbitColorEntry(key: "venus_orbit_color",   formattedLine: "venus_orbit_color   = 1.0,0.7,0.3", expectedValue: "1.0,0.7,0.3")
    ]

    /// transl.ja.tcl / transl.en.tcl 準拠の主要ラベル 1 対 1 双方向変換テーブル
    private static let uiTranslationPairs: [(ja: String, en: String)] = [
        // Selection タブ
        ("一般", "General"),
        ("星座 春", "Spring"),
        ("星座 夏", "Summer"),
        ("星座 秋", "Autumn"),
        ("星座 冬", "Winter"),
        ("天体", "Obj"),
        ("情報", "Info"),
        ("設定", "Conf"),

        // 上部 GUI バー / 状態バー / 共通
        ("終", "Exit"),
        ("日時", "Date"),
        ("編集", "Edit"),
        ("フォルダを開く", "Open Folder"),
        ("外部Editor", "Ext.Editor"),
        ("クリップボードへコピー", "Copy to Clipboard"),
        ("キャンセル", "Cancel"),
        ("接続", "Connect"),
        ("閉じる", "Close"),
        ("再読込", "Refresh"),
        ("全Off", "AL.Off"),
        ("保存", "Save"),
        ("モード:", "Mode:"),

        // General
        ("初期設定", "Initialize"),
        ("時刻レート", "Time Rate"),
        ("太陽系・光害", "Light Pollution"),
        ("大気", "Atmosphere"),
        ("天の川 光量", "Milky Way Intensity"),
        ("星表現（絶対）", "StarScl:Abs"),
        ("星表現（相対）", "StarScl:Rel"),
        ("星表現:絶対", "StarScl:Abs"),
        ("星表現:相対", "StarScl:Rel"),
        ("流星群名", "Meteor Mkr"),
        ("流星 ZHR", "Meteor ZHR"),
        ("方角", "Cardinal"),
        ("風景（透）", "Land. Tr"),
        ("風景(透)", "Land. Tr"),
        ("場所", "Loc."),
        ("最小FPS", "Min.FPS"),
        ("方角切替", "Change Azim."),
        ("方角切替（Dome モード）", "Change Azim. (Dome)"),
        ("秒", "S"),
        ("時計", "Clock"),
        ("調整", "Adj."),

        // Constellation
        ("星座名称", "Con.Labels"),
        ("星座線", "Constel.Lines"),
        ("星座絵", "Constel.Art"),
        ("星座境界線", "Con.Boundaries"),
        ("アステリズム名称", "Asterism Labels"),
        ("アステリズム", "Asterism"),
        ("星座 選択", "Select Constel."),
        ("黄道帯", "Zodiac"),
        ("恒星 名称", "Stellar Labels"),
        ("名称個別", "Individual Labels"),

        // Solar System
        ("太陽系 表示", "Solar System"),
        ("太陽系 天体名称", "Object Labels"),
        ("太陽系 名称", "Object Labels"),
        ("軌道", "Orbits"),
        ("地球 軌道", "Earth Orbit"),
        ("天体 表示サイズ", "Object Scale"),

        // Grid Lines
        ("座標線 表示", "Grid Lines"),
        ("高度方位", "Azimuthal Grid"),
        ("黄経/黄緯", "Ecliptic Grid"),
        ("黄道", "Ecliptic Line"),
        ("赤経/赤緯", "Equator Grid"),
        ("天の赤道", "Equator Line"),
        ("太陽 日周運動", "Sun Diurnal Motion"),
        ("銀経/銀緯", "Galactic Grid"),
        ("銀河面", "Galactic Equator"),

        // Objects
        ("星雲/星団 一覧", "DSO List"),
        ("位置表示", "Show Hints"),
        ("カタログ選択", "Select a Catalog"),
        ("ヒント", "Hints"),
        ("ラベル", "Labels"),
        ("天体 個別", "Obj.Individual"),
        ("星雲/星団写真表示", "Show DSO Photos"),
        ("写真表示", "Show DSO Photos"),
        ("リセット", "Reset"),
        ("マーカー", "Marker"),
        ("天体選択", "Select Object"),
        ("移動&ズーム(度)", "Move&Zoom (deg)"),
        ("視野円(度)", "FOV (deg)"),

        // Object Info
        ("main/status 要約", "main/status Summary"),
        ("selectioninfo（整形済み）", "selectioninfo (Formatted)"),
        ("生 JSON（GET /api/main/status）", "Raw JSON (GET /api/main/status)"),
        ("アプリ動作ログ", "Application Log"),

        // Config & フェーズ4操作
        ("設定ファイル編集", "Edit Config Files"),
        ("ネイティブ接続・サーバ設定", "Connection & Server Settings"),
        ("接続・表示設定 (Qt 版)", "Connection & Display (Qt)"),
        ("システム操作 (明示実行)", "System Actions (Manual)"),
        ("設定を保存", "Save Settings"),
        ("設定を保存・適用", "Save & Apply"),
        ("既定値に戻す", "Reset to Defaults"),
        ("起動モード", "Launch Mode"),
        ("起動モード既定", "Default Mode"),
        ("UI言語", "UI Language"),
        ("ホスト追従", "Sync Host Mode"),
        ("常駐スケジューラを有効化", "Enable Scheduler"),
        ("起動時にconfig.iniを準備", "Prepare config.ini on Startup"),
        ("Stellariumプロセスを管理", "Manage Stellarium Process"),
        ("Stellarium実行ファイル", "Stellarium Executable"),
        ("黒マスク (w,h,x,y)", "Black Mask (w,h,x,y)"),
        ("config.ini準備を実行", "Prepare config.ini"),
        ("Stellarium起動", "Launch Stellarium"),
        ("Stellarium終了", "Kill Stellarium"),
        ("ウィンドウ最大化", "Maximize Window"),
        ("ウィンドウ最小化", "Minimize Window"),
        ("ウィンドウ復帰", "Restore Window"),
        ("黒マスク表示/非表示", "Toggle Black Mask"),
        ("起動 / 再起動", "Start / Restart"),
        ("停止", "Stop"),
        ("自動起動", "Auto Start"),
        ("Large GUI を使用", "Use Large GUI"),

        // Remote 接続先選択
        ("接続先を選んでください", "Select a Remote Host"),

        // 待機・終了メニュー
        ("全終了", "Exit All"),
        ("Navi/Dome切替", "Switch Navi/Dome"),
        ("GUI再起動", "Restart GUI"),
        ("Screen最小化", "Hide Screen"),
        ("GUI最小化", "Hide GUI"),
        ("操作へ戻る", "Return to Operations"),

        // DatePanel / MediaPanel
        ("スクリーン日時", "Screen DateTime"),
        ("スクリーンUTC", "Screen UTC"),
        ("天文薄明", "Astron.Twilight"),
        ("即送信", "Immediat"),
        ("取消", "Cancl"),
        ("コンパクト表示", "Shrink"),
        ("PC日付時刻", "PC DateTime"),
        ("薄明・月明・光害を制御", "Twilight/Poll. Ctrl"),
        ("朝薄明で太陽系ON", "Turn Sol.Sys ON when Astr.Dawn"),
        ("ユーザ時刻送信", "Send User's Time"),
        ("本日日付も送信", "Send with Today's Date"),
        ("画像選択", "Select Images"),
        ("1つだけ表示", "Show only one image")
    ]

    private static let jaToEnMap: [String: String] = {
        var map: [String: String] = [:]
        for pair in uiTranslationPairs where map[pair.ja] == nil {
            map[pair.ja] = pair.en
        }
        return map
    }()

    private static let enToJaMap: [String: String] = {
        var map: [String: String] = [:]
        for pair in uiTranslationPairs where map[pair.en] == nil {
            map[pair.en] = pair.ja
        }
        return map
    }()

    // MARK: - UI 言語

    /// UI 言語文字列を "ja" または "en" に正規化する（未知値は "ja"）
    static func normalizeUILanguage(_ raw: String) -> String {
        raw.trimmingCharacters(in: .whitespacesAndNewlines).lowercased() == "en" ? "en" : "ja"
    }

    /// 主要 UI ラベルの ja <-> en 双方向変換（未知文字列はそのまま返す）
    static func translateUIText(_ text: String, targetLang: String) -> String {
        let lang = targetLang.trimmingCharacters(in: .whitespacesAndNewlines).lowercased()
        if lang == "en" {
            return jaToEnMap[text] ?? text
        }
        if lang == "ja" {
            return enToJaMap[text] ?? text
        }
        return text
    }

    /// 辞書に登録されている文字列かどうかを返す
    static func hasUITranslation(_ text: String) -> Bool {
        jaToEnMap[text] != nil || enToJaMap[text] != nil
    }

    // MARK: - config.ini 準備（isc-prepare.tcl 準拠）

    /// initialSettings.isc.txt の内容をパースする
    static func parseInitialSettingsText(_ content: String) -> InitialSettingsValues {
        var values = InitialSettingsValues()
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let trimmed = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if trimmed.isEmpty || trimmed.hasPrefix("#") {
                continue
            }
            let cols = trimmed.split(separator: ",", omittingEmptySubsequences: false)
            guard cols.count >= 2 else { continue }
            let key = cols[0].trimmingCharacters(in: .whitespaces)
            let val = cols[1].trimmingCharacters(in: .whitespaces)
            guard !val.isEmpty else { continue }

            switch key {
            case "AppLanguage":
                values.appLanguage = val
            case "FlagSaveAppLanguage":
                values.flagSaveAppLanguage = (val.lowercased() == "true")
            case "SkyCulture":
                values.skyCulture = val
            default:
                break
            }
        }
        return values
    }

    /// バージョン文字列先頭からメジャー番号を抽出する（不明・不正時は -1）
    static func extractStellariumMajorVersion(_ versionString: String) -> Int {
        let trimmed = versionString.trimmingCharacters(in: .whitespacesAndNewlines)
        guard let regex = try? NSRegularExpression(pattern: #"^([0-9]+)"#),
              let match = regex.firstMatch(in: trimmed, range: NSRange(trimmed.startIndex..<trimmed.endIndex, in: trimmed)),
              let range = Range(match.range(at: 1), in: trimmed),
              let major = Int(trimmed[range], radix: 10) else {
            return -1
        }
        return major
    }

    /// config.ini の不足項目のみを末尾へ追記する（既存行不変・冪等）
    static func prepareConfigIni(
        existingText: String,
        initSettings: InitialSettingsValues
    ) -> ConfigIniPrepareResult {
        var result = ConfigIniPrepareResult(outputText: existingText)

        // セクション名 -> (キー名 -> 最後に出現した値)
        var sectionValues: [String: [String: String]] = [:]
        var currentSection = ""

        let sectionRegex = try? NSRegularExpression(pattern: #"^\[([^\[\]]+)\]$"#)
        let normalized = existingText
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let trimmed = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if trimmed.isEmpty || trimmed.hasPrefix("#") || trimmed.hasPrefix(";") {
                continue
            }
            let nsRange = NSRange(trimmed.startIndex..<trimmed.endIndex, in: trimmed)
            if let match = sectionRegex?.firstMatch(in: trimmed, range: nsRange),
               let secRange = Range(match.range(at: 1), in: trimmed) {
                currentSection = trimmed[secRange].trimmingCharacters(in: .whitespaces)
                continue
            }
            guard let eqIndex = trimmed.firstIndex(of: "="),
                  eqIndex > trimmed.startIndex,
                  !currentSection.isEmpty else {
                continue
            }
            let key = trimmed[..<eqIndex].trimmingCharacters(in: .whitespaces)
            let val = trimmed[trimmed.index(after: eqIndex)...].trimmingCharacters(in: .whitespaces)
            sectionValues[currentSection, default: [:]][key] = val
        }

        let detectedVersion = (sectionValues["main"]?["version"] ?? "").trimmingCharacters(in: .whitespaces)
        if !detectedVersion.isEmpty {
            result.stellariumVersion = detectedVersion
            result.stellariumMajorVersion = extractStellariumMajorVersion(detectedVersion)
        }

        func hasExpected(_ section: String, _ key: String, _ expected: String) -> Bool {
            sectionValues[section]?[key] == expected
        }

        func formatSection(_ name: String, _ lines: [String]) -> String {
            "[\(name)]\n" + lines.map { "\($0)\n" }.joined()
        }

        let effectiveAppLang = initSettings.appLanguage.trimmingCharacters(in: .whitespaces).isEmpty
            ? "system"
            : initSettings.appLanguage.trimmingCharacters(in: .whitespaces)
        let effectiveSkyCulture = initSettings.skyCulture.trimmingCharacters(in: .whitespaces).isEmpty
            ? "japanese_misato-art"
            : initSettings.skyCulture.trimmingCharacters(in: .whitespaces)

        var appendBlocks: [String] = []

        // [plugins_load_at_startup]
        do {
            var missing: [String] = []
            if !hasExpected("plugins_load_at_startup", "RemoteControl", "true") {
                missing.append("RemoteControl = true")
                result.appendedItems.append("[plugins_load_at_startup] RemoteControl = true")
            }
            if !missing.isEmpty {
                appendBlocks.append(formatSection("plugins_load_at_startup", missing))
            }
        }

        // [RemoteControl]
        do {
            var missing: [String] = []
            if !hasExpected("RemoteControl", "autostart", "true") {
                missing.append("autostart = true")
                result.appendedItems.append("[RemoteControl] autostart = true")
            }
            if !hasExpected("RemoteControl", "enable_cors", "true") {
                missing.append("enable_cors = true")
                result.appendedItems.append("[RemoteControl] enable_cors = true")
            }
            if !missing.isEmpty {
                appendBlocks.append(formatSection("RemoteControl", missing))
            }
        }

        // [color]（major < 25 かつ既知の場合のみ）
        if result.stellariumMajorVersion >= 0 && result.stellariumMajorVersion < 25 {
            var missing: [String] = []
            for entry in orbitColorEntries {
                if !hasExpected("color", entry.key, entry.expectedValue) {
                    missing.append(entry.formattedLine)
                    result.appendedItems.append("[color] \(entry.formattedLine)")
                }
            }
            if !missing.isEmpty {
                appendBlocks.append(formatSection("color", missing))
            }
        }

        // [localization]
        do {
            var missing: [String] = []
            if initSettings.flagSaveAppLanguage && !hasExpected("localization", "app_locale", effectiveAppLang) {
                let line = "app_locale = \(effectiveAppLang)"
                missing.append(line)
                result.appendedItems.append("[localization] \(line)")
            }
            if !hasExpected("localization", "sky_culture", effectiveSkyCulture) {
                let line = "sky_culture = \(effectiveSkyCulture)"
                missing.append(line)
                result.appendedItems.append("[localization] \(line)")
            }
            if initSettings.flagSaveAppLanguage && !hasExpected("localization", "sky_locale", effectiveAppLang) {
                let line = "sky_locale = \(effectiveAppLang)"
                missing.append(line)
                result.appendedItems.append("[localization] \(line)")
            }
            if !missing.isEmpty {
                appendBlocks.append(formatSection("localization", missing))
            }
        }

        if !appendBlocks.isEmpty {
            var out = existingText
            if !out.isEmpty && !out.hasSuffix("\n") {
                out.append("\n")
            }
            for block in appendBlocks {
                if !out.isEmpty {
                    out.append("\n")
                }
                out.append(block)
            }
            result.outputText = out
            result.changed = true
        }

        return result
    }

    // MARK: - スケジューラ判定（isc-scheduler.tcl 準拠）

    /// スケジューラの 1 tick（250ms 周期の位相 0/1）で実行すべき .ssc 一覧を返す
    /// - 位相 0: flag_light_moon_pollution -> updateLightMoonPollution.ssc
    /// - 位相 1: flag_astronomical_dawn -> setSolarSystem.ssc、続けて flag_light_moon_pollution -> updateLightMoonPollution.ssc
    static func evaluateSchedulerTick(
        tickPhase: Int,
        hasLightMoonPollutionFlag: Bool,
        hasAstronomicalDawnFlag: Bool
    ) -> [String] {
        var scripts: [String] = []
        if tickPhase % 2 == 0 {
            if hasLightMoonPollutionFlag {
                scripts.append("updateLightMoonPollution.ssc")
            }
        } else {
            if hasAstronomicalDawnFlag {
                scripts.append("setSolarSystem.ssc")
            }
            if hasLightMoonPollutionFlag {
                scripts.append("updateLightMoonPollution.ssc")
            }
        }
        return scripts
    }

    // MARK: - black-mask / date-monitor_conf / list_host / /new_remote_id パース

    /// "w,h,x,y" 形式の黒マスク指定を検証付きでパースする（w, h は正の整数）
    static func parseBlackMaskSpec(_ spec: String) -> BlackMaskSpec {
        let trimmed = spec.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else {
            return BlackMaskSpec(errorMessage: "黒マスク指定が空です（w,h,x,y の形式で指定してください）。")
        }
        let parts = trimmed.split(separator: ",", omittingEmptySubsequences: false)
        guard parts.count == 4 else {
            return BlackMaskSpec(errorMessage: "黒マスク指定は w,h,x,y の 4 整数で指定してください: \(trimmed)")
        }
        guard let w = parseStrictInt(String(parts[0])),
              let h = parseStrictInt(String(parts[1])),
              let x = parseStrictInt(String(parts[2])),
              let y = parseStrictInt(String(parts[3])) else {
            return BlackMaskSpec(errorMessage: "黒マスク指定に整数以外の値が含まれています: \(trimmed)")
        }
        guard w > 0 && h > 0 else {
            return BlackMaskSpec(errorMessage: "黒マスクの幅・高さは正の整数で指定してください: \(trimmed)")
        }
        return BlackMaskSpec(valid: true, width: w, height: h, x: x, y: y)
    }

    /// date-monitor_conf.txt の内容をパースする（source 行は無視して記録のみ）
    static func parseDateMonitorConfig(_ content: String) -> DateMonitorConfig {
        var cfg = DateMonitorConfig()
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let trimmed = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if trimmed.isEmpty || trimmed.hasPrefix("#") {
                continue
            }
            if let eqIndex = trimmed.firstIndex(of: "="), eqIndex > trimmed.startIndex {
                let key = trimmed[..<eqIndex].trimmingCharacters(in: .whitespaces)
                let val = trimmed[trimmed.index(after: eqIndex)...].trimmingCharacters(in: .whitespaces)

                switch key {
                case "FONT_SIZE":
                    if let v = parseStrictInt(val), v > 0 { cfg.fontSize = v }
                case "RADIUS_FOR_PLACING_CHARS":
                    if let v = parseStrictDouble(val), v > 0.0 { cfg.radiusForPlacingChars = v }
                case "ANGLE_BETWEEN_TWO_CHARS":
                    if let v = parseStrictDouble(val) { cfg.angleBetweenTwoChars = v }
                case "RADIUS_FOR_SHADOW":
                    if let v = parseStrictDouble(val) { cfg.radiusForShadow = v }
                case "ANGLE_FOR_SHADOW":
                    if let v = parseStrictDouble(val) { cfg.angleForShadow = v }
                case "ORIENTATION_A":
                    if let v = parseStrictInt(val) { cfg.orientationA = v }
                case "POS_X_FOR_SCREEN_A":
                    if let v = parseStrictInt(val) { cfg.posXScreenA = v }
                case "POS_Y_FOR_SCREEN_A":
                    if let v = parseStrictInt(val) { cfg.posYScreenA = v }
                case "ORIENTATION_B":
                    if let v = parseStrictInt(val) { cfg.orientationB = v }
                case "POS_X_FOR_SCREEN_B":
                    if let v = parseStrictInt(val) { cfg.posXScreenB = v }
                case "POS_Y_FOR_SCREEN_B":
                    if let v = parseStrictInt(val) { cfg.posYScreenB = v }
                default:
                    break
                }
                continue
            }

            let tokens = trimmed.split(whereSeparator: { $0.isWhitespace })
            if tokens.count >= 2 && tokens[0] == "source" {
                cfg.ignoredSourceLines.append(trimmed)
            }
        }
        return cfg
    }

    /// list_host.txt の内容をパースする（不正ポートの行はフォールバックせず無効行として数える）
    static func parseHostListText(_ content: String) -> HostListParseResult {
        var result = HostListParseResult()
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")
        var nextID = 0

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let trimmed = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if trimmed.isEmpty || trimmed.hasPrefix("#") {
                continue
            }
            let cols = trimmed.split(separator: ",", omittingEmptySubsequences: false)
            let hostname = cols[0].trimmingCharacters(in: .whitespaces)
            guard !hostname.isEmpty else {
                result.invalidLineCount += 1
                continue
            }

            var port0: UInt16 = 8090
            var port1: UInt16 = 8091
            var description = ""

            if cols.count >= 2 {
                let p0Text = cols[1].trimmingCharacters(in: .whitespaces)
                if !p0Text.isEmpty {
                    guard let parsed = parsePortStrict(p0Text) else {
                        result.invalidLineCount += 1
                        continue
                    }
                    port0 = parsed
                }
            }
            if cols.count >= 3 {
                let p1Text = cols[2].trimmingCharacters(in: .whitespaces)
                if !p1Text.isEmpty {
                    guard let parsed = parsePortStrict(p1Text) else {
                        result.invalidLineCount += 1
                        continue
                    }
                    port1 = parsed
                }
            }
            if cols.count >= 4 {
                description = cols[3...].joined(separator: ",").trimmingCharacters(in: .whitespaces)
            }

            result.entries.append(RemoteHostEntry(
                id: nextID,
                hostname: hostname,
                port0: port0,
                port1: port1,
                description: description
            ))
            nextID += 1
        }
        return result
    }

    /// GET /new_remote_id の応答テキストを解析する（1..9 のみ有効、その他は 0）
    static func parseRemoteIdResponse(_ responseText: String) -> Int {
        let trimmed = responseText.trimmingCharacters(in: .whitespacesAndNewlines)
        guard trimmed.count == 1,
              let ch = trimmed.unicodeScalars.first,
              ch.value >= 49 && ch.value <= 57 else {
            return 0
        }
        return Int(ch.value - 48)
    }

    // MARK: - Dome 方角切替

    /// 方位角を [0, 360) へ正規化する（NaN/非有限はそのまま返す）
    static func normalizeAzimuth(_ az: Double) -> Double {
        guard az.isFinite else { return az }
        var normalized = az.truncatingRemainder(dividingBy: 360.0)
        if normalized < 0.0 {
            normalized += 360.0
        }
        if normalized >= 360.0 || abs(normalized) < 1e-12 {
            normalized = 0.0
        }
        return normalized
    }

    /// 方角切替秒数を [0, 99] にクランプして増減する
    static func adjustAzChangeDuration(current: Int, delta: Int) -> Int {
        min(max(current + delta, 0), 99)
    }

    /// 現在高度を保って方角切替の 1 行 direct コマンドを生成する
    /// 高度 > 89.99999 は 89.99999 に丸め、NaN/非有限値はエラーを返す
    static func buildDomeAzimuthCommand(
        currentAltitude: Double,
        targetAzimuth: Double,
        durationSec: Int
    ) -> DomeAzimuthCommandResult {
        guard currentAltitude.isFinite else {
            return DomeAzimuthCommandResult(
                errorMessage: "高度の値が NaN または非有限のため方角切替を中止しました。"
            )
        }
        guard targetAzimuth.isFinite else {
            return DomeAzimuthCommandResult(
                errorMessage: "方位角の値が NaN または非有限のため方角切替を中止しました。"
            )
        }

        let altStr: String
        if currentAltitude > 89.99999 {
            altStr = "89.99999"
        } else if currentAltitude >= 89.9995 {
            altStr = String(format: "%.5f", currentAltitude)
        } else {
            let safeAlt = abs(currentAltitude) < 1e-12 ? 0.0 : currentAltitude
            altStr = String(format: "%.3f", safeAlt)
        }

        let normAz = normalizeAzimuth(targetAzimuth)
        let azStr = String(format: "%.2f", normAz)
        let clampedDuration = adjustAzChangeDuration(current: durationSec, delta: 0)

        return DomeAzimuthCommandResult(
            valid: true,
            command: "core.moveToAltAzi('\(altStr)','\(azStr)',\(clampedDuration))",
            normalizedAzimuth: normAz
        )
    }

    // MARK: - 時計モード

    /// 時計モード文字列（Off / A / B / ON / ab / 調整 / grid 等）を解釈する
    static func parseClockMode(_ input: String) -> ClockMode? {
        let trimmed = input.trimmingCharacters(in: .whitespacesAndNewlines)
        let lower = trimmed.lowercased()
        switch lower {
        case "off":
            return .off
        case "a":
            return .a
        case "b":
            return .b
        case "on", "ab", "/ab":
            return .ab
        case "adj.", "adj", "grid", "config":
            return .grid
        default:
            if trimmed == "調整" {
                return .grid
            }
            return nil
        }
    }

    static func clockModeDisplayName(_ mode: ClockMode) -> String {
        switch mode {
        case .off: return "Off"
        case .a: return "A"
        case .b: return "B"
        case .ab: return "ON"
        case .grid: return "調整"
        }
    }

    // MARK: - macOS コマンド仕様生成

    /// Stellarium 起動コマンド仕様（--full-screen yes/no）
    static func buildLaunchStellariumCommand(
        customExecutablePath: String,
        fullscreen: Bool
    ) -> CommandSpec {
        let trimmed = customExecutablePath.trimmingCharacters(in: .whitespacesAndNewlines)
        let program = trimmed.isEmpty ? defaultStellariumExecutablePath : trimmed
        return CommandSpec(
            program: program,
            arguments: ["--full-screen", fullscreen ? "yes" : "no"]
        )
    }

    /// Stellarium 終了コマンド仕様（stellarium 本体のみ対象）
    static func buildKillStellariumCommand() -> CommandSpec {
        CommandSpec(
            program: "/usr/bin/pkill",
            arguments: ["-x", "stellarium"]
        )
    }

    /// system-proc.tcl 準拠の osascript ウィンドウ制御コマンド仕様
    static func buildWindowControlCommand(action: WindowAction) -> CommandSpec {
        let scriptLines: [String]
        switch action {
        case .maximize:
            scriptLines = [
                "tell application \"System Events\"",
                "  tell process \"stellarium\"",
                "    set visible to true",
                "    set frontmost to true",
                "    try",
                "      set value of attribute \"AXFullScreen\" of window 1 to true",
                "    end try",
                "  end tell",
                "end tell"
            ]
        case .minimize:
            scriptLines = [
                "tell application \"System Events\"",
                "  set visible of process \"stellarium\" to false",
                "end tell"
            ]
        case .restore:
            scriptLines = [
                "tell application \"System Events\"",
                "  tell process \"stellarium\"",
                "    set visible to true",
                "    set frontmost to true",
                "  end tell",
                "end tell"
            ]
        }

        var args: [String] = []
        args.reserveCapacity(scriptLines.count * 2)
        for line in scriptLines {
            args.append("-e")
            args.append(line)
        }
        return CommandSpec(program: "/usr/bin/osascript", arguments: args)
    }

    /// macOS 外部エディタ（TextEdit）起動コマンド仕様
    static func buildExternalEditorCommand(filePath: String) -> CommandSpec {
        let trimmed = filePath.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else {
            return CommandSpec(errorMessage: "開くファイルパスが空です。")
        }
        return CommandSpec(
            program: "/usr/bin/open",
            arguments: ["-a", "TextEdit", trimmed]
        )
    }

    // MARK: - 厳密数値パースヘルパー

    private static func parseStrictInt(_ raw: String) -> Int? {
        let trimmed = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else { return nil }
        return Int(trimmed, radix: 10)
    }

    private static func parseStrictDouble(_ raw: String) -> Double? {
        let trimmed = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty, let value = Double(trimmed), value.isFinite else {
            return nil
        }
        return value
    }

    private static func parsePortStrict(_ raw: String) -> UInt16? {
        guard let value = parseStrictInt(raw), (1...65535).contains(value) else {
            return nil
        }
        return UInt16(value)
    }
}
