import AppKit
import Darwin
import SwiftUI

/// macOS アプリのライフサイクル管理用デリゲート
/// swift run で直接起動した場合でも前面表示・キーボードフォーカスを確保する。
@MainActor
final class ISCAppDelegate: NSObject, NSApplicationDelegate {
    var onShouldTerminate: (() -> Bool)?
    var onTerminate: (() -> Void)?

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApplication.shared.setActivationPolicy(.regular)
        NSApplication.shared.activate()
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }

    func applicationShouldTerminate(_ sender: NSApplication) -> NSApplication.TerminateReply {
        if let onShouldTerminate = onShouldTerminate, !onShouldTerminate() {
            return .terminateCancel
        }
        return .terminateNow
    }

    func applicationWillTerminate(_ notification: Notification) {
        onTerminate?()
    }
}

/// Interstellar Console Native（Mac ネイティブ版）エントリポイント
@main
struct ISCApp: App {
    @NSApplicationDelegateAdaptor(ISCAppDelegate.self) private var appDelegate
    @StateObject private var viewModel: AppViewModel

    @MainActor
    init() {
        let options = LaunchOptions.parse()
        if options.killOnly {
            // --kill は明示指定時のみ Stellarium プロセスのみ終了して自身も終了する
            let result = ProcessControl.killStellarium()
            if result.success {
                print(result.message)
                Darwin.exit(0)
            } else {
                fputs("\(result.message)\n", stderr)
                Darwin.exit(1)
            }
        }
        _viewModel = StateObject(wrappedValue: AppViewModel(launchOptions: options))
    }

    var body: some Scene {
        WindowGroup {
            MainWindowView(viewModel: viewModel)
                .preferredColorScheme(.dark)
                .navigationTitle(viewModel.windowTitle)
                .onAppear {
                    let vm = viewModel
                    appDelegate.onShouldTerminate = { [weak vm] in
                        vm?.handleUrgentClosePrompt() ?? true
                    }
                    appDelegate.onTerminate = { [weak vm] in
                        vm?.shutdownServices()
                    }
                    viewModel.startInitialServicesIfNeeded()
                }
        }
        .defaultSize(width: 1280, height: 780)
        .commands {
            CommandMenu("モード切替") {
                ForEach(LaunchMode.allCases) { mode in
                    Button(mode.displayName) {
                        viewModel.switchMode(to: mode)
                    }
                }
            }
        }
    }
}
