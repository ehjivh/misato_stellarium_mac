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

    /// サブパネル（日時 / Media / 待機・終了 / Remote接続先）表示フラグ
    @Published var showDateSheet: Bool = false
    @Published var showMediaSheet: Bool = false
    @Published var showStandbySheet: Bool = false
    @Published var showRemoteHostSheet: Bool = false

    /// フェーズ4実行時状態
    @Published var isStandbyMode: Bool = false
    @Published var standbyScreenHidden: Bool = false
    @Published var standbyGuiHidden: Bool = false
    @Published var remoteHostDomeMode: Bool = false
    @Published var remoteId: Int = 0
    @Published var currentMinFps: Double = 18.0
    @Published var clockMode: ClockMode = .off
    @Published var isSchedulerRunning: Bool = false
    @Published var isBlackMaskVisible: Bool = false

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
    private var scheduler: IscScheduler?
    private var clockController: ClockWindowController?
    private var blackMaskController: BlackMaskWindowController?
    private var didStartServices = false
    private var noFullscreenFlag = false
    private var allowDirectClose = false
    private var isShowingUrgentPrompt = false
    private var standbyBackupMinFps: Double = 18.0
    private var activeSkyImageIDs: Set<String> = []

    /// 直列コマンドキュー（Stellarium の direct 1行制約と順序保証のため）
    private var commandQueue: [StellariumCommand] = []
    private var isProcessingQueue = false
    private var isFetchingStatus = false
    private var inFlightSilentPollTask: Task<Result<StellariumStatusResponse, Error>, Never>?

    /// 星個別ラベル ID マップ（_tmp_starLabels.isc.txt）
    private var starLabelIDs: [String: String] = [:]
    private var lastSentAppLanguage: String
    private var lastDateArg: String

    private let documentURLs = [
        "https://stellarium.org/doc/head/scripting.html",
        "http://www.nct9.ne.jp/m_hiroi/tcl_tk_doc/"
    ]
    private var documentURLIndex = 0

    /// Host 時は自身のモード、Remote 時は取得したホスト側 FlagDomeMode に従う
    var isEffectiveDomeMode: Bool {
        activeMode.isHostMode ? activeMode.isDomeMode : remoteHostDomeMode
    }

    /// ウィンドウタイトル（Tcl 版の形式に準拠）
    var windowTitle: String {
        let role = activeMode.isHostMode ? "Host" : settings.stellariumBaseURL
        return "Interstellar Console Native :: main (\(activeMode.shortLabel), macOS, \(role))"
    }

    /// UI 言語辞書で主要ラベルを変換する（辞書外はそのまま返す）
    func tr(_ text: String) -> String {
        Phase4Commands.translateUIText(text, targetLang: settings.uiLanguage)
    }

    /// selectioninfo（HTML）の整形済みプレーンテキスト
    var formattedSelectionInfo: String {
        guard let html = lastStatus?.selectioninfo, !html.isEmpty else { return "" }
        return StellariumCommands.formatSelectionInfoHTML(html)
    }

    init(launchOptions: LaunchOptions = .parse()) {
        self.settingsFilePath = settingsStore.settingsURL.path

        var loadedSettings: AppSettings
        var initialLogs: [String] = []
        do {
            loadedSettings = try settingsStore.load()
        } catch {
            loadedSettings = .default
            initialLogs.append("設定読込エラーのため既定値を使用: \(error.localizedDescription)")
        }

        // 起動引数による実行時上書き（永続化は画面操作時のみ行う）
        if let argLang = launchOptions.uiLanguage {
            loadedSettings.uiLanguage = Phase4Commands.normalizeUILanguage(argLang)
        }
        if let argMask = launchOptions.blackMaskSpec {
            loadedSettings.blackMaskSpec = argMask
        }
        if launchOptions.enableScheduler {
            loadedSettings.schedulerEnabled = true
        }
        if launchOptions.prepareOnStartup {
            loadedSettings.prepareOnStartup = true
        }
        if launchOptions.manageStellarium {
            loadedSettings.manageStellariumProcess = true
        }

        let resolvedMode = launchOptions.mode ?? loadedSettings.defaultLaunchMode
        self.settings = loadedSettings
        self.activeMode = resolvedMode
        self.noFullscreenFlag = launchOptions.noFullscreen
        self.dateFlagLightMoonPollution = resolvedMode.isHostMode
        self.dateFlagAstronomicalDawn = resolvedMode.isHostMode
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

        self.scheduler = IscScheduler(
            onRunScript: { [weak self] script in
                self?.runScript(script)
            },
            onLog: { [weak self] message in
                self?.appendLog(message)
            },
            onRunningStateChange: { [weak self] running in
                self?.isSchedulerRunning = running
            }
        )

        self.clockController = ClockWindowController(
            pollStatus: { [weak self] in
                guard let self = self else {
                    return .failure(CancellationError())
                }
                return await self.pollMainStatusSilent()
            },
            onLog: { [weak self] message in
                self?.appendLog(message)
            },
            onModeChange: { [weak self] mode in
                self?.clockMode = mode
            }
        )

        self.blackMaskController = BlackMaskWindowController(
            pollStatus: { [weak self] in
                guard let self = self else {
                    return .failure(CancellationError())
                }
                return await self.pollMainStatusSilent()
            },
            onLog: { [weak self] message in
                self?.appendLog(message)
            },
            onVisibilityChange: { [weak self] visible in
                self?.isBlackMaskVisible = visible
            }
        )

        reloadObjectLists()
    }

    /// 起動時のバックグラウンドサービス初期化（重複起動防止付き）
    func startInitialServicesIfNeeded() {
        guard !didStartServices else { return }
        didStartServices = true

        // 1. config.ini 準備（既定 OFF、引数 --prepare または設定有効時のみ）
        if settings.prepareOnStartup {
            runPrepareConfig()
        }

        // 2. ISC Info Server（8091）
        if activeMode.isHostMode && settings.autoStartInfoServer {
            startInfoServer()
        } else if !activeMode.isHostMode {
            appendLog("Remote モードのためローカル ISC Info Server（8091）の自動起動をスキップしました")
        }

        // 3. 内蔵常駐スケジューラ（既定 OFF、Host のみ）
        syncSchedulerState()

        // 4. Stellarium 起動管理（既定 OFF、Host のみ）
        if settings.manageStellariumProcess && activeMode.isHostMode {
            if activeMode == .dome {
                runLaunchStellarium(fullscreen: !noFullscreenFlag, maximizeAfterDelay: noFullscreenFlag)
            } else if activeMode == .navi {
                runLaunchStellarium(fullscreen: false, maximizeAfterDelay: false)
            }
        }

        // 5. 黒マスク（指定時のみ）
        let maskSpecText = settings.blackMaskSpec.trimmingCharacters(in: .whitespacesAndNewlines)
        if !maskSpecText.isEmpty {
            let spec = Phase4Commands.parseBlackMaskSpec(maskSpecText)
            if spec.valid {
                blackMaskController?.show(spec: spec)
            } else {
                appendLog("[BlackMask] 起動時指定エラー: \(spec.errorMessage)")
            }
        }

        // 6. Remote モード時は接続先選択シートを表示
        if activeMode == .remote {
            showRemoteHostSheet = true
        }
    }

    /// 終了時のクリーンアップ
    func shutdownServices() {
        scheduler?.stop()
        clockController?.stop()
        blackMaskController?.hide()
        removeTrackedSkyImagesOnExit()
        if activeMode.isHostMode {
            clearSchedulerFlagFiles()
        }
        infoServer?.stop()
    }

    /// 起動モードを切り替える
    func switchMode(to mode: LaunchMode) {
        let previousMode = activeMode
        guard previousMode != mode else { return }

        let wasHost = previousMode.isHostMode
        if wasHost && !mode.isHostMode {
            clearSchedulerFlagFiles()
            dateFlagLightMoonPollution = false
            dateFlagAstronomicalDawn = false
        } else if !wasHost && mode.isHostMode {
            dateFlagLightMoonPollution = true
            dateFlagAstronomicalDawn = true
            remoteHostDomeMode = false
        }

        activeMode = mode
        appendLog("モードを \(mode.displayName) に切り替えました")
        codeFieldText = "モード切替: \(mode.displayName)"

        if mode.isHostMode {
            if mode == .dome {
                runScript("setFlagDomeMode.ssc")
            } else if previousMode == .dome {
                runScript("unsetFlagDomeMode.ssc")
            }
            if settings.autoStartInfoServer && infoServerState == .stopped {
                startInfoServer()
                appendLog("Host モードへ切り替えたため ISC Info Server の自動起動を開始しました")
            }
        } else {
            remoteHostDomeMode = false
            showRemoteHostSheet = true
        }

        syncSchedulerState()
    }

    /// 現在の設定を JSON ファイルへ保存し、データファイルを再読込する
    func saveSettings() {
        settings.uiLanguage = Phase4Commands.normalizeUILanguage(settings.uiLanguage)
        do {
            try settingsStore.save(settings)
            reloadObjectLists()
            starLabelIDs.removeAll()
            syncSchedulerState()
            let message = "設定を保存しました: \(settingsFilePath) (UI言語: \(settings.uiLanguage), スケジューラ: \(settings.schedulerEnabled ? "ON" : "Off"))"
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

    /// 日時 GUI・時計・黒マスクの周期ポーリング用（リクエスト合流付き・メインのコード欄ログを上書きしない）
    func pollMainStatusSilent() async -> Result<StellariumStatus, Error> {
        if let existing = inFlightSilentPollTask {
            let sharedResult = await existing.value
            return sharedResult.map { $0.status }
        }

        let baseURL = settings.stellariumBaseURL
        let client = stellariumClient
        let task = Task<Result<StellariumStatusResponse, Error>, Never> {
            do {
                let response = try await client.fetchStatus(baseURL: baseURL)
                return .success(response)
            } catch {
                return .failure(error)
            }
        }
        inFlightSilentPollTask = task
        defer { inFlightSilentPollTask = nil }

        let result = await task.value
        switch result {
        case .success(let response):
            lastStatus = response.status
            lastStatusFetchedAt = response.fetchedAt
            stellariumReachable = true
            return .success(response.status)
        case .failure(let error):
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
            isDomeMode: isEffectiveDomeMode,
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

    // MARK: - フェーズ4機能（編集・準備・プロセス/ウィンドウ制御・Dome・時計・黒マスク・待機メニュー・Remote）

    /// 表示中の Sky Image ID を追跡する（終了・再起動時の自動解除用）
    func updateTrackedSkyImages(activeIDs: [String]) {
        activeSkyImageIDs = Set(activeIDs)
    }

    private func removeTrackedSkyImagesOnExit() {
        guard !activeSkyImageIDs.isEmpty else { return }
        let cmds = activeSkyImageIDs.sorted().map { DateMediaCommands.buildRemoveSkyImageCommand($0) }
        activeSkyImageIDs.removeAll()
        appendLog("[Media] 終了のため表示中の Sky Image \(cmds.count) 件を解除します")
        sendDirectLines(cmds)
    }

    /// 内蔵または外部エディタ（TextEdit）でテキストファイルを開く
    @discardableResult
    func openEditableFile(_ fileName: String) -> Bool {
        EditorService.openTextFile(fileName: fileName, settings: settings) { [weak self] message in
            self?.codeFieldText = message
            self?.appendLog(message)
        }
    }

    /// 設定ディレクトリ（infoServerRootPath）を Finder で開く
    @discardableResult
    func openConfigFolder() -> Bool {
        EditorService.openDirectory(path: settings.infoServerRootPath) { [weak self] message in
            self?.codeFieldText = message
            self?.appendLog(message)
        }
    }

    /// config.ini 準備処理を実行する（明示操作のため設定 OFF でも実行可）
    func runPrepareConfig() {
        let result = StellariumPreparer.prepare()
        for line in result.logs {
            appendLog(line)
        }
        if let last = result.logs.last {
            codeFieldText = last
        }
    }

    /// Stellarium を起動する
    func runLaunchStellarium(fullscreen: Bool, maximizeAfterDelay: Bool) {
        let result = ProcessControl.launchStellarium(settings: settings, fullscreen: fullscreen)
        codeFieldText = result.message
        appendLog(result.message)
        if result.success && maximizeAfterDelay {
            Task { @MainActor [weak self] in
                try? await Task.sleep(nanoseconds: 2_000_000_000)
                guard let self = self else { return }
                self.appendLog("Dome (--no-fullscreen) のため Stellarium ウィンドウ最大化を試行します。")
                self.runWindowControl(.maximize)
            }
        }
    }

    /// 設定パネルの「Stellarium起動」ボタン（明示操作のため設定 OFF でも実行可）
    func runLaunchStellariumManual() {
        let isDome = (activeMode == .dome)
        let fullscreen = isDome && !noFullscreenFlag
        runLaunchStellarium(fullscreen: fullscreen, maximizeAfterDelay: isDome && noFullscreenFlag)
    }

    /// Stellarium プロセスのみ終了する（明示操作のため設定 OFF でも実行可）
    func runKillStellarium() {
        let result = ProcessControl.killStellarium()
        codeFieldText = result.message
        appendLog(result.message)
    }

    /// osascript 経由で Stellarium ウィンドウを制御する
    func runWindowControl(_ action: WindowAction) {
        let result = ProcessControl.controlStellariumWindow(action: action)
        codeFieldText = result.message
        appendLog(result.message)
    }

    /// 黒マスクを表示/非表示トグルする
    func toggleBlackMask() {
        guard let controller = blackMaskController else { return }
        if controller.isVisible {
            controller.hide(reason: "手動操作により黒マスクを非表示にしました。")
            return
        }
        let spec = Phase4Commands.parseBlackMaskSpec(settings.blackMaskSpec)
        guard spec.valid else {
            let msg = "[BlackMask] 設定値エラー: \(spec.errorMessage)"
            codeFieldText = msg
            appendLog(msg)
            return
        }
        controller.show(spec: spec)
    }

    /// 内蔵常駐スケジューラの稼働状態を設定・モードと同期する
    func syncSchedulerState() {
        guard let scheduler = scheduler else { return }
        if settings.schedulerEnabled && activeMode.isHostMode {
            if !scheduler.isRunning {
                scheduler.start(ioDirectory: settings.infoServerRootPath)
            }
        } else if scheduler.isRunning {
            scheduler.stop()
        }
    }

    /// Dome モードの方角切替コマンド（core.moveToAltAzi）を送信する
    func sendDomeAzimuth(targetAzimuth: Double, durationSec: Int) {
        let trimmedAlt = viewAltitudeText.trimmingCharacters(in: .whitespacesAndNewlines)
        let parsedAlt = Double(trimmedAlt) ?? Double.nan
        let result = Phase4Commands.buildDomeAzimuthCommand(
            currentAltitude: parsedAlt,
            targetAzimuth: targetAzimuth,
            durationSec: durationSec
        )
        guard result.valid else {
            let msg = "方角切替エラー: \(result.errorMessage)"
            codeFieldText = msg
            appendLog(msg)
            return
        }
        viewAzimuthText = StellariumCommands.formatFixed(result.normalizedAzimuth, decimals: 2)
        sendDirect(result.command)
    }

    /// 時計オーバーレイモードを切り替える（Off / A / B / ON / 調整）
    func setClockMode(_ modeText: String) {
        guard let mode = Phase4Commands.parseClockMode(modeText) else {
            appendLog("[Clock] 不明な時計モード指定: \(modeText)")
            return
        }
        clockController?.setMode(mode, settings: settings)
    }

    // MARK: - 待機・終了メニュー / Urgent 終了 / 自プロセス再起動

    /// 「終」ボタン押下時：timerate 0 と MinFps 0.2 を送って待機メニューを開く
    func openStandbyExitMenu() {
        standbyBackupMinFps = currentMinFps
        isStandbyMode = true
        standbyScreenHidden = false
        standbyGuiHidden = false
        sendDirectLines([
            "core.setTimeRate(0.0)",
            "core.setMinFps(0.2)"
        ])
        appendLog("待機メニューを開きました（timerate=0, MinFps=0.2）。")
        showStandbySheet = true
    }

    func restoreMinFpsAttempt(backup: Double) {
        let formatted = StellariumCommands.formatFixed(backup, decimals: 1)
        appendLog("MinFps を元の値 (\(formatted)) へ戻す試行を送信します。")
        sendDirect("core.setMinFps(\(formatted))")
    }

    func standbyExitAll() {
        showStandbySheet = false
        isStandbyMode = false
        restoreMinFpsAttempt(backup: standbyBackupMinFps)
        if settings.manageStellariumProcess {
            runKillStellarium()
        } else {
            appendLog("Stellarium プロセス管理が OFF のため自アプリのみ終了します。")
        }
        allowDirectClose = true
        NSApplication.shared.terminate(nil)
    }

    func standbySwitchNaviDome() {
        let nextMode: LaunchMode = (activeMode == .dome) ? .navi : .dome
        restoreMinFpsAttempt(backup: standbyBackupMinFps)
        if restartSelf(nextMode: nextMode) {
            showStandbySheet = false
        }
    }

    func standbyRestartGUI() {
        restoreMinFpsAttempt(backup: standbyBackupMinFps)
        if restartSelf(nextMode: activeMode) {
            showStandbySheet = false
        }
    }

    func standbyMinimizeScreen() {
        runWindowControl(.minimize)
        clockController?.pauseForScreenHide()
        standbyScreenHidden = true
    }

    func standbyMinimizeGUI() {
        for window in NSApplication.shared.windows where window.styleMask.contains(.miniaturizable) {
            window.miniaturize(nil)
        }
        standbyGuiHidden = true
    }

    func returnFromStandbyMenu() {
        guard isStandbyMode || showStandbySheet else { return }
        showStandbySheet = false
        isStandbyMode = false
        if standbyScreenHidden {
            runWindowControl(.restore)
            clockController?.resumeAfterScreenHide(settings: settings)
            standbyScreenHidden = false
        }
        restoreMinFpsAttempt(backup: standbyBackupMinFps)
        if standbyGuiHidden {
            for window in NSApplication.shared.windows where window.isMiniaturized {
                window.deminiaturize(nil)
            }
            NSApplication.shared.activate()
            standbyGuiHidden = false
        }
    }

    /// 自プロセスを再起動する（失敗時はログを出して現行プロセスを継続）
    @discardableResult
    func restartSelf(nextMode: LaunchMode) -> Bool {
        let exeURL: URL
        if let bundleURL = Bundle.main.executableURL {
            exeURL = bundleURL
        } else if let firstArg = CommandLine.arguments.first, !firstArg.isEmpty {
            exeURL = URL(fileURLWithPath: firstArg)
        } else {
            appendLog("自プロセス実行ファイルのパスを特定できないため再起動を中止しました。")
            return false
        }

        guard FileManager.default.isExecutableFile(atPath: exeURL.path) else {
            appendLog("自プロセス実行ファイルが実行不可のため再起動を中止しました: \(exeURL.path)")
            return false
        }

        var args = [
            "--mode", nextMode.rawValue,
            "--lang", Phase4Commands.normalizeUILanguage(settings.uiLanguage)
        ]
        if settings.schedulerEnabled {
            args.append("--enable-scheduler")
        }
        if settings.manageStellariumProcess {
            args.append("--manage-stellarium")
        }
        if noFullscreenFlag {
            args.append("--no-fullscreen")
        }
        let trimmedMask = settings.blackMaskSpec.trimmingCharacters(in: .whitespacesAndNewlines)
        if !trimmedMask.isEmpty && Phase4Commands.parseBlackMaskSpec(trimmedMask).valid {
            args.append("--black-mask")
            args.append(trimmedMask)
        }

        removeTrackedSkyImagesOnExit()
        infoServer?.stop()

        let process = Process()
        process.executableURL = exeURL
        process.arguments = args
        process.standardOutput = FileHandle.nullDevice
        process.standardError = FileHandle.nullDevice

        do {
            try process.run()
            appendLog("自プロセスを再起動します: \(exeURL.path) \(args.joined(separator: " "))")
            allowDirectClose = true
            NSApplication.shared.terminate(nil)
            return true
        } catch {
            appendLog("自プロセス再起動に失敗しました: \(exeURL.path) (\(error.localizedDescription))")
            if activeMode.isHostMode && settings.autoStartInfoServer {
                startInfoServer()
            }
            return false
        }
    }

    /// Host モード時のウィンドウ閉じ / アプリ終了確認（Urgent Exit メニュー）
    /// Remote モードまたは明示終了許可済みの場合はそのまま閉じる
    func handleUrgentClosePrompt() -> Bool {
        if !activeMode.isHostMode || allowDirectClose {
            return true
        }
        if isShowingUrgentPrompt {
            return false
        }
        isShowingUrgentPrompt = true
        defer { isShowingUrgentPrompt = false }

        let alert = NSAlert()
        alert.messageText = "Urgent Exit"
        alert.informativeText = settings.uiLanguage == "en"
            ? "Stellarium & ISC: Emergency Exit Menu. Select an action:"
            : "Stellarium & ISC: 非常用 終了メニュー\n以下より選択してください:"
        alert.alertStyle = .warning
        alert.addButton(withTitle: tr("全終了"))
        alert.addButton(withTitle: tr("Navi/Dome切替"))
        alert.addButton(withTitle: tr("GUI再起動"))
        alert.addButton(withTitle: tr("キャンセル"))

        let response = alert.runModal()
        switch response {
        case .alertFirstButtonReturn:
            if settings.manageStellariumProcess {
                runKillStellarium()
            } else {
                appendLog("Stellarium プロセス管理が OFF のため自アプリのみ終了します。")
            }
            allowDirectClose = true
            return true
        case .alertSecondButtonReturn:
            let nextMode: LaunchMode = (activeMode == .dome) ? .navi : .dome
            return restartSelf(nextMode: nextMode)
        case .alertThirdButtonReturn:
            return restartSelf(nextMode: activeMode)
        default:
            return false
        }
    }

    // MARK: - Remote 詳細（list_host.txt / /new_remote_id / FlagDomeMode 追従）

    /// Remote 接続先選択シートの確定処理
    func connectRemoteHost(hostname: String, port0: UInt16, port1: UInt16, largeGUI: Bool) {
        let trimmedHost = hostname.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmedHost.isEmpty else { return }

        showRemoteHostSheet = false
        settings.stellariumBaseURL = "http://\(trimmedHost):\(port0)"
        settings.infoServerPort = port1
        settings.useLargeGUI = largeGUI

        do {
            try settingsStore.save(settings)
        } catch {
            appendLog("[Remote] 接続先設定の保存に失敗しました: \(error.localizedDescription)")
        }
        appendLog("[Remote] 接続先を更新しました: \(settings.stellariumBaseURL) (InfoServer:\(port1))")
        requestRemoteIdAndSync()
    }

    /// Remote 接続先選択シートのキャンセル（従来設定で継続）
    func cancelRemoteHostSelection() {
        showRemoteHostSheet = false
        appendLog("[Remote] 接続先選択がキャンセルされたため現在の設定で継続します (\(settings.stellariumBaseURL) / Info:\(settings.infoServerPort))。")
    }

    /// 8091 GET /new_remote_id で Remote ID（1..9）を取得してホストモードへ追従する
    func requestRemoteIdAndSync() {
        Task { @MainActor [weak self] in
            guard let self = self else { return }
            do {
                let body = try await self.fetchInfoServerText(fileName: "new_remote_id")
                let parsedID = Phase4Commands.parseRemoteIdResponse(body)
                if parsedID <= 0 {
                    self.remoteId = 0
                    self.appendLog("[Remote] /new_remote_id が上限超過または無効応答 ('\(body.trimmingCharacters(in: .whitespacesAndNewlines))') のため ID なしで継続します。")
                } else {
                    self.remoteId = parsedID
                    self.appendLog("[Remote] Remote ID=\(parsedID) を取得しました（現在設定取得は getCurrentSettings_\(parsedID).ssc を使用）。")
                }
            } catch {
                self.remoteId = 0
                self.appendLog("[Remote] /new_remote_id 取得失敗のため ID なしで継続します: \(error.localizedDescription)")
            }
            self.syncHostDomeMode()
        }
    }

    /// ホストの FlagDomeMode に 1 回追従する（接続時・手動ボタン時のみ、常時監視しない）
    func syncHostDomeMode() {
        let id = (activeMode == .remote) ? remoteId : 0
        let sscName = "getCurrentSettings_\(id).ssc"
        let txtName = "_tmp_currentSettings_\(id).isc.txt"

        appendLog("[Remote] ホスト追従を実行します (\(sscName) -> \(txtName))。")
        runScript(sscName)

        Task { @MainActor [weak self] in
            try? await Task.sleep(nanoseconds: 500_000_000)
            guard let self = self else { return }
            do {
                let body = try await self.fetchInfoServerText(fileName: txtName)
                let kv = StellariumCommands.parseKeyValueCSV(body)
                guard let rawFlag = kv["FlagDomeMode"] else {
                    self.appendLog("[Remote] \(txtName) に FlagDomeMode が含まれていません。")
                    return
                }
                let hostDome = (rawFlag.trimmingCharacters(in: .whitespacesAndNewlines).lowercased() == "true")
                self.remoteHostDomeMode = hostDome
                self.appendLog("[Remote] ホスト FlagDomeMode=\(hostDome ? "true (Dome)" : "false (Navi)") に追従しました。")
            } catch {
                self.appendLog("[Remote] \(txtName) の取得に失敗しました: \(error.localizedDescription)")
            }
        }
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
