import Foundation

/// Tcl 版ランチャー4種に対応する起動モード
enum LaunchMode: String, CaseIterable, Identifiable, Codable, Sendable {
    /// Navigator モード（通常操作・Host）
    case navi
    /// Dome モード（ドーム投影・Host）
    case dome
    /// GUI (Rescue) モード（既存 Stellarium への救済接続・Host）
    case gui
    /// Remote モード（別端末/別ホスト接続・非 Host）
    case remote

    var id: String { rawValue }

    /// ウィンドウタイトル等に表示する短縮名
    var displayName: String {
        switch self {
        case .navi:
            return "Navigator"
        case .dome:
            return "Dome"
        case .gui:
            return "GUI (Rescue)"
        case .remote:
            return "Remote"
        }
    }

    /// タイトルバー用のラベル（Tcl 版の表記に準拠）
    var shortLabel: String {
        switch self {
        case .navi:
            return "Navi"
        case .dome:
            return "Dome"
        case .gui:
            return "GUI/Rescue"
        case .remote:
            return "Remote"
        }
    }

    /// Host 側 GUI かどうか（Tcl 版の flag_host_gui 相当）
    var isHostMode: Bool {
        self != .remote
    }

    /// Dome モード固有 UI を表示するかどうか（Tcl 版の flag_dome_mode 相当）
    var isDomeMode: Bool {
        self == .dome
    }

    /// Tcl 版の初期値にならった Large GUI 既定値
    var defaultUseLargeGUI: Bool {
        switch self {
        case .dome, .remote:
            return true
        case .navi, .gui:
            return false
        }
    }
}

/// コマンドライン引数の解析結果
struct LaunchOptions: Equatable, Sendable {
    /// 明示指定された起動モード（未指定なら nil とし永続設定の既定値を使う）
    let mode: LaunchMode?
    /// フェーズ4追加引数
    let uiLanguage: String?
    let noFullscreen: Bool
    let blackMaskSpec: String?
    let enableScheduler: Bool
    let prepareOnStartup: Bool
    let manageStellarium: Bool
    let killOnly: Bool
    /// 不正引数があった場合の警告メッセージ
    let warnings: [String]

    /// プロセス引数を解析する
    static func parse(arguments: [String] = CommandLine.arguments) -> LaunchOptions {
        var parsedMode: LaunchMode?
        var parsedLang: String?
        var noFullscreen = false
        var parsedBlackMask: String?
        var enableScheduler = false
        var prepareOnStartup = false
        var manageStellarium = false
        var killOnly = false
        var warnings: [String] = []

        var index = 1
        while index < arguments.count {
            let arg = arguments[index]

            if arg == "--mode" {
                let nextIndex = index + 1
                if nextIndex < arguments.count {
                    let value = arguments[nextIndex].lowercased()
                    if let mode = LaunchMode(rawValue: value) {
                        parsedMode = mode
                    } else {
                        warnings.append("不明な --mode 値です: \(arguments[nextIndex])（navi|dome|gui|remote を指定してください）")
                    }
                    index += 2
                    continue
                } else {
                    warnings.append("--mode の値が指定されていません（navi|dome|gui|remote）")
                }
            } else if arg.hasPrefix("--mode=") {
                let value = String(arg.dropFirst("--mode=".count)).lowercased()
                if let mode = LaunchMode(rawValue: value) {
                    parsedMode = mode
                } else {
                    warnings.append("不明な --mode 値です: \(value)（navi|dome|gui|remote を指定してください）")
                }
            } else if arg == "--lang" {
                let nextIndex = index + 1
                if nextIndex < arguments.count {
                    let value = arguments[nextIndex].lowercased()
                    if value == "ja" || value == "en" {
                        parsedLang = value
                    } else {
                        warnings.append("不明な --lang 値です: \(arguments[nextIndex])（ja|en を指定してください）")
                    }
                    index += 2
                    continue
                } else {
                    warnings.append("--lang の値が指定されていません（ja|en）")
                }
            } else if arg.hasPrefix("--lang=") {
                let value = String(arg.dropFirst("--lang=".count)).lowercased()
                if value == "ja" || value == "en" {
                    parsedLang = value
                } else {
                    warnings.append("不明な --lang 値です: \(value)（ja|en を指定してください）")
                }
            } else if arg == "--no-fullscreen" {
                noFullscreen = true
            } else if arg == "--black-mask" {
                let nextIndex = index + 1
                if nextIndex < arguments.count {
                    let value = arguments[nextIndex].trimmingCharacters(in: .whitespacesAndNewlines)
                    let spec = Phase4Commands.parseBlackMaskSpec(value)
                    if spec.valid {
                        parsedBlackMask = value
                    } else {
                        warnings.append("不正な --black-mask 値です: \(spec.errorMessage)")
                    }
                    index += 2
                    continue
                } else {
                    warnings.append("--black-mask の値が指定されていません（w,h,x,y）")
                }
            } else if arg.hasPrefix("--black-mask=") {
                let value = String(arg.dropFirst("--black-mask=".count)).trimmingCharacters(in: .whitespacesAndNewlines)
                let spec = Phase4Commands.parseBlackMaskSpec(value)
                if spec.valid {
                    parsedBlackMask = value
                } else {
                    warnings.append("不正な --black-mask 値です: \(spec.errorMessage)")
                }
            } else if arg == "--enable-scheduler" {
                enableScheduler = true
            } else if arg == "--prepare" {
                prepareOnStartup = true
            } else if arg == "--manage-stellarium" {
                manageStellarium = true
            } else if arg == "--kill" {
                killOnly = true
            } else {
                warnings.append("不明な起動引数です: \(arg)")
            }

            index += 1
        }

        return LaunchOptions(
            mode: parsedMode,
            uiLanguage: parsedLang,
            noFullscreen: noFullscreen,
            blackMaskSpec: parsedBlackMask,
            enableScheduler: enableScheduler,
            prepareOnStartup: prepareOnStartup,
            manageStellarium: manageStellarium,
            killOnly: killOnly,
            warnings: warnings
        )
    }
}
