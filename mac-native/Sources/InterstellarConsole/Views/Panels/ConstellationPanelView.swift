import SwiftUI

/// 季節別タブで扱う星座・アステリズム・一等星の定義（misato-gui.tcl 準拠）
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

    var constellations: [(label: String, targets: [String])] {
        switch self {
        case .spring:
            return [
                ("おおぐま座", ["Ursa Major"]),
                ("こぐま座", ["Ursa Minor"]),
                ("しし座", ["Leo"]),
                ("うしかい座", ["Bootes"]),
                ("おとめ座", ["Virgo"]),
                ("からす座", ["Corvus"]),
                ("かに座", ["Cancer"]),
                ("かみのけ座", ["Coma Berenices"]),
                ("りょうけん座", ["Canes Venatici"]),
                ("うみへび座", ["Hydra"]),
                ("コップ座", ["Crater"]),
                ("ケンタウルス座", ["Centaurus"]),
                ("みなみじゅうじ座", ["Crux"])
            ]
        case .summer:
            return [
                ("はくちょう座", ["Cygnus"]),
                ("こと座", ["Lyra"]),
                ("わし座", ["Aquila"]),
                ("さそり座", ["Scorpius"]),
                ("いて座", ["Sagittarius"]),
                ("てんびん座", ["Libra"]),
                ("ヘルクレス座", ["Hercules"]),
                ("かんむり座", ["Corona Borealis"]),
                ("へびつかい座", ["Ophiuchus"]),
                ("へび座", ["Serpens"]),
                ("りゅう座", ["Draco"]),
                ("いるか座", ["Delphinus"]),
                ("おおかみ座", ["Lupus"])
            ]
        case .autumn:
            return [
                ("カシオペヤ座", ["Cassiopeia"]),
                ("ペガスス座", ["Pegasus"]),
                ("アンドロメダ座", ["Andromeda"]),
                ("ペルセウス座", ["Perseus"]),
                ("ケフェウス座", ["Cepheus"]),
                ("うお座", ["Pisces"]),
                ("くじら座", ["Cetus"]),
                ("みなみのうお座", ["Piscis Austrinus"]),
                ("みずがめ座", ["Aquarius"]),
                ("おひつじ座", ["Aries"]),
                ("やぎ座", ["Capricornus"]),
                ("つる座", ["Grus"]),
                ("ちょうこくしつ座", ["Sculptor"])
            ]
        case .winter:
            return [
                ("オリオン座", ["Orion"]),
                ("おおいぬ座", ["Canis Major"]),
                ("こいぬ座", ["Canis Minor"]),
                ("ふたご座", ["Gemini"]),
                ("おうし座", ["Taurus"]),
                ("ぎょしゃ座", ["Auriga"]),
                ("うさぎ座", ["Lepus"]),
                ("はと座", ["Columba"]),
                ("いっかくじゅう座", ["Monoceros"]),
                ("きりん座", ["Camelopardalis"]),
                ("やまねこ座", ["Lynx"]),
                ("とも座", ["Puppis"]),
                ("りゅうこつ座", ["Carina"]),
                ("アルゴ船座", ["Carina", "Puppis", "Vela", "Pyxis"])
            ]
        }
    }

    var asterisms: [(label: String, target: String)] {
        switch self {
        case .spring:
            return [
                ("北斗七星", "Big Dipper (Plough)"),
                ("北斗七星5倍線", "Big Dipper to Polaris"),
                ("春の大三角", "Spring Triangle"),
                ("春の大曲線", "Spring Curve"),
                ("春のDiamond", "Great Diamond"),
                ("乙女座のＬ", "L of Virgo"),
                ("カシオペヤ座5倍線", "Cassiopeia to Polaris")
            ]
        case .summer:
            return [
                ("北斗七星", "Big Dipper (Plough)"),
                ("北斗七星5倍線", "Big Dipper to Polaris"),
                ("夏の大三角", "Summer Triangle"),
                ("北十字", "Northern Cross"),
                ("ティーポット", "Teapot"),
                ("南斗六星", "Milk Dipper"),
                ("カシオペヤ座5倍線", "Cassiopeia to Polaris")
            ]
        case .autumn:
            return [
                ("北斗七星", "Big Dipper (Plough)"),
                ("北斗七星5倍線", "Big Dipper to Polaris"),
                ("秋の四辺形", "Great Square of Pegasus"),
                ("四辺形から北極星", "Great Square to Polaris"),
                ("メドゥーサの首", "Head of Medusa Gorgon"),
                ("カシオペヤ座5倍線", "Cassiopeia to Polaris")
            ]
        case .winter:
            return [
                ("北斗七星", "Big Dipper (Plough)"),
                ("北斗七星5倍線", "Big Dipper to Polaris"),
                ("冬の大三角", "Winter Triangle"),
                ("冬のダイヤモンド", "Winter Hexagon (Winter Circle)"),
                ("カシオペヤ座5倍線", "Cassiopeia to Polaris")
            ]
        }
    }

    var stars: [(label: String, key: String)] {
        switch self {
        case .spring:
            return [
                ("北極星", "Polaris"), ("ミザール", "Mizar"), ("アークトゥルス", "Arcturus"),
                ("スピカ", "Spica"), ("レグルス", "Regulus"), ("デネボラ", "Denebola"),
                ("コル・カロリ", "CorCaroli"), ("リギル・ケンタウルス", "RigilKentaurus"), ("アクルックス", "Acrux")
            ]
        case .summer:
            return [
                ("北極星", "Polaris"), ("アンタレス", "Antares"), ("ベガ", "Vega"),
                ("アルタイル", "Altair"), ("デネブ", "Deneb"), ("アルビレオ", "Albireo")
            ]
        case .autumn:
            return [
                ("北極星", "Polaris"), ("ミラ", "Mira"), ("フォーマルハウト", "Fomalhaut"),
                ("デネブ・カイトス", "Diphda"), ("アルフェラッツ", "Alpheratz")
            ]
        case .winter:
            return [
                ("北極星", "Polaris"), ("すばる", "M45"), ("ベテルギウス", "Betelgeuse"),
                ("リゲル", "Rigel"), ("シリウス", "Sirius"), ("プロキオン", "Procyon"),
                ("ポルックス", "Pollux"), ("カストル", "Castor"), ("カペラ", "Capella"),
                ("アルデバラン", "Aldebaran"), ("カノープス", "Canopus")
            ]
        }
    }
}

/// misato-gui.tcl の .lf_constel（Constellation パネル）
struct ConstellationPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    @State private var stellarLabelsText = "0.0"

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Constellation", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    actionButton("初期値") {
                        stellarLabelsText = "0.0"
                        viewModel.enqueueCommands(StellariumCommands.resetConstellationCommands())
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys("fixedstars")
                        )
                    }
                    Spacer()
                }

                row("星座名称") {
                    actionButton("ON") { viewModel.sendDirect("ConstellationMgr.setFlagLabels(true)") }
                    actionButton("Off") { viewModel.sendDirect("ConstellationMgr.setFlagLabels(false)") }
                }

                row("星座線") {
                    actionButton("ON") { viewModel.sendDirect("ConstellationMgr.setFlagLines(true)") }
                    actionButton("Off") { viewModel.sendDirect("ConstellationMgr.setFlagLines(false)") }
                }

                row("星座絵") {
                    actionButton("Off") { viewModel.sendDirect("ConstellationMgr.setFlagArt(false)") }
                    ForEach(1...5, id: \.self) { level in
                        let intensity = String(format: "%.1f", Double(level) * 0.1)
                        actionButton("\(level)") {
                            viewModel.sendDirectLines([
                                "ConstellationMgr.setFlagArt(true)",
                                "ConstellationMgr.setArtIntensity(\(intensity))"
                            ])
                        }
                    }
                }

                row("星座境界線") {
                    actionButton("ON") { viewModel.sendDirect("ConstellationMgr.setFlagBoundaries(true)") }
                    actionButton("Off") { viewModel.sendDirect("ConstellationMgr.setFlagBoundaries(false)") }
                }

                ISCSectionBanner(viewModel.tr("アステリズム"), large: large)
                row("名称") {
                    actionButton("Off") { viewModel.sendDirect("AsterismMgr.setFlagLabels(false)") }
                    actionButton("ON") { viewModel.sendDirect("AsterismMgr.setFlagLabels(true)") }
                }
                row("アステリズム") {
                    actionButton("Off") {
                        viewModel.sendDirectLines([
                            "AsterismMgr.setFlagIsolateAsterismSelected(true)",
                            "AsterismMgr.deselectAsterisms()",
                            "AsterismMgr.deselectAsterisms()"
                        ])
                    }
                    actionButton("全") {
                        viewModel.sendDirectLines([
                            "AsterismMgr.setFlagIsolateAsterismSelected(false)",
                            "AsterismMgr.setFlagLines(true)"
                        ])
                    }
                }

                ISCSectionBanner(viewModel.tr("星座 選択"), large: large)
                HStack(spacing: 4) {
                    actionButton("全88") { viewModel.runScript("setConstellationAll.ssc") }
                    actionButton("黄12") { viewModel.runScript("setEclipticConstellationAll.ssc") }
                    actionButton("Unset") { viewModel.runScript("unsetConstellationAll.ssc") }
                }

                row("黄道帯") {
                    actionButton("Off") { viewModel.sendDirect("ConstellationMgr.setFlagZodiac(false)") }
                    actionButton("ON") { viewModel.sendDirect("ConstellationMgr.setFlagZodiac(true)") }
                }

                row("恒星 名称") {
                    actionButton("Off") { applyStellarLabels(0.0, show: false) }
                    TextField("", text: $stellarLabelsText)
                        .iscEntryStyle(large: large)
                        .frame(width: 40)
                        .onSubmit {
                            applyStellarLabels(StellariumCommands.parseDouble(stellarLabelsText, fallback: 0.0), show: true)
                        }
                    actionButton("＜") {
                        applyStellarLabels(StellariumCommands.parseDouble(stellarLabelsText, fallback: 0.0) - 0.1, show: true)
                    }
                    actionButton("＞") {
                        applyStellarLabels(StellariumCommands.parseDouble(stellarLabelsText, fallback: 0.0) + 0.1, show: true)
                    }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func applyStellarLabels(_ value: Double, show: Bool) {
        let clamped = show ? StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0) : 0.0
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        stellarLabelsText = formatted
        viewModel.sendDirectLines([
            "StarMgr.setFlagLabels(\(show ? "true" : "false"))",
            "StarMgr.setLabelsAmount(\(formatted))"
        ])
    }

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(viewModel.tr(label))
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
}

/// 季節別星座パネル（.lf_spring / .lf_summer / .lf_autumn / .lf_winter）
struct SeasonalConstellationPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let season: ConstellationSeason

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame(season.constellationPanelTitle, large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 4) {
                ForEach(season.constellations, id: \.label) { item in
                    HStack(spacing: 4) {
                        Text(item.label)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        actionButton("SET") {
                            viewModel.enqueueCommands(
                                StellariumCommands.constellationCommands(nativeNames: item.targets, select: true)
                            )
                        }
                        actionButton("Unset") {
                            viewModel.enqueueCommands(
                                StellariumCommands.constellationCommands(nativeNames: item.targets, select: false)
                            )
                        }
                    }
                }
                Spacer(minLength: 0)
            }
        }
    }

    private func actionButton(_ title: String, action: @escaping () -> Void) -> some View {
        Button(title, action: action)
            .buttonStyle(
                ISCButtonStyle(
                    font: ISCTheme.smallFont(large: large),
                    horizontalPadding: 6,
                    verticalPadding: 2
                )
            )
    }
}

/// 季節別アステリズム・一等星パネル（.lf_*_asterism_star）
struct SeasonalAsterismStarPanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let season: ConstellationSeason

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame(season.asterismPanelTitle, large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 4) {
                ForEach(season.asterisms, id: \.label) { item in
                    HStack(spacing: 4) {
                        Text(item.label)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        actionButton("SET") {
                            viewModel.enqueueCommands(
                                StellariumCommands.asterismCommands(name: item.target, select: true)
                            )
                        }
                        actionButton("Unset") {
                            viewModel.enqueueCommands(
                                StellariumCommands.asterismCommands(name: item.target, select: false)
                            )
                        }
                    }
                }

                ISCSectionBanner(viewModel.tr("名称個別"), large: large)
                    .padding(.top, 4)

                HStack(spacing: 4) {
                    actionButton(viewModel.tr("全Off")) {
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys(season.rawValue)
                        )
                    }
                    actionButton("全ON") {
                        viewModel.updateStarLabels(
                            show: true,
                            keys: StellariumCommands.starLabelGroupKeys(season.rawValue)
                        )
                    }
                    Spacer()
                }

                ForEach(season.stars, id: \.label) { star in
                    HStack(spacing: 4) {
                        Text(star.label)
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                            .lineLimit(1)
                        Spacer(minLength: 4)
                        actionButton("ON") {
                            viewModel.updateStarLabels(show: true, keys: [star.key])
                        }
                        actionButton("Off") {
                            viewModel.updateStarLabels(show: false, keys: [star.key])
                        }
                    }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func actionButton(_ title: String, action: @escaping () -> Void) -> some View {
        Button(title, action: action)
            .buttonStyle(
                ISCButtonStyle(
                    font: ISCTheme.smallFont(large: large),
                    horizontalPadding: 6,
                    verticalPadding: 2
                )
            )
    }
}
