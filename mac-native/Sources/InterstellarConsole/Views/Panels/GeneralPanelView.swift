import SwiftUI

/// misato-gui.tcl の .lf_general（General パネル）の骨格実装
/// Navi / Dome モードに応じて「VIEW」と「方角切替」を切り替えて表示する。
struct GeneralPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var timeRateText = "0"
    @State private var milkyWayText = "1.0"
    @State private var absStarScaleText = "1.0"
    @State private var relStarScaleText = "1.0"
    @State private var meteorZHRText = "0"
    @State private var landscapeTransText = "0.0"
    @State private var azChangeSecText = "5"
    @State private var planetName = "Earth"
    @State private var altitudeText = "0"
    @State private var latitudeText = "34.1919"
    @State private var longitudeText = "135.1899"
    @State private var minFpsText = "18.0"

    private let planets = [
        "Earth", "Moon", "Mercury", "Venus", "Mars",
        "Jupiter", "Saturn", "Uranus", "Neptune", "Sun"
    ]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("General", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                // 初期設定
                row("初期設定") {
                    stubButton("全")
                    stubButton("VIEW")
                    stubButton("場所")
                    stubButton("20時")
                }

                // 時刻レート（日周運動）
                row("時刻レート") {
                    stubButton("０")
                    stubButton("実")
                    entry($timeRateText, width: 46)
                    stubButton("＜")
                    stubButton("＞")
                }

                // 太陽系・光害
                row("太陽系・光害") {
                    stubButton("ON")
                    stubButton("Off")
                    stubButton("太陽系OFF")
                }

                // 大気
                row("大気") {
                    stubButton("FOG")
                    stubButton("ON")
                    stubButton("Off")
                }

                // 天の川 光量
                row("天の川 光量") {
                    stubButton("初期値")
                    entry($milkyWayText, width: 42)
                    stubButton("＜")
                    stubButton("＞")
                }

                // 星表現（絶対 / 相対）
                row("星表現:絶対") {
                    stubButton("初期値")
                    entry($absStarScaleText, width: 42)
                    stubButton("＜")
                    stubButton("＞")
                }
                row("星表現:相対") {
                    stubButton("初期値")
                    entry($relStarScaleText, width: 42)
                    stubButton("＜")
                    stubButton("＞")
                }

                // 流星群名 / ZHR
                row("流星群名") {
                    stubButton("Off")
                    stubButton("ON")
                }
                row("流星 ZHR") {
                    stubButton("0")
                    entry($meteorZHRText, width: 46)
                    stubButton("<")
                    stubButton(">")
                }

                // 方角 / 風景
                row("方角") {
                    stubButton("ON")
                    stubButton("Off")
                }
                row("風景(透)") {
                    stubButton("初")
                    entry($landscapeTransText, width: 38)
                    stubButton("ON")
                    stubButton("Off")
                }

                // モード分岐: Navi 時は VIEW、Dome 時は方角切替
                if viewModel.activeMode.isDomeMode {
                    ISCSectionBanner("方角切替（Dome モード）", large: large)
                    HStack(spacing: 3) {
                        entry($azChangeSecText, width: 34)
                        Text("秒")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                        stubButton("＜", phase: 4)
                        stubButton("＞", phase: 4)
                        stubButton("0", phase: 4)
                        stubButton("90", phase: 4)
                        stubButton("180", phase: 4)
                        stubButton("270", phase: 4)
                    }
                } else {
                    ISCSectionBanner("VIEW（Navigator / 共通）", large: large)
                    VStack(alignment: .leading, spacing: 3) {
                        HStack(spacing: 3) {
                            stubButton("北")
                            stubButton("東")
                            stubButton("南")
                            stubButton("西")
                            stubButton("↑")
                        }
                        HStack(spacing: 3) {
                            stubButton("初期値")
                            stubButton("－")
                            stubButton("＋")
                            stubButton("←")
                            stubButton("→")
                            stubButton("↓")
                        }
                    }
                }

                // 場所
                ISCSectionBanner("場所", large: large)
                VStack(alignment: .leading, spacing: 3) {
                    HStack(spacing: 4) {
                        Picker("惑星", selection: $planetName) {
                            ForEach(planets, id: \.self) { name in
                                Text(name).tag(name)
                            }
                        }
                        .labelsHidden()
                        .pickerStyle(.menu)
                        .frame(width: 96)

                        Text("高")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                        stubButton("初")
                        entry($altitudeText, width: 46)
                        Text("m")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                    }

                    row("緯度") {
                        stubButton("初")
                        entry($latitudeText, width: 72)
                        stubButton("Ｓ")
                        stubButton("Ｎ")
                    }

                    row("経度") {
                        stubButton("初")
                        entry($longitudeText, width: 72)
                        stubButton("Ｗ")
                        stubButton("Ｅ")
                    }
                }

                // 最小FPS
                row("最小FPS") {
                    stubButton("初")
                    entry($minFpsText, width: 42)
                    stubButton("＜")
                    stubButton("＞")
                }

                // 時計（date-monitor.tcl）
                row("時計") {
                    stubButton("Off", phase: 4)
                    stubButton("A", phase: 4)
                    stubButton("B", phase: 4)
                    stubButton("ON", phase: 4)
                    stubButton("調整", phase: 4)
                }
            }
        }
    }

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(label)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(minWidth: 68, alignment: .leading)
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

    private func stubButton(_ title: String, phase: Int = 2) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature("General/\(title)", phase: phase)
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
