import SwiftUI

/// misato-gui.tcl の .lf_solarsystem（Solar System パネル）
struct SolarSystemPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var labelsAmountText = "0.0"
    @State private var planetScaleText = "1"
    @State private var moonScaleText = "4"
    @State private var sunScaleText = "4"

    private let initMoonScale = 4
    private let initSunScale = 4

    private let orbitPlanets: [(label: String, script: String)] = [
        ("水", "setMercuryOrbit.ssc"),
        ("金", "setVenusOrbit.ssc"),
        ("火", "setMarsOrbit.ssc"),
        ("木", "setJupiterOrbit.ssc"),
        ("土", "setSaturnOrbit.ssc"),
        ("天", "setUranusOrbit.ssc"),
        ("海", "setNeptuneOrbit.ssc"),
        ("月", "setMoonsOrbits.ssc")
    ]
    private let individualBodies: [(label: String, key: String)] = [
        ("太陽", "Sun"), ("月", "Moon"), ("水星", "Mercury"), ("金星", "Venus"), ("地球", "Earth"),
        ("火星", "Mars"), ("木星", "Jupiter"), ("土星", "Saturn"), ("天王星", "Uranus"), ("海王星", "Neptune")
    ]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Solar System", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    actionButton("初期値") {
                        labelsAmountText = "0.0"
                        planetScaleText = "1"
                        moonScaleText = String(initMoonScale)
                        sunScaleText = String(initSunScale)
                        viewModel.enqueueCommands(
                            StellariumCommands.resetSolarSystemCommands(
                                initMoonScale: initMoonScale,
                                initSunScale: initSunScale
                            )
                        )
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys("solarsystem")
                        )
                    }
                    Spacer()
                }

                row("太陽系 表示") {
                    actionButton("Off") {
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys("solarsystem")
                        )
                        viewModel.enqueueCommands([
                            .script("unsetSolarSystem.ssc"),
                            .script("updateLightMoonPollution.ssc")
                        ])
                    }
                    actionButton("ON") {
                        viewModel.enqueueCommands([
                            .script("setSolarSystem.ssc"),
                            .script("updateLightMoonPollution.ssc")
                        ])
                    }
                }

                row("太陽系 名称") {
                    actionButton("Unset") { applyLabelsAmount(0.0, show: false) }
                    entry($labelsAmountText, width: 38) {
                        applyLabelsAmount(StellariumCommands.parseDouble(labelsAmountText, fallback: 0.0), show: true)
                    }
                    actionButton("＜") {
                        applyLabelsAmount(StellariumCommands.parseDouble(labelsAmountText, fallback: 0.0) - 0.5, show: true)
                    }
                    actionButton("＞") {
                        applyLabelsAmount(StellariumCommands.parseDouble(labelsAmountText, fallback: 0.0) + 0.5, show: true)
                    }
                }

                ISCSectionBanner(viewModel.tr("軌道"), large: large)
                VStack(alignment: .leading, spacing: 3) {
                    HStack(spacing: 3) {
                        actionButton("Unset") {
                            viewModel.enqueueCommands([
                                .script("unsetEarthOrbitLabels.ssc"),
                                .script("unsetEarthOrbit.ssc"),
                                .script("initPlanetaryOrbits.ssc")
                            ])
                        }
                        actionButton("全") {
                            viewModel.enqueueCommands([
                                .script("initPlanetaryOrbits.ssc"),
                                .script("setMercuryOrbit.ssc"),
                                .script("setVenusOrbit.ssc"),
                                .script("setEarthOrbit.ssc"),
                                .script("setMarsOrbit.ssc"),
                                .script("setJupiterOrbit.ssc"),
                                .script("setSaturnOrbit.ssc"),
                                .script("setUranusOrbit.ssc"),
                                .script("setNeptuneOrbit.ssc"),
                                .script("setMoonsOrbits.ssc")
                            ])
                        }
                        actionButton("惑") {
                            viewModel.enqueueCommands([
                                .script("initPlanetaryOrbits.ssc"),
                                .script("setMercuryOrbit.ssc"),
                                .script("setVenusOrbit.ssc"),
                                .script("setEarthOrbit.ssc"),
                                .script("setMarsOrbit.ssc"),
                                .script("setJupiterOrbit.ssc"),
                                .script("setSaturnOrbit.ssc"),
                                .script("setUranusOrbit.ssc"),
                                .script("setNeptuneOrbit.ssc")
                            ])
                        }
                        actionButton("SET") {
                            viewModel.enqueueCommands([
                                .direct("SolarSystem.setOrbitColorStyle(\"one_color\")"),
                                .script("setPlanetaryOrbits.ssc")
                            ])
                        }
                        actionButton("色") {
                            viewModel.enqueueCommands([
                                .script("setPlanetaryOrbits.ssc"),
                                .direct("SolarSystem.setOrbitColorStyle(\"major_planets_minor_types\")")
                            ])
                        }
                    }
                    HStack(spacing: 3) {
                        ForEach(orbitPlanets, id: \.label) { orbit in
                            actionButton(orbit.label) { viewModel.runScript(orbit.script) }
                        }
                    }
                }

                row("地球 軌道") {
                    actionButton("Unset") {
                        viewModel.enqueueCommands([
                            .script("unsetEarthOrbitLabels.ssc"),
                            .script("unsetEarthOrbit.ssc")
                        ])
                    }
                    actionButton("SET") {
                        viewModel.enqueueCommands([
                            .script("unsetEarthOrbitLabels.ssc"),
                            .script("setEarthOrbit.ssc")
                        ])
                    }
                    actionButton("DATE") {
                        viewModel.enqueueCommands([
                            .script("setEarthOrbit.ssc"),
                            .script("setEarthOrbitLabels.ssc")
                        ])
                    }
                }

                ISCSectionBanner(viewModel.tr("天体 表示サイズ"), large: large)
                VStack(alignment: .leading, spacing: 3) {
                    HStack(spacing: 3) {
                        actionButton("惑1x") { applyPlanetScale(1.0, enabled: false) }
                        actionButton("400x") { applyPlanetScale(400.0, enabled: true) }
                        entry($planetScaleText, width: 38) {
                            applyPlanetScale(StellariumCommands.parseDouble(planetScaleText, fallback: 1.0), enabled: true)
                        }
                        actionButton("＜") {
                            let cur = StellariumCommands.parseDouble(planetScaleText, fallback: 1.0)
                            applyPlanetScale(StellariumCommands.adjustMultiplied(cur, factor: 0.5, min: 1.0, max: 6400.0), enabled: true)
                        }
                        actionButton("＞") {
                            let cur = StellariumCommands.parseDouble(planetScaleText, fallback: 1.0)
                            applyPlanetScale(StellariumCommands.adjustMultiplied(cur, factor: 2.0, min: 1.0, max: 6400.0), enabled: true)
                        }
                    }
                    HStack(spacing: 3) {
                        actionButton("月1x") { applyMoonScale(1.0, use1xScript: true) }
                        actionButton("初") { applyMoonScale(Double(initMoonScale), use1xScript: false) }
                        entry($moonScaleText, width: 38) {
                            applyMoonScale(StellariumCommands.parseDouble(moonScaleText, fallback: Double(initMoonScale)), use1xScript: false)
                        }
                        actionButton("＜") {
                            let cur = StellariumCommands.parseDouble(moonScaleText, fallback: Double(initMoonScale))
                            applyMoonScale(StellariumCommands.adjustMultiplied(cur, factor: 0.5, min: 1.0, max: 128.0), use1xScript: false)
                        }
                        actionButton("＞") {
                            let cur = StellariumCommands.parseDouble(moonScaleText, fallback: Double(initMoonScale))
                            applyMoonScale(StellariumCommands.adjustMultiplied(cur, factor: 2.0, min: 1.0, max: 128.0), use1xScript: false)
                        }
                    }
                    HStack(spacing: 3) {
                        actionButton("太1x") { applySunScale(1.0, use1xScript: true) }
                        actionButton("初") { applySunScale(Double(initSunScale), use1xScript: false) }
                        entry($sunScaleText, width: 38) {
                            applySunScale(StellariumCommands.parseDouble(sunScaleText, fallback: Double(initSunScale)), use1xScript: false)
                        }
                        actionButton("＜") {
                            let cur = StellariumCommands.parseDouble(sunScaleText, fallback: Double(initSunScale))
                            applySunScale(StellariumCommands.adjustMultiplied(cur, factor: 0.5, min: 1.0, max: 128.0), use1xScript: false)
                        }
                        actionButton("＞") {
                            let cur = StellariumCommands.parseDouble(sunScaleText, fallback: Double(initSunScale))
                            applySunScale(StellariumCommands.adjustMultiplied(cur, factor: 2.0, min: 1.0, max: 128.0), use1xScript: false)
                        }
                    }
                }

                ISCSectionBanner(viewModel.tr("名称個別"), large: large)
                HStack(spacing: 4) {
                    actionButton(viewModel.tr("全Off")) {
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys("solarsystem")
                        )
                    }
                    actionButton("全ON") {
                        viewModel.updateStarLabels(
                            show: true,
                            keys: StellariumCommands.starLabelGroupKeys("solarsystem")
                        )
                    }
                    Spacer()
                }

                LazyVGrid(
                    columns: [GridItem(.flexible(), spacing: 4), GridItem(.flexible(), spacing: 4)],
                    alignment: .leading,
                    spacing: 3
                ) {
                    ForEach(individualBodies, id: \.label) { bodyItem in
                        HStack(spacing: 2) {
                            Text(bodyItem.label)
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.labelForeground)
                                .lineLimit(1)
                            Spacer(minLength: 2)
                            actionButton("ON") { viewModel.updateStarLabels(show: true, keys: [bodyItem.key]) }
                            actionButton("Off") { viewModel.updateStarLabels(show: false, keys: [bodyItem.key]) }
                        }
                    }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func applyLabelsAmount(_ value: Double, show: Bool) {
        let clamped = show ? StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0) : 0.0
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        labelsAmountText = formatted
        viewModel.sendDirectLines([
            "SolarSystem.setFlagLabels(\(show ? "true" : "false"))",
            "SolarSystem.setLabelsAmount(\(formatted))"
        ])
    }

    private func applyPlanetScale(_ value: Double, enabled: Bool) {
        let clamped = enabled ? StellariumCommands.adjustClamped(value, delta: 0.0, min: 1.0, max: 6400.0) : 1.0
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 0)
        planetScaleText = formatted
        viewModel.sendDirectLines([
            "SolarSystem.setFlagPlanetScale(\(enabled ? "true" : "false"))",
            "SolarSystem.setPlanetScale(\(formatted))"
        ])
    }

    private func applyMoonScale(_ value: Double, use1xScript: Bool) {
        let clamped = use1xScript ? 1.0 : StellariumCommands.adjustClamped(value, delta: 0.0, min: 1.0, max: 128.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 0)
        moonScaleText = formatted
        if use1xScript {
            viewModel.runScript("setMoonScale1x.ssc")
        } else {
            viewModel.sendDirectLines([
                "SolarSystem.setFlagDrawMoonHalo(false)",
                "SolarSystem.setFlagMoonScale(true)",
                "SolarSystem.setMoonScale(\(formatted))"
            ])
        }
    }

    private func applySunScale(_ value: Double, use1xScript: Bool) {
        let clamped = use1xScript ? 1.0 : StellariumCommands.adjustClamped(value, delta: 0.0, min: 1.0, max: 128.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 0)
        sunScaleText = formatted
        if use1xScript {
            viewModel.runScript("setSunScale1x.ssc")
        } else {
            viewModel.sendDirectLines([
                "SolarSystem.setFlagDrawSunHalo(false)",
                "SolarSystem.setFlagSunScale(true)",
                "SolarSystem.setSunScale(\(formatted))"
            ])
        }
    }

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(viewModel.tr(label))
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(minWidth: 70, alignment: .leading)
                .lineLimit(1)
            content()
            Spacer(minLength: 0)
        }
    }

    private func entry(_ text: Binding<String>, width: CGFloat, onSubmit: @escaping () -> Void) -> some View {
        TextField("", text: text)
            .iscEntryStyle(large: large)
            .frame(width: width)
            .onSubmit(onSubmit)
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

/// misato-gui.tcl の .lf_gridlines（Grid Lines パネル）
struct GridLinesPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Grid Lines", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                HStack(spacing: 4) {
                    actionButton("初期値") {
                        viewModel.enqueueCommands(StellariumCommands.resetGridLinesCommands())
                    }
                    Spacer()
                }

                row("座標線 表示") {
                    actionButton("ON") { viewModel.runScript("setFlagGridLines.ssc") }
                    actionButton("Off") { viewModel.runScript("unsetFlagGridLines.ssc") }
                }

                row("高度方位") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagAzimuthalGrid(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagAzimuthalGrid(false)") }
                }

                row("黄経/黄緯") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagEclipticGrid(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagEclipticGrid(false)") }
                }

                row("黄道") {
                    actionButton("DATE") {
                        viewModel.enqueueCommands([
                            .direct("GridLinesMgr.setFlagEclipticLine(true)"),
                            .script("setEclipticDateLabels.ssc")
                        ])
                    }
                    actionButton("SET") {
                        viewModel.enqueueCommands([
                            .script("unsetEclipticDateLabels.ssc"),
                            .direct("GridLinesMgr.setFlagEclipticLine(true)")
                        ])
                    }
                    actionButton("Unset") {
                        viewModel.enqueueCommands([
                            .script("unsetEclipticDateLabels.ssc"),
                            .direct("GridLinesMgr.setFlagEclipticLine(false)")
                        ])
                    }
                }

                row("赤経/赤緯") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagEquatorGrid(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagEquatorGrid(false)") }
                }

                row("天の赤道") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagEquatorLine(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagEquatorLine(false)") }
                }

                row("太陽 日周運動") {
                    actionButton("SET") { viewModel.runScript("setSunDiurnalMotion.ssc") }
                    actionButton("Unset") { viewModel.runScript("unsetSunDiurnalMotion.ssc") }
                }

                row("銀経/銀緯") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagGalacticGrid(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagGalacticGrid(false)") }
                }

                row("銀河面") {
                    actionButton("SET") { viewModel.sendDirect("GridLinesMgr.setFlagGalacticEquatorLine(true)") }
                    actionButton("Unset") { viewModel.sendDirect("GridLinesMgr.setFlagGalacticEquatorLine(false)") }
                }

                Spacer(minLength: 0)
            }
        }
    }

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(viewModel.tr(label))
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(minWidth: 78, alignment: .leading)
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
