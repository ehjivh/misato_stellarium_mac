import SwiftUI

/// date-gui.tcl 同等の日時設定・天文時刻表示シート
struct DatePanelView: View {
    @ObservedObject var viewModel: AppViewModel
    let onClose: () -> Void

    @State private var duringInput: Bool = false
    @State private var inputDateText: String = "0000-00-00"
    @State private var inputTimeText: String = "00:00:00"

    @State private var currentLocalDate: String = "0000-00-00"
    @State private var currentLocalTime: String = "00:00:00"
    @State private var currentLocalSeconds: Int = 0
    @State private var currentPlanet: String = "-"
    @State private var currentLon: String = "0.0"
    @State private var currentLat: String = "0.0"
    @State private var currentAlt: String = "0m"
    @State private var utcDate: String = "0000-00-00"
    @State private var utcTime: String = "00:00:00"

    @State private var sunPlanetsInfo: SunPlanetsInfo = SunPlanetsInfo()
    @State private var moonInfo: MoonInfo = MoonInfo()

    @State private var pcDateText: String = "0000-00-00"
    @State private var pcTimeText: String = "00:00:00"
    @State private var userTimeEntries: [UserTimeEntry] = DateMediaCommands.defaultUserTimeList()
    @State private var logText: String = "-"

    @State private var hasSeenStatus: Bool = false
    @State private var needsInitialFetch: Bool = true
    @State private var delayedComputeCounter: Int = 0
    @State private var hostSunPlanetsCounter: Int = 0
    @State private var hostMoonCounter: Int = 0
    @State private var remoteSunPlanetsCounter: String = ""
    @State private var remoteMoonCounter: String = ""
    @State private var schedulerPendingUpdate: Bool = false

    private var large: Bool {
        viewModel.settings.useLargeGUI
    }

    private var isHost: Bool {
        viewModel.activeMode.isHostMode
    }

    private var titleText: String {
        let suffix = isHost ? "Host" : viewModel.settings.stellariumBaseURL
        return "Interstellar Console Native :: date time (\(suffix))"
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 6) {
            HStack {
                Text(titleText)
                    .font(ISCTheme.bodyFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                Spacer()
                Button(viewModel.tr("閉じる")) {
                    viewModel.clearSchedulerFlagFiles()
                    onClose()
                }
                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 10))
            }

            HStack(alignment: .top, spacing: 6) {
                // 左カラム
                VStack(alignment: .leading, spacing: 6) {
                    dateTimeInfoGroup
                    setDateTimeGroup
                    planetsGroup
                    if isHost {
                        schedulingGroup
                    }
                }
                .frame(minWidth: 500, alignment: .topLeading)

                // 右カラム
                VStack(alignment: .leading, spacing: 6) {
                    pcInfoGroup
                    userTimeListGroup
                }
                .frame(width: 210, alignment: .topLeading)
            }

            // 下部 Log 欄
            HStack(spacing: 4) {
                Text("Log")
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.labelForeground)
                TextField("", text: .constant(logText))
                    .disabled(true)
                    .iscEntryStyle(large: large)
            }
        }
        .padding(10)
        .frame(minWidth: 740, minHeight: 460)
        .background(ISCTheme.background)
        .preferredColorScheme(.dark)
        .task {
            setupOnOpen()
            await runPollLoop()
        }
        .onDisappear {
            viewModel.clearSchedulerFlagFiles()
        }
    }

    // MARK: - Date Time Info

    private var dateTimeInfoGroup: some View {
        ISCLabelFrame("Date Time Info", large: large) {
            VStack(alignment: .leading, spacing: 4) {
                HStack(spacing: 6) {
                    Text(viewModel.tr("スクリーン日時"))
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 104, alignment: .leading)

                    if duringInput {
                        TextField("YYYY-MM-DD", text: $inputDateText)
                            .iscEntryStyle(large: large)
                            .frame(width: 118)
                            .onSubmit { sendLocalDateTime() }
                        TextField("HH:MM:SS", text: $inputTimeText)
                            .iscEntryStyle(large: large)
                            .frame(width: 94)
                            .onSubmit { sendLocalDateTime() }
                    } else {
                        readonlyDateField(inputDateText, width: 118)
                        readonlyDateField(inputTimeText, width: 94)
                    }
                    Spacer()
                }

                HStack(spacing: 8) {
                    Text("場所 (\(currentPlanet))")
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 104, alignment: .leading)
                    Text(currentLon)
                    Text(currentLat)
                    Text(currentAlt)
                    Spacer()
                }
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)

                HStack(spacing: 6) {
                    Text(viewModel.tr("スクリーンUTC"))
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                        .frame(width: 104, alignment: .leading)
                    Text(utcDate)
                        .frame(width: 118)
                    Text(utcTime)
                        .frame(width: 94)
                    Spacer()
                }
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)

                infoPairRow(title: "太陽", label1: "出", value1: sunPlanetsInfo.sunRise, label2: "没", value2: sunPlanetsInfo.sunSet)
                infoPairRow(title: viewModel.tr("天文薄明"), label1: "始", value1: sunPlanetsInfo.astronomicalDawn, label2: "終", value2: sunPlanetsInfo.astronomicalDusk)
                infoPairRow(title: "月 (月齢 \(moonInfo.moonAge))", label1: "出", value1: moonInfo.moonRise, label2: "没", value2: moonInfo.moonSet)
            }
        }
    }

    private func readonlyDateField(_ text: String, width: CGFloat) -> some View {
        Text(text)
            .font(ISCTheme.codeFont(large: large))
            .foregroundColor(ISCTheme.disabledEntryForeground)
            .frame(width: width)
            .padding(.horizontal, 4)
            .padding(.vertical, 2)
            .background(ISCTheme.disabledEntryBackground)
            .overlay(
                Rectangle()
                    .stroke(ISCTheme.entryBorder, lineWidth: 1)
            )
            .contentShape(Rectangle())
            .onTapGesture {
                duringInput = true
            }
    }

    private func infoPairRow(title: String, label1: String, value1: String, label2: String, value2: String) -> some View {
        HStack(spacing: 6) {
            Text(title)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(width: 104, alignment: .leading)
            Text(label1)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
            Text(value1)
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
                .frame(width: 64)
            Text(label2)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
            Text(value2)
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
                .frame(width: 64)
            Spacer()
        }
    }

    // MARK: - Set Date Time

    private var setDateTimeGroup: some View {
        ISCLabelFrame("Set Date Time", large: large) {
            HStack(alignment: .center, spacing: 4) {
                VStack(alignment: .leading, spacing: 3) {
                    Toggle(viewModel.tr("即送信"), isOn: $viewModel.dateImmediateInput)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                    HStack(spacing: 3) {
                        Button("SEND") {
                            sendLocalDateTime()
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 6, verticalPadding: 3))
                        Button(viewModel.tr("取消")) {
                            cancelInput()
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 6, verticalPadding: 3))
                    }
                }

                digitColumn(
                    offsets: [
                        (1000, 0, 0, 0, "1000年"),
                        (100, 0, 0, 0, "100年"),
                        (10, 0, 0, 0, "10年"),
                        (1, 0, 0, 0, "1年")
                    ],
                    background: ISCTheme.dateAdjustButtonBackground
                )
                separatorLabel("-")
                digitColumn(
                    offsets: [
                        (0, 10, 0, 0, "10月"),
                        (0, 1, 0, 0, "1月")
                    ],
                    background: ISCTheme.dateAdjustButtonBackground
                )
                separatorLabel("-")
                digitColumn(
                    offsets: [
                        (0, 0, 10, 0, "10日"),
                        (0, 0, 1, 0, "1日")
                    ],
                    background: ISCTheme.dateAdjustButtonBackground
                )
                separatorLabel("T")
                digitColumn(
                    offsets: [
                        (0, 0, 0, 36_000, "10時間"),
                        (0, 0, 0, 3_600, "1時間")
                    ],
                    background: ISCTheme.timeAdjustButtonBackground
                )
                separatorLabel(":")
                digitColumn(
                    offsets: [
                        (0, 0, 0, 600, "10分"),
                        (0, 0, 0, 60, "1分")
                    ],
                    background: ISCTheme.timeAdjustButtonBackground
                )
                separatorLabel(":")
                digitColumn(
                    offsets: [
                        (0, 0, 0, 10, "10秒"),
                        (0, 0, 0, 1, "1秒")
                    ],
                    background: ISCTheme.timeAdjustButtonBackground
                )
            }
        }
    }

    private func separatorLabel(_ text: String) -> some View {
        Text(text)
            .font(ISCTheme.codeFont(large: large))
            .foregroundColor(ISCTheme.labelForeground)
    }

    private func digitColumn(
        offsets: [(Int, Int, Int, Int, String)],
        background: Color
    ) -> some View {
        VStack(spacing: 2) {
            HStack(spacing: 1) {
                ForEach(0..<offsets.count, id: \.self) { idx in
                    let o = offsets[idx]
                    Button("+") {
                        adjustDateTime(offYear: o.0, offMonth: o.1, offDay: o.2, offSec: o.3)
                    }
                    .help("+\(o.4)")
                    .buttonStyle(
                        ISCButtonStyle(
                            background: background,
                            foreground: ISCTheme.exitButtonForeground,
                            font: ISCTheme.codeFont(large: large),
                            horizontalPadding: 4,
                            verticalPadding: 2
                        )
                    )
                }
            }
            HStack(spacing: 1) {
                ForEach(0..<offsets.count, id: \.self) { idx in
                    let o = offsets[idx]
                    Button("-") {
                        adjustDateTime(offYear: -o.0, offMonth: -o.1, offDay: -o.2, offSec: -o.3)
                    }
                    .help("-\(o.4)")
                    .buttonStyle(
                        ISCButtonStyle(
                            background: background,
                            foreground: ISCTheme.exitButtonForeground,
                            font: ISCTheme.codeFont(large: large),
                            horizontalPadding: 4,
                            verticalPadding: 2
                        )
                    )
                }
            }
        }
    }

    // MARK: - Planets Rise/Transit/Set

    @ViewBuilder
    private var planetsGroup: some View {
        if !viewModel.datePlanetsDetailed {
            ISCLabelFrame("Planets Rise/Set", large: large) {
                HStack(spacing: 8) {
                    Button("詳") {
                        viewModel.datePlanetsDetailed = true
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 2))

                    compactPlanetItem(name: "金", rts: sunPlanetsInfo.venus)
                    compactPlanetItem(name: "木", rts: sunPlanetsInfo.jupiter)
                    compactPlanetItem(name: "土", rts: sunPlanetsInfo.saturn)
                    Spacer()
                }
            }
        } else {
            ISCLabelFrame("Planets Rise/Transit/Set", large: large) {
                HStack(alignment: .top, spacing: 14) {
                    VStack(alignment: .leading, spacing: 2) {
                        planetTableHeader
                        planetTableRow(name: "水星", rts: sunPlanetsInfo.mercury)
                        planetTableRow(name: "金星", rts: sunPlanetsInfo.venus)
                        planetTableRow(name: "火星", rts: sunPlanetsInfo.mars)
                        Button(viewModel.tr("コンパクト表示")) {
                            viewModel.datePlanetsDetailed = false
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 2, expandsWidth: true))
                        .padding(.top, 2)
                    }

                    VStack(alignment: .leading, spacing: 2) {
                        planetTableHeader
                        planetTableRow(name: "木星", rts: sunPlanetsInfo.jupiter)
                        planetTableRow(name: "土星", rts: sunPlanetsInfo.saturn)
                        planetTableRow(name: "天王星", rts: sunPlanetsInfo.uranus)
                        planetTableRow(name: "海王星", rts: sunPlanetsInfo.neptune)
                    }
                }
            }
        }
    }

    private func compactPlanetItem(name: String, rts: PlanetRiseTransitSet) -> some View {
        HStack(spacing: 4) {
            Text(name)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
            Text(rts.rise)
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
            Text(rts.set)
                .font(ISCTheme.codeFont(large: large))
                .foregroundColor(ISCTheme.textForeground)
        }
    }

    private var planetTableHeader: some View {
        HStack(spacing: 6) {
            Text("惑星").frame(width: 44, alignment: .leading)
            Text("出").frame(width: 46)
            Text("南中").frame(width: 46)
            Text("没").frame(width: 46)
        }
        .font(ISCTheme.smallFont(large: large))
        .foregroundColor(ISCTheme.labelForeground)
    }

    private func planetTableRow(name: String, rts: PlanetRiseTransitSet) -> some View {
        HStack(spacing: 6) {
            Text(name)
                .font(ISCTheme.smallFont(large: large))
                .foregroundColor(ISCTheme.labelForeground)
                .frame(width: 44, alignment: .leading)
            Text(rts.rise).frame(width: 46)
            Text(rts.transit).frame(width: 46)
            Text(rts.set).frame(width: 46)
        }
        .font(ISCTheme.codeFont(large: large))
        .foregroundColor(ISCTheme.textForeground)
    }

    // MARK: - Scheduling (Host のみ)

    private var schedulingGroup: some View {
        ISCLabelFrame("Scheduling / Automatic Parameter Adjustment", large: large) {
            VStack(alignment: .leading, spacing: 4) {
                HStack(spacing: 12) {
                    Toggle(viewModel.tr("薄明・月明・光害を制御"), isOn: $viewModel.dateFlagLightMoonPollution)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        .onChange(of: viewModel.dateFlagLightMoonPollution) { _, newValue in
                            if !newValue {
                                evaluateAndSyncSchedulerFlags(flagDo: schedulerPendingUpdate)
                            }
                        }

                    Toggle(viewModel.tr("朝薄明で太陽系ON"), isOn: $viewModel.dateFlagAstronomicalDawn)
                        .toggleStyle(ISCCheckboxToggleStyle(large: large))
                        .onChange(of: viewModel.dateFlagAstronomicalDawn) { _, newValue in
                            if !newValue {
                                evaluateAndSyncSchedulerFlags(flagDo: schedulerPendingUpdate)
                            }
                        }
                }

                Text(
                    viewModel.isSchedulerRunning
                        ? "※フラグファイル（flag_light_moon_pollution / flag_astronomical_dawn）を内蔵常駐スケジューラ（稼働中）で監視・実行します。"
                        : "※フラグファイル（flag_light_moon_pollution / flag_astronomical_dawn）を作成・削除します。内蔵常駐スケジューラは安全側既定 OFF です（設定タブまたは --enable-scheduler で有効化）。"
                )
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.textForeground)
            }
        }
    }

    // MARK: - PC Info

    private var pcInfoGroup: some View {
        ISCLabelFrame("PC Info", large: large) {
            VStack(alignment: .leading, spacing: 4) {
                Text(viewModel.tr("PC日付時刻"))
                    .font(ISCTheme.smallFont(large: large))
                    .foregroundColor(ISCTheme.pcInfoForeground)
                HStack(spacing: 6) {
                    Button("SET") {
                        setPCDate()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 2))
                    Text(pcDateText)
                        .font(ISCTheme.codeFont(large: large))
                        .foregroundColor(ISCTheme.pcInfoForeground)
                }
                HStack(spacing: 6) {
                    Button("SET") {
                        setPCTime()
                    }
                    .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 8, verticalPadding: 2))
                    Text(pcTimeText)
                        .font(ISCTheme.codeFont(large: large))
                        .foregroundColor(ISCTheme.pcInfoForeground)
                }
            }
        }
    }

    // MARK: - List of User's Time

    private var userTimeListGroup: some View {
        ISCLabelFrame("List of User's Time", large: large, expandsHeight: true) {
            VStack(alignment: .leading, spacing: 4) {
                HStack {
                    Text(viewModel.tr("ユーザ時刻送信"))
                        .font(ISCTheme.smallFont(large: large))
                        .foregroundColor(ISCTheme.labelForeground)
                    Spacer()
                    if isHost {
                        Button(viewModel.tr("編集")) {
                            let ok = viewModel.openEditableFile(DateMediaCommands.startTimeListFileName)
                            logText = ok
                                ? "\(DateMediaCommands.startTimeListFileName) を開きました"
                                : "\(DateMediaCommands.startTimeListFileName) を開けませんでした（ログを確認してください）"
                        }
                        .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 6, verticalPadding: 2))
                    }
                }

                Toggle(viewModel.tr("本日日付も送信"), isOn: $viewModel.dateSendTodayWithUserTime)
                    .toggleStyle(ISCCheckboxToggleStyle(large: large))

                let columns = Array(repeating: GridItem(.flexible(), spacing: 3), count: 3)
                let rem = userTimeEntries.count % 3
                let paddedCount = rem == 0 ? userTimeEntries.count : (userTimeEntries.count + 3 - rem)
                LazyVGrid(columns: columns, spacing: 3) {
                    ForEach(0..<paddedCount, id: \.self) { idx in
                        if idx < userTimeEntries.count {
                            let entry = userTimeEntries[idx]
                            Button(entry.label) {
                                onUserTimeClicked(entry)
                            }
                            .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 2, verticalPadding: 3, expandsWidth: true))
                        } else {
                            Button("--:--") {}
                                .disabled(true)
                                .buttonStyle(ISCButtonStyle(font: ISCTheme.smallFont(large: large), horizontalPadding: 2, verticalPadding: 3, expandsWidth: true))
                        }
                    }
                }
                Spacer(minLength: 0)
            }
        }
    }

    // MARK: - Actions & Polling

    private func setupOnOpen() {
        userTimeEntries = viewModel.loadUserTimeList()
        updatePCClockLabels()
        hasSeenStatus = false
        needsInitialFetch = true
        delayedComputeCounter = 0

        if isHost {
            viewModel.writeHostInfoCounter(fileName: DateMediaCommands.countSunPlanetsFileName, value: hostSunPlanetsCounter)
            viewModel.writeHostInfoCounter(fileName: DateMediaCommands.countMoonFileName, value: hostMoonCounter)
        }
    }

    private func runPollLoop() async {
        while !Task.isCancelled {
            await performPollTick()
            let sleepNs: UInt64 = viewModel.isStandbyMode ? 5_000_000_000 : 500_000_000
            try? await Task.sleep(nanoseconds: sleepNs)
        }
    }

    private func performPollTick() async {
        updatePCClockLabels()
        let result = await viewModel.pollMainStatusSilent()
        switch result {
        case .success(let status):
            handleStatusUpdate(status)
        case .failure(let error):
            if !(error is CancellationError) {
                logText = "main/status 取得失敗: \(error.localizedDescription)"
            }
        }
    }

    private func handleStatusUpdate(_ status: StellariumStatus) {
        var dateOrSiteChanged = false
        var hourChanged = false
        var timeChanged = false

        if let localRaw = status.time?.local {
            let parts = DateMediaCommands.parseIsoDateTime(localRaw)
            if parts.valid {
                if !hasSeenStatus || parts.time != currentLocalTime {
                    let prevHour = currentLocalSeconds / 3600
                    let newHour = parts.secondsOfDay / 3600
                    if hasSeenStatus && prevHour != newHour {
                        hourChanged = true
                    }
                    timeChanged = true
                    currentLocalTime = parts.time
                    currentLocalSeconds = parts.secondsOfDay
                }
                if !hasSeenStatus || parts.date != currentLocalDate {
                    currentLocalDate = parts.date
                    dateOrSiteChanged = true
                }
            }
        }

        if let loc = status.location {
            let newAlt = String(format: "%.0fm", loc.altitude ?? 0.0)
            let newLon = String(format: "%+.4f", loc.longitude ?? 0.0)
            let newLat = String(format: "%+.4f", loc.latitude ?? 0.0)
            let newPlanet = (loc.planet?.isEmpty == false) ? (loc.planet ?? "-") : "-"
            if newAlt != currentAlt || newLon != currentLon || newLat != currentLat || newPlanet != currentPlanet {
                currentAlt = newAlt
                currentLon = newLon
                currentLat = newLat
                currentPlanet = newPlanet
                dateOrSiteChanged = true
            }
        }

        if let utcRaw = status.time?.utc {
            let utcParts = DateMediaCommands.parseIsoDateTime(utcRaw)
            if utcParts.valid {
                utcDate = utcParts.date
                utcTime = utcParts.time
            }
        }

        if !duringInput {
            inputDateText = currentLocalDate
            inputTimeText = currentLocalTime
        }

        hasSeenStatus = true

        if hourChanged {
            if delayedComputeCounter > 0 && delayedComputeCounter < 100 {
                delayedComputeCounter = 3
            } else {
                delayedComputeCounter = 103
            }
        }
        if dateOrSiteChanged || needsInitialFetch {
            delayedComputeCounter = 3
        }

        if isHost {
            if delayedComputeCounter == 2 {
                // date-gui.tcl 準拠: 太陽・月・惑星情報更新に続けてグリッド更新 4 本を実行（正本側で自己ガード付き）
                viewModel.enqueueCommands([
                    .script("getSunPlanetsTime.ssc"),
                    .script("getMoonTime.ssc"),
                    .script("updateEclipticDateLabels.ssc"),
                    .script("updateSunDiurnalMotion.ssc"),
                    .script("updateEarthOrbit.ssc"),
                    .script("updateEarthOrbitLabels.ssc")
                ])
            } else if delayedComputeCounter == 102 {
                viewModel.runScript("getMoonTime.ssc")
            } else if delayedComputeCounter == 1 {
                Task {
                    await fetchSunPlanets()
                    await fetchMoon()
                }
                hostSunPlanetsCounter += 1
                viewModel.writeHostInfoCounter(fileName: DateMediaCommands.countSunPlanetsFileName, value: hostSunPlanetsCounter)
            } else if delayedComputeCounter == 101 {
                Task {
                    await fetchMoon()
                }
                hostMoonCounter += 1
                viewModel.writeHostInfoCounter(fileName: DateMediaCommands.countMoonFileName, value: hostMoonCounter)
            }

            let flagDo = !viewModel.isStandbyMode && (timeChanged || dateOrSiteChanged || needsInitialFetch)
            schedulerPendingUpdate = flagDo
            evaluateAndSyncSchedulerFlags(flagDo: flagDo)
        } else {
            if needsInitialFetch {
                Task {
                    await fetchSunPlanets()
                    await fetchMoon()
                }
            }
            Task {
                await pollRemoteCounters()
            }
        }

        needsInitialFetch = false
        if delayedComputeCounter > 0 {
            delayedComputeCounter -= 1
            if delayedComputeCounter == 100 {
                delayedComputeCounter = 0
            }
        }
    }

    private func fetchSunPlanets() async {
        do {
            let text = try await viewModel.fetchInfoServerText(fileName: DateMediaCommands.sunPlanetsFileName)
            let parsed = DateMediaCommands.parseSunPlanetsInfoCSV(text)
            if parsed.hasValidData {
                sunPlanetsInfo = parsed
                if isHost {
                    evaluateAndSyncSchedulerFlags(flagDo: schedulerPendingUpdate)
                }
            } else {
                logText = "\(DateMediaCommands.sunPlanetsFileName) に有効なデータがありません（表示を維持）"
            }
        } catch {
            logText = "GET \(DateMediaCommands.sunPlanetsFileName) 失敗: \(error.localizedDescription)"
        }
    }

    private func fetchMoon() async {
        do {
            let text = try await viewModel.fetchInfoServerText(fileName: DateMediaCommands.moonFileName)
            let parsed = DateMediaCommands.parseMoonInfoCSV(text)
            if parsed.hasValidTimes {
                moonInfo.hasValidTimes = true
                moonInfo.moonRise = parsed.moonRise
                moonInfo.moonSet = parsed.moonSet
                moonInfo.moonTransit = parsed.moonTransit
            }
            if parsed.hasValidAge {
                moonInfo.hasValidAge = true
                moonInfo.moonAge = parsed.moonAge
            }
        } catch {
            logText = "GET \(DateMediaCommands.moonFileName) 失敗: \(error.localizedDescription)"
        }
    }

    private func pollRemoteCounters() async {
        if let text = try? await viewModel.fetchInfoServerText(fileName: DateMediaCommands.countSunPlanetsFileName) {
            let cnt = text.trimmingCharacters(in: .whitespacesAndNewlines)
            if !cnt.isEmpty && cnt != remoteSunPlanetsCounter {
                remoteSunPlanetsCounter = cnt
                await fetchSunPlanets()
            }
        }
        if let text = try? await viewModel.fetchInfoServerText(fileName: DateMediaCommands.countMoonFileName) {
            let cnt = text.trimmingCharacters(in: .whitespacesAndNewlines)
            if !cnt.isEmpty && cnt != remoteMoonCounter {
                remoteMoonCounter = cnt
                await fetchMoon()
            }
        }
    }

    private func evaluateAndSyncSchedulerFlags(flagDo: Bool) {
        guard isHost else { return }
        let decision = DateMediaCommands.evaluateSchedulerFlags(
            flagDo: flagDo,
            checkLightMoon: viewModel.dateFlagLightMoonPollution,
            checkAstroDawn: viewModel.dateFlagAstronomicalDawn,
            currentSeconds: currentLocalSeconds,
            sunRiseSeconds: sunPlanetsInfo.sunRiseSeconds,
            sunSetSeconds: sunPlanetsInfo.sunSetSeconds,
            astronomicalDawnSeconds: sunPlanetsInfo.astronomicalDawnSeconds
        )
        viewModel.syncSchedulerFlagFiles(
            enableLightMoon: decision.lightMoonPollution,
            enableAstroDawn: decision.astronomicalDawn
        )
    }

    private func adjustDateTime(offYear: Int, offMonth: Int, offDay: Int, offSec: Int) {
        duringInput = true
        let result = DateMediaCommands.adjustLocalDateTime(
            currentDate: inputDateText,
            currentTime: inputTimeText,
            offYear: offYear,
            offMonth: offMonth,
            offDay: offDay,
            offSec: offSec
        )
        guard result.valid else {
            logText = "日時の解析に失敗したため調整をスキップしました"
            return
        }
        inputDateText = result.date
        inputTimeText = result.time
        if viewModel.dateImmediateInput {
            sendLocalDateTime()
        }
    }

    private func sendLocalDateTime() {
        guard duringInput else { return }
        let d = DateMediaCommands.sanitizeDateInput(inputDateText)
        let t = DateMediaCommands.sanitizeTimeInput(inputTimeText)
        inputDateText = d
        inputTimeText = t
        logText = viewModel.sendLocalDateTime(date: d, time: t)
        duringInput = false
    }

    private func cancelInput() {
        duringInput = false
        inputDateText = currentLocalDate
        inputTimeText = currentLocalTime
    }

    private func setPCDate() {
        duringInput = true
        inputDateText = formatDate(Date(), pattern: "yyyy-MM-dd")
        if viewModel.dateImmediateInput {
            sendLocalDateTime()
        }
    }

    private func setPCTime() {
        duringInput = true
        inputTimeText = formatDate(Date(), pattern: "HH:mm:ss")
        if viewModel.dateImmediateInput {
            sendLocalDateTime()
        }
    }

    private func onUserTimeClicked(_ entry: UserTimeEntry) {
        duringInput = true
        let now = Date()
        if viewModel.dateSendTodayWithUserTime {
            inputDateText = formatDate(now, pattern: "yyyy-MM-dd")
        }
        if entry.isNow {
            inputTimeText = formatDate(now, pattern: "HH:mm:ss")
        } else {
            inputTimeText = "\(entry.timeValue):00"
        }
        // set_start_time 準拠: 即送信チェックに関わらず送信
        sendLocalDateTime()
    }

    private func updatePCClockLabels() {
        let now = Date()
        pcDateText = formatDate(now, pattern: "yyyy-MM-dd")
        pcTimeText = formatDate(now, pattern: "HH:mm:ss")
    }

    private func formatDate(_ date: Date, pattern: String) -> String {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = pattern
        return formatter.string(from: date)
    }
}
