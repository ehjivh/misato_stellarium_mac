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

    /// 通信中フラグ（status 取得中 または 直列コマンドキュー処理中）
    @Published var isBusy: Bool = false

    /// 共有表示状態（General の VIEW と Configuration の入力欄を同期）
    @Published var viewFovText: String = "190.00"
    @Published var viewAltitudeText: String = "90.000"
    @Published var viewAzimuthText: String = "180.00"
    @Published var selectedObjectText: String = "M42"

    /// objects_*.txt / list_fov-circular.txt の読込結果
    @Published var objectListSections: [String: [ObjectListEntry]] = [:]
    @Published var objectListFound: [String: Bool] = [:]
    @Published var fovCircularPresets: [ObjectListEntry] = []

    /// サブパネル（日時 / Media）表示フラグ
    @Published var showDateSheet: Bool = false
    @Published var showMediaSheet: Bool = false

    /// Date GUI 設定保持（シート開閉をまたいで保持）
    @Published var dateImmediateInput: Bool = false
    @Published var dateSendTodayWithUserTime: Bool = true
    @Published var dateFlagLightMoonPollution: Bool = false
    @Published var dateFlagAstronomicalDawn: Bool = false
    @Published var datePlanetsDetailed: Bool = false

    /// 内部ログ（Object Info / 動作確認補助用）
    @Published var logEntries: [String] = []

    /// 設定保存先パス（UI 表示用）
    let settingsFilePath: String

    private let settingsStore = SettingsStore()
    private let stellariumClient = StellariumClient()
    private var infoServer: ISCInfoServer?
    private var didStartServices = false

    /// 直列コマンドキュー（Stellarium の direct 1行制約と順序保証のため）
    private var commandQueue: [StellariumCommand] = []
    private var isProcessingQueue = false
    private var isFetchingStatus = false
    private var isPollingStatusSilent = false

    /// 星個別ラベル ID マップ（_tmp_starLabels.isc.txt）
    private var starLabelIDs: [String: String] = [:]
    private var lastSentAppLanguage: String
    private var lastDateArg: String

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

    /// selectioninfo（HTML）の整形済みプレーンテキスト
    var formattedSelectionInfo: String {
        guard let html = lastStatus?.selectioninfo, !html.isEmpty else { return "" }
        return StellariumCommands.formatSelectionInfoHTML(html)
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
        self.dateFlagLightMoonPollution = (launchOptions.mode ?? loadedSettings.defaultLaunchMode).isHostMode
        self.dateFlagAstronomicalDawn = (launchOptions.mode ?? loadedSettings.defaultLaunchMode).isHostMode
        self.logEntries = initialLogs
        self.lastSentAppLanguage = loadedSettings.appLanguage == "KANA" ? "ja_JP" : loadedSettings.appLanguage

        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyy-MM-dd'T'HH:mm:ss"
        self.lastDateArg = formatter.string(from: Date())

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

        reloadObjectLists()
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
        if activeMode.isHostMode {
            clearSchedulerFlagFiles()
        }
        infoServer?.stop()
    }

    /// 起動モードを切り替える
    func switchMode(to mode: LaunchMode) {
        let wasHost = activeMode.isHostMode
        if wasHost && !mode.isHostMode {
            clearSchedulerFlagFiles()
            dateFlagLightMoonPollution = false
            dateFlagAstronomicalDawn = false
        } else if !wasHost && mode.isHostMode {
            dateFlagLightMoonPollution = true
            dateFlagAstronomicalDawn = true
        }
        activeMode = mode
        appendLog("モードを \(mode.displayName) に切り替えました")
        codeFieldText = "モード切替: \(mode.displayName)"

        if mode.isHostMode && settings.autoStartInfoServer && infoServerState == .stopped {
            startInfoServer()
            appendLog("Host モードへ切り替えたため ISC Info Server の自動起動を開始しました")
        }
    }

    /// 現在の設定を JSON ファイルへ保存し、データファイルを再読込する
    func saveSettings() {
        do {
            try settingsStore.save(settings)
            reloadObjectLists()
            starLabelIDs.removeAll()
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

    /// objects_*.txt と list_fov-circular.txt を再読込する
    func reloadObjectLists() {
        let objectFiles = [
            "objects_spring.txt", "objects_summer.txt", "objects_etc1.txt",
            "objects_autumn.txt", "objects_winter.txt", "objects_etc2.txt"
        ]
        for file in objectFiles {
            let loaded = StellariumCommands.loadObjectList(
                fileName: file,
                ioDirectory: settings.infoServerRootPath,
                scriptDirectory: settings.scriptDirectoryName
            )
            objectListFound[file] = loaded.found
            objectListSections[file] = loaded.entries
        }
        let fov = StellariumCommands.loadObjectList(
            fileName: "list_fov-circular.txt",
            ioDirectory: settings.infoServerRootPath,
            scriptDirectory: settings.scriptDirectoryName
        )
        fovCircularPresets = fov.entries
    }

    private func updateBusyFlag() {
        isBusy = isFetchingStatus || isProcessingQueue
    }

    /// GET /api/main/status を取得して画面へ反映する
    func fetchMainStatus() {
        guard !isFetchingStatus else { return }
        isFetchingStatus = true
        updateBusyFlag()
        let baseURL = settings.stellariumBaseURL
        codeFieldText = "GET /api/main/status ..."

        Task {
            defer {
                isFetchingStatus = false
                updateBusyFlag()
            }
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

        if StellariumCommands.isHTTPURL(input) {
            let message = "URL は送信できません（Doc URL 表示中）: \(input)"
            codeFieldText = message
            appendLog(message)
            return
        }

        enqueueCommands([.classify(input)])
    }

    /// POST /api/scripts/run で指定の .ssc を直列キュー経由で実行する
    func runScript(_ scriptFile: String) {
        enqueueCommands([.script(scriptFile)])
    }

    /// POST /api/scripts/direct で1行スクリプトを直列キュー経由で送信する
    func sendDirect(_ code: String) {
        enqueueCommands([.direct(code)])
    }

    /// 複数行の direct 命令を直列キューへ投入して順序送信する
    func sendDirectLines(_ lines: [String]) {
        enqueueCommands(lines.map { .direct($0) })
    }

    /// .ssc と direct の混在コマンド列を直列キューへ投入して順序送信する
    func enqueueCommands(_ commands: [StellariumCommand]) {
        guard !commands.isEmpty else { return }
        // direct 行の複数行混入を投入前に検証
        for command in commands {
            if case .direct(let code) = command {
                if code.contains("\n") || code.contains("\r") {
                    let message = "送信拒否: \(StellariumClientError.multiLineDirectScript.localizedDescription)"
                    codeFieldText = message
                    appendLog("[8090 direct] \(message)")
                    return
                }
            }
        }
        commandQueue.append(contentsOf: commands)
        if !isProcessingQueue {
            processNextQueuedCommand()
        }
    }

    private func processNextQueuedCommand() {
        guard !commandQueue.isEmpty else {
            isProcessingQueue = false
            updateBusyFlag()
            return
        }

        isProcessingQueue = true
        updateBusyFlag()
        let command = commandQueue.removeFirst()
        let baseURL = settings.stellariumBaseURL
        let scriptDir = settings.scriptDirectoryName

        Task {
            do {
                switch command {
                case .script(let scriptFile):
                    codeFieldText = "run: \(scriptFile)"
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

                case .direct(let code):
                    codeFieldText = "direct: \(code)"
                    let result = try await stellariumClient.runDirect(baseURL: baseURL, code: code)
                    stellariumReachable = true
                    let displayResult = result.isEmpty ? "ok" : result
                    let message = "direct OK: \(displayResult)"
                    codeFieldText = message
                    appendLog("[8090 direct] \(code) -> \(displayResult)")
                }
                processNextQueuedCommand()
            } catch {
                stellariumReachable = false
                let message = "\(command.displayText) / ERROR: \(error.localizedDescription)"
                codeFieldText = message
                appendLog("[8090] \(message)")
                commandQueue.removeAll()
                isProcessingQueue = false
                updateBusyFlag()
            }
        }
    }

    /// 20時ボタン等で更新したローカル日時を記録する
    func updateLastDateArg(_ isoDateTime: String) {
        lastDateArg = isoDateTime
    }

    /// 日時 GUI の周期ポーリング用（メインのコード欄ログを上書きせずに status のみ返す）
    func pollMainStatusSilent() async -> Result<StellariumStatus, Error> {
        guard !isPollingStatusSilent else {
            if let existing = lastStatus {
                return .success(existing)
            }
            return .failure(CancellationError())
        }
        isPollingStatusSilent = true
        defer { isPollingStatusSilent = false }

        do {
            let response = try await stellariumClient.fetchStatus(baseURL: settings.stellariumBaseURL)
            lastStatus = response.status
            lastStatusFetchedAt = response.fetchedAt
            stellariumReachable = true
            return .success(response.status)
        } catch {
            stellariumReachable = false
            return .failure(error)
        }
    }

    /// ISC Info Server（8091）経由でテキストファイルを取得する
    func fetchInfoServerText(fileName: String) async throws -> String {
        try await stellariumClient.fetchInfoServerText(
            stellariumBaseURL: settings.stellariumBaseURL,
            infoServerPort: settings.infoServerPort,
            fileName: fileName
        )
    }

    /// list_start-time.txt をローカル探索経路で読み込む
    func loadUserTimeList() -> [UserTimeEntry] {
        let dirs = StellariumCommands.searchDirectories(
            ioDirectory: settings.infoServerRootPath,
            scriptDirectory: settings.scriptDirectoryName
        )
        guard let path = StellariumCommands.resolveDataFile(DateMediaCommands.startTimeListFileName, in: dirs),
              let content = try? String(contentsOfFile: path, encoding: .utf8) else {
            return DateMediaCommands.defaultUserTimeList()
        }
        return DateMediaCommands.parseUserTimeList(content)
    }

    /// ローカル日時を core.setDate(...,"local") で送信し、Host+光害制御ON時は 250ms 後に updateLightMoonPollution.ssc を実行する
    func sendLocalDateTime(date: String, time: String) -> String {
        let sanitizedDate = DateMediaCommands.sanitizeDateInput(date)
        let sanitizedTime = DateMediaCommands.sanitizeTimeInput(time)
        let iso = "\(sanitizedDate)T\(sanitizedTime)"
        lastDateArg = iso
        let cmd = DateMediaCommands.buildSetLocalDateTimeCommand(rawDate: sanitizedDate, rawTime: sanitizedTime)
        enqueueCommands([cmd])

        if activeMode.isHostMode && dateFlagLightMoonPollution {
            Task { @MainActor [weak self] in
                try? await Task.sleep(nanoseconds: 250_000_000)
                guard let self = self,
                      self.activeMode.isHostMode,
                      self.dateFlagLightMoonPollution else {
                    return
                }
                self.runScript("updateLightMoonPollution.ssc")
            }
        }
        return cmd.displayText
    }

    /// IO ディレクトリをチルダ展開したパスとして返す
    private func expandedIODirectoryPath() -> String {
        (settings.infoServerRootPath as NSString)
            .expandingTildeInPath
            .trimmingCharacters(in: .whitespacesAndNewlines)
    }

    /// Host モード時のカウンタファイル書き出し（_tmp_count_*.isc.txt）
    func writeHostInfoCounter(fileName: String, value: Int) {
        guard activeMode.isHostMode else { return }
        let rootPath = expandedIODirectoryPath()
        guard !rootPath.isEmpty else { return }
        let fm = FileManager.default
        do {
            try fm.createDirectory(atPath: rootPath, withIntermediateDirectories: true)
            let path = (rootPath as NSString).appendingPathComponent(fileName)
            try "\(value)\r\n".write(toFile: path, atomically: true, encoding: .utf8)
        } catch {
            appendLog("[日時] カウンタファイル書込失敗 (\(fileName)): \(error.localizedDescription)")
        }
    }

    /// Host モード時のスケジューラフラグファイル作成・削除
    func syncSchedulerFlagFiles(enableLightMoon: Bool, enableAstroDawn: Bool) {
        guard activeMode.isHostMode else { return }
        syncSingleSchedulerFlag(DateMediaCommands.flagLightMoonFileName, shouldExist: enableLightMoon)
        syncSingleSchedulerFlag(DateMediaCommands.flagAstroDawnFileName, shouldExist: enableAstroDawn)
    }

    func clearSchedulerFlagFiles() {
        syncSingleSchedulerFlag(DateMediaCommands.flagLightMoonFileName, shouldExist: false)
        syncSingleSchedulerFlag(DateMediaCommands.flagAstroDawnFileName, shouldExist: false)
    }

    private func syncSingleSchedulerFlag(_ fileName: String, shouldExist: Bool) {
        guard activeMode.isHostMode else { return }
        let rootPath = expandedIODirectoryPath()
        guard !rootPath.isEmpty else { return }
        let fm = FileManager.default
        let path = (rootPath as NSString).appendingPathComponent(fileName)
        let exists = fm.fileExists(atPath: path)
        do {
            if shouldExist && !exists {
                try fm.createDirectory(atPath: rootPath, withIntermediateDirectories: true)
                try Data().write(to: URL(fileURLWithPath: path), options: .atomic)
            } else if !shouldExist && exists {
                try fm.removeItem(atPath: path)
            }
        } catch {
            appendLog("[日時] フラグファイル操作失敗 (\(fileName)): \(error.localizedDescription)")
        }
    }

    /// Host モードで Media GUI を開く際、<ioDir>/media/list_sky-image.txt を <ioDir>/list_sky-image.txt へコピーする
    func prepareHostMediaListCopy() -> String {
        guard activeMode.isHostMode else { return "" }
        let rootPath = expandedIODirectoryPath()
        guard !rootPath.isEmpty else {
            let msg = "IO ディレクトリが未設定のためコピーをスキップしました"
            appendLog("[Media] \(msg)")
            return msg
        }
        let fm = FileManager.default
        let srcPath = ((rootPath as NSString).appendingPathComponent("media") as NSString)
            .appendingPathComponent(DateMediaCommands.skyImageListFileName)
        let dstPath = (rootPath as NSString).appendingPathComponent(DateMediaCommands.skyImageListFileName)

        guard fm.fileExists(atPath: srcPath) else {
            let msg = "コピー元が見つからないためそのまま 8091 GET を試みます: \(srcPath)"
            appendLog("[Media] \(msg)")
            return msg
        }
        do {
            if fm.fileExists(atPath: dstPath) {
                try fm.removeItem(atPath: dstPath)
            }
            try fm.copyItem(atPath: srcPath, toPath: dstPath)
            let msg = "copy: \(srcPath) -> \(dstPath)"
            appendLog("[Media] \(msg)")
            return msg
        } catch {
            let msg = "コピー失敗: \(error.localizedDescription)"
            appendLog("[Media] \(msg)")
            return msg
        }
    }

    /// Host モードで media フォルダ（無ければ IO ディレクトリ）を Finder で開く
    func openMediaFolderInFinder() -> String {
        let rootPath = expandedIODirectoryPath()
        guard !rootPath.isEmpty else {
            let msg = "IO ディレクトリが未設定です"
            appendLog("[Media] \(msg)")
            return msg
        }
        let fm = FileManager.default
        let mediaPath = (rootPath as NSString).appendingPathComponent("media")
        var isDir: ObjCBool = false
        let target = (fm.fileExists(atPath: mediaPath, isDirectory: &isDir) && isDir.boolValue) ? mediaPath : rootPath
        guard fm.fileExists(atPath: target) else {
            let msg = "フォルダが存在しません: \(target)"
            appendLog("[Media] \(msg)")
            return msg
        }
        if NSWorkspace.shared.open(URL(fileURLWithPath: target, isDirectory: true)) {
            let msg = "フォルダを開きました: \(target)"
            appendLog("[Media] \(msg)")
            return msg
        } else {
            let msg = "フォルダを開けませんでした: \(target)"
            appendLog("[Media] \(msg)")
            return msg
        }
    }

    /// 方角 ON（KANA 時は setCardinalWithRuby.ssc）
    func sendCardinalOn() {
        let script = settings.appLanguage == "KANA" ? "setCardinalWithRuby.ssc" : "setCardinal.ssc"
        runScript(script)
    }

    /// 言語切替（KANA → ja_JP、Dome モードで言語変化時は updateCardinal.ssc）
    func applyAppLanguage(_ language: String) {
        let result = StellariumCommands.appLanguageCommands(
            selectedLang: language,
            isDomeMode: activeMode.isDomeMode,
            previousSentLang: lastSentAppLanguage
        )
        lastSentAppLanguage = result.effectiveLang
        enqueueCommands(result.commands)
    }

    /// 天体を選択して 500ms 後に main/status を再取得する
    func selectObject(_ target: String) {
        let trimmed = target.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else { return }
        selectedObjectText = trimmed
        enqueueCommands([StellariumCommands.selectObjectCommand(trimmed)])

        Task {
            try? await Task.sleep(nanoseconds: 500_000_000)
            fetchMainStatus()
        }
    }

    /// _tmp_starLabels.isc.txt を読み込む
    private func loadStarLabelIDsFromDisk() -> Bool {
        let dirs = StellariumCommands.searchDirectories(
            ioDirectory: settings.infoServerRootPath,
            scriptDirectory: settings.scriptDirectoryName
        )
        guard let path = StellariumCommands.resolveDataFile("_tmp_starLabels.isc.txt", in: dirs),
              let content = try? String(contentsOfFile: path, encoding: .utf8) else {
            return false
        }
        let parsed = StellariumCommands.parseKeyValueCSV(content)
        guard !parsed.isEmpty else { return false }
        starLabelIDs = parsed
        return true
    }

    /// 星個別ラベルの ON/Off（未生成時は Host モードなら createStarLabels.ssc を実行して再試行）
    func updateStarLabels(show: Bool, keys: [String], allowCreateRetry: Bool = true) {
        guard !keys.isEmpty else { return }
        if starLabelIDs.isEmpty && !loadStarLabelIDsFromDisk() {
            if allowCreateRetry && activeMode.isHostMode {
                appendLog("_tmp_starLabels.isc.txt が未生成のため createStarLabels.ssc を実行して再読込します")
                enqueueCommands([
                    .direct("LabelMgr.deleteAllLabels()"),
                    .script("createStarLabels.ssc")
                ])
                Task {
                    try? await Task.sleep(nanoseconds: 600_000_000)
                    updateStarLabels(show: show, keys: keys, allowCreateRetry: false)
                }
            } else {
                appendLog("_tmp_starLabels.isc.txt を読み込めませんでした（星個別ラベル操作をスキップ）")
            }
            return
        }

        let cmds = StellariumCommands.buildStarLabelCommands(
            labelIDs: starLabelIDs,
            starKeys: keys,
            show: show,
            appLanguage: settings.appLanguage
        )
        if cmds.isEmpty {
            appendLog("対象ラベル ID が見つかりませんでした")
            return
        }
        enqueueCommands(cmds)
    }

    /// コード欄をクリアする
    func clearCodeField() {
        codeFieldText = ""
    }

    /// lastDateArg を使った core.setDate(...) 命令をコード欄へ入力する（Tcl 版 Date ボタン互換）
    func fillCurrentDateToCodeField() {
        if case .direct(let cmd) = StellariumCommands.setDateCommand(lastDateArg) {
            codeFieldText = cmd
        }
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

    /// 整形済み天体情報（未選択時は生 JSON）をクリップボードへコピーする
    func copyObjectInfoToClipboard() {
        let formatted = formattedSelectionInfo
        let textToCopy = formatted.isEmpty ? rawStatusJSON : formatted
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

    /// 後続フェーズで未結線のコントロールが押された際の案内ログ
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
