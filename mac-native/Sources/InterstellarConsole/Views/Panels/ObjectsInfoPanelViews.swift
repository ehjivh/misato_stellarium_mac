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

/// misato-gui.tcl の .lf_dso_p0（Objects パネル）の骨格実装
struct ObjectsControlPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var filterNGC = false
    @State private var filterIC = false
    @State private var filterM = true
    @State private var hintsText = "0"
    @State private var labelsText = "0"
    @State private var selectedObjectText = "M42"
    @State private var fovCircularText = "2.0"

    private let zoomDegrees = ["32", "16", "8", "4", "2", "1", "0.3", "0.1", "0.03", "0.01"]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Objects", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                ISCSectionBanner("星雲/星団 一覧", large: large)
                row("位置表示") {
                    stubButton("ON", label: "DSO位置 ON")
                    stubButton("Off", label: "DSO位置 Off")
                }
                row("カタログ選択") {
                    Toggle("NGC", isOn: $filterNGC)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                    Toggle("IC", isOn: $filterIC)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                    Toggle("M", isOn: $filterM)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                }
                row("ヒント") {
                    stubButton("0", label: "DSOヒント 0")
                    TextField("", text: $hintsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 40)
                    stubButton("＜", label: "DSOヒント ＜")
                    stubButton("＞", label: "DSOヒント ＞")
                }
                row("ラベル") {
                    stubButton("0", label: "DSOラベル 0")
                    TextField("", text: $labelsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 40)
                    stubButton("＜", label: "DSOラベル ＜")
                    stubButton("＞", label: "DSOラベル ＞")
                }

                ISCSectionBanner("天体 個別", large: large)
                row("写真表示") {
                    stubButton("Off", label: "DSO写真 Off")
                    stubButton("ON", label: "DSO写真 ON")
                }
                row("リセット") {
                    stubButton("マーカー", label: "DSOリセット マーカー")
                    stubButton("VIEW", label: "DSOリセット VIEW")
                }
                row("天体選択") {
                    TextField("", text: $selectedObjectText)
                        .iscEntryStyle(large: large)
                        .frame(width: 82)
                    stubButton("SET", label: "天体選択 SET")
                }

                ISCSectionBanner("移動&ズーム(度)", large: large)
                LazyVGrid(
                    columns: Array(repeating: GridItem(.flexible(), spacing: 3), count: 5),
                    spacing: 3
                ) {
                    ForEach(zoomDegrees, id: \.self) { degree in
                        Button(degree) {
                            viewModel.reportUnimplementedFeature("移動&ズーム \(degree)°", phase: 2)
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
                    stubButton("Off", label: "視野円 Off")
                    TextField("", text: $fovCircularText)
                        .iscEntryStyle(large: large)
                        .frame(width: 46)
                    stubButton("ON", label: "視野円 ON")
                }

                Spacer(minLength: 0)
            }
        }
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

    private func stubButton(_ title: String, label: String, phase: Int = 2) -> some View {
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

/// misato-gui.tcl の .lf_dso_p1 / .lf_dso_p2（Objects 1 / Objects 2）の骨格実装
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

                        Text("未結線（フェーズ2で \(section.file) を読込）")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.textForeground)
                            .padding(.vertical, 4)
                    }
                }
                Spacer(minLength: 0)
            }
        }
    }
}

/// misato-gui.tcl の .lf_objinfo（Object Info パネル）
/// フェーズ1では GET /api/main/status の結果・生 JSON・内部ログを表示する。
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

                // selectioninfo（フェーズ2で HTML→プレーンテキスト整形）
                ISCSectionBanner("selectioninfo（フェーズ1は生文字列）", large: large)
                ScrollView {
                    Text(viewModel.lastStatus?.selectioninfo ?? "（未取得または未選択）")
                        .font(ISCTheme.codeFont(large: large))
                        .foregroundColor(ISCTheme.textForeground)
                        .textSelection(.enabled)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(6)
                }
                .frame(minHeight: 80, maxHeight: 140)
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
                .frame(minHeight: 100, maxHeight: 180)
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
                .frame(minHeight: 100, maxHeight: .infinity)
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
