import SwiftUI

/// misato-gui.tcl の .lf_solarsystem（Solar System パネル）の骨格実装
struct SolarSystemPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var labelsAmountText = "0"
    @State private var planetScaleText = "1"
    @State private var moonScaleText = "4"
    @State private var sunScaleText = "4"

    private let orbitPlanets = ["水", "金", "火", "木", "土", "天", "海", "月"]
    private let individualBodies = [
        "太陽", "月", "水星", "金星", "地球",
        "火星", "木星", "土星", "天王星", "海王星"
    ]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Solar System", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    stubButton("初期値", label: "Solar System/初期値")
                    Spacer()
                }

                row("太陽系 表示") {
                    stubButton("Off", label: "太陽系 Off")
                    stubButton("ON", label: "太陽系 ON")
                }

                row("太陽系 名称") {
                    stubButton("Unset", label: "太陽系名称 Unset")
                    entry($labelsAmountText, width: 34)
                    stubButton("＜", label: "太陽系名称 ＜")
                    stubButton("＞", label: "太陽系名称 ＞")
                }

                ISCSectionBanner("軌道", large: large)
                VStack(alignment: .leading, spacing: 3) {
                    HStack(spacing: 3) {
                        stubButton("Unset", label: "軌道 Unset")
                        stubButton("全", label: "軌道 全")
                        stubButton("惑", label: "軌道 惑")
                        stubButton("SET", label: "軌道 SET(v25+)")
                        stubButton("色", label: "軌道 色(v25+)")
                    }
                    HStack(spacing: 3) {
                        ForEach(orbitPlanets, id: \.self) { name in
                            stubButton(name, label: "軌道 \(name)")
                        }
                    }
                }

                row("地球 軌道") {
                    stubButton("Unset", label: "地球軌道 Unset")
                    stubButton("SET", label: "地球軌道 SET")
                    stubButton("DATE", label: "地球軌道 DATE")
                }

                ISCSectionBanner("天体 表示サイズ", large: large)
                VStack(alignment: .leading, spacing: 3) {
                    HStack(spacing: 3) {
                        stubButton("惑1x", label: "惑1x")
                        stubButton("400x", label: "惑400x")
                        entry($planetScaleText, width: 38)
                        stubButton("＜", label: "惑星サイズ ＜")
                        stubButton("＞", label: "惑星サイズ ＞")
                    }
                    HStack(spacing: 3) {
                        stubButton("月1x", label: "月1x")
                        stubButton("初", label: "月サイズ 初")
                        entry($moonScaleText, width: 38)
                        stubButton("＜", label: "月サイズ ＜")
                        stubButton("＞", label: "月サイズ ＞")
                    }
                    HStack(spacing: 3) {
                        stubButton("太1x", label: "太1x")
                        stubButton("初", label: "太陽サイズ 初")
                        entry($sunScaleText, width: 38)
                        stubButton("＜", label: "太陽サイズ ＜")
                        stubButton("＞", label: "太陽サイズ ＞")
                    }
                }

                ISCSectionBanner("名称個別", large: large)
                HStack(spacing: 4) {
                    stubButton("全Off", label: "太陽系ラベル 全Off")
                    stubButton("全ON", label: "太陽系ラベル 全ON")
                    Spacer()
                }

                LazyVGrid(
                    columns: [GridItem(.flexible(), spacing: 4), GridItem(.flexible(), spacing: 4)],
                    alignment: .leading,
                    spacing: 3
                ) {
                    ForEach(individualBodies, id: \.self) { bodyName in
                        HStack(spacing: 2) {
                            Text(bodyName)
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.labelForeground)
                                .lineLimit(1)
                            Spacer(minLength: 2)
                            stubButton("ON", label: "\(bodyName) ラベル ON")
                            stubButton("Off", label: "\(bodyName) ラベル Off")
                        }
                    }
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
                .frame(minWidth: 70, alignment: .leading)
                .lineLimit(1)
            content()
            Spacer(minLength: 0)
        }
    }

    private func entry(_ text: Binding<String>, width: CGFloat) -> some View {
        TextField("", text: text)
            .iscEntryStyle(large: large)
            .frame(width: width)
    }

    private func stubButton(_ title: String, label: String) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature(label, phase: 2)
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

/// misato-gui.tcl の .lf_gridlines（Grid Lines パネル）の骨格実装
struct GridLinesPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Grid Lines", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    stubButton("初期値", label: "Grid Lines/初期値")
                    Spacer()
                }

                row("座標線 表示") {
                    stubButton("ON", label: "座標線 ON")
                    stubButton("Off", label: "座標線 Off")
                }

                row("高度方位") {
                    stubButton("SET", label: "高度方位 SET")
                    stubButton("Unset", label: "高度方位 Unset")
                }

                row("黄経/黄緯") {
                    stubButton("SET", label: "黄経/黄緯 SET")
                    stubButton("Unset", label: "黄経/黄緯 Unset")
                }

                row("黄道") {
                    stubButton("DATE", label: "黄道 DATE")
                    stubButton("SET", label: "黄道 SET")
                    stubButton("Unset", label: "黄道 Unset")
                }

                row("赤経/赤緯") {
                    stubButton("SET", label: "赤経/赤緯 SET")
                    stubButton("Unset", label: "赤経/赤緯 Unset")
                }

                row("天の赤道") {
                    stubButton("SET", label: "天の赤道 SET")
                    stubButton("Unset", label: "天の赤道 Unset")
                }

                row("太陽 日周運動") {
                    stubButton("SET", label: "太陽日周運動 SET")
                    stubButton("Unset", label: "太陽日周運動 Unset")
                }

                row("銀経/銀緯") {
                    stubButton("SET", label: "銀経/銀緯 SET")
                    stubButton("Unset", label: "銀経/銀緯 Unset")
                }

                row("銀河面") {
                    stubButton("SET", label: "銀河面 SET")
                    stubButton("Unset", label: "銀河面 Unset")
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
                .frame(minWidth: 78, alignment: .leading)
                .lineLimit(1)
            content()
            Spacer(minLength: 0)
        }
    }

    private func stubButton(_ title: String, label: String) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature(label, phase: 2)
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
