import SwiftUI

/// media-gui.tcl 同等の Sky Image 表示・解除シート
struct MediaPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let onClose: () -> Void

    @State private var soloMode: Bool = false
    @State private var entries: [SkyImageEntry] = []
    @State private var checkedStates: [Bool] = []
    @State private var logText: String = "-"
    @State private var didCleanupOnClose: Bool = false

    private var large: Bool {
        viewModel.settings.useLargeGUI
    }

    private var isHost: Bool {
        viewModel.activeMode.isHostMode
    }

    private var titleText: String {
        let suffix = isHost ? "Host" : viewModel.settings.stellariumBaseURL
        return "Interstellar Console Native :: media (\(suffix))"
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text(titleText)
                    .font(ISCTheme.bodyFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Spacer()
                Button(viewModel.tr("閉じる")) {
                    cleanupOnClose()
                    onClose()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10))
            }

            ISCLabelFrame("Sky Image", large: large, expandsHeight: true) {
                VStack(alignment: .leading, spacing: 6) {
                    HStack(spacing: 6) {
                        Text(viewModel.tr("画像選択"))
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                        Spacer()
                        Toggle(viewModel.tr("1つだけ表示"), isOn: $soloMode)
                            .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        Button(viewModel.tr("全Off")) {
                            removeAllSkyImages(logWhenEmpty: true)
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
                        Button(viewModel.tr("再読込")) {
                            Task { await refreshList() }
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
                        if isHost {
                            Button(viewModel.tr("編集")) {
                                let ok = viewModel.openEditableFile(DateMediaCommands.skyImageListFileName)
                                logText = ok
                                    ? "\(DateMediaCommands.skyImageListFileName) を開きました"
                                    : "\(DateMediaCommands.skyImageListFileName) を開けませんでした（ログを確認してください）"
                            }
                            .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
                        }
                    }

                    ScrollView {
                        VStack(alignment: .leading, spacing: 4) {
                            if entries.isEmpty {
                                Text("表示可能な Sky Image 定義がありません（\(DateMediaCommands.skyImageListFileName) を確認してください）。")
                                    .font(ISCTheme.smallFont(large: large))
                                    .foregroundColor(ISCTheme.textForeground)
                                    .frame(maxWidth: .infinity, alignment: .leading)
                                    .padding(.vertical, 6)
                            } else {
                                ForEach(0..<entries.count, id: \.self) { idx in
                                    let entry = entries[idx]
                                    HStack(spacing: 8) {
                                        Toggle(
                                            entry.id,
                                            isOn: Binding(
                                                get: { idx < checkedStates.count ? checkedStates[idx] : false },
                                                set: { newValue in toggleImage(index: idx, newChecked: newValue) }
                                            )
                                        )
                                        .toggleStyle(ISCCheckboxToggleStyle(large: large))

                                        Text("(\(entry.rawFilename), \(entry.frame), \(entry.lon), \(entry.lat), \(entry.angSize))")
                                            .font(ISCTheme.smallFont(large: large))
                                            .foregroundColor(ISCTheme.textForeground)
                                            .lineLimit(1)
                                        Spacer()
                                    }
                                }
                            }
                        }
                        .frame(maxWidth: .infinity, alignment: .leading)
                    }
                }
            }

            HStack(spacing: 4) {
                Text("Log")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                TextField("", text: .constant(logText))
                    .disabled(true)
                    .iscEntryStyle(large: large)
                if isHost {
                    Button(viewModel.tr("フォルダを開く")) {
                        logText = viewModel.openMediaFolderInFinder()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 3))
                }
            }
        }
        .padding(12)
        .frame(width: 640, height: 420)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
        .task {
            didCleanupOnClose = false
            await refreshList()
        }
        .onDisappear {
            cleanupOnClose()
        }
    }

    // MARK: - Actions

    private func refreshList() async {
        if !entries.isEmpty {
            removeAllSkyImages(logWhenEmpty: false)
        }

        if isHost {
            let copyMessage = viewModel.prepareHostMediaListCopy()
            if !copyMessage.isEmpty {
                logText = copyMessage
            }
        }

        do {
            let content = try await viewModel.fetchInfoServerText(fileName: DateMediaCommands.skyImageListFileName)
            let parsed = DateMediaCommands.parseSkyImageList(
                content,
                scriptDirectory: viewModel.settings.scriptDirectoryName
            )
            entries = parsed
            checkedStates = Array(repeating: false, count: parsed.count)
            syncActiveSkyImages()
            let msg = "\(DateMediaCommands.skyImageListFileName) を読み込みました（\(parsed.count) 件）"
            logText = msg
            viewModel.appendLog("[Media] \(msg)")
        } catch {
            entries = []
            checkedStates = []
            syncActiveSkyImages()
            let msg = "GET \(DateMediaCommands.skyImageListFileName) 失敗: \(error.localizedDescription)"
            logText = msg
            viewModel.appendLog("[Media] \(msg)")
        }
    }

    private func toggleImage(index: Int, newChecked: Bool) {
        guard index >= 0 && index < entries.count && index < checkedStates.count else { return }
        var nextStates = checkedStates
        let cmds = DateMediaCommands.buildSkyImageToggleCommands(
            entries: entries,
            checkedStates: &nextStates,
            targetIndex: index,
            newChecked: newChecked,
            soloMode: soloMode
        )
        checkedStates = nextStates
        syncActiveSkyImages()
        if let last = cmds.last {
            logText = last
        }
        viewModel.sendDirectLines(cmds)
    }

    private func removeAllSkyImages(logWhenEmpty: Bool) {
        var nextStates = checkedStates
        let cmds = DateMediaCommands.buildRemoveAllSkyImagesCommands(
            entries: entries,
            checkedStates: &nextStates
        )
        checkedStates = nextStates
        syncActiveSkyImages()
        if !cmds.isEmpty {
            let msg = "表示中の Sky Image \(cmds.count) 件を解除します"
            logText = msg
            viewModel.appendLog("[Media] \(msg)")
            viewModel.sendDirectLines(cmds)
        } else if logWhenEmpty {
            logText = "表示中の Sky Image はありません"
        }
    }

    private func syncActiveSkyImages() {
        var activeIDs: [String] = []
        let count = min(entries.count, checkedStates.count)
        for idx in 0..<count where checkedStates[idx] {
            activeIDs.append(entries[idx].id)
        }
        viewModel.updateTrackedSkyImages(activeIDs: activeIDs)
    }

    private func cleanupOnClose() {
        guard !didCleanupOnClose else { return }
        didCleanupOnClose = true

        if checkedStates.contains(true) {
            let msg = "Media GUI を閉じるため表示中の Sky Image を全て解除します（destroy_media_gui 準拠）"
            logText = msg
            viewModel.appendLog("[Media] \(msg)")
            removeAllSkyImages(logWhenEmpty: false)
        }
    }
}
