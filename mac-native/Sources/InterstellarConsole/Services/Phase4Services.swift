import AppKit
import Foundation

// MARK: - スレッド安全バッファ（Process stderr 回収用）

private final class LockedDataBox: @unchecked Sendable {
    private let lock = NSLock()
    private var data = Data()

    func set(_ newData: Data) {
        lock.lock()
        data = newData
        lock.unlock()
    }

    func get() -> Data {
        lock.lock()
        let copy = data
        lock.unlock()
        return copy
    }
}

private func expandPath(_ raw: String) -> String {
    (raw as NSString)
        .expandingTildeInPath
        .trimmingCharacters(in: .whitespacesAndNewlines)
}

private func primaryScreenTopY() -> CGFloat {
    // プライマリ画面（メニューバーがある画面）の左上を基準 (0, 0) として Cocoa 座標へ変換する
    if let primary = NSScreen.screens.first {
        return primary.frame.maxY
    }
    if let main = NSScreen.main {
        return main.frame.maxY
    }
    return 1080.0
}

private func topLeftToCocoaRect(x: Int, y: Int, width: Int, height: Int) -> NSRect {
    let topY = primaryScreenTopY()
    let cocoaY = topY - CGFloat(y) - CGFloat(height)
    return NSRect(x: CGFloat(x), y: cocoaY, width: CGFloat(width), height: CGFloat(height))
}

// MARK: - 1. 内蔵常駐スケジューラ（isc-scheduler.tcl 相当、既定 OFF）

@MainActor
final class IscScheduler {
    static let tickIntervalSeconds: TimeInterval = 0.25
    static let flagLightMoonFileName = "flag_light_moon_pollution"
    static let flagAstroDawnFileName = "flag_astronomical_dawn"

    private let onRunScript: (String) -> Void
    private let onLog: (String) -> Void
    private let onRunningStateChange: ((Bool) -> Void)?

    private var timer: Timer?
    private var ioDirectory: String = ""
    private(set) var isRunning: Bool = false
    private var tickPhase: Int = 0
    private(set) var lightMoonRunCount: Int = 0
    private(set) var astroDawnRunCount: Int = 0

    init(
        onRunScript: @escaping (String) -> Void,
        onLog: @escaping (String) -> Void,
        onRunningStateChange: ((Bool) -> Void)? = nil
    ) {
        self.onRunScript = onRunScript
        self.onLog = onLog
        self.onRunningStateChange = onRunningStateChange
    }

    @discardableResult
    func start(ioDirectory rawDirectory: String) -> Bool {
        if isRunning {
            log("スケジューラは既に稼働中のため二重開始をスキップしました。")
            return false
        }

        let dirPath = expandPath(rawDirectory)
        var isDir: ObjCBool = false
        guard !dirPath.isEmpty,
              FileManager.default.fileExists(atPath: dirPath, isDirectory: &isDir),
              isDir.boolValue else {
            log("スケジューラを開始できません（IO ディレクトリが存在しません）: \(dirPath)")
            return false
        }

        ioDirectory = dirPath
        tickPhase = 0
        isRunning = true
        onRunningStateChange?(true)

        // 安全側の差異: 開始時に既存のフラグファイルを削除しない
        let newTimer = Timer(timeInterval: Self.tickIntervalSeconds, repeats: true) { [weak self] _ in
            Task { @MainActor [weak self] in
                self?.onTick()
            }
        }
        RunLoop.main.add(newTimer, forMode: .common)
        timer = newTimer

        log("内蔵スケジューラを開始しました（250ms 周期 / フラグ探索先: \(dirPath)）。既存フラグは保持します。")
        return true
    }

    func stop() {
        guard isRunning else { return }
        timer?.invalidate()
        timer = nil
        isRunning = false
        onRunningStateChange?(false)
        log("内蔵スケジューラを停止しました（実行回数: light=\(lightMoonRunCount), dawn=\(astroDawnRunCount)）。")
    }

    private func onTick() {
        guard isRunning else { return }
        let fm = FileManager.default
        let lightPath = (ioDirectory as NSString).appendingPathComponent(Self.flagLightMoonFileName)
        let dawnPath = (ioDirectory as NSString).appendingPathComponent(Self.flagAstroDawnFileName)

        var isDirLight: ObjCBool = false
        let hasLight = fm.fileExists(atPath: lightPath, isDirectory: &isDirLight) && !isDirLight.boolValue
        var isDirDawn: ObjCBool = false
        let hasDawn = fm.fileExists(atPath: dawnPath, isDirectory: &isDirDawn) && !isDirDawn.boolValue

        let scripts = Phase4Commands.evaluateSchedulerTick(
            tickPhase: tickPhase,
            hasLightMoonPollutionFlag: hasLight,
            hasAstronomicalDawnFlag: hasDawn
        )
        tickPhase = (tickPhase == 0) ? 1 : 0

        for script in scripts {
            if script == "updateLightMoonPollution.ssc" {
                lightMoonRunCount += 1
            } else if script == "setSolarSystem.ssc" {
                astroDawnRunCount += 1
            }
            onRunScript(script)
        }
    }

    private func log(_ message: String) {
        onLog("[Scheduler] \(message)")
    }
}

// MARK: - 2. config.ini 準備（isc-prepare.tcl 相当）

enum StellariumPreparer {
    struct PrepareResult: Sendable {
        var success: Bool = false
        var configChanged: Bool = false
        var stellariumVersion: String = "unknown"
        var logs: [String] = []
    }

    static func prepare() -> PrepareResult {
        var result = PrepareResult()
        let targetDir = AppSettings.defaultStellariumIODirectoryPath
        let fm = FileManager.default

        var isDir: ObjCBool = false
        if !fm.fileExists(atPath: targetDir, isDirectory: &isDir) {
            do {
                try fm.createDirectory(atPath: targetDir, withIntermediateDirectories: true)
            } catch {
                result.logs.append("[Preparer] エラー: ディレクトリを作成できません (\(targetDir)): \(error.localizedDescription)")
                return result
            }
        } else if !isDir.boolValue {
            result.logs.append("[Preparer] エラー: 対象パスがディレクトリではありません: \(targetDir)")
            return result
        }

        let initPath = (targetDir as NSString).appendingPathComponent("initialSettings.isc.txt")
        var initValues = InitialSettingsValues()
        if fm.fileExists(atPath: initPath) {
            if let initText = try? String(contentsOfFile: initPath, encoding: .utf8) {
                initValues = Phase4Commands.parseInitialSettingsText(initText)
                result.logs.append(
                    "[Preparer] initialSettings.isc.txt を読み込みました: AppLanguage=\(initValues.appLanguage), FlagSaveAppLanguage=\(initValues.flagSaveAppLanguage), SkyCulture=\(initValues.skyCulture)"
                )
            } else {
                result.logs.append("[Preparer] 警告: initialSettings.isc.txt の読込に失敗したため既定値を使用します: \(initPath)")
            }
        } else {
            result.logs.append("[Preparer] initialSettings.isc.txt が無いため既定値を使用します。")
        }

        let configPath = (targetDir as NSString).appendingPathComponent("config.ini")
        let backupPath = (targetDir as NSString).appendingPathComponent("config.ini.isc-backup")
        var existingConfig = ""
        let configExists = fm.fileExists(atPath: configPath)
        if configExists {
            do {
                existingConfig = try String(contentsOfFile: configPath, encoding: .utf8)
            } catch {
                result.logs.append("[Preparer] エラー: config.ini の読込に失敗したため中止します (\(configPath)): \(error.localizedDescription)")
                return result
            }
        }

        let converted = Phase4Commands.prepareConfigIni(existingText: existingConfig, initSettings: initValues)
        result.stellariumVersion = converted.stellariumVersion
        result.configChanged = converted.changed

        if converted.changed {
            if configExists && !fm.fileExists(atPath: backupPath) {
                do {
                    try fm.copyItem(atPath: configPath, toPath: backupPath)
                    result.logs.append("[Preparer] バックアップを作成しました: \(backupPath)")
                } catch {
                    result.logs.append("[Preparer] エラー: バックアップ作成に失敗したため中止します (\(backupPath)): \(error.localizedDescription)")
                    return result
                }
            } else if configExists {
                result.logs.append("[Preparer] 既存バックアップを保持します（上書きしません）: \(backupPath)")
            }

            do {
                try converted.outputText.write(toFile: configPath, atomically: true, encoding: .utf8)
            } catch {
                result.logs.append("[Preparer] エラー: config.ini 書込失敗 (\(configPath)): \(error.localizedDescription)")
                return result
            }

            result.logs.append("[Preparer] config.ini へ不足 \(converted.appendedItems.count) 件を追記しました: \(configPath)")
            for item in converted.appendedItems {
                result.logs.append("  + \(item)")
            }
        } else {
            result.logs.append("[Preparer] config.ini は変更不要でした: \(configPath)")
        }

        let versionPath = (targetDir as NSString).appendingPathComponent("stellarium_version.isc.txt")
        do {
            try "\(converted.stellariumVersion)\n".write(toFile: versionPath, atomically: true, encoding: .utf8)
        } catch {
            result.logs.append("[Preparer] エラー: stellarium_version.isc.txt 書込失敗 (\(versionPath)): \(error.localizedDescription)")
            return result
        }

        result.logs.append("[Preparer] stellarium_version.isc.txt を更新しました: \(converted.stellariumVersion)")
        result.success = true
        return result
    }
}

// MARK: - 3. プロセス・ウィンドウ制御

enum ProcessControl {
    struct ActionResult: Sendable {
        let success: Bool
        let message: String
    }

    private static let syncTimeoutSeconds: TimeInterval = 5.0

    static func launchStellarium(settings: AppSettings, fullscreen: Bool) -> ActionResult {
        let spec = Phase4Commands.buildLaunchStellariumCommand(
            customExecutablePath: settings.stellariumExecutablePath,
            fullscreen: fullscreen
        )
        guard spec.isValid else {
            return ActionResult(success: false, message: spec.errorMessage)
        }

        let executablePath = expandPath(spec.program)
        var isDir: ObjCBool = false
        guard FileManager.default.fileExists(atPath: executablePath, isDirectory: &isDir),
              !isDir.boolValue else {
            return ActionResult(
                success: false,
                message: "Stellarium 実行ファイルが見つかりません: \(executablePath)"
            )
        }
        guard FileManager.default.isExecutableFile(atPath: executablePath) else {
            return ActionResult(
                success: false,
                message: "Stellarium 実行ファイルに実行権限がありません: \(executablePath)"
            )
        }

        let process = Process()
        process.executableURL = URL(fileURLWithPath: executablePath)
        process.arguments = spec.arguments
        process.standardOutput = FileHandle.nullDevice
        process.standardError = FileHandle.nullDevice

        do {
            try process.run()
            let argsText = spec.arguments.joined(separator: " ")
            return ActionResult(
                success: true,
                message: "Stellarium を起動しました (PID=\(process.processIdentifier)): \(executablePath) \(argsText)"
            )
        } catch {
            return ActionResult(
                success: false,
                message: "Stellarium 起動に失敗しました: \(executablePath) (\(error.localizedDescription))"
            )
        }
    }

    static func killStellarium() -> ActionResult {
        let spec = Phase4Commands.buildKillStellariumCommand()
        let outcome = runSyncProcess(spec: spec, timeoutSeconds: syncTimeoutSeconds)
        if let startError = outcome.startError {
            return ActionResult(
                success: false,
                message: "Stellarium 終了コマンドの起動に失敗しました: \(startError)"
            )
        }
        if outcome.timedOut {
            return ActionResult(
                success: false,
                message: "Stellarium 終了コマンドがタイムアウトしました: \(spec.program)"
            )
        }
        if outcome.exitCode != 0 {
            return ActionResult(
                success: false,
                message: formatFailure(actionLabel: "Stellarium 終了", exitCode: outcome.exitCode, stderr: outcome.stderr)
            )
        }
        return ActionResult(
            success: true,
            message: "Stellarium 終了コマンドを実行しました (終了コード: 0)。"
        )
    }

    static func controlStellariumWindow(action: WindowAction) -> ActionResult {
        let actionName: String
        switch action {
        case .maximize: actionName = "最大化"
        case .minimize: actionName = "最小化"
        case .restore: actionName = "復帰"
        }

        let spec = Phase4Commands.buildWindowControlCommand(action: action)
        let outcome = runSyncProcess(spec: spec, timeoutSeconds: syncTimeoutSeconds)
        if let startError = outcome.startError {
            return ActionResult(
                success: false,
                message: "ウィンドウ\(actionName)コマンドの起動に失敗しました: \(startError)"
            )
        }
        if outcome.timedOut {
            return ActionResult(
                success: false,
                message: "ウィンドウ\(actionName)コマンドがタイムアウトしました。"
            )
        }
        if outcome.exitCode != 0 {
            let base = formatFailure(actionLabel: "ウィンドウ\(actionName)", exitCode: outcome.exitCode, stderr: outcome.stderr)
            return ActionResult(
                success: false,
                message: "\(base)（macOS ではシステム設定→プライバシーとセキュリティ→アクセシビリティ権限が必要な場合があります）"
            )
        }
        return ActionResult(
            success: true,
            message: "Stellarium ウィンドウ\(actionName)を実行しました (終了コード: 0)。"
        )
    }

    static func launchExternalEditor(filePath: String) -> ActionResult {
        let spec = Phase4Commands.buildExternalEditorCommand(filePath: filePath)
        guard spec.isValid else {
            return ActionResult(success: false, message: spec.errorMessage)
        }
        let outcome = runSyncProcess(spec: spec, timeoutSeconds: syncTimeoutSeconds)
        if let startError = outcome.startError {
            return ActionResult(
                success: false,
                message: "外部エディタの起動に失敗しました: \(startError)"
            )
        }
        if outcome.timedOut {
            return ActionResult(
                success: false,
                message: "外部エディタ起動コマンドがタイムアウトしました: \(spec.program)"
            )
        }
        if outcome.exitCode != 0 {
            return ActionResult(
                success: false,
                message: formatFailure(actionLabel: "外部エディタ起動", exitCode: outcome.exitCode, stderr: outcome.stderr)
            )
        }
        return ActionResult(
            success: true,
            message: "外部エディタ（TextEdit）を起動しました: \(filePath)"
        )
    }

    private struct SyncProcessOutcome {
        var exitCode: Int32 = -1
        var stderr: String = ""
        var timedOut: Bool = false
        var startError: String?
    }

    private static func runSyncProcess(spec: CommandSpec, timeoutSeconds: TimeInterval) -> SyncProcessOutcome {
        guard spec.isValid else {
            return SyncProcessOutcome(startError: spec.errorMessage)
        }

        let process = Process()
        process.executableURL = URL(fileURLWithPath: spec.program)
        process.arguments = spec.arguments
        process.standardOutput = FileHandle.nullDevice

        let stderrPipe = Pipe()
        process.standardError = stderrPipe

        let stderrBox = LockedDataBox()
        let exitSemaphore = DispatchSemaphore(value: 0)
        let drainSemaphore = DispatchSemaphore(value: 0)

        process.terminationHandler = { _ in
            exitSemaphore.signal()
        }

        do {
            try process.run()
        } catch {
            return SyncProcessOutcome(startError: "\(spec.program): \(error.localizedDescription)")
        }

        let readHandle = stderrPipe.fileHandleForReading
        DispatchQueue.global(qos: .utility).async {
            let data = readHandle.readDataToEndOfFile()
            stderrBox.set(data)
            drainSemaphore.signal()
        }

        if exitSemaphore.wait(timeout: .now() + timeoutSeconds) == .timedOut {
            process.terminate()
            _ = exitSemaphore.wait(timeout: .now() + 0.5)
            try? readHandle.close()
            let partial = String(decoding: stderrBox.get(), as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
            return SyncProcessOutcome(exitCode: -1, stderr: partial, timedOut: true)
        }

        _ = drainSemaphore.wait(timeout: .now() + 1.0)
        let stderrText = String(decoding: stderrBox.get(), as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
        return SyncProcessOutcome(exitCode: process.terminationStatus, stderr: stderrText, timedOut: false)
    }

    private static func formatFailure(actionLabel: String, exitCode: Int32, stderr: String) -> String {
        var message = "\(actionLabel) 失敗 (終了コード: \(exitCode))"
        if !stderr.isEmpty {
            message += " / stderr: \(stderr)"
        }
        return message
    }
}

// MARK: - 4. 内蔵テキストエディタ & EditorService

@MainActor
final class BuiltinTextEditorWindowController: NSObject, NSWindowDelegate, NSTextViewDelegate {
    private static var activeControllers: [ObjectIdentifier: BuiltinTextEditorWindowController] = [:]

    private let filePath: String
    private let onLog: (String) -> Void
    private let window: NSWindow
    private let fileLabel: NSTextField
    private let textView: NSTextView
    private var isModified: Bool = false

    init(filePath: String, initialContent: String, onLog: @escaping (String) -> Void) {
        self.filePath = filePath
        self.onLog = onLog

        let rect = NSRect(x: 120, y: 120, width: 720, height: 520)
        let win = NSWindow(
            contentRect: rect,
            styleMask: [.titled, .closable, .miniaturizable, .resizable],
            backing: .buffered,
            defer: false
        )
        win.backgroundColor = NSColor(srgbRed: 0, green: 0, blue: 0, alpha: 1)
        win.isReleasedWhenClosed = false

        let root = NSView(frame: rect)
        root.wantsLayer = true
        root.layer?.backgroundColor = NSColor.black.cgColor
        root.autoresizingMask = [.width, .height]

        let header = NSStackView()
        header.orientation = .horizontal
        header.spacing = 6
        header.alignment = .centerY
        header.translatesAutoresizingMaskIntoConstraints = false

        let saveButton = NSButton(title: "保存 (⌘S)", target: nil, action: nil)
        saveButton.bezelStyle = .rounded
        saveButton.keyEquivalent = "s"
        saveButton.keyEquivalentModifierMask = [.command]

        let closeButton = NSButton(title: "閉じる", target: nil, action: nil)
        closeButton.bezelStyle = .rounded

        let pathLabel = NSTextField(labelWithString: filePath)
        pathLabel.textColor = NSColor(srgbRed: 1.0, green: 0x70 / 255.0, blue: 0x30 / 255.0, alpha: 1.0)
        pathLabel.font = NSFont.monospacedSystemFont(ofSize: 11, weight: .regular)
        pathLabel.lineBreakMode = .byTruncatingMiddle
        pathLabel.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)

        header.addArrangedSubview(saveButton)
        header.addArrangedSubview(closeButton)
        header.addArrangedSubview(pathLabel)

        let scrollView = NSScrollView()
        scrollView.hasVerticalScroller = true
        scrollView.hasHorizontalScroller = true
        scrollView.borderType = .lineBorder
        scrollView.backgroundColor = NSColor(srgbRed: 0x18 / 255.0, green: 0x18 / 255.0, blue: 0x18 / 255.0, alpha: 1.0)
        scrollView.translatesAutoresizingMaskIntoConstraints = false

        let tv = NSTextView(frame: NSRect(x: 0, y: 0, width: 700, height: 460))
        tv.isEditable = true
        tv.isSelectable = true
        tv.isRichText = false
        tv.allowsUndo = true
        tv.isAutomaticQuoteSubstitutionEnabled = false
        tv.isAutomaticDashSubstitutionEnabled = false
        tv.isAutomaticTextReplacementEnabled = false
        tv.isAutomaticSpellingCorrectionEnabled = false
        tv.font = NSFont.monospacedSystemFont(ofSize: 12, weight: .regular)
        tv.textColor = NSColor(srgbRed: 1.0, green: 0xE0 / 255.0, blue: 0.0, alpha: 1.0)
        tv.backgroundColor = NSColor(srgbRed: 0x20 / 255.0, green: 0x20 / 255.0, blue: 0x20 / 255.0, alpha: 1.0)
        tv.insertionPointColor = NSColor(srgbRed: 0.0, green: 1.0, blue: 0.0, alpha: 1.0)
        tv.string = initialContent
        tv.minSize = NSSize(width: 0, height: 0)
        tv.maxSize = NSSize(width: CGFloat.greatestFiniteMagnitude, height: CGFloat.greatestFiniteMagnitude)
        tv.isVerticallyResizable = true
        tv.isHorizontallyResizable = true
        tv.textContainer?.widthTracksTextView = false
        tv.textContainer?.containerSize = NSSize(width: CGFloat.greatestFiniteMagnitude, height: CGFloat.greatestFiniteMagnitude)

        scrollView.documentView = tv

        root.addSubview(header)
        root.addSubview(scrollView)
        NSLayoutConstraint.activate([
            header.topAnchor.constraint(equalTo: root.topAnchor, constant: 8),
            header.leadingAnchor.constraint(equalTo: root.leadingAnchor, constant: 8),
            header.trailingAnchor.constraint(equalTo: root.trailingAnchor, constant: -8),
            scrollView.topAnchor.constraint(equalTo: header.bottomAnchor, constant: 6),
            scrollView.leadingAnchor.constraint(equalTo: root.leadingAnchor, constant: 8),
            scrollView.trailingAnchor.constraint(equalTo: root.trailingAnchor, constant: -8),
            scrollView.bottomAnchor.constraint(equalTo: root.bottomAnchor, constant: -8)
        ])

        win.contentView = root

        self.window = win
        self.fileLabel = pathLabel
        self.textView = tv

        super.init()

        saveButton.target = self
        saveButton.action = #selector(saveAction)
        closeButton.target = self
        closeButton.action = #selector(closeAction)
        win.delegate = self
        tv.delegate = self
        updateTitleAndHeader()
    }

    func show() {
        Self.activeControllers[ObjectIdentifier(self)] = self
        window.center()
        window.makeKeyAndOrderFront(nil)
    }

    private func updateTitleAndHeader() {
        let baseName = (filePath as NSString).lastPathComponent
        let prefix = isModified ? "(変更) " : ""
        fileLabel.stringValue = "\(prefix)\(filePath)"
        window.title = "Interstellar Console Native :: \(prefix)\(baseName)"
    }

    @objc private func saveAction() {
        _ = saveFile()
    }

    @objc private func closeAction() {
        window.performClose(nil)
    }

    @discardableResult
    private func saveFile() -> Bool {
        do {
            try textView.string.write(toFile: filePath, atomically: true, encoding: .utf8)
            isModified = false
            updateTitleAndHeader()
            onLog("ファイルを保存しました: \(filePath)")
            return true
        } catch {
            let message = "ファイル保存に失敗しました: \(filePath) (\(error.localizedDescription))"
            onLog(message)
            let alert = NSAlert()
            alert.messageText = "保存エラー"
            alert.informativeText = message
            alert.alertStyle = .warning
            alert.addButton(withTitle: "OK")
            alert.runModal()
            return false
        }
    }

    func textDidChange(_ notification: Notification) {
        if !isModified {
            isModified = true
            updateTitleAndHeader()
        }
    }

    func windowShouldClose(_ sender: NSWindow) -> Bool {
        guard isModified else { return true }

        let alert = NSAlert()
        alert.messageText = "未保存の変更"
        alert.informativeText = "終了前に変更内容を上書き保存しますか？\n\(filePath)"
        alert.alertStyle = .warning
        alert.addButton(withTitle: "保存")
        alert.addButton(withTitle: "破棄")
        alert.addButton(withTitle: "キャンセル")

        let response = alert.runModal()
        switch response {
        case .alertFirstButtonReturn:
            return saveFile()
        case .alertSecondButtonReturn:
            return true
        default:
            return false
        }
    }

    func windowWillClose(_ notification: Notification) {
        Self.activeControllers.removeValue(forKey: ObjectIdentifier(self))
    }
}

@MainActor
enum EditorService {
    @discardableResult
    static func openTextFile(
        fileName: String,
        settings: AppSettings,
        onLog: @escaping (String) -> Void
    ) -> Bool {
        let searchDirs = StellariumCommands.searchDirectories(
            ioDirectory: settings.infoServerRootPath,
            scriptDirectory: settings.scriptDirectoryName
        )
        var resolved = StellariumCommands.resolveDataFile(fileName, in: searchDirs)
        if resolved == nil && fileName == "list_sky-image.txt" {
            resolved = StellariumCommands.resolveDataFile("media/list_sky-image.txt", in: searchDirs)
        }

        guard let targetPath = resolved else {
            let ioDir = expandPath(settings.infoServerRootPath)
            var isDir: ObjCBool = false
            let canCreate = !ioDir.isEmpty
                && FileManager.default.fileExists(atPath: ioDir, isDirectory: &isDir)
                && isDir.boolValue
                && FileManager.default.isWritableFile(atPath: ioDir)
            onLog("編集対象ファイルが見つからないため中止しました（新規作成は行いません）: \(fileName) / ioDirectory 直下作成可否: \(canCreate ? "作成可能" : "不可または未作成")")
            return false
        }

        if settings.useExternalEditor {
            let result = ProcessControl.launchExternalEditor(filePath: targetPath)
            onLog(result.message)
            return result.success
        }

        guard let content = try? String(contentsOfFile: targetPath, encoding: .utf8) else {
            onLog("ファイル読込に失敗したため内蔵エディタを開けません: \(targetPath)")
            return false
        }

        let controller = BuiltinTextEditorWindowController(
            filePath: targetPath,
            initialContent: content,
            onLog: onLog
        )
        controller.show()
        onLog("内蔵エディタで開きました: \(targetPath)")
        return true
    }

    @discardableResult
    static func openDirectory(path rawPath: String, onLog: @escaping (String) -> Void) -> Bool {
        let dirPath = expandPath(rawPath)
        var isDir: ObjCBool = false
        guard !dirPath.isEmpty,
              FileManager.default.fileExists(atPath: dirPath, isDirectory: &isDir),
              isDir.boolValue else {
            onLog("フォルダが存在しないため開けません: \(dirPath)")
            return false
        }
        if NSWorkspace.shared.open(URL(fileURLWithPath: dirPath, isDirectory: true)) {
            onLog("フォルダを開きました: \(dirPath)")
            return true
        }
        onLog("フォルダを開けませんでした: \(dirPath)")
        return false
    }
}

// MARK: - 5. 時計オーバーレイ（date-monitor.tcl 相当）

@MainActor
private final class ClockOverlayView: NSView {
    private let config: DateMonitorConfig
    private let orientation: Int
    private let drawGrid: Bool
    private let horizontalCenter: Double
    private let verticalOffset: Double

    private var dateString: String = "+0000-00-00"
    private var timeString: String = "12:00:00"

    override var isFlipped: Bool { true }
    override var isOpaque: Bool { true }

    init(
        frame: NSRect,
        config: DateMonitorConfig,
        orientation: Int,
        drawGrid: Bool,
        horizontalCenter: Double,
        verticalOffset: Double
    ) {
        self.config = config
        self.orientation = orientation
        self.drawGrid = drawGrid
        self.horizontalCenter = horizontalCenter
        self.verticalOffset = verticalOffset
        super.init(frame: frame)
    }

    @available(*, unavailable)
    required init?(coder: NSCoder) {
        fatalError("init(coder:) has not been implemented")
    }

    func updateDateTime(date: String, time: String) {
        dateString = date
        timeString = time
        needsDisplay = true
    }

    override func draw(_ dirtyRect: NSRect) {
        NSColor.black.setFill()
        bounds.fill()

        guard let ctx = NSGraphicsContext.current?.cgContext else { return }
        let clockColor = NSColor(srgbRed: 1.0, green: 0x50 / 255.0, blue: 0x10 / 255.0, alpha: 1.0)

        if drawGrid {
            clockColor.setStroke()
            let path = NSBezierPath()
            let cx = bounds.midX
            let cy = bounds.midY
            path.move(to: NSPoint(x: cx, y: 0))
            path.line(to: NSPoint(x: cx, y: bounds.height))
            path.move(to: NSPoint(x: 0, y: cy))
            path.line(to: NSPoint(x: bounds.width, y: cy))
            path.lineWidth = 1.0
            path.stroke()
        }

        let fontSize = max(8, config.fontSize)
        let font = NSFont.boldSystemFont(ofSize: CGFloat(fontSize))
        let attributes: [NSAttributedString.Key: Any] = [
            .font: font,
            .foregroundColor: clockColor
        ]

        var flgSw0 = 1.0
        var flgSw1 = 0.0
        var chrSign = 1.0
        var drwSign = 1.0
        var chrRot = 0.0

        if orientation == 3 {
            flgSw0 = 0.0
            flgSw1 = 1.0
            chrSign = 1.0
            drwSign = -1.0
            chrRot = 270.0
        } else if orientation == 2 {
            flgSw0 = 1.0
            flgSw1 = 0.0
            chrSign = -1.0
            drwSign = -1.0
            chrRot = 180.0
        } else if orientation == 1 {
            flgSw0 = 0.0
            flgSw1 = 1.0
            chrSign = -1.0
            drwSign = 1.0
            chrRot = 90.0
        }

        let r = config.radiusForPlacingChars > 0.0 ? config.radiusForPlacingChars : 1630.0

        func drawArcChar(_ ch: Character, slotIndex: Double) {
            let theta = slotIndex * config.angleBetweenTwoChars
            let radTheta = Double.pi * theta / 180.0
            let chrTheta = (chrSign * theta) + chrRot
            let x0 = horizontalCenter + (r * sin(radTheta))
            let y0 = drwSign * ((r * cos(radTheta)) - r) + verticalOffset
            let x = (x0 * flgSw0) + (y0 * flgSw1)
            let y = (y0 * flgSw0) + (x0 * flgSw1)

            ctx.saveGState()
            ctx.translateBy(x: CGFloat(x), y: CGFloat(y))
            ctx.rotate(by: CGFloat(-chrTheta * Double.pi / 180.0))

            let str = String(ch) as NSString
            let size = str.size(withAttributes: attributes)
            let point = NSPoint(x: -size.width * 0.5, y: -size.height * 0.5)
            str.draw(at: point, withAttributes: attributes)

            ctx.restoreGState()
        }

        let paddedDate: String
        if dateString.count < 11 {
            paddedDate = String(repeating: " ", count: 11 - dateString.count) + dateString
        } else {
            paddedDate = dateString
        }

        let dateChars = Array(paddedDate)
        let dateLen = dateChars.count
        for idx in 0..<dateLen {
            let slot = chrSign * Double(-4 - dateLen + idx)
            drawArcChar(dateChars[idx], slotIndex: slot)
        }

        let timeChars = Array(timeString.prefix(8))
        for idx in 0..<timeChars.count {
            let slot = chrSign * Double(5 + idx)
            drawArcChar(timeChars[idx], slotIndex: slot)
        }
    }
}

@MainActor
private final class ClockOverlayWindow: NSWindow {
    var onEscape: (() -> Void)?
    private let clockView: ClockOverlayView

    override var canBecomeKey: Bool { true }
    override var canBecomeMain: Bool { false }

    init(
        config: DateMonitorConfig,
        orientation: Int,
        posX: Int,
        posY: Int,
        drawGrid: Bool
    ) {
        let r = config.radiusForPlacingChars > 0.0 ? config.radiusForPlacingChars : 1630.0
        let theta = 20.0 * config.angleBetweenTwoChars
        let radTheta = Double.pi * theta / 180.0
        let rawW = ((r * sin(radTheta)) + 2.0 * Double(config.fontSize)) * 2.0
        let rawH = (r - (r * cos(radTheta))) + 2.0 * Double(config.fontSize)

        let winW: Int
        let winH: Int
        let horizCenter: Double
        let vertOffset: Double

        if orientation == 1 || orientation == 3 {
            winW = max(120, Int(rawH.rounded()))
            winH = max(120, Int(rawW.rounded()))
            horizCenter = Double(winH) * 0.5
            vertOffset = (orientation == 3)
                ? Double(config.fontSize)
                : Double(winW - config.fontSize)
        } else {
            winW = max(120, Int(rawW.rounded()))
            winH = max(60, Int(rawH.rounded()))
            horizCenter = Double(winW) * 0.5
            vertOffset = (orientation == 2)
                ? Double(config.fontSize)
                : Double(winH - config.fontSize)
        }

        let frame = topLeftToCocoaRect(x: posX, y: posY, width: winW, height: winH)
        let view = ClockOverlayView(
            frame: NSRect(x: 0, y: 0, width: winW, height: winH),
            config: config,
            orientation: orientation,
            drawGrid: drawGrid,
            horizontalCenter: horizCenter,
            verticalOffset: vertOffset
        )
        self.clockView = view

        super.init(
            contentRect: frame,
            styleMask: [.borderless],
            backing: .buffered,
            defer: false
        )

        self.title = "Interstellar Console Native :: Clock"
        self.isOpaque = true
        self.backgroundColor = .black
        self.hasShadow = false
        self.level = .floating
        self.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary]
        self.isReleasedWhenClosed = false
        self.contentView = view
    }

    func updateDateTime(date: String, time: String) {
        clockView.updateDateTime(date: date, time: time)
    }

    override func keyDown(with event: NSEvent) {
        if event.keyCode == 53 {
            onEscape?()
            return
        }
        super.keyDown(with: event)
    }
}

@MainActor
final class ClockWindowController {
    static let pollIntervalNanoseconds: UInt64 = 500_000_000
    private static let confFileName = "date-monitor_conf.txt"

    private let pollStatus: () async -> Result<StellariumStatus, Error>
    private let onLog: (String) -> Void
    private let onModeChange: ((ClockMode) -> Void)?

    private var pollTask: Task<Void, Never>?
    private var windowA: ClockOverlayWindow?
    private var windowB: ClockOverlayWindow?
    private(set) var currentMode: ClockMode = .off
    private var pausedMode: ClockMode = .off
    private var fallbackLogged: Bool = false

    init(
        pollStatus: @escaping () async -> Result<StellariumStatus, Error>,
        onLog: @escaping (String) -> Void,
        onModeChange: ((ClockMode) -> Void)? = nil
    ) {
        self.pollStatus = pollStatus
        self.onLog = onLog
        self.onModeChange = onModeChange
    }

    func setMode(_ mode: ClockMode, settings: AppSettings) {
        clearWindows()
        pollTask?.cancel()
        pollTask = nil

        currentMode = mode
        pausedMode = .off
        fallbackLogged = false
        onModeChange?(mode)

        if mode == .off {
            log("時計表示を Off にしました。")
            return
        }

        createWindows(for: mode, settings: settings)
        startPollLoop()
        log("時計表示モードを \(Phase4Commands.clockModeDisplayName(mode)) に切り替えました。")
    }

    func stop() {
        pollTask?.cancel()
        pollTask = nil
        clearWindows()
        currentMode = .off
        pausedMode = .off
        onModeChange?(.off)
    }

    func pauseForScreenHide() {
        guard currentMode != .off else { return }
        pausedMode = currentMode
        pollTask?.cancel()
        pollTask = nil
        clearWindows()
        currentMode = .off
        onModeChange?(.off)
    }

    func resumeAfterScreenHide(settings: AppSettings) {
        guard pausedMode != .off else { return }
        let mode = pausedMode
        pausedMode = .off
        setMode(mode, settings: settings)
    }

    private func clearWindows() {
        windowA?.orderOut(nil)
        windowA?.close()
        windowA = nil
        windowB?.orderOut(nil)
        windowB?.close()
        windowB = nil
    }

    private func createWindows(for mode: ClockMode, settings: AppSettings) {
        var config = DateMonitorConfig()
        let searchDirs = StellariumCommands.searchDirectories(
            ioDirectory: settings.infoServerRootPath,
            scriptDirectory: settings.scriptDirectoryName
        )
        if let confPath = StellariumCommands.resolveDataFile(Self.confFileName, in: searchDirs) {
            if let content = try? String(contentsOfFile: confPath, encoding: .utf8) {
                config = Phase4Commands.parseDateMonitorConfig(content)
                if !config.ignoredSourceLines.isEmpty {
                    log("\(confPath) 内の source 行は無視しました（\(config.ignoredSourceLines.count) 件）。")
                }
            } else {
                log("\(confPath) の読込に失敗したため既定値で時計を表示します。")
            }
        } else {
            log("\(Self.confFileName) が見つからないため既定値で時計を表示します。")
        }

        let drawGrid = (mode == .grid)
        let wantA = (mode == .a || mode == .ab || mode == .grid)
        let wantB = (mode == .b || mode == .ab || mode == .grid)

        if wantA {
            var orientA = config.orientationA
            if orientA < 0 {
                orientA = 0
                log("ORIENTATION_A が無効値のため既定 orientation=0 を使用します。")
            }
            let win = ClockOverlayWindow(
                config: config,
                orientation: orientA,
                posX: config.posXScreenA,
                posY: config.posYScreenA,
                drawGrid: drawGrid
            )
            win.onEscape = { [weak self] in
                self?.stop()
                self?.log("Esc キーにより時計表示を閉じました。")
            }
            win.orderFrontRegardless()
            windowA = win
        }

        if wantB && (config.orientationB >= 0 || mode == .b) {
            var orientB = config.orientationB
            if orientB < 0 {
                orientB = 2
                log("ORIENTATION_B が無効値のため既定 orientation=2 を使用します。")
            }
            let win = ClockOverlayWindow(
                config: config,
                orientation: orientB,
                posX: config.posXScreenB,
                posY: config.posYScreenB,
                drawGrid: drawGrid
            )
            win.onEscape = { [weak self] in
                self?.stop()
                self?.log("Esc キーにより時計表示を閉じました。")
            }
            win.orderFrontRegardless()
            windowB = win
        }

        applyPCFallbackTime()
    }

    private func startPollLoop() {
        pollTask = Task { @MainActor [weak self] in
            while !Task.isCancelled {
                guard let self = self, self.currentMode != .off else { break }
                let result = await self.pollStatus()
                guard !Task.isCancelled, self.currentMode != .off else { break }
                switch result {
                case .success(let status):
                    let parts = DateMediaCommands.parseIsoDateTime(status.time?.local ?? "")
                    if parts.valid {
                        self.applyDateTime(date: parts.date, time: parts.time)
                    } else {
                        self.handlePollFailure("local 日時が取得できませんでした")
                    }
                case .failure(let error):
                    self.handlePollFailure(error.localizedDescription)
                }
                try? await Task.sleep(nanoseconds: Self.pollIntervalNanoseconds)
            }
        }
    }

    private func handlePollFailure(_ reason: String) {
        if !fallbackLogged {
            fallbackLogged = true
            log("Stellarium 日時取得に失敗したため PC 時刻へフォールバックします（以降同ログは省略）: \(reason)")
        }
        applyPCFallbackTime()
    }

    private func applyPCFallbackTime() {
        let now = Date()
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyy-MM-dd"
        let d = formatter.string(from: now)
        formatter.dateFormat = "HH:mm:ss"
        let t = formatter.string(from: now)
        applyDateTime(date: d, time: t)
    }

    private func applyDateTime(date: String, time: String) {
        windowA?.updateDateTime(date: date, time: time)
        windowB?.updateDateTime(date: date, time: time)
    }

    private func log(_ message: String) {
        onLog("[Clock] \(message)")
    }
}

// MARK: - 6. 黒マスクウィンドウ（black-mask.tcl 相当）

@MainActor
private final class BlackMaskContentView: NSView {
    var onDoubleClick: (() -> Void)?

    override var isOpaque: Bool { true }

    override func draw(_ dirtyRect: NSRect) {
        NSColor.black.setFill()
        bounds.fill()
    }

    override func mouseDown(with event: NSEvent) {
        if event.clickCount >= 2 {
            onDoubleClick?()
            return
        }
        super.mouseDown(with: event)
    }
}

@MainActor
private final class BlackMaskPanelWindow: NSWindow {
    var onEscape: (() -> Void)?

    override var canBecomeKey: Bool { true }
    override var canBecomeMain: Bool { false }

    override func keyDown(with event: NSEvent) {
        if event.keyCode == 53 {
            onEscape?()
            return
        }
        super.keyDown(with: event)
    }
}

@MainActor
final class BlackMaskWindowController {
    static let watchIntervalNanoseconds: UInt64 = 5_000_000_000
    static let maxConsecutiveFailures: Int = 3

    private let pollStatus: () async -> Result<StellariumStatus, Error>
    private let onLog: (String) -> Void
    private let onVisibilityChange: ((Bool) -> Void)?

    private var window: BlackMaskPanelWindow?
    private var watchTask: Task<Void, Never>?
    private var consecutiveFailures: Int = 0
    private(set) var isVisible: Bool = false

    init(
        pollStatus: @escaping () async -> Result<StellariumStatus, Error>,
        onLog: @escaping (String) -> Void,
        onVisibilityChange: ((Bool) -> Void)? = nil
    ) {
        self.pollStatus = pollStatus
        self.onLog = onLog
        self.onVisibilityChange = onVisibilityChange
    }

    func show(spec: BlackMaskSpec) {
        guard spec.valid else {
            log(spec.errorMessage)
            return
        }

        consecutiveFailures = 0
        watchTask?.cancel()
        watchTask = nil

        let frame = topLeftToCocoaRect(x: spec.x, y: spec.y, width: spec.width, height: spec.height)
        let win: BlackMaskPanelWindow
        if let existing = window {
            win = existing
            win.setFrame(frame, display: true)
        } else {
            let created = BlackMaskPanelWindow(
                contentRect: frame,
                styleMask: [.borderless],
                backing: .buffered,
                defer: false
            )
            created.title = "Interstellar Console Native :: Black Mask"
            created.isOpaque = true
            created.backgroundColor = .black
            created.hasShadow = false
            created.level = .floating
            created.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary]
            created.isReleasedWhenClosed = false
            created.onEscape = { [weak self] in
                self?.hide(reason: "Esc キーにより黒マスクを閉じました。")
            }

            let contentView = BlackMaskContentView(frame: NSRect(x: 0, y: 0, width: spec.width, height: spec.height))
            contentView.autoresizingMask = [.width, .height]
            contentView.onDoubleClick = { [weak self] in
                self?.hide(reason: "ダブルクリックにより黒マスクを閉じました。")
            }
            created.contentView = contentView
            window = created
            win = created
        }

        win.orderFrontRegardless()
        isVisible = true
        onVisibilityChange?(true)
        startWatchLoop()
        log("黒マスクを表示しました (w=\(spec.width), h=\(spec.height), x=\(spec.x), y=\(spec.y))。")
    }

    func hide(reason: String = "") {
        watchTask?.cancel()
        watchTask = nil
        consecutiveFailures = 0
        if let win = window {
            win.orderOut(nil)
        }
        let wasVisible = isVisible
        isVisible = false
        onVisibilityChange?(false)
        if wasVisible && !reason.isEmpty {
            log(reason)
        }
    }

    private func startWatchLoop() {
        watchTask = Task { @MainActor [weak self] in
            while !Task.isCancelled {
                try? await Task.sleep(nanoseconds: Self.watchIntervalNanoseconds)
                guard !Task.isCancelled, let self = self, self.isVisible else { break }

                let result = await self.pollStatus()
                guard !Task.isCancelled, self.isVisible else { break }
                switch result {
                case .success:
                    self.consecutiveFailures = 0
                case .failure(let error):
                    self.consecutiveFailures += 1
                    self.log("Stellarium 監視応答失敗 (\(self.consecutiveFailures)/\(Self.maxConsecutiveFailures)): \(error.localizedDescription)")
                    if self.consecutiveFailures >= Self.maxConsecutiveFailures {
                        self.hide(reason: "Stellarium 応答が \(Self.maxConsecutiveFailures) 回連続で失敗したため黒マスクを自動で閉じました。")
                        break
                    }
                }
            }
        }
    }

    private func log(_ message: String) {
        onLog("[BlackMask] \(message)")
    }
}
