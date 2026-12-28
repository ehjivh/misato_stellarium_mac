import AppKit
import SwiftUI

/// macOS アプリのライフサイクル管理用デリゲート
/// swift run で直接起動した場合でも前面表示・キーボードフォーカスを確保する。
@MainActor
final class ISCAppDelegate: NSObject, NSApplicationDelegate {
    var onTerminate: (() -> Void)?

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApplication.shared.setActivationPolicy(.regular)
        NSApplication.shared.activate()
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }

    func applicationWillTerminate(_ notification: Notification) {
        onTerminate?()
    }
}

/// Interstellar Console Native（Mac ネイティブ版）エントリポイント
@main
struct ISCApp: App {
    @NSApplicationDelegateAdaptor(ISCAppDelegate.self) private var appDelegate
    @StateObject private var viewModel = AppViewModel(launchOptions: .parse())

    var body: some Scene {
        WindowGroup {
            MainWindowView(viewModel: viewModel)
                .preferredColorScheme(.dark)
                .navigationTitle(viewModel.windowTitle)
                .onAppear {
                    let vm = viewModel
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
