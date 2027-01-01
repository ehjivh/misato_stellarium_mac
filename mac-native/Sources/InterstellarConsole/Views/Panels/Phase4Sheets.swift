import AppKit
import SwiftUI

/// 「終」ボタン押下時の待機・終了メニューシート（misato-gui.tcl .dlg_stdby_mode 準拠）
struct StandbyExitMenuSheet: View {
    @ObservedObject var viewModel: AppViewModel
    let onClose: () -> Void

    @State private var didHandleExit: Bool = false

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Standby mode: Exit?")
                .font(ISCTheme.bodyFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)

            Text(
                viewModel.settings.uiLanguage == "en"
                    ? "Stellarium & ISC are in standby mode. Select an action:"
                    : "Stellarium & ISC は現在、省電力待機中です。\n以下より選択してください:"
            )
            .font(ISCTheme.smallFont(large: large))
            .foregroundColor(ISCTheme.textForeground)

            VStack(spacing: 6) {
                Button(viewModel.tr("全終了")) {
                    didHandleExit = true
                    viewModel.standbyExitAll()
                }
                .buttonStyle(
                    ISCButtonStyle(
                        background: ISCTheme.exitButtonBackground,
                        foreground: ISCTheme.exitButtonForeground,
                        font: ISCTheme.bodyFont(large: large),
                        verticalPadding: 5,
                        expandsWidth: true
                    )
                )

                Button(viewModel.tr("Navi/Dome切替")) {
                    didHandleExit = true
                    viewModel.standbySwitchNaviDome()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.bodyFont(large: large), verticalPadding: 5, expandsWidth: true))

                Button(viewModel.tr("GUI再起動")) {
                    didHandleExit = true
                    viewModel.standbyRestartGUI()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.bodyFont(large: large), verticalPadding: 5, expandsWidth: true))

                Button(viewModel.tr("Screen最小化")) {
                    viewModel.standbyMinimizeScreen()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.bodyFont(large: large), verticalPadding: 5, expandsWidth: true))

                Button(viewModel.tr("GUI最小化")) {
                    viewModel.standbyMinimizeGUI()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.bodyFont(large: large), verticalPadding: 5, expandsWidth: true))

                Button(viewModel.tr("操作へ戻る")) {
                    didHandleExit = true
                    viewModel.returnFromStandbyMenu()
                    onClose()
                }
                .buttonStyle(
                    ISCButtonStyle(
                        background: ISCTheme.reloadButtonBackground,
                        foreground: ISCTheme.selectedTabBackground,
                        font: ISCTheme.bodyFont(large: large),
                        verticalPadding: 5,
                        expandsWidth: true
                    )
                )
            }
        }
        .padding(14)
        .frame(width: 340)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
        .onDisappear {
            if !didHandleExit {
                viewModel.returnFromStandbyMenu()
            }
        }
    }
}

/// Remote モード接続先選択シート（list_host.txt 一覧 + 直接入力 + Large GUI + 編集）
struct RemoteHostSelectionSheet: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var entries: [RemoteHostEntry] = []
    @State private var statusMessage: String = ""
    @State private var directHost: String = "localhost"
    @State private var defaultPort0: UInt16 = 8090
    @State private var largeGUI: Bool = true
    @State private var didSelectOrCancel: Bool = false

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text(viewModel.tr("接続先を選んでください"))
                    .font(ISCTheme.bodyFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Spacer()
                Button(viewModel.tr("再読込")) {
                    reloadHosts()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
                Button(viewModel.tr("編集")) {
                    _ = viewModel.openEditableFile("list_host.txt")
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
            }

            ISCLabelFrame("list_host.txt", large: large) {
                ScrollView {
                    VStack(alignment: .leading, spacing: 4) {
                        if entries.isEmpty {
                            Text(statusMessage.isEmpty ? "有効な接続先エントリがありません。" : statusMessage)
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.textForeground)
                                .frame(maxWidth: .infinity, alignment: .leading)
                                .padding(.vertical, 4)
                        } else {
                            ForEach(entries) { entry in
                                let title = entry.description.isEmpty
                                    ? "\(entry.hostname) (\(entry.port0)/\(entry.port1))"
                                    : "\(entry.hostname) --- \(entry.description)"
                                Button(title) {
                                    didSelectOrCancel = true
                                    viewModel.connectRemoteHost(
                                        hostname: entry.hostname,
                                        port0: entry.port0,
                                        port1: entry.port1,
                                        largeGUI: largeGUI
                                    )
                                }
                                .buttonStyle(
                                    ISCButtonStyle(
                                        font: ISCTheme.smallFont(large: large),
                                        horizontalPadding: 8,
                                        verticalPadding: 4,
                                        expandsWidth: true
                                    )
                                )
                            }
                        }
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                }
                .frame(minHeight: 110, maxHeight: 200)
            }

            HStack(spacing: 4) {
                Text("http://")
                    .font(ISCTheme.codeFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                TextField("host", text: $directHost)
                    .iscEntryStyle(large: large)
                    .onSubmit {
                        connectDirect()
                    }
                Text(":\(defaultPort0),\(viewModel.settings.infoServerPort)")
                    .font(ISCTheme.codeFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Button(viewModel.tr("接続")) {
                    connectDirect()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10, verticalPadding: 3))
            }

            Toggle(viewModel.tr("Large GUI を使用"), isOn: $largeGUI)
                .toggleStyle(ISCCheckboxToggleStyle(large: large))

            HStack {
                if !entries.isEmpty && !statusMessage.isEmpty {
                    Text(statusMessage)
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.textForeground)
                }
                Spacer()
                Button(viewModel.tr("キャンセル")) {
                    didSelectOrCancel = true
                    viewModel.cancelRemoteHostSelection()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10, verticalPadding: 3))
            }
        }
        .padding(14)
        .frame(width: 480)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
        .onAppear {
            parseInitialDirectHost()
            largeGUI = true
            didSelectOrCancel = false
            reloadHosts()
        }
        .onDisappear {
            if !didSelectOrCancel {
                viewModel.cancelRemoteHostSelection()
            }
        }
    }

    private func parseInitialDirectHost() {
        let trimmed = viewModel.settings.stellariumBaseURL.trimmingCharacters(in: .whitespacesAndNewlines)
        if let components = URLComponents(string: trimmed), let host = components.host, !host.isEmpty {
            directHost = host
            if let port = components.port, port > 0 && port <= 65535 {
                defaultPort0 = UInt16(port)
            } else {
                defaultPort0 = 8090
            }
        } else {
            directHost = "localhost"
            defaultPort0 = 8090
        }
    }

    private func reloadHosts() {
        let searchDirs = StellariumCommands.searchDirectories(
            ioDirectory: viewModel.settings.infoServerRootPath,
            scriptDirectory: viewModel.settings.scriptDirectoryName
        )
        guard let path = StellariumCommands.resolveDataFile("list_host.txt", in: searchDirs) else {
            entries = []
            statusMessage = "list_host.txt が見つかりません（直接入力で接続できます）。"
            return
        }
        guard let content = try? String(contentsOfFile: path, encoding: .utf8) else {
            entries = []
            statusMessage = "list_host.txt の読込に失敗しました: \(path)"
            return
        }
        let parsed = Phase4Commands.parseHostListText(content)
        entries = parsed.entries
        if parsed.invalidLineCount > 0 {
            let msg = "list_host.txt 内に無効な行が \(parsed.invalidLineCount) 件ありました（不正ポートはスキップ）。"
            statusMessage = msg
            viewModel.appendLog("[Remote] \(msg)")
        } else {
            statusMessage = ""
        }
    }

    private func connectDirect() {
        let host = directHost.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !host.isEmpty else { return }
        didSelectOrCancel = true
        viewModel.connectRemoteHost(
            hostname: host,
            port0: defaultPort0,
            port1: viewModel.settings.infoServerPort,
            largeGUI: largeGUI
        )
    }
}

// MARK: - メインウィンドウの閉じる操作（Host 時 Urgent Exit 確認）フック

@MainActor
private final class HostCloseProxyDelegate: NSObject, NSWindowDelegate {
    weak var originalDelegate: NSWindowDelegate?
    var shouldCloseHandler: () -> Bool

    init(originalDelegate: NSWindowDelegate?, shouldCloseHandler: @escaping () -> Bool) {
        self.originalDelegate = originalDelegate
        self.shouldCloseHandler = shouldCloseHandler
        super.init()
    }

    override func responds(to aSelector: Selector!) -> Bool {
        if aSelector == #selector(NSWindowDelegate.windowShouldClose(_:)) {
            return true
        }
        if super.responds(to: aSelector) {
            return true
        }
        return originalDelegate?.responds(to: aSelector) ?? false
    }

    override func forwardingTarget(for aSelector: Selector!) -> Any? {
        if aSelector == #selector(NSWindowDelegate.windowShouldClose(_:)) {
            return nil
        }
        if let original = originalDelegate, original.responds(to: aSelector) {
            return original
        }
        return super.forwardingTarget(for: aSelector)
    }

    func windowShouldClose(_ sender: NSWindow) -> Bool {
        guard shouldCloseHandler() else {
            return false
        }
        return originalDelegate?.windowShouldClose?(sender) ?? true
    }
}

/// SwiftUI のメインウィンドウの NSWindowDelegate をラップし、閉じるボタン押下時に確認を挟む
struct WindowCloseInterceptor: NSViewRepresentable {
    let shouldClose: () -> Bool

    func makeCoordinator() -> Coordinator {
        Coordinator(shouldClose: shouldClose)
    }

    func makeNSView(context: Context) -> InterceptorView {
        let view = InterceptorView()
        let coordinator = context.coordinator
        view.onWindowChange = { [weak coordinator] window in
            coordinator?.attach(to: window)
        }
        return view
    }

    func updateNSView(_ nsView: InterceptorView, context: Context) {
        context.coordinator.shouldClose = shouldClose
        context.coordinator.proxyDelegate?.shouldCloseHandler = shouldClose
        if let window = nsView.window {
            context.coordinator.attach(to: window)
        }
    }

    @MainActor
    final class InterceptorView: NSView {
        var onWindowChange: ((NSWindow?) -> Void)?

        override func viewDidMoveToWindow() {
            super.viewDidMoveToWindow()
            onWindowChange?(window)
        }
    }

    @MainActor
    final class Coordinator {
        var shouldClose: () -> Bool
        fileprivate var proxyDelegate: HostCloseProxyDelegate?
        weak var attachedWindow: NSWindow?

        init(shouldClose: @escaping () -> Bool) {
            self.shouldClose = shouldClose
        }

        func attach(to window: NSWindow?) {
            guard let window = window else { return }
            if attachedWindow === window && window.delegate === proxyDelegate {
                return
            }
            if window.delegate is HostCloseProxyDelegate {
                return
            }
            let proxy = HostCloseProxyDelegate(
                originalDelegate: window.delegate,
                shouldCloseHandler: shouldClose
            )
            proxyDelegate = proxy
            attachedWindow = window
            window.delegate = proxy
        }
    }
}
