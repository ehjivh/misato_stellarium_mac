import AppKit
import Combine
import Foundation

/// アプリ全体の状態・サービス連携・永続化を管理する ViewModel
@MainActor
final class AppViewModel: ObservableObject {
    @Published var settings: AppSettings
    @Published var activeMode: LaunchMode
    @Published var selectedTab: SelectionTab = .general

    /// 下部 Log / Send or Exec an SSC 欄のテキスト（Tcl 版 buffer_codefield 相当）
    @Published var codeFieldText: String = ""

    /// GET /api/main/status の取得結果
    @Published var rawStatusJSON: String = ""
    @Published var lastStatus: StellariumStatus?
    @Published var lastStatusFetchedAt: Date?
    @Published var stellariumReachable: Bool?

    /// ISC Info Server（8091）状態
    @Published var infoServerState: ISCInfoServerState = .stopped

    /// 通信中フラグ
    @Published var isBusy: Bool = false

    /// サブパネル（日時 / Media）表示フラグ
    @Published var showDateSheet: Bool = false
    @Published var showMediaSheet: Bool = false

    /// 内部ログ（Object Info / 動作確認補助用）
    @Published var logEntries: [String] = []

    /// 設定保存先パス（UI 表示用）
    let settingsFilePath: String

    private let settingsStore = SettingsStore()
    private let stellariumClient = StellariumClient()
    private var infoServer: ISCInfoServer?
    private var didStartServices = false

    private let documentURLs = [
        "https://stellarium.org/doc/head/scripting.html",
        "http://www.nct9.ne.jp/m_hiroi/tcl_tk_doc/"
    ]
    private var documentURLIndex = 0

    /// ウィンドウタイトル（Tcl 版の形式に準拠）
    var windowTitle: String {
        let role = activeMode.isHostMode ? "Host" : settings.stellariumBaseURL
        return "Interstellar Console Native :: main (\(activeMode.shortLabel), macOS, \(role))"
    }

    init(launchOptions: LaunchOptions = .parse()) {
        self.settingsFilePath = settingsStore.settingsURL.path

        let loadedSettings: AppSettings
        var initialLogs: [String] = []
        do {
            loadedSettings = try settingsStore.load()
        } catch {
            loadedSettings = .default
            initialLogs.append("設定読込エラーのため既定値を使用: \(error.localizedDescription)")
        }

        self.settings = loadedSettings
        self.activeMode = launchOptions.mode ?? loadedSettings.defaultLaunchMode
        self.logEntries = initialLogs

        for warning in launchOptions.warnings {
            appendLog("警告: \(warning)")
        }

        if let explicitMode = launchOptions.mode {
            appendLog("起動モード（引数指定）: \(explicitMode.displayName)")
        } else {
            appendLog("起動モード（設定既定）: \(activeMode.displayName)")
        }

        self.infoServer = ISCInfoServer(
            onStateChange: { [weak self] state in
                Task { @MainActor in
                    self?.infoServerState = state
                }
            },
            onLog: { [weak self] message in
                Task { @MainActor in
                    self?.appendLog(message)
                }
            }
        )
    }

    /// 起動時のバックグラウンドサービス初期化（重複起動防止付き）
    func startInitialServicesIfNeeded() {
        guard !didStartServices else { return }
        didStartServices = true

        if activeMode.isHostMode && settings.autoStartInfoServer {
            startInfoServer()
        } else if !activeMode.isHostMode {
            appendLog("Remote モードのためローカル ISC Info Server（8091）の自動起動をスキップしました")
        }
    }

    /// 終了時のクリーンアップ
    func shutdownServices() {
        infoServer?.stop()
    }

    /// 起動モードを切り替える（フェーズ1では UI 切替とログ出力、必要に応じた Info Server 起動案内）
    func switchMode(to mode: LaunchMode) {
        activeMode = mode
        appendLog("モードを \(mode.displayName) に切り替えました")
        codeFieldText = "モード切替: \(mode.displayName)"

        if mode.isHostMode && settings.autoStartInfoServer && infoServerState == .stopped {
            startInfoServer()
            appendLog("Host モードへ切り替えたため ISC Info Server の自動起動を開始しました")
        }
    }

    /// 現在の設定を JSON ファイルへ保存する
    func saveSettings() {
        do {
            try settingsStore.save(settings)
            let message = "設定を保存しました: \(settingsFilePath)"
            codeFieldText = message
            appendLog(message)
        } catch {
            let message = "設定保存エラー: \(error.localizedDescription)"
            codeFieldText = message
            appendLog(message)
        }
    }

    /// 設定を既定値に戻す（保存ボタンを押すまでファイルには未反映）
    func resetSettingsToDefault() {
        settings = .default
        let message = "設定を既定値に戻しました（永続化するには「設定を保存」を押してください）"
        codeFieldText = message
        appendLog(message)
    }

    /// ISC Info Server（8091）を起動・再起動する
    func startInfoServer() {
        infoServer?.start(port: settings.infoServerPort, rootPath: settings.infoServerRootPath)
    }

    /// ISC Info Server（8091）を停止する
    func stopInfoServer() {
        infoServer?.stop()
    }

    /// GET /api/main/status を取得して画面へ反映する
    func fetchMainStatus() {
        guard !isBusy else { return }
        isBusy = true
        let baseURL = settings.stellariumBaseURL
        codeFieldText = "GET /api/main/status ..."

        Task {
            defer { isBusy = false }
            do {
                let response = try await stellariumClient.fetchStatus(baseURL: baseURL)
                rawStatusJSON = response.rawJSON
                lastStatus = response.status
                lastStatusFetchedAt = response.fetchedAt
                stellariumReachable = true
                let locationName = response.status.location?.name ?? "取得成功"
                let message = "status OK (\(locationName))"
                codeFieldText = message
                appendLog("[8090] \(message)")
            } catch {
                stellariumReachable = false
                let message = "status ERROR: \(error.localizedDescription)"
                codeFieldText = message
                appendLog("[8090] \(message)")
            }
        }
    }

    /// 下部コード欄の内容を実行する（末尾が .ssc なら run、それ以外は direct）
    /// URL（http:// / https://）が入力されている場合は Stellarium へ送信しない（misato-gui.tcl 互換）
    func executeCodeField() {
        let input = codeFieldText.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !input.isEmpty else {
            codeFieldText = "実行する .ssc ファイル名またはスクリプト1行を入力してください"
            return
        }

        let lower = input.lowercased()
        if lower.hasPrefix("http://") || lower.hasPrefix("https://") {
            let message = "URL は送信できません（Doc URL 表示中）: \(input)"
            codeFieldText = message
            appendLog(message)
            return
        }

        if lower.hasSuffix(".ssc") {
            runScript(input)
        } else {
            sendDirect(input)
        }
    }

    /// POST /api/scripts/run で指定の .ssc を実行する
    func runScript(_ scriptFile: String) {
        guard !isBusy else { return }
        isBusy = true
        let baseURL = settings.stellariumBaseURL
        let scriptDir = settings.scriptDirectoryName
        codeFieldText = "run: \(scriptFile)"

        Task {
            defer { isBusy = false }
            do {
                let result = try await stellariumClient.runScript(
                    baseURL: baseURL,
                    scriptDirectory: scriptDir,
                    scriptFile: scriptFile
                )
                stellariumReachable = true
                let displayResult = result.isEmpty ? "ok" : result
                let message = "\(scriptFile) -> \(displayResult)"
                codeFieldText = message
                appendLog("[8090 run] \(message)")
            } catch {
                stellariumReachable = false
                let message = "\(scriptFile) / ERROR: \(error.localizedDescription)"
                codeFieldText = message
                appendLog("[8090 run] \(message)")
            }
        }
    }

    /// POST /api/scripts/direct で1行スクリプトを送信する
    func sendDirect(_ code: String) {
        guard !isBusy else { return }
        isBusy = true
        let baseURL = settings.stellariumBaseURL
        codeFieldText = "direct: \(code)"

        Task {
            defer { isBusy = false }
            do {
                let result = try await stellariumClient.runDirect(baseURL: baseURL, code: code)
                stellariumReachable = true
                let displayResult = result.isEmpty ? "ok" : result
                let message = "direct OK: \(displayResult)"
                codeFieldText = message
                appendLog("[8090 direct] \(code) -> \(displayResult)")
            } catch {
                stellariumReachable = false
                let message = "direct ERROR: \(error.localizedDescription)"
                codeFieldText = message
                appendLog("[8090 direct] \(message)")
            }
        }
    }

    /// コード欄をクリアする
    func clearCodeField() {
        codeFieldText = ""
    }

    /// 現在日時を ISO 形式（YYYY-MM-DDTHH:MM:SS）でコード欄へ入力する
    func fillCurrentDateToCodeField() {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyy-MM-dd'T'HH:mm:ss"
        codeFieldText = formatter.string(from: Date())
    }

    /// ドキュメント URL を循環表示する（Tcl 版 Doc ボタン相当）
    func cycleDocumentURL() {
        guard !documentURLs.isEmpty else { return }
        if documentURLIndex >= documentURLs.count {
            documentURLIndex = 0
        }
        codeFieldText = documentURLs[documentURLIndex]
        documentURLIndex += 1
    }

    /// 取得済みステータス/天体情報をクリップボードへコピーする
    func copyObjectInfoToClipboard() {
        let textToCopy = rawStatusJSON.isEmpty ? (lastStatus?.selectioninfo ?? "") : rawStatusJSON
        guard !textToCopy.isEmpty else {
            codeFieldText = "コピーするステータス情報がありません（先に Reload を実行してください）"
            return
        }
        let pasteboard = NSPasteboard.general
        pasteboard.clearContents()
        pasteboard.setString(textToCopy, forType: .string)
        codeFieldText = "クリップボードへコピーしました"
        appendLog("Object Info をクリップボードへコピーしました")
    }

    /// フェーズ1で未結線のコントロールが押された際の案内ログ
    func reportUnimplementedFeature(_ label: String, phase: Int) {
        let message = "未結線（フェーズ\(phase)で実装予定）: \(label)"
        codeFieldText = message
        appendLog(message)
    }

    /// ログを末尾へ追加（上限 200 件）
    func appendLog(_ message: String) {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "HH:mm:ss"
        let stamped = "[\(formatter.string(from: Date()))] \(message)"
        logEntries.append(stamped)
        if logEntries.count > 200 {
            logEntries.removeFirst(logEntries.count - 200)
        }
    }
}
