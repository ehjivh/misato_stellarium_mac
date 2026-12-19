import SwiftUI

/// 季節別タブで扱う星座・アステリズム・一等星の定義（misato-gui.tcl / transl.ja.tcl 準拠）
enum ConstellationSeason: String, CaseIterable, Identifiable {
    case spring
    case summer
    case autumn
    case winter

    var id: String { rawValue }

    var constellationPanelTitle: String {
        switch self {
        case .spring: return "Spring Constel."
        case .summer: return "Summer Constel."
        case .autumn: return "Autumn Constel."
        case .winter: return "Winter Constel."
        }
    }

    var asterismPanelTitle: String {
        switch self {
        case .spring: return "Spring Asterism/Stars"
        case .summer: return "Summer Asterism/Stars"
        case .autumn: return "Autumn Asterism/Stars"
        case .winter: return "Winter Asterism/Stars"
        }
    }

    var constellations: [String] {
        switch self {
        case .spring:
            return [
                "おおぐま座", "こぐま座", "しし座", "うしかい座", "おとめ座",
                "からす座", "かに座", "かみのけ座", "りょうけん座", "うみへび座",
                "コップ座", "ケンタウルス座", "みなみじゅうじ座"
            ]
        case .summer:
            return [
                "はくちょう座", "こと座", "わし座", "さそり座", "いて座",
                "てんびん座", "ヘルクレス座", "かんむり座", "へびつかい座", "へび座",
                "りゅう座", "いるか座", "おおかみ座"
            ]
        case .autumn:
            return [
                "カシオペヤ座", "ペガスス座", "アンドロメダ座", "ペルセウス座", "ケフェウス座",
                "うお座", "くじら座", "みなみのうお座", "みずがめ座", "おひつじ座",
                "やぎ座", "つる座", "ちょうこくしつ座"
            ]
        case .winter:
            return [
                "オリオン座", "おおいぬ座", "こいぬ座", "ふたご座", "おうし座",
                "ぎょしゃ座", "うさぎ座", "はと座", "いっかくじゅう座", "きりん座",
                "やまねこ座", "とも座", "りゅうこつ座", "アルゴ船座"
            ]
        }
    }

    var asterisms: [String] {
        switch self {
        case .spring:
            return [
                "北斗七星", "北斗七星5倍線", "春の大三角", "春の大曲線",
                "春のDiamond", "乙女座のＬ", "カシオペヤ座5倍線"
            ]
        case .summer:
            return [
                "北斗七星", "北斗七星5倍線", "夏の大三角", "北十字",
                "ティーポット", "南斗六星", "カシオペヤ座5倍線"
            ]
        case .autumn:
            return [
                "北斗七星", "北斗七星5倍線", "秋の四辺形", "四辺形から北極星",
                "メドゥーサの首", "カシオペヤ座5倍線"
            ]
        case .winter:
            return [
                "北斗七星", "北斗七星5倍線", "冬の大三角", "冬のダイヤモンド",
                "カシオペヤ座5倍線"
            ]
        }
    }

    var stars: [String] {
        switch self {
        case .spring:
            return [
                "北極星", "ミザール", "アークトゥルス", "スピカ", "レグルス",
                "デネボラ", "コル・カロリ", "リギル・ケンタウルス", "アクルックス"
            ]
        case .summer:
            return [
                "北極星", "アンタレス", "ベガ", "アルタイル", "デネブ", "アルビレオ"
            ]
        case .autumn:
            return [
                "北極星", "ミラ", "フォーマルハウト", "デネブ・カイトス", "アルフェラッツ"
            ]
        case .winter:
            return [
                "北極星", "すばる", "ベテルギウス", "リゲル", "シリウス", "プロキオン",
                "ポルックス", "カストル", "カペラ", "アルデバラン", "カノープス"
            ]
        }
    }
}

/// misato-gui.tcl の .lf_constel（Constellation パネル）の骨格実装
struct ConstellationPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    @State private var stellarLabelsText = "0"

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Constellation", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    stubButton("初期値", label: "Constellation/初期値")
                    Spacer()
                }

                row("星座名称") {
                    stubButton("ON", label: "星座名称 ON")
                    stubButton("Off", label: "星座名称 Off")
                }

                row("星座線") {
                    stubButton("ON", label: "星座線 ON")
                    stubButton("Off", label: "星座線 Off")
                }

                row("星座絵") {
                    stubButton("Off", label: "星座絵 Off")
                    ForEach(1...5, id: \.self) { level in
                        stubButton("\(level)", label: "星座絵 \(level)")
                    }
                }

                row("星座境界線") {
                    stubButton("ON", label: "星座境界線 ON")
                    stubButton("Off", label: "星座境界線 Off")
                }

                ISCSectionBanner("アステリズム", large: large)
                row("名称") {
                    stubButton("Off", label: "アステリズム名称 Off")
                    stubButton("ON", label: "アステリズム名称 ON")
                }
                row("アステリズム") {
                    stubButton("Off", label: "アステリズム Off")
                    stubButton("全", label: "アステリズム 全")
                }

                ISCSectionBanner("星座 選択", large: large)
                HStack(spacing: 4) {
                    stubButton("全88", label: "星座選択 全88")
                    stubButton("黄12", label: "星座選択 黄12")
                    stubButton("Unset", label: "星座選択 Unset")
                }

                row("黄道帯") {
                    stubButton("Off", label: "黄道帯 Off")
                    stubButton("ON", label: "黄道帯 ON")
                }

                row("恒星 名称") {
                    stubButton("Off", label: "恒星名称 Off")
                    TextField("", text: $stellarLabelsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 38)
                    stubButton("＜", label: "恒星名称 ＜")
                    stubButton("＞", label: "恒星名称 ＞")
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

/// 季節別星座パネル（.lf_spring / .lf_summer / .lf_autumn / .lf_winter）の骨格実装
struct SeasonalConstellationPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let season: ConstellationSeason

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame(season.constellationPanelTitle, large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 4) {
                ForEach(season.constellations, id: \.self) { name in
                    HStack(spacing: 4) {
                        Text(name)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        stubButton("ON", label: "\(name) ON")
                        stubButton("Off", label: "\(name) Off")
                    }
                }
                Spacer(minLength: 0)
            }
        }
    }

    private func stubButton(_ title: String, label: String) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature(label, phase: 2)
        }
        .buttonStyle(
            ISCButtonStyle(
                font: ISCTheme.smallFont(large: large),
                horizontalPadding: 6,
                verticalPadding: 2
            )
        )
    }
}

/// 季節別アステリズム・一等星パネル（.lf_*_asterism_star）の骨格実装
struct SeasonalAsterismStarPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let season: ConstellationSeason

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame(season.asterismPanelTitle, large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 4) {
                ForEach(season.asterisms, id: \.self) { name in
                    HStack(spacing: 4) {
                        Text(name)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        stubButton("ON", label: "\(name) ON")
                        stubButton("Off", label: "\(name) Off")
                    }
                }

                ISCSectionBanner("名称個別", large: large)
                    .padding(.top, 4)

                HStack(spacing: 4) {
                    stubButton("全Off", label: "\(season.rawValue) 恒星 全Off")
                    stubButton("全ON", label: "\(season.rawValue) 恒星 全ON")
                    Spacer()
                }

                ForEach(season.stars, id: \.self) { star in
                    HStack(spacing: 4) {
                        Text(star)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        stubButton("ON", label: "\(star) ON")
                        stubButton("Off", label: "\(star) Off")
                    }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func stubButton(_ title: String, label: String) -> some View {
        Button(title) {
            viewModel.reportUnimplementedFeature(label, phase: 2)
        }
        .buttonStyle(
            ISCButtonStyle(
                font: ISCTheme.smallFont(large: large),
                horizontalPadding: 6,
                verticalPadding: 2
            )
        )
    }
}
