import SwiftUI

/// Objects 1 / Objects 2 のスロット識別子
enum ObjectsListSlot {
    case objects1
    case objects2

    var title: String {
        switch self {
        case .objects1: return "Objects 1"
        case .objects2: return "Objects 2"
        }
    }

    var sections: [(name: String, file: String)] {
        switch self {
        case .objects1:
            return [
                ("春", "objects_spring.txt"),
                ("夏", "objects_summer.txt"),
                ("etc.1", "objects_etc1.txt")
            ]
        case .objects2:
            return [
                ("秋", "objects_autumn.txt"),
                ("冬", "objects_winter.txt"),
                ("etc.2", "objects_etc2.txt")
            ]
        }
    }
}

/// misato-gui.tcl の .lf_dso_p0（Objects パネル）
struct ObjectsControlPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var filterNGC = false
    @State private var filterIC = false
    @State private var filterM = true
    @State private var hintsText = "0.0"
    @State private var labelsText = "0.0"
    @State private var fovCircularText = "1.0000"

    private let zoomDegrees = ["32", "16", "8", "4", "2", "1", "0.3", "0.1", "0.03", "0.01"]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Objects", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                ISCSectionBanner("星雲/星団 一覧", large: large)
                row("位置表示") {
                    actionButton("ON") {
                        viewModel.sendDirectLines([
                            "NebulaMgr.setFlagHints(true)",
                            "NebulaMgr.setFlagShow(true)"
                        ])
                    }
                    actionButton("Off") {
                        viewModel.sendDirectLines([
                            "NebulaMgr.setFlagHints(false)",
                            "NebulaMgr.setFlagShow(false)"
                        ])
                    }
                }
                row("カタログ選択") {
                    Toggle("NGC", isOn: $filterNGC)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        .onChange(of: filterNGC) { _, _ in sendCatalogFilters() }
                    Toggle("IC", isOn: $filterIC)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        .onChange(of: filterIC) { _, _ in sendCatalogFilters() }
                    Toggle("M", isOn: $filterM)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        .onChange(of: filterM) { _, _ in sendCatalogFilters() }
                }
                row("ヒント") {
                    actionButton("0") { applyHints(0.0) }
                    TextField("", text: $hintsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 42)
                        .onSubmit {
                            applyHints(StellariumCommands.parseDouble(hintsText, fallback: 0.0))
                        }
                    actionButton("＜") {
                        applyHints(StellariumCommands.parseDouble(hintsText, fallback: 0.0) - 0.5)
                    }
                    actionButton("＞") {
                        applyHints(StellariumCommands.parseDouble(hintsText, fallback: 0.0) + 0.5)
                    }
                }
                row("ラベル") {
                    actionButton("0") { applyLabels(0.0) }
                    TextField("", text: $labelsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 42)
                        .onSubmit {
                            applyLabels(StellariumCommands.parseDouble(labelsText, fallback: 0.0))
                        }
                    actionButton("＜") {
                        applyLabels(StellariumCommands.parseDouble(labelsText, fallback: 0.0) - 0.5)
                    }
                    actionButton("＞") {
                        applyLabels(StellariumCommands.parseDouble(labelsText, fallback: 0.0) + 0.5)
                    }
                }

                ISCSectionBanner("天体 個別", large: large)
                row("写真表示") {
                    actionButton("Off") { viewModel.runScript("unsetDSOImages.ssc") }
                    actionButton("ON") { viewModel.runScript("setDSOImages.ssc") }
                }
                row("リセット") {
                    actionButton("マーカー") { viewModel.sendDirect("core.setSelectedObjectMarkerVisible(false)") }
                    actionButton("VIEW") { viewModel.runScript("localInitView.ssc") }
                }
                row("天体選択") {
                    TextField("", text: $viewModel.selectedObjectText)
                        .iscEntryStyle(large: large)
                        .frame(width: 82)
                        .onSubmit { viewModel.selectObject(viewModel.selectedObjectText) }
                    actionButton("SET") { viewModel.selectObject(viewModel.selectedObjectText) }
                }

                ISCSectionBanner("移動&ズーム(度)", large: large)
                LazyVGrid(
                    columns: Array(repeating: GridItem(.flexible(), spacing: 3), count: 5),
                    spacing: 3
                ) {
                    ForEach(zoomDegrees, id: \.self) { degree in
                        Button(degree) {
                            viewModel.enqueueCommands(
                                StellariumCommands.dsoZoomCommands(
                                    fovLabel: degree,
                                    isDomeMode: viewModel.activeMode.isDomeMode
                                )
                            )
                        }
                        .buttonStyle(
                            ISCButtonStyle(
                                font: ISCTheme.smallFont(large: large),
                                horizontalPadding: 4,
                                verticalPadding: 2,
                                expandsWidth: true
                            )
                        )
                    }
                }

                ISCSectionBanner("視野円(度)", large: large)
                HStack(spacing: 3) {
                    stubButton("編集", label: "視野円 編集", phase: 4)
                    actionButton("Off") {
                        viewModel.sendDirect("SpecialMarkersMgr.setFlagFOVCircularMarker(false)")
                    }
                    TextField("", text: $fovCircularText)
                        .iscEntryStyle(large: large)
                        .frame(width: 58)
                        .onSubmit {
                            applyFovCircular(StellariumCommands.parseDouble(fovCircularText, fallback: 1.0))
                        }
                    actionButton("ON") {
                        applyFovCircular(StellariumCommands.parseDouble(fovCircularText, fallback: 1.0))
                    }
                }

                if !viewModel.fovCircularPresets.isEmpty {
                    LazyVGrid(
                        columns: Array(repeating: GridItem(.flexible(), spacing: 3), count: 4),
                        spacing: 3
                    ) {
                        ForEach(viewModel.fovCircularPresets) { entry in
                            if entry.isSpacer {
                                Color.clear.frame(height: 1)
                            } else {
                                Button(entry.label) {
                                    applyFovCircular(StellariumCommands.parseDouble(entry.target, fallback: 1.0))
                                }
                                .buttonStyle(
                                    ISCButtonStyle(
                                        font: ISCTheme.smallFont(large: large),
                                        horizontalPadding: 4,
                                        verticalPadding: 2,
                                        expandsWidth: true
                                    )
                                )
                            }
                        }
                    }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func sendCatalogFilters() {
        viewModel.enqueueCommands([
            StellariumCommands.catalogFilterCommand(ngc: filterNGC, ic: filterIC, messier: filterM)
        ])
    }

    private func applyHints(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        hintsText = formatted
        viewModel.sendDirect("NebulaMgr.setHintsAmount(\(formatted))")
    }

    private func applyLabels(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        labelsText = formatted
        viewModel.sendDirect("NebulaMgr.setLabelsAmount(\(formatted))")
    }

    private func applyFovCircular(_ size: Double) {
        let adjusted = size < 0.0 ? 0.0001 : size
        let formatted = StellariumCommands.formatFixed(adjusted, decimals: 4)
        fovCircularText = formatted
        viewModel.sendDirectLines([
            "SpecialMarkersMgr.setFOVCircularMarkerSize(\(formatted))",
            "SpecialMarkersMgr.setFlagFOVCircularMarker(true)"
        ])
    }

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(label)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(minWidth: 74, alignment: .leading)
                .lineLimit(1)
            content()
            Spacer(minLength: 0)
        }
    }

    private func actionButton(_ title: String, action: @escaping () -> Void) -> some View {
        Button(title, action: action)
            .buttonStyle(
                ISCButtonStyle(
                    font: ISCTheme.smallFont(large: large),
                    horizontalPadding: 5,
                    verticalPadding: 2
                )
            )
    }

    private func stubButton(_ title: String, label: String, phase: Int) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature(label, phase: phase)
        }
        .buttonStyle(
            ISCButtonStyle(
                font: ISCTheme.smallFont(large: large),
                horizontalPadding: 5,
                verticalPadding: 2
            )
        )
    }
}

/// misato-gui.tcl の .lf_dso_p1 / .lf_dso_p2（Objects 1 / Objects 2）
struct ObjectsListPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let slot: ObjectsListSlot

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame(slot.title, large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 8) {
                ForEach(slot.sections, id: \.file) { section in
                    VStack(alignment: .leading, spacing: 4) {
                        HStack(spacing: 6) {
                            ISCSectionBanner(section.name, large: large)
                            if viewModel.activeMode.isHostMode {
                                Button("編集") {
                                    viewModel.reportUnimplementedFeature("\(section.file) 編集", phase: 4)
                                }
                                .buttonStyle(
                                    ISCButtonStyle(
                                        font: ISCTheme.smallFont(large: large),
                                        horizontalPadding: 5,
                                        verticalPadding: 2
                                    )
                                )
                            }
                        }

                        let found = viewModel.objectListFound[section.file] ?? false
                        let entries = viewModel.objectListSections[section.file] ?? []
                        if !found {
                            Text("\(section.file) が見つかりません（IO/スクリプトディレクトリへ配置してください）")
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.textForeground)
                                .padding(.vertical, 2)
                        } else if entries.isEmpty {
                            Text("\(section.file) に登録天体がありません")
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.textForeground)
                                .padding(.vertical, 2)
                        } else {
                            LazyVGrid(
                                columns: Array(repeating: GridItem(.flexible(), spacing: 3), count: 3),
                                spacing: 3
                            ) {
                                ForEach(entries) { entry in
                                    if entry.isSpacer {
                                        Color.clear.frame(height: 1)
                                    } else {
                                        Button(entry.label) {
                                            viewModel.selectObject(entry.target)
                                        }
                                        .buttonStyle(
                                            ISCButtonStyle(
                                                font: ISCTheme.smallFont(large: large),
                                                horizontalPadding: 4,
                                                verticalPadding: 2,
                                                expandsWidth: true
                                            )
                                        )
                                    }
                                }
                            }
                        }
                    }
                }
                Spacer(minLength: 0)
            }
        }
    }
}

/// misato-gui.tcl の .lf_objinfo（Object Info パネル）
struct ObjectInfoPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    private static let timeFormatter: DateFormatter = {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "yyyy-MM-dd HH:mm:ss"
        return formatter
    }()

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Object Info", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 6) {
                HStack(spacing: 6) {
                    Button("Reload") {
                        viewModel.fetchMainStatus()
                    }
                    .disabled(viewModel.isBusy)
                    .buttonStyle(
                        ISCButtonStyle(
                            background: ISCTheme.reloadButtonBackground,
                            foreground: ISCTheme.reloadButtonForeground,
                            font: ISCTheme.smallFont(large: large),
                            horizontalPadding: 8,
                            verticalPadding: 3
                        )
                    )

                    Button("クリップボードへコピー") {
                        viewModel.copyObjectInfoToClipboard()
                    }
                    .buttonStyle(
                        ISCButtonStyle(
                            font: ISCTheme.smallFont(large: large),
                            horizontalPadding: 8,
                            verticalPadding: 3
                        )
                    )

                    if let fetchedAt = viewModel.lastStatusFetchedAt {
                        Text("取得: \(Self.timeFormatter.string(from: fetchedAt))")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.textForeground)
                    }

                    Spacer()
                }

                // ステータス要約
                ISCSectionBanner("main/status 要約", large: large)
                if let status = viewModel.lastStatus {
                    VStack(alignment: .leading, spacing: 2) {
                        infoLine("ローカル時刻", status.time?.local ?? "-")
                        infoLine("UTC", status.time?.utc ?? "-")
                        infoLine("場所", formatLocation(status.location))
                        infoLine("FOV", status.view?.fov.map { String(format: "%.3f°", $0) } ?? "-")
                        infoLine("TimeRate", status.time?.timerate.map { String($0) } ?? "-")
                    }
                    .padding(6)
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .background(ISCTheme.entryBackground)
                } else {
                    Text("まだ取得されていません。上部の「Reload」を押してください。")
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.textForeground)
                        .padding(4)
                }

                // selectioninfo（HTML 整形済みプレーンテキスト）
                ISCSectionBanner("selectioninfo（整形済み）", large: large)
                ScrollView {
                    let formatted = viewModel.formattedSelectionInfo
                    Text(formatted.isEmpty ? "（未取得または未選択）" : formatted)
                        .font(ISCTheme.codeFont(large: large))
                        .foregroundColor(ISCTheme.textForeground)
                        .textSelection(.enabled)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(6)
                }
                .frame(minHeight: 100, maxHeight: 180)
                .background(ISCTheme.entryBackground)
                .overlay(
                    Rectangle()
                        .stroke(ISCTheme.entryBorder, lineWidth: 1)
                        .allowsHitTesting(false)
                )

                // 生 JSON
                ISCSectionBanner("生 JSON（GET /api/main/status）", large: large)
                ScrollView {
                    Text(viewModel.rawStatusJSON.isEmpty ? "（未取得）" : viewModel.rawStatusJSON)
                        .font(ISCTheme.codeFont(large: large))
                        .foregroundColor(ISCTheme.entryForeground)
                        .textSelection(.enabled)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(6)
                }
                .frame(minHeight: 90, maxHeight: 150)
                .background(ISCTheme.entryBackground)
                .overlay(
                    Rectangle()
                        .stroke(ISCTheme.entryBorder, lineWidth: 1)
                        .allowsHitTesting(false)
                )

                // 内部ログ
                ISCSectionBanner("アプリ動作ログ", large: large)
                ScrollView {
                    VStack(alignment: .leading, spacing: 2) {
                        ForEach(Array(viewModel.logEntries.enumerated()), id: \.offset) { _, line in
                            Text(line)
                                .font(ISCTheme.codeFont(large: large))
                                .foregroundColor(ISCTheme.textForeground)
                                .textSelection(.enabled)
                                .frame(maxWidth: .infinity, alignment: .leading)
                        }
                    }
                    .padding(6)
                }
                .frame(minHeight: 90, maxHeight: .infinity)
                .background(ISCTheme.entryBackground)
                .overlay(
                    Rectangle()
                        .stroke(ISCTheme.entryBorder, lineWidth: 1)
                        .allowsHitTesting(false)
                )
            }
        }
    }

    private func infoLine(_ key: String, _ value: String) -> some View {
        HStack(spacing: 6) {
            Text("\(key):")
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(width: 84, alignment: .leading)
            Text(value)
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.entryForeground)
                .textSelection(.enabled)
            Spacer(minLength: 0)
        }
    }

    private func formatLocation(_ location: StellariumStatus.LocationInfo?) -> String {
        guard let location else { return "-" }
        let name = location.name ?? "-"
        let planet = location.planet ?? "-"
        let lat = location.latitude.map { String(format: "%.4f", $0) } ?? "-"
        let lon = location.longitude.map { String(format: "%.4f", $0) } ?? "-"
        return "\(name) (\(planet), lat=\(lat), lon=\(lon))"
    }
}
