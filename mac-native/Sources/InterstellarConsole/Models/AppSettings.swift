import Foundation

/// アプリ設定（JSON 永続化対象）
/// 既存の ~/Library/Application Support/Stellarium/ 配下（config.ini 等）と衝突しないよう、
/// 専用サブディレクトリ isc-mac-native/settings.json に保存する。
struct AppSettings: Codable, Equatable, Sendable {
    /// Stellarium RemoteControl のベース URL（既定 http://localhost:8090）
    var stellariumBaseURL: String
    /// ISC Info Server の待ち受けポート（既定 8091）
    var infoServerPort: UInt16
    /// ISC Info Server のドキュメントルート（Stellarium の入出力ディレクトリ）
    var infoServerRootPath: String
    /// Stellarium 内の ISC スクリプトディレクトリ名（localConfig.ssc の stellarium_script_dir 相当）
    var scriptDirectoryName: String
    /// 引数未指定時に使う起動モード
    var defaultLaunchMode: LaunchMode
    /// Large GUI 表示フラグ
    var useLargeGUI: Bool
    /// 外部エディタ利用フラグ（Host 版 Tcl 既定値に合わせて true）
    var useExternalEditor: Bool
    /// Stellarium 表示言語設定（Options 欄の Lang）
    var appLanguage: String
    /// Host モード起動時に ISC Info Server（8091）を自動起動するかどうか
    var autoStartInfoServer: Bool

    // フェーズ4追加設定（安全側既定値：常駐・プロセス管理・config.ini書換は既定 OFF）
    /// UI 表示言語（"ja" / "en"、Stellarium の appLanguage とは別）
    var uiLanguage: String
    /// 内蔵常駐スケジューラ（0.25秒周期）の有効化フラグ
    var schedulerEnabled: Bool
    /// 起動時に config.ini 準備処理を実行するかどうか
    var prepareOnStartup: Bool
    /// Stellarium プロセスの起動・終了管理を有効にするかどうか
    var manageStellariumProcess: Bool
    /// Stellarium 実行ファイルパス（空=/Applications/Stellarium.app/Contents/MacOS/stellarium）
    var stellariumExecutablePath: String
    /// 黒マスク指定（"w,h,x,y"）
    var blackMaskSpec: String

    /// macOS における Stellarium 入出力ディレクトリ既定値（system-proc.tcl 互換）
    static var defaultStellariumIODirectoryPath: String {
        FileManager.default.homeDirectoryForCurrentUser
            .appendingPathComponent("Library")
            .appendingPathComponent("Application Support")
            .appendingPathComponent("Stellarium")
            .path
    }

    /// 既定設定
    static let `default` = AppSettings(
        stellariumBaseURL: "http://localhost:8090",
        infoServerPort: 8091,
        infoServerRootPath: defaultStellariumIODirectoryPath,
        scriptDirectoryName: "interstellar-console",
        defaultLaunchMode: .navi,
        useLargeGUI: false,
        useExternalEditor: true,
        appLanguage: "ja_JP",
        autoStartInfoServer: true,
        uiLanguage: "ja",
        schedulerEnabled: false,
        prepareOnStartup: false,
        manageStellariumProcess: false,
        stellariumExecutablePath: "",
        blackMaskSpec: ""
    )

    init(
        stellariumBaseURL: String,
        infoServerPort: UInt16,
        infoServerRootPath: String,
        scriptDirectoryName: String,
        defaultLaunchMode: LaunchMode,
        useLargeGUI: Bool,
        useExternalEditor: Bool,
        appLanguage: String,
        autoStartInfoServer: Bool,
        uiLanguage: String = "ja",
        schedulerEnabled: Bool = false,
        prepareOnStartup: Bool = false,
        manageStellariumProcess: Bool = false,
        stellariumExecutablePath: String = "",
        blackMaskSpec: String = ""
    ) {
        self.stellariumBaseURL = stellariumBaseURL
        self.infoServerPort = infoServerPort
        self.infoServerRootPath = infoServerRootPath
        self.scriptDirectoryName = scriptDirectoryName
        self.defaultLaunchMode = defaultLaunchMode
        self.useLargeGUI = useLargeGUI
        self.useExternalEditor = useExternalEditor
        self.appLanguage = appLanguage
        self.autoStartInfoServer = autoStartInfoServer
        self.uiLanguage = Phase4Commands.normalizeUILanguage(uiLanguage)
        self.schedulerEnabled = schedulerEnabled
        self.prepareOnStartup = prepareOnStartup
        self.manageStellariumProcess = manageStellariumProcess
        self.stellariumExecutablePath = stellariumExecutablePath
        self.blackMaskSpec = blackMaskSpec
    }

    /// 将来フェーズで設定項目が増減しても既存 settings.json を安全に読めるようにする
    init(from decoder: Decoder) throws {
        let container = try decoder.container(keyedBy: CodingKeys.self)
        let fallback = AppSettings.default
        self.stellariumBaseURL = try container.decodeIfPresent(String.self, forKey: .stellariumBaseURL) ?? fallback.stellariumBaseURL
        self.infoServerPort = try container.decodeIfPresent(UInt16.self, forKey: .infoServerPort) ?? fallback.infoServerPort
        self.infoServerRootPath = try container.decodeIfPresent(String.self, forKey: .infoServerRootPath) ?? fallback.infoServerRootPath
        self.scriptDirectoryName = try container.decodeIfPresent(String.self, forKey: .scriptDirectoryName) ?? fallback.scriptDirectoryName
        self.defaultLaunchMode = try container.decodeIfPresent(LaunchMode.self, forKey: .defaultLaunchMode) ?? fallback.defaultLaunchMode
        self.useLargeGUI = try container.decodeIfPresent(Bool.self, forKey: .useLargeGUI) ?? fallback.useLargeGUI
        self.useExternalEditor = try container.decodeIfPresent(Bool.self, forKey: .useExternalEditor) ?? fallback.useExternalEditor
        self.appLanguage = try container.decodeIfPresent(String.self, forKey: .appLanguage) ?? fallback.appLanguage
        self.autoStartInfoServer = try container.decodeIfPresent(Bool.self, forKey: .autoStartInfoServer) ?? fallback.autoStartInfoServer
        let decodedUILang = try container.decodeIfPresent(String.self, forKey: .uiLanguage) ?? fallback.uiLanguage
        self.uiLanguage = Phase4Commands.normalizeUILanguage(decodedUILang)
        self.schedulerEnabled = try container.decodeIfPresent(Bool.self, forKey: .schedulerEnabled) ?? fallback.schedulerEnabled
        self.prepareOnStartup = try container.decodeIfPresent(Bool.self, forKey: .prepareOnStartup) ?? fallback.prepareOnStartup
        self.manageStellariumProcess = try container.decodeIfPresent(Bool.self, forKey: .manageStellariumProcess) ?? fallback.manageStellariumProcess
        self.stellariumExecutablePath = try container.decodeIfPresent(String.self, forKey: .stellariumExecutablePath) ?? fallback.stellariumExecutablePath
        self.blackMaskSpec = try container.decodeIfPresent(String.self, forKey: .blackMaskSpec) ?? fallback.blackMaskSpec
    }
}
