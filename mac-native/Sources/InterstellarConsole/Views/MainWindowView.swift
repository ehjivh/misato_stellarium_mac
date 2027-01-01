import SwiftUI

/// misato-gui.tcl のメインウィンドウ構成（上部バー・中央パネル列・下部バー）を再現するルート View
struct MainWindowView: View {
    @ObservedObject var viewModel: AppViewModel

    private let appLanguages: [String] = [
        "ja_JP", "KANA", "en_US", "fr_FR", "es_ES",
        "it_IT", "pt_PT", "de_DE", "ru_RU", "zh_TW"
    ]

    private var large: Bool {
        viewModel.settings.useLargeGUI
    }

    private enum ActiveSheet: Identifiable {
        case date
        case media
        case standby
        case remoteHost

        var id: String {
            switch self {
            case .date: return "date"
            case .media: return "media"
            case .standby: return "standby"
            case .remoteHost: return "remoteHost"
            }
        }
    }

    private var activeSheet: Binding<ActiveSheet?> {
        Binding(
            get: {
                if viewModel.showRemoteHostSheet { return .remoteHost }
                if viewModel.showStandbySheet { return .standby }
                if viewModel.showDateSheet { return .date }
                if viewModel.showMediaSheet { return .media }
                return nil
            },
            set: { newValue in
                if newValue == nil {
                    viewModel.showDateSheet = false
                    viewModel.showMediaSheet = false
                    viewModel.showStandbySheet = false
                    viewModel.showRemoteHostSheet = false
                }
            }
        )
    }

    var body: some View {
        VStack(spacing: 4) {
            // 上部バー（.fr_guitab 相当）
            topBar

            // コンパクト状態バー（起動モード・8090疎通・8091サーバ状態）
            statusBar

            // 中央マルチカラム領域（.pw 相当）
            ScrollView([.horizontal, .vertical]) {
                HStack(alignment: .top, spacing: 6) {
                    centerPanels
                }
                .padding(.horizontal, 2)
                .padding(.vertical, 2)
                .frame(minWidth: 1180, alignment: .leading)
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)

            // 下部バー（.lf_codefield / .lf_options 相当）
            bottomBar
        }
        .padding(6)
        .background(ISCTheme.background)
        .frame(minWidth: 960, minHeight: 620)
        .background(WindowCloseInterceptor {
            viewModel.handleUrgentClosePrompt()
        })
        // 同一 View への .sheet 重ね掛けは片方が表示されないことがあるため、単一の sheet(item:) に集約する
        .sheet(item: activeSheet) { sheet in
            switch sheet {
            case .date:
                DatePanelView(viewModel: viewModel) {
                    viewModel.showDateSheet = false
                }
            case .media:
                MediaPanelView(viewModel: viewModel) {
                    viewModel.showMediaSheet = false
                }
            case .standby:
                StandbyExitMenuSheet(viewModel: viewModel) {
                    viewModel.showStandbySheet = false
                }
            case .remoteHost:
                RemoteHostSelectionSheet(viewModel: viewModel)
            }
        }
    }

    // MARK: - 上部バー

    private var topBar: some View {
        HStack(alignment: .center, spacing: 6) {
            // .lf_gui
            ISCLabelFrame("GUI", large: large) {
                HStack(spacing: 4) {
                    if viewModel.activeMode.isHostMode {
                        Button(viewModel.tr("終")) {
                            viewModel.openStandbyExitMenu()
                        }
                        .buttonStyle(
                            ISCButtonStyle(
                                background: ISCTheme.exitButtonBackground,
                                foreground: ISCTheme.exitButtonForeground,
                                font: ISCTheme.bodyFont(large: large),
                                horizontalPadding: 8,
                                verticalPadding: 4
                            )
                        )
                    }

                    Button(viewModel.tr("日時")) {
                        viewModel.showDateSheet = true
                    }
                    .buttonStyle(
                        ISCButtonStyle(
                            font: ISCTheme.smallFont(large: large),
                            horizontalPadding: 8,
                            verticalPadding: 4
                        )
                    )

                    Button("Media") {
                        viewModel.showMediaSheet = true
                    }
                    .buttonStyle(
                        ISCButtonStyle(
                            font: ISCTheme.smallFont(large: large),
                            horizontalPadding: 8,
                            verticalPadding: 4
                        )
                    )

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
                            verticalPadding: 4
                        )
                    )
                }
            }
            .fixedSize(horizontal: true, vertical: false)

            // .lf_selection（ボタン列タブ）
            ISCLabelFrame("Selection", large: large) {
                HStack(spacing: 3) {
                    ForEach(SelectionTab.allCases) { tab in
                        let isSelected = (viewModel.selectedTab == tab)
                        Button(viewModel.tr(tab.title)) {
                            viewModel.selectedTab = tab
                        }
                        .buttonStyle(
                            ISCButtonStyle(
                                background: isSelected ? ISCTheme.selectedTabBackground : ISCTheme.buttonBackground,
                                foreground: isSelected ? ISCTheme.selectedTabForeground : ISCTheme.buttonForeground,
                                border: isSelected ? ISCTheme.selectedTabBackground : ISCTheme.buttonBorder,
                                font: ISCTheme.bodyFont(large: large),
                                horizontalPadding: 8,
                                verticalPadding: 4,
                                expandsWidth: tab.expandsHorizontally
                            )
                        )
                    }
                }
            }
            .frame(maxWidth: .infinity)
        }
    }

    // MARK: - 状態バー

    private var statusBar: some View {
        HStack(spacing: 12) {
            HStack(spacing: 6) {
                Text(viewModel.tr("モード:"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)

                Picker(
                    viewModel.tr("起動モード"),
                    selection: Binding(
                        get: { viewModel.activeMode },
                        set: { viewModel.switchMode(to: $0) }
                    )
                ) {
                    ForEach(LaunchMode.allCases) { mode in
                        Text(mode.displayName).tag(mode)
                    }
                }
                .labelsHidden()
                .pickerStyle(.menu)
                .frame(width: 140)
            }

            HStack(spacing: 4) {
                Circle()
                    .fill(stellariumStatusColor)
                    .frame(width: 8, height: 8)
                Text("Stellarium (8090): \(stellariumStatusText)")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(stellariumStatusColor)
            }

            HStack(spacing: 4) {
                Circle()
                    .fill(infoServerStatusColor)
                    .frame(width: 8, height: 8)
                Text("ISC Info Server: \(viewModel.infoServerState.summaryText)")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(infoServerStatusColor)
            }

            Spacer()

            if viewModel.isBusy {
                Text("通信中...")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.statusWarn)
            }
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 3)
        .background(Color(hex: 0x161616))
        .overlay(
            Rectangle()
                .stroke(ISCTheme.panelBorder, lineWidth: 1)
                .allowsHitTesting(false)
        )
    }

    private var stellariumStatusText: String {
        switch viewModel.stellariumReachable {
        case .none: return "未確認"
        case .some(true): return "接続OK"
        case .some(false): return "エラー"
        }
    }

    private var stellariumStatusColor: Color {
        switch viewModel.stellariumReachable {
        case .none: return ISCTheme.statusWarn
        case .some(true): return ISCTheme.statusOK
        case .some(false): return ISCTheme.statusError
        }
    }

    private var infoServerStatusColor: Color {
        switch viewModel.infoServerState {
        case .running: return ISCTheme.statusOK
        case .starting: return ISCTheme.statusWarn
        case .stopped: return ISCTheme.labelForeground
        case .failed: return ISCTheme.statusError
        }
    }

    // MARK: - 中央パネル構成（misato-gui.tcl の select_* に対応）

    @ViewBuilder
    private var centerPanels: some View {
        switch viewModel.selectedTab {
        case .general:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ConstellationPanelView(viewModel: viewModel)
                .frame(width: 260)
            SolarSystemPanelView(viewModel: viewModel)
                .frame(width: 300)
            GridLinesPanelView(viewModel: viewModel)
                .frame(width: 260)

        case .spring:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ConstellationPanelView(viewModel: viewModel)
                .frame(width: 260)
            SeasonalConstellationPanelView(viewModel: viewModel, season: .spring)
                .frame(width: 280)
            SeasonalAsterismStarPanelView(viewModel: viewModel, season: .spring)
                .frame(width: 290)

        case .summer:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ConstellationPanelView(viewModel: viewModel)
                .frame(width: 260)
            SeasonalConstellationPanelView(viewModel: viewModel, season: .summer)
                .frame(width: 280)
            SeasonalAsterismStarPanelView(viewModel: viewModel, season: .summer)
                .frame(width: 290)

        case .autumn:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ConstellationPanelView(viewModel: viewModel)
                .frame(width: 260)
            SeasonalConstellationPanelView(viewModel: viewModel, season: .autumn)
                .frame(width: 280)
            SeasonalAsterismStarPanelView(viewModel: viewModel, season: .autumn)
                .frame(width: 290)

        case .winter:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ConstellationPanelView(viewModel: viewModel)
                .frame(width: 260)
            SeasonalConstellationPanelView(viewModel: viewModel, season: .winter)
                .frame(width: 280)
            SeasonalAsterismStarPanelView(viewModel: viewModel, season: .winter)
                .frame(width: 290)

        case .objects:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 300)
            ObjectsControlPanelView(viewModel: viewModel)
                .frame(width: 290)
            ObjectsListPanelView(viewModel: viewModel, slot: .objects1)
                .frame(width: 270)
            ObjectsListPanelView(viewModel: viewModel, slot: .objects2)
                .frame(width: 270)

        case .info:
            ObjectsControlPanelView(viewModel: viewModel)
                .frame(width: 300)
            ObjectInfoPanelView(viewModel: viewModel)
                .frame(minWidth: 680, maxWidth: .infinity)

        case .config:
            GeneralPanelView(viewModel: viewModel)
                .frame(width: 290)
            SolarSystemPanelView(viewModel: viewModel)
                .frame(width: 280)
            GridLinesPanelView(viewModel: viewModel)
                .frame(width: 240)
            ConfigurationPanelView(viewModel: viewModel)
                .frame(minWidth: 380, maxWidth: .infinity)
        }
    }

    // MARK: - 下部バー

    private var bottomBar: some View {
        HStack(alignment: .center, spacing: 6) {
            // .lf_codefield
            ISCLabelFrame("Log / Send or Exec an SSC", large: large) {
                HStack(spacing: 4) {
                    Button("Clr") {
                        viewModel.clearCodeField()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.codeFont(large: large)))

                    Button("Date") {
                        viewModel.fillCurrentDateToCodeField()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.codeFont(large: large)))

                    Button("Doc") {
                        viewModel.cycleDocumentURL()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.codeFont(large: large)))

                    TextField("例: getCurrentSettings_0.ssc または core.setTimeRate(0)", text: $viewModel.codeFieldText)
                        .iscEntryStyle(large: large)
                        .onSubmit {
                            viewModel.executeCodeField()
                        }

                    Button("EXEC") {
                        viewModel.executeCodeField()
                    }
                    .disabled(viewModel.isBusy)
                    .buttonStyle(
                        ISCButtonStyle(
                            background: ISCTheme.buttonBackground,
                            foreground: ISCTheme.selectedTabBackground,
                            font: ISCTheme.codeFont(large: large),
                            horizontalPadding: 10
                        )
                    )
                }
            }
            .frame(maxWidth: .infinity)

            // .lf_options
            ISCLabelFrame("Options", large: large) {
                HStack(spacing: 8) {
                    HStack(spacing: 4) {
                        Text("Lang")
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)

                        Picker("Lang", selection: $viewModel.settings.appLanguage) {
                            ForEach(appLanguages, id: \.self) { lang in
                                Text(lang).tag(lang)
                            }
                        }
                        .labelsHidden()
                        .pickerStyle(.menu)
                        .frame(width: 82)
                        .onChange(of: viewModel.settings.appLanguage) { _, newValue in
                            viewModel.applyAppLanguage(newValue)
                        }
                    }

                    HStack(spacing: 4) {
                        Text(viewModel.tr("UI言語"))
                            .font(ISCTheme.smallFont(large: large))
                            .foregroundColor(ISCTheme.labelForeground)

                        Picker(viewModel.tr("UI言語"), selection: $viewModel.settings.uiLanguage) {
                            Text("ja").tag("ja")
                            Text("en").tag("en")
                        }
                        .labelsHidden()
                        .pickerStyle(.menu)
                        .frame(width: 58)
                        .onChange(of: viewModel.settings.uiLanguage) { _, newValue in
                            viewModel.appendLog("UI 表示言語を \(newValue) に切り替えました（辞書未登録ラベルは日本語のまま維持）。")
                        }
                    }

                    Toggle(viewModel.tr("外部Editor"), isOn: $viewModel.settings.useExternalEditor)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                }
            }
            .fixedSize(horizontal: true, vertical: false)
        }
    }
}
