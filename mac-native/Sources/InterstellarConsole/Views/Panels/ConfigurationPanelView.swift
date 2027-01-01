import SwiftUI

/// misato-gui.tcl の .lf_config（Configuration パネル）
struct ConfigurationPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var displayGammaText = "2.20"
    @State private var projectionMode = "ProjectionStereographic"
    @State private var viewportXText = "0.000"
    @State private var viewportYText = "0.000"
    @State private var portText = ""

    private let initGamma = 2.20
    private let initViewFov = 190.0
    private let initViewportX = 0.0
    private let initViewportY = 0.0
    private let initViewAlt = 90.0
    private let initViewAz = 180.0

    private let projectionModes = [
        "ProjectionPerspective",
        "ProjectionEqualArea",
        "ProjectionStereographic",
        "ProjectionFisheye",
        "ProjectionHammer",
        "ProjectionMollweide",
        "ProjectionCylinder",
        "ProjectionMercator",
        "ProjectionOrthographic",
        "ProjectionSinusoidal",
        "ProjectionMiller"
    ]

    private let configFiles = [
        "localConfig.ssc",
        "localInitView.ssc",
        "localInitLocation.ssc",
        "localInitSettings.ssc",
        "date-monitor_conf.txt"
    ]

    private var large: Bool { viewModel.settings.useLargeGUI }

    var body: some View {
        ISCLabelFrame("Configuration", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 6) {
                ISCSectionBanner(viewModel.tr("ネイティブ接続・サーバ設定"), large: large)
                nativeSettingsSection

                ISCSectionBanner("GUI & Info of Screen", large: large)
                HStack(spacing: 3) {
                    ForEach(["Off", "GUI", "INFO1", "2", "3"], id: \.self) { label in
                        actionButton(label) {
                            viewModel.enqueueCommands(StellariumCommands.guiInfoCommands(mode: label))
                        }
                    }
                }

                adjustRow(
                    "Display Gamma",
                    value: $displayGammaText,
                    bigStep: 0.1,
                    smallStep: 0.01,
                    onReset: { applyGamma(initGamma) },
                    onSubmit: { applyGamma(StellariumCommands.parseDouble(displayGammaText, fallback: initGamma)) },
                    onStep: { delta in
                        applyGamma(StellariumCommands.parseDouble(displayGammaText, fallback: initGamma) + delta)
                    }
                )

                HStack(spacing: 4) {
                    Text("Projection Mode")
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 96, alignment: .leading)
                    Picker("Projection", selection: $projectionMode) {
                        ForEach(projectionModes, id: \.self) { mode in
                            Text(mode).tag(mode)
                        }
                    }
                    .labelsHidden()
                    .pickerStyle(.menu)
                    .onChange(of: projectionMode) { _, newValue in
                        viewModel.sendDirect("core.setProjectionMode(\"\(newValue)\")")
                    }
                }

                HStack(spacing: 3) {
                    Text("Disk Viewport")
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 96, alignment: .leading)
                    actionButton("初期値") { viewModel.sendDirect("core.setDiskViewport(false)") }
                    actionButton("Off") { viewModel.sendDirect("core.setDiskViewport(false)") }
                    actionButton("ON") { viewModel.sendDirect("core.setDiskViewport(true)") }
                }

                adjustRow(
                    "View FOV",
                    value: $viewModel.viewFovText,
                    bigStep: 5.0,
                    smallStep: 0.5,
                    onReset: { applyViewFov(initViewFov) },
                    onSubmit: { applyViewFov(StellariumCommands.parseDouble(viewModel.viewFovText, fallback: initViewFov)) },
                    onStep: { delta in
                        applyViewFov(StellariumCommands.parseDouble(viewModel.viewFovText, fallback: initViewFov) + delta)
                    }
                )

                adjustRow(
                    "Viewport X",
                    value: $viewportXText,
                    bigStep: 0.1,
                    smallStep: 0.01,
                    onReset: { applyViewportX(initViewportX) },
                    onSubmit: { applyViewportX(StellariumCommands.parseDouble(viewportXText, fallback: initViewportX)) },
                    onStep: { delta in
                        applyViewportX(StellariumCommands.parseDouble(viewportXText, fallback: initViewportX) + delta)
                    }
                )

                adjustRow(
                    "Viewport Y",
                    value: $viewportYText,
                    bigStep: 0.1,
                    smallStep: 0.01,
                    onReset: { applyViewportY(initViewportY) },
                    onSubmit: { applyViewportY(StellariumCommands.parseDouble(viewportYText, fallback: initViewportY)) },
                    onStep: { delta in
                        applyViewportY(StellariumCommands.parseDouble(viewportYText, fallback: initViewportY) + delta)
                    }
                )

                adjustRow(
                    "View Altitude",
                    value: $viewModel.viewAltitudeText,
                    bigStep: 5.0,
                    smallStep: 0.5,
                    onReset: {
                        sendAltAz(alt: initViewAlt, az: StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz))
                    },
                    onSubmit: {
                        sendAltAz(
                            alt: StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt),
                            az: StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz)
                        )
                    },
                    onStep: { delta in
                        sendAltAz(
                            alt: StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt) + delta,
                            az: StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz)
                        )
                    }
                )

                adjustRow(
                    "View Azimuth",
                    value: $viewModel.viewAzimuthText,
                    bigStep: 10.0,
                    smallStep: 1.0,
                    onReset: {
                        sendAltAz(alt: StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt), az: initViewAz)
                    },
                    onSubmit: {
                        sendAltAz(
                            alt: StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt),
                            az: StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz)
                        )
                    },
                    onStep: { delta in
                        sendAltAz(
                            alt: StellariumCommands.parseDouble(viewModel.viewAltitudeText, fallback: initViewAlt),
                            az: StellariumCommands.parseDouble(viewModel.viewAzimuthText, fallback: initViewAz) + delta
                        )
                    }
                )

                if viewModel.activeMode.isHostMode {
                    ISCSectionBanner(viewModel.tr("設定ファイル編集"), large: large)
                    LazyVGrid(
                        columns: [GridItem(.adaptive(minimum: 120), spacing: 4)],
                        alignment: .leading,
                        spacing: 3
                    ) {
                        ForEach(configFiles, id: \.self) { file in
                            actionButton(file) {
                                _ = viewModel.openEditableFile(file)
                            }
                        }
                        actionButton(viewModel.tr("フォルダを開く")) {
                            _ = viewModel.openConfigFolder()
                        }
                    }
                }

                ISCSectionBanner(viewModel.tr("システム操作 (明示実行)"), large: large)
                VStack(alignment: .leading, spacing: 4) {
                    HStack(spacing: 4) {
                        actionButton(viewModel.tr("config.ini準備を実行")) {
                            viewModel.runPrepareConfig()
                        }
                        actionButton(viewModel.tr("ホスト追従")) {
                            viewModel.syncHostDomeMode()
                        }
                    }
                    HStack(spacing: 4) {
                        actionButton(viewModel.tr("Stellarium起動")) {
                            viewModel.runLaunchStellariumManual()
                        }
                        actionButton(viewModel.tr("Stellarium終了")) {
                            viewModel.runKillStellarium()
                        }
                    }
                    HStack(spacing: 4) {
                        actionButton(viewModel.tr("ウィンドウ最大化")) {
                            viewModel.runWindowControl(.maximize)
                        }
                        actionButton(viewModel.tr("ウィンドウ最小化")) {
                            viewModel.runWindowControl(.minimize)
                        }
                        actionButton(viewModel.tr("ウィンドウ復帰")) {
                            viewModel.runWindowControl(.restore)
                        }
                    }
                    HStack(spacing: 4) {
                        actionButton(viewModel.tr("黒マスク表示/非表示")) {
                            viewModel.toggleBlackMask()
                        }
                        if viewModel.isBlackMaskVisible {
                            Text("ON")
                                .font(ISCTheme.smallFont(large: large))
                                .foregroundColor(ISCTheme.statusOK)
                        }
                    }
                }

                Spacer(minLength: 0)
            }
        }
        .onAppear {
            portText = String(viewModel.settings.infoServerPort)
        }
        .onChange(of: viewModel.settings.infoServerPort) { _, newValue in
            let newString = String(newValue)
            if portText != newString {
                portText = newString
            }
        }
    }

    private func applyGamma(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 0.0, max: 100.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 2)
        displayGammaText = formatted
        viewModel.sendDirect("core.setDisplayGamma(\(formatted))")
    }

    private func applyViewFov(_ value: Double) {
        let clamped = StellariumCommands.adjustClamped(value, delta: 0.0, min: 5.0, max: 360.0)
        let formatted = StellariumCommands.formatFixed(clamped, decimals: 2)
        viewModel.viewFovText = formatted
        viewModel.sendDirect("StelMovementMgr.zoomTo(\(formatted),0.0)")
    }

    private func applyViewportX(_ value: Double) {
        viewportXText = StellariumCommands.formatFixed(value, decimals: 3)
        sendViewport()
    }

    private func applyViewportY(_ value: Double) {
        viewportYText = StellariumCommands.formatFixed(value, decimals: 3)
        sendViewport()
    }

    private func sendViewport() {
        let xStr = StellariumCommands.formatFixed(StellariumCommands.parseDouble(viewportXText, fallback: initViewportX), decimals: 3)
        let yStr = StellariumCommands.formatFixed(StellariumCommands.parseDouble(viewportYText, fallback: initViewportY), decimals: 3)
        viewModel.sendDirect("StelMovementMgr.moveViewport(\(xStr),\(yStr),0.0)")
    }

    private func sendAltAz(alt: Double, az: Double) {
        let clampedAlt = StellariumCommands.adjustClamped(alt, delta: 0.0, min: 0.0, max: 90.0)
        let wrappedAz = StellariumCommands.wrapAzimuth(az)
        viewModel.viewAltitudeText = StellariumCommands.formatFixed(clampedAlt, decimals: 3)
        viewModel.viewAzimuthText = StellariumCommands.formatFixed(wrappedAz, decimals: 2)
        viewModel.enqueueCommands([StellariumCommands.moveToAltAziCommand(alt: clampedAlt, az: wrappedAz)])
    }

    private var nativeSettingsSection: some View {
        VStack(alignment: .leading, spacing: 5) {
            HStack(spacing: 6) {
                Text(viewModel.tr("起動モード既定"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                Picker(viewModel.tr("起動モード既定"), selection: $viewModel.settings.defaultLaunchMode) {
                    ForEach(LaunchMode.allCases) { mode in
                        Text(mode.displayName).tag(mode)
                    }
                }
                .labelsHidden()
                .pickerStyle(.menu)
                .frame(width: 140)
            }

            HStack(spacing: 6) {
                Text(viewModel.tr("UI言語"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                Picker(viewModel.tr("UI言語"), selection: $viewModel.settings.uiLanguage) {
                    Text("日本語 (ja)").tag("ja")
                    Text("English (en)").tag("en")
                }
                .labelsHidden()
                .pickerStyle(.menu)
                .frame(width: 140)
            }

            HStack(spacing: 6) {
                Text("Stellarium URL")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                TextField("http://localhost:8090", text: $viewModel.settings.stellariumBaseURL)
                    .iscEntryStyle(large: large)
            }

            HStack(spacing: 6) {
                Text("Script Dir")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                TextField("interstellar-console", text: $viewModel.settings.scriptDirectoryName)
                    .iscEntryStyle(large: large)
            }

            HStack(spacing: 6) {
                Button("Status 取得") {
                    viewModel.fetchMainStatus()
                }
                .disabled(viewModel.isBusy)
                .buttonStyle(
                    ISCButtonStyle(
                        background: ISCTheme.reloadButtonBackground,
                        foreground: ISCTheme.reloadButtonForeground,
                        font: ISCTheme.smallFont(large: large)
                    )
                )

                Button("getCurrentSettings_0.ssc 実行") {
                    viewModel.runScript("getCurrentSettings_0.ssc")
                }
                .disabled(viewModel.isBusy)
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))
            }

            HStack(spacing: 6) {
                Text("8091 ポート")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                TextField("8091", text: $portText)
                    .iscEntryStyle(large: large)
                    .frame(width: 72)
                    .onChange(of: portText) { _, newValue in
                        let digits = newValue.filter { $0.isNumber }
                        if digits != newValue {
                            portText = digits
                        }
                        if let port = UInt16(digits), port > 0 {
                            viewModel.settings.infoServerPort = port
                        }
                    }

                Toggle(viewModel.tr("自動起動"), isOn: $viewModel.settings.autoStartInfoServer)
                    .toggleStyle(ISCCheckboxToggleStyle(large: large))
            }

            HStack(spacing: 6) {
                Text("8091 ルート")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                TextField("", text: $viewModel.settings.infoServerRootPath)
                    .iscEntryStyle(large: large)
            }

            HStack(spacing: 6) {
                Button(viewModel.tr("起動 / 再起動")) {
                    viewModel.startInfoServer()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))

                Button(viewModel.tr("停止")) {
                    viewModel.stopInfoServer()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))

                Text(viewModel.infoServerState.summaryText)
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.textForeground)
            }

            HStack(spacing: 6) {
                Text(viewModel.tr("Stellarium実行ファイル"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 120, alignment: .leading)
                TextField("空=/Applications/Stellarium.app/Contents/MacOS/stellarium", text: $viewModel.settings.stellariumExecutablePath)
                    .iscEntryStyle(large: large)
            }

            HStack(spacing: 6) {
                Text(viewModel.tr("黒マスク (w,h,x,y)"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 120, alignment: .leading)
                TextField("w,h,x,y", text: $viewModel.settings.blackMaskSpec)
                    .iscEntryStyle(large: large)
            }

            Toggle(viewModel.tr("Large GUI を使用"), isOn: $viewModel.settings.useLargeGUI)
                .toggleStyle(ISCCheckboxToggleStyle(large: large))

            HStack(spacing: 8) {
                Toggle(viewModel.tr("常駐スケジューラを有効化"), isOn: $viewModel.settings.schedulerEnabled)
                    .toggleStyle(ISCCheckboxToggleStyle(large: large))
                Text(viewModel.isSchedulerRunning ? "(稼働中)" : "(停止中)")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(viewModel.isSchedulerRunning ? ISCTheme.statusOK : ISCTheme.textForeground)
            }

            Toggle(viewModel.tr("起動時にconfig.iniを準備"), isOn: $viewModel.settings.prepareOnStartup)
                .toggleStyle(ISCCheckboxToggleStyle(large: large))

            Toggle(viewModel.tr("Stellariumプロセスを管理"), isOn: $viewModel.settings.manageStellariumProcess)
                .toggleStyle(ISCCheckboxToggleStyle(large: large))

            HStack(spacing: 6) {
                Button(viewModel.tr("設定を保存")) {
                    viewModel.saveSettings()
                }
                .buttonStyle(
                    ISCButtonStyle(
                        foreground: ISCTheme.selectedTabBackground,
                        font: ISCTheme.smallFont(large: large),
                        horizontalPadding: 8
                    )
                )

                Button(viewModel.tr("既定値に戻す")) {
                    viewModel.resetSettingsToDefault()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))
            }

            Text("保存先: \(viewModel.settingsFilePath)")
                .font(ISCTheme.codeFont(large: false))
                .foregroundColor(ISCTheme.textForeground)
                .textSelection(.enabled)
        }
    }

    private func adjustRow(
        _ label: String,
        value: Binding<String>,
        bigStep: Double,
        smallStep: Double,
        onReset: @escaping () -> Void,
        onSubmit: @escaping () -> Void,
        onStep: @escaping (Double) -> Void
    ) -> some View {
        HStack(spacing: 3) {
            Text(label)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(width: 96, alignment: .leading)
                .lineLimit(1)
            actionButton("初", action: onReset)
            TextField("", text: value)
                .iscEntryStyle(large: large)
                .frame(width: 62)
                .onSubmit(onSubmit)
            actionButton("≪") { onStep(-bigStep) }
            actionButton("<") { onStep(-smallStep) }
            actionButton(">") { onStep(smallStep) }
            actionButton("≫") { onStep(bigStep) }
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
