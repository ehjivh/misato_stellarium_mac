import SwiftUI

/// misato-gui.tcl の .lf_general（General パネル）
/// Navi / Dome モードに応じて「VIEW」と「方角切替」を切り替えて表示する。
struct GeneralPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var timeRateText = "0.0"
    @State private var milkyWayText = "1.0"
    @State private var absStarScaleText = "1.00"
    @State private var relStarScaleText = "1.00"
    @State private var meteorZHRText = "0"
    @State private var landscapeTransText = "0.0"
    @State private var azChangeSecText = "5"
    @State private var planetName = "Earth"
    @State private var altitudeText = "0"
    @State private var latitudeText = "34.19189835"
    @State private var longitudeText = "135.18989563"
    @State private var minFpsText = "18.0"

    private let planets = [
        "Sun", "Mercury", "Venus", "Earth", "Moon",
        "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"
    ]

    private let initMilkyWay = 1.0
    private let initAbsStarScale = 1.0
    private let initRelStarScale = 1.0
    private let initLandscapeTrans = 0.0
    private let initAltitude = 0.0
    private let initLatitude = 34.19189835
    private let initLongitude = 135.18989563
    private let initMinFps = 18.0
    private let initViewFov = 190.0
    private let initViewAlt = 90.0
    private let initViewAz = 180.0

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("General", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 5) {
                // 初期設定
                row("初期設定") {
                    actionButton("全") {
                        viewModel.enqueueCommands(
                            StellariumCommands.initAllCommands(isDomeMode: viewModel.activeMode.isDomeMode)
                        )
                    }
                    actionButton("VIEW") {
                        viewModel.runScript("localInitView.ssc")
                    }
                    actionButton("場所") {
                        var cmds: [StellariumCommand] = [
                            .script("localInitLocation.ssc"),
                            .script("setLandscape.ssc")
                        ]
                        if viewModel.activeMode.isDomeMode {
                            cmds.append(.script("updateCardinal.ssc"))
                        }
                        viewModel.enqueueCommands(cmds)
                    }
                    actionButton("20時") {
                        let formatter = DateFormatter()
                        formatter.locale = Locale(identifier: "en_US_POSIX")
                        formatter.dateFormat = "yyyy-MM-dd"
                        let iso = "\(formatter.string(from: Date()))T20:00:00"
                        viewModel.updateLastDateArg(iso)
                        viewModel.enqueueCommands([StellariumCommands.setDateCommand(iso)])
                    }
                }

                // 時刻レート（日周運動）
                row("時刻レート") {
                    actionButton("０") { applyTimeRate(0.0) }
                    actionButton("実") { applyTimeRate(1.0) }
                    entry($timeRateText, width: 46) {
                        applyTimeRate(StellariumCommands.parseDouble(timeRateText, fallback: 0.0))
                    }
                    actionButton("＜") {
                        applyTimeRate(StellariumCommands.parseDouble(timeRateText, fallback: 0.0) - 20.0)
                    }
                    actionButton("＞") {
                        applyTimeRate(StellariumCommands.parseDouble(timeRateText, fallback: 0.0) + 20.0)
                    }
                }

                // 太陽系・光害
                row("太陽系・光害") {
                    actionButton("ON") {
                        viewModel.enqueueCommands([
                            .script("setLightPollution.ssc"),
                            .script("setLandscape.ssc")
                        ])
                    }
                    actionButton("Off") {
                        viewModel.enqueueCommands([
                            .script("unsetLightPollution.ssc"),
                            .script("setLandscape.ssc")
                        ])
                    }
                    actionButton("太陽系OFF") {
                        viewModel.updateStarLabels(
                            show: false,
                            keys: StellariumCommands.starLabelGroupKeys("solarsystem")
                        )
                        viewModel.enqueueCommands([
                            .script("unsetSolarSystemLightPollution.ssc"),
                            .script("setLandscape.ssc")
                        ])
                    }
                }

                // 大気
                row("大気") {
                    actionButton("FOG") {
                        viewModel.sendDirectLines([
                            "LandscapeMgr.setFlagAtmosphere(true)",
                            "LandscapeMgr.setFlagFog(true)"
                        ])
                    }
                    actionButton("ON") {
                        viewModel.sendDirectLines([
                            "LandscapeMgr.setFlagFog(false)",
                            "LandscapeMgr.setFlagAtmosphere(true)"
                        ])
                    }
                    actionButton("Off") {
                        viewModel.sendDirectLines([
                            "LandscapeMgr.setFlagFog(false)",
                            "LandscapeMgr.setFlagAtmosphere(false)"
                        ])
                    }
                }

                // 天の川 光量
                row("天の川 光量") {
                    actionButton("初期値") { applyMilkyWay(initMilkyWay) }
                    entry($milkyWayText, width: 42) {
                        applyMilkyWay(StellariumCommands.parseDouble(milkyWayText, fallback: initMilkyWay))
                    }
                    actionButton("＜") {
                        applyMilkyWay(StellariumCommands.parseDouble(milkyWayText, fallback: initMilkyWay) - 0.1)
                    }
                    actionButton("＞") {
                        applyMilkyWay(StellariumCommands.parseDouble(milkyWayText, fallback: initMilkyWay) + 0.1)
                    }
                }

                // 星表現（絶対 / 相対）
                row("星表現:絶対") {
                    actionButton("初期値") { applyAbsStarScale(initAbsStarScale) }
                    entry($absStarScaleText, width: 42) {
                        applyAbsStarScale(StellariumCommands.parseDouble(absStarScaleText, fallback: initAbsStarScale))
                    }
                    actionButton("＜") {
                        applyAbsStarScale(StellariumCommands.parseDouble(absStarScaleText, fallback: initAbsStarScale) - 0.05)
                    }
                    actionButton("＞") {
                        applyAbsStarScale(StellariumCommands.parseDouble(absStarScaleText, fallback: initAbsStarScale) + 0.05)
                    }
                }
                row("星表現:相対") {
                    actionButton("初期値") { applyRelStarScale(initRelStarScale) }
                    entry($relStarScaleText, width: 42) {
                        applyRelStarScale(StellariumCommands.parseDouble(relStarScaleText, fallback: initRelStarScale))
                    }
                    actionButton("＜") {
                        applyRelStarScale(StellariumCommands.parseDouble(relStarScaleText, fallback: initRelStarScale) - 0.05)
                    }
                    actionButton("＞") {
                        applyRelStarScale(StellariumCommands.parseDouble(relStarScaleText, fallback: initRelStarScale) + 0.05)
                    }
                }

                // 流星群名 / ZHR
                row("流星群名") {
                    actionButton("Off") { viewModel.sendDirect("MeteorShowers.setEnableMarker(false)") }
                    actionButton("ON") { viewModel.sendDirect("MeteorShowers.setEnableMarker(true)") }
                }
                row("流星 ZHR") {
                    actionButton("0") { applyMeteorZHR(0.0, show: false) }
                    entry($meteorZHRText, width: 46) {
                        applyMeteorZHR(StellariumCommands.parseDouble(meteorZHRText, fallback: 0.0), show: true)
                    }
                    actionButton("<") {
                        applyMeteorZHR(StellariumCommands.parseDouble(meteorZHRText, fallback: 0.0) - 1000.0, show: true)
                    }
                    actionButton(">") {
                        applyMeteorZHR(StellariumCommands.parseDouble(meteorZHRText, fallback: 0.0) + 1000.0, show: true)
                    }
                }

                // 方角 / 風景
                row("方角") {
                    actionButton("ON") { viewModel.sendCardinalOn() }
                    actionButton("Off") { viewModel.runScript("unsetCardinal.ssc") }
                }
                row("風景(透)") {
                    actionButton("初") { applyLandscapeTrans(initLandscapeTrans) }
                    entry($landscapeTransText, width: 38) {
                        applyLandscapeTrans(StellariumCommands.parseDouble(landscapeTransText, fallback: initLandscapeTrans))
                    }
                    actionButton("ON") { viewModel.sendDirect("LandscapeMgr.setFlagLandscape(true)") }
                    actionButton("Off") { viewModel.sendDirect("LandscapeMgr.setFlagLandscape(false)") }
                }

                // モード分岐: Navi 時は VIEW、Dome 時は方角切替
                if viewModel.isEffectiveDomeMode {
                    ISCSectionBanner(viewModel.tr("方角切替（Dome モード）"), large: large)
                    HStack(spacing: 3) {
                        entry($azChangeSecText, width: 34) {
                            let cur = Int(azChangeSecText.trimmingCharacters(in: .whitespacesAndNewlines)) ?? Phase4Commands.defaultAzChangeDuration
                            azChangeSecText = String(Phase4Commands.adjustAzChangeDuration(current: cur, delta: 0))
                        }
                        Text(viewModel.tr("秒"))
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                        actionButton("＜") { adjustAzDuration(-1) }
                        actionButton("＞") { adjustAzDuration(1) }
                        actionButton("0") { sendDomeAz(0.0) }
                        actionButton("90") { sendDomeAz(90.0) }
                        actionButton("180") { sendDomeAz(180.0) }
                        actionButton("270") { sendDomeAz(270.0) }
                    }
                } else {
                    ISCSectionBanner("VIEW（Navigator / 共通）", large: large)
                    VStack(alignment: .leading, spacing: 3) {
                        HStack(spacing: 3) {
                            actionButton("北") { applyViewAz(0.0, relative: false) }
                            actionButton("東") { applyViewAz(90.0, relative: false) }
                            actionButton("南") { applyViewAz(180.0, relative: false) }
                            actionButton("西") { applyViewAz(270.0, relative: false) }
                            actionButton("↑") { applyViewAltDelta(5.0) }
                        }
                        HStack(spacing: 3) {
                            actionButton("初期値") {
                                viewModel.viewFovText = StellariumCommands.formatFixed(initViewFov, decimals: 2)
                                viewModel.viewAltitudeText = StellariumCommands.formatFixed(initViewAlt, decimals: 3)
                                viewModel.viewAzimuthText = StellariumCommands.formatFixed(initViewAz, decimals: 2)
                                viewModel.enqueueCommands([
                                    .direct("StelMovementMgr.zoomTo(\(viewModel.viewFovText),0.0)"),
                                    StellariumCommands.moveToAltAziCommand(alt: initViewAlt, az: initViewAz)
                                ])
                            }
                            // Tcl 版どおり: 「－」はズームアウト（FOV +5.0）、「＋」はズームイン（FOV -5.0）
                            actionButton("－") { applyViewFovDelta(5.0) }
                            actionButton("＋") { applyViewFovDelta(-5.0) }
                            actionButton("←") { applyViewAz(-10.0, relative: true) }
                            actionButton("→") { applyViewAz(10.0, relative: true) }
                            actionButton("↓") { applyViewAltDelta(-5.0) }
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
                        .onChange(of: planetName) { _, _ in
                            sendObserverLocation(includeLandscape: true)
                        }

                        Text("高")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                        actionButton("初") { applyAltitude(initAltitude) }
                        entry($altitudeText, width: 46) {
                            applyAltitude(StellariumCommands.parseDouble(altitudeText, fallback: initAltitude))
                        }
                        Text("m")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)
                    }

                    row("緯度") {
                        actionButton("初") { applyLatitude(initLatitude) }
                        entry($latitudeText, width: 78) {
                            applyLatitude(StellariumCommands.parseDouble(latitudeText, fallback: initLatitude))
                        }
                        actionButton("Ｓ") {
                            applyLatitude(StellariumCommands.parseDouble(latitudeText, fallback: initLatitude) - 5.0)
                        }
                        actionButton("Ｎ") {
                            applyLatitude(StellariumCommands.parseDouble(latitudeText, fallback: initLatitude) + 5.0)
                        }
                    }

                    row("経度") {
                        actionButton("初") { applyLongitude(initLongitude) }
                        entry($longitudeText, width: 78) {
                            applyLongitude(StellariumCommands.parseDouble(longitudeText, fallback: initLongitude))
                        }
                        actionButton("Ｗ") {
                            applyLongitude(StellariumCommands.parseDouble(longitudeText, fallback: initLongitude) - 5.0)
                        }
                        actionButton("Ｅ") {
                            applyLongitude(StellariumCommands.parseDouble(longitudeText, fallback: initLongitude) + 5.0)
                        }
                    }
                }

                // 最小FPS
                row("最小FPS") {
                    actionButton("初") { applyMinFps(initMinFps) }
                    entry($minFpsText, width: 42) {
                        applyMinFps(StellariumCommands.parseDouble(minFpsText, fallback: initMinFps))
                    }
                    actionButton("＜") {
                        let cur = StellariumCommands.parseDouble(minFpsText, fallback: initMinFps)
                        applyMinFps(StellariumCommands.stepMinFps(cur, delta: -1.0))
                    }
                    actionButton("＞") {
                        let cur = StellariumCommands.parseDouble(minFpsText, fallback: initMinFps)
                        applyMinFps(StellariumCommands.stepMinFps(cur, delta: 1.0))
                    }
                }

                // 時計（date-monitor.tcl 相当）
                row("時計") {
                    actionButton("Off") { viewModel.setClockMode("Off") }
                    actionButton("A") { viewModel.setClockMode("A") }
                    actionButton("B") { viewModel.setClockMode("B") }
                    actionButton("ON") { viewModel.setClockMode("ON") }
                    actionButton(viewModel.tr("調整")) { viewModel.setClockMode("調整") }
                }
            }
        }
    }

    // MARK: - 送信ヘルパー

    private func applyTimeRate(_ value: Double) {
        let formatted = StellariumCommands.formatFixed(value, decimals: 1)
        timeRateText = formatted
        viewModel.sendDirect("core.setTimeRate(\(formatted))")
    }

    private func applyMilkyWay(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        milkyWayText = formatted
        viewModel.sendDirect("MilkyWay.setIntensity(\(formatted))")
    }

    private func applyAbsStarScale(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 2)
        absStarScaleText = formatted
        viewModel.sendDirect("StelSkyDrawer.setAbsoluteStarScale(\(formatted))")
    }

    private func applyRelStarScale(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 2)
        relStarScaleText = formatted
        viewModel.sendDirect("StelSkyDrawer.setRelativeStarScale(\(formatted))")
    }

    private func applyMeteorZHR(_ value: Double, show: Bool) {
        let clamped = show ? StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 1.0e9) : 0.0
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 0)
        meteorZHRText = formatted
        viewModel.sendDirectLines([
            "SporadicMeteorMgr.setFlagShow(\(show ? "true" : "false"))",
            "SporadicMeteorMgr.setZHR(\(formatted))"
        ])
    }

    private func applyLandscapeTrans(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 1.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        landscapeTransText = formatted
        viewModel.sendDirect("LandscapeMgr.setLandscapeTransparency(\(formatted))")
    }

    private func applyViewAz(_ az: Double, relative: Bool) {
        let currentAlt = StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt)
        let currentAz = StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz)
        let nextAz = StellariumCommands.wrapAzimuth(relative ? (currentAz + az) : az)
        viewModel.viewAzimuthText = StellariumCommands.formatFixed(nextAz, decimals: 2)
        viewModel.enqueueCommands([StellariumCommands.moveToAltAziCommand(alt: currentAlt, az: nextAz)])
    }

    private func applyViewAltDelta(_ delta: Double) {
        let currentAlt = StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt)
        let currentAz = StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz)
        let nextAlt = StellariumCommands.adjustClamped(currentAlt, delta: delta, min: 0.0, max: 90.0)
        viewModel.viewAltitudeText = StellariumCommands.formatFixed(nextAlt, decimals: 3)
        viewModel.enqueueCommands([StellariumCommands.moveToAltAziCommand(alt: nextAlt, az: currentAz)])
    }

    private func applyViewFovDelta(_ delta: Double) {
        let currentFov = StellariumCommands.parseDouble(viewModel.viewFovText, fallback: initViewFov)
        let nextFov = StellariumCommands.adjustClamped(currentFov, delta: delta, min: 5.0, max: 360.0)
        let formatted = StellariumCommands.formatFixed(nextFov, decimals: 2)
        viewModel.viewFovText = formatted
        viewModel.sendDirect("StelMovementMgr.zoomTo(\(formatted),0.0)")
    }

    private func applyAltitude(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 1.0e9)
        altitudeText = StellariumCommands.formatFixed(clamped, decimals: 0)
        sendObserverLocation(includeLandscape: false)
    }

    private func applyLatitude(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: -90.0, max: 90.0)
        latitudeText = StellariumCommands.formatFixed(clamped, decimals: 8)
        sendObserverLocation(includeLandscape: false)
    }

    private func applyLongitude(_ value: Double) {
        let wrapped = StellariumCommands.wrapLongitude(value)
        longitudeText = StellariumCommands.formatFixed(wrapped, decimals: 8)
        sendObserverLocation(includeLandscape: false)
    }

    private func sendObserverLocation(includeLandscape: Bool) {
        let cmd = StellariumCommands.setObserverLocationCommand(
            lon: longitudeText,
            lat: latitudeText,
            alt: altitudeText,
            planet: planetName
        )
        if includeLandscape {
            viewModel.enqueueCommands([cmd, .script("setLandscape.ssc")])
        } else {
            viewModel.enqueueCommands([cmd])
        }
    }

    private func applyMinFps(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 1.0, max: 1000.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 1)
        minFpsText = formatted
        viewModel.currentMinFps = clamped
        viewModel.sendDirect("core.setMinFps(\(formatted))")
    }

    private func adjustAzDuration(_ delta: Int) {
        let current = Int(azChangeSecText.trimmingCharacters(in: .whitespacesAndNewlines)) ?? Phase4Commands.defaultAzChangeDuration
        azChangeSecText = String(Phase4Commands.adjustAzChangeDuration(current: current, delta: delta))
    }

    private func sendDomeAz(_ targetAz: Double) {
        let raw = Int(azChangeSecText.trimmingCharacters(in: .whitespacesAndNewlines)) ?? Phase4Commands.defaultAzChangeDuration
        let duration = Phase4Commands.adjustAzChangeDuration(current: raw, delta: 0)
        azChangeSecText = String(duration)
        viewModel.sendDomeAzimuth(targetAzimuth: targetAz, durationSec: duration)
    }

    // MARK: - レイアウトヘルパー

    private func row<Content: View>(_ label: String, @ViewBuilder content: () -> Content) -> some View {
        HStack(spacing: 3) {
            Text(viewModel.tr(label))
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(minWidth: 68, alignment: .leading)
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
