import SwiftUI

/// misato-gui.tcl の .lf_config（Configuration パネル）
/// Tcl 版設定コントロール骨格と、フェーズ1実動作の接続・サーバ・永続化設定を提供する。
struct ConfigurationPanelView: View {
    @ObservedObject var viewModel: AppViewModel

    @State private var displayGammaText = "2.2"
    @State private var projectionMode = "ProjectionStereographic"
    @State private var viewFovText = "190.0"
    @State private var viewportXText = "0.0"
    @State private var viewportYText = "0.0"
    @State private var viewAltitudeText = "90.0"
    @State private var viewAzimuthText = "180.0"
    @State private var portText = ""

    private let projectionModes = [
        "ProjectionPerspective",
        "ProjectionEqualArea",
        "ProjectionStereographic",
        "ProjectionFisheye",
        "ProjectionHammer",
        "ProjectionCylinder",
        "ProjectionMercator",
        "ProjectionOrthographic",
        "ProjectionSinusoidal",
        "ProjectionMiller",
        "ProjectionMollweide"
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
                // フェーズ1 実動作セクション
                ISCSectionBanner("ネイティブ接続・サーバ設定（フェーズ1対応）", large: large)
                nativeSettingsSection

                // Tcl 版骨格セクション
                ISCSectionBanner("GUI & Info of Screen（フェーズ2）", large: large)
                HStack(spacing: 3) {
                    stubButton("Off", label: "GUI/Info Off")
                    stubButton("GUI", label: "GUI")
                    stubButton("INFO1", label: "INFO1")
                    stubButton("2", label: "INFO2")
                    stubButton("3", label: "INFO3")
                }

                adjustRow("Display Gamma", value: $displayGammaText)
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
                }

                HStack(spacing: 3) {
                    Text("Disk Viewport")
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 96, alignment: .leading)
                    stubButton("初期値", label: "Disk Viewport 初期値")
                    stubButton("Off", label: "Disk Viewport Off")
                    stubButton("ON", label: "Disk Viewport ON")
                }

                adjustRow("View FOV", value: $viewFovText)
                adjustRow("Viewport X", value: $viewportXText)
                adjustRow("Viewport Y", value: $viewportYText)
                adjustRow("View Altitude", value: $viewAltitudeText)
                adjustRow("View Azimuth", value: $viewAzimuthText)

                if viewModel.activeMode.isHostMode {
                    ISCSectionBanner("設定ファイル編集（フェーズ4）", large: large)
                    LazyVGrid(
                        columns: [GridItem(.adaptive(minimum: 120), spacing: 4)],
                        alignment: .leading,
                        spacing: 3
                    ) {
                        ForEach(configFiles, id: \.self) { file in
                            stubButton(file, label: "\(file) 編集", phase: 4)
                        }
                        stubButton("フォルダを開く", label: "フォルダを開く", phase: 4)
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

    private var nativeSettingsSection: some View {
        VStack(alignment: .leading, spacing: 5) {
            HStack(spacing: 6) {
                Text("起動モード既定")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                    .frame(width: 104, alignment: .leading)
                Picker("起動モード既定", selection: $viewModel.settings.defaultLaunchMode) {
                    ForEach(LaunchMode.allCases) { mode in
                        Text(mode.displayName).tag(mode)
                    }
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

                Toggle("自動起動", isOn: $viewModel.settings.autoStartInfoServer)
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
                Button("起動 / 再起動") {
                    viewModel.startInfoServer()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))

                Button("停止") {
                    viewModel.stopInfoServer()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large)))

                Text(viewModel.infoServerState.summaryText)
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.textForeground)
            }

            Toggle("Large GUI を使用", isOn: $viewModel.settings.useLargeGUI)
                .toggleStyle(ISCCheckboxToggleStyle(large: large))

            HStack(spacing: 6) {
                Button("設定を保存") {
                    viewModel.saveSettings()
                }
                .buttonStyle(
                    ISCButtonStyle(
                        foreground: ISCTheme.selectedTabBackground,
                        font: ISCTheme.smallFont(large: large),
                        horizontalPadding: 8
                    )
                )

                Button("既定値に戻す") {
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

    private func adjustRow(_ label: String, value: Binding<String>) -> some View {
        HStack(spacing: 3) {
            Text(label)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(width: 96, alignment: .leading)
                .lineLimit(1)
            stubButton("初", label: "\(label) 初")
            TextField("", text: value)
                .iscEntryStyle(large: large)
                .frame(width: 58)
            stubButton("≪", label: "\(label) ≪")
            stubButton("<", label: "\(label) <")
            stubButton(">", label: "\(label) >")
            stubButton("≫", label: "\(label) ≫")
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
