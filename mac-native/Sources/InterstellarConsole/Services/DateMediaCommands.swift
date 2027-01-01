import Foundation

/// ISO 8601 日時文字列（例: "2026-12-20T20:00:00+09:00"）から抽出した日付・時刻
struct IsoDateTimeParts: Equatable, Sendable {
    var valid: Bool = false
    var date: String = ""
    var time: String = ""
    var secondsOfDay: Int = 0
}

/// 日時 +/- 調整の結果
struct DateTimeAdjustResult: Equatable, Sendable {
    var valid: Bool = false
    var date: String = ""
    var time: String = ""
}

/// 惑星の出・南中・没時刻（"HH:MM" または "--:--"）
struct PlanetRiseTransitSet: Equatable, Sendable {
    var rise: String = "--:--"
    var transit: String = "--:--"
    var set: String = "--:--"
}

/// _tmp_SunPlanetsTime.isc.txt のパース結果
struct SunPlanetsInfo: Equatable, Sendable {
    var hasValidData: Bool = false
    var sunRise: String = "--:--"
    var sunSet: String = "--:--"
    var astronomicalDawn: String = "--:--"
    var astronomicalDusk: String = "--:--"
    var sunRiseSeconds: Int = -1
    var sunSetSeconds: Int = -1
    var astronomicalDawnSeconds: Int = -1

    var mercury: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var venus: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var mars: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var jupiter: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var saturn: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var uranus: PlanetRiseTransitSet = PlanetRiseTransitSet()
    var neptune: PlanetRiseTransitSet = PlanetRiseTransitSet()
}

/// _tmp_MoonTime.isc.txt のパース結果
struct MoonInfo: Equatable, Sendable {
    var hasValidTimes: Bool = false
    var moonRise: String = "--:--"
    var moonSet: String = "--:--"
    var moonTransit: String = "--:--"
    var hasValidAge: Bool = false
    var moonAge: String = "-"
}

/// スケジューラフラグ判定結果
struct SchedulerFlagDecision: Equatable, Sendable {
    var lightMoonPollution: Bool = false
    var astronomicalDawn: Bool = false
}

/// list_start-time.txt の 1 要素
struct UserTimeEntry: Identifiable, Equatable, Sendable {
    let id: Int
    let isNow: Bool
    let label: String      // "NOW" または "HH:MM"
    let timeValue: String  // "-"（NOW）または "HH:MM"
}

/// list_sky-image.txt の 1 要素
struct SkyImageEntry: Identifiable, Equatable, Sendable {
    let id: String
    let rawFilename: String
    let resolvedPath: String
    let frame: String
    let lon: String
    let lat: String
    let angSize: String
    let rotation: String   // 既定 "0"
    let minRes: String     // 既定 "2.5"
    let maxBright: String  // 既定 "-14"
}

/// date-gui.tcl / media-gui.tcl 準拠の純粋ロジック群
enum DateMediaCommands {
    static let sunPlanetsFileName = "_tmp_SunPlanetsTime.isc.txt"
    static let moonFileName = "_tmp_MoonTime.isc.txt"
    static let countSunPlanetsFileName = "_tmp_count_sunplanets_info.isc.txt"
    static let countMoonFileName = "_tmp_count_moon_info.isc.txt"
    static let flagLightMoonFileName = "flag_light_moon_pollution"
    static let flagAstroDawnFileName = "flag_astronomical_dawn"
    static let startTimeListFileName = "list_start-time.txt"
    static let skyImageListFileName = "list_sky-image.txt"

    /// ISO 日時文字列からローカル/UTC 日付・時刻と 0:00 からの秒数を抽出する
    static func parseIsoDateTime(_ iso: String) -> IsoDateTimeParts {
        let trimmed = iso.trimmingCharacters(in: .whitespacesAndNewlines)
        guard let regex = try? NSRegularExpression(pattern: #"^(-?\d+-\d{2}-\d{2})T(\d{2}):(\d{2}):(\d{2})"#),
              let match = regex.firstMatch(in: trimmed, range: NSRange(trimmed.startIndex..<trimmed.endIndex, in: trimmed)),
              let dateRange = Range(match.range(at: 1), in: trimmed),
              let hRange = Range(match.range(at: 2), in: trimmed),
              let mRange = Range(match.range(at: 3), in: trimmed),
              let sRange = Range(match.range(at: 4), in: trimmed),
              let hh = Int(trimmed[hRange]),
              let mm = Int(trimmed[mRange]),
              let ss = Int(trimmed[sRange]) else {
            return IsoDateTimeParts()
        }
        return IsoDateTimeParts(
            valid: true,
            date: String(trimmed[dateRange]),
            time: String(format: "%02d:%02d:%02d", hh, mm, ss),
            secondsOfDay: hh * 3600 + mm * 60 + ss
        )
    }

    /// "H:M" / "HH:MM:SS" 形式から "HH:MM" と秒数を抽出する
    static func parseHourMinute(_ raw: String) -> (valid: Bool, formatted: String, seconds: Int) {
        let trimmed = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard let regex = try? NSRegularExpression(pattern: #"([0-9]+):([0-9]+)"#),
              let match = regex.firstMatch(in: trimmed, range: NSRange(trimmed.startIndex..<trimmed.endIndex, in: trimmed)),
              let hRange = Range(match.range(at: 1), in: trimmed),
              let mRange = Range(match.range(at: 2), in: trimmed) else {
            return (false, "--:--", -1)
        }
        let hh = parseDecimalNoOctal(String(trimmed[hRange]))
        let mm = parseDecimalNoOctal(String(trimmed[mRange]))
        return (true, String(format: "%02d:%02d", hh, mm), hh * 3600 + mm * 60)
    }

    /// 日付入力のサニタイズ（'/'→'-'、数字と'-'以外を除去）
    static func sanitizeDateInput(_ raw: String) -> String {
        let replaced = raw.replacingOccurrences(of: "/", with: "-")
        return replaced.filter { $0.isASCII && ($0.isNumber || $0 == "-") }
    }

    /// 時刻入力のサニタイズ（'-'→':'、数字と':'以外を除去）
    static func sanitizeTimeInput(_ raw: String) -> String {
        let replaced = raw.replacingOccurrences(of: "-", with: ":")
        return replaced.filter { $0.isASCII && ($0.isNumber || $0 == ":") }
    }

    /// core.setDate("YYYY-MM-DDTHH:MM:SS","local") の命令を生成する
    static func buildSetLocalDateTimeCommand(rawDate: String, rawTime: String) -> StellariumCommand {
        let d = sanitizeDateInput(rawDate)
        let t = sanitizeTimeInput(rawTime)
        return StellariumCommands.setDateCommand("\(d)T\(t)")
    }

    /// date-gui.tcl の set_ldatetime_by_ymds 相当の日時 +/- 調整・正規化
    /// タイムゾーンや DST の影響を受けないよう UTC のグレゴリオ暦で計算する
    static func adjustLocalDateTime(
        currentDate: String,
        currentTime: String,
        offYear: Int,
        offMonth: Int,
        offDay: Int,
        offSec: Int
    ) -> DateTimeAdjustResult {
        var dateIn = currentDate.trimmingCharacters(in: .whitespacesAndNewlines)
        while let first = dateIn.first, !(first.isASCII && (first.isNumber || first == "-")) {
            dateIn.removeFirst()
        }
        var timeIn = currentTime.trimmingCharacters(in: .whitespacesAndNewlines)
        while let first = timeIn.first, !(first.isASCII && first.isNumber) {
            timeIn.removeFirst()
        }

        if dateIn.isEmpty || dateIn.hasPrefix("-") || dateIn.hasPrefix("0000") {
            dateIn = "0001-01-01"
        }

        let dParts = dateIn.split(separator: "-", omittingEmptySubsequences: false)
        let tParts = timeIn.split(separator: ":", omittingEmptySubsequences: false)
        guard dParts.count >= 3, tParts.count >= 3 else {
            return DateTimeAdjustResult()
        }

        var year = parseDecimalNoOctal(String(dParts[0]))
        var month = parseDecimalNoOctal(String(dParts[1]))
        var day = parseDecimalNoOctal(String(dParts[2]))
        var hour = parseDecimalNoOctal(String(tParts[0]))
        var minute = parseDecimalNoOctal(String(tParts[1]))
        var second = parseDecimalNoOctal(String(tParts[2]))

        if year < 1 {
            year = 1
            month = 1
            day = 1
        } else if year > 9999 {
            year = 9999
        }
        month = min(max(month, 1), 12)
        day = min(max(day, 1), daysInMonth(year: year, month: month))

        var adjustedOffDay = offDay
        if offSec != 0 {
            var totalSec = Int64(hour) * 3600 + Int64(minute) * 60 + Int64(second) + Int64(offSec)
            var diffDay: Int64 = 0
            while totalSec < 0 {
                totalSec += 86_400
                diffDay -= 1
            }
            if totalSec >= 86_400 {
                diffDay += totalSec / 86_400
                totalSec %= 86_400
            }
            hour = Int(totalSec / 3600)
            minute = Int((totalSec % 3600) / 60)
            second = Int(totalSec % 60)
            adjustedOffDay += Int(diffDay)
        }

        var calendar = Calendar(identifier: .gregorian)
        calendar.timeZone = TimeZone(secondsFromGMT: 0)!

        var comps = DateComponents()
        comps.year = year
        comps.month = month
        comps.day = day
        comps.hour = 12
        guard var date = calendar.date(from: comps) else {
            return DateTimeAdjustResult()
        }

        if adjustedOffDay != 0, let next = calendar.date(byAdding: .day, value: adjustedOffDay, to: date) {
            date = next
        }
        if offMonth != 0, let next = calendar.date(byAdding: .month, value: offMonth, to: date) {
            date = next
        }

        let afterDM = calendar.dateComponents([.era, .year, .month, .day], from: date)
        var finalYear = (afterDM.era == 0) ? 1 : (afterDM.year ?? 1)
        var finalMonth = afterDM.month ?? 1
        var finalDay = afterDM.day ?? 1
        if afterDM.era == 0 {
            finalMonth = 1
            finalDay = 1
        }
        if offYear != 0 {
            finalYear = min(max(finalYear + offYear, 1), 9999)
        } else {
            finalYear = min(max(finalYear, 1), 9999)
        }
        finalDay = min(finalDay, daysInMonth(year: finalYear, month: finalMonth))

        return DateTimeAdjustResult(
            valid: true,
            date: String(format: "%04d-%02d-%02d", finalYear, finalMonth, finalDay),
            time: String(format: "%02d:%02d:%02d", hour, minute, second)
        )
    }

    /// _tmp_SunPlanetsTime.isc.txt をパースする（有効キー0件時は hasValidData=false）
    static func parseSunPlanetsInfoCSV(_ content: String) -> SunPlanetsInfo {
        let map = StellariumCommands.parseKeyValueCSV(content)
        guard !map.isEmpty else { return SunPlanetsInfo() }

        let validCount = map.values.reduce(0) { count, rawValue in
            let v = rawValue.trimmingCharacters(in: .whitespacesAndNewlines)
            return (!v.isEmpty && v != "-") ? count + 1 : count
        }
        guard validCount > 0 else { return SunPlanetsInfo() }

        var info = SunPlanetsInfo()
        info.hasValidData = true

        let sr = parseHourMinute(map["SunRise"] ?? "")
        info.sunRise = sr.formatted
        info.sunRiseSeconds = sr.seconds

        let ss = parseHourMinute(map["SunSet"] ?? "")
        info.sunSet = ss.formatted
        info.sunSetSeconds = ss.seconds

        let dawn = parseHourMinute(map["AstronomicalDawn"] ?? "")
        info.astronomicalDawn = dawn.formatted
        info.astronomicalDawnSeconds = dawn.seconds

        let dusk = parseHourMinute(map["AstronomicalDusk"] ?? "")
        info.astronomicalDusk = dusk.formatted

        info.mercury = parsePlanetTriple(map, prefix: "Mercury")
        info.venus = parsePlanetTriple(map, prefix: "Venus")
        info.mars = parsePlanetTriple(map, prefix: "Mars")
        info.jupiter = parsePlanetTriple(map, prefix: "Jupiter")
        info.saturn = parsePlanetTriple(map, prefix: "Saturn")
        info.uranus = parsePlanetTriple(map, prefix: "Uranus")
        info.neptune = parsePlanetTriple(map, prefix: "Neptune")
        return info
    }

    /// _tmp_MoonTime.isc.txt をパースする（出/没/南中すべて無効時は hasValidTimes=false）
    static func parseMoonInfoCSV(_ content: String) -> MoonInfo {
        let map = StellariumCommands.parseKeyValueCSV(content)
        guard !map.isEmpty else { return MoonInfo() }

        var info = MoonInfo()
        let rise = parseHourMinute(map["MoonRise"] ?? "")
        let set = parseHourMinute(map["MoonSet"] ?? "")
        let transit = parseHourMinute(map["MoonTransit"] ?? "")

        if rise.valid || set.valid || transit.valid {
            info.hasValidTimes = true
            info.moonRise = rise.formatted
            info.moonSet = set.formatted
            info.moonTransit = transit.formatted
        }

        let rawAge = (map["MoonAge"] ?? "").trimmingCharacters(in: .whitespacesAndNewlines)
        if !rawAge.isEmpty {
            let isNumeric = rawAge.allSatisfy { $0.isASCII && ($0.isNumber || $0 == ".") }
            if isNumeric, let ageVal = Double(rawAge) {
                info.hasValidAge = true
                info.moonAge = String(format: "%.1f", ageVal)
            } else {
                info.hasValidAge = true
                info.moonAge = "-"
            }
        }
        return info
    }

    /// date-gui.tcl の update_flags_for_scheduler 相当の判定
    static func evaluateSchedulerFlags(
        flagDo: Bool,
        checkLightMoon: Bool,
        checkAstroDawn: Bool,
        currentSeconds: Int,
        sunRiseSeconds: Int,
        sunSetSeconds: Int,
        astronomicalDawnSeconds: Int
    ) -> SchedulerFlagDecision {
        guard flagDo else { return SchedulerFlagDecision() }

        var decision = SchedulerFlagDecision()
        if checkLightMoon && sunRiseSeconds >= 0 && sunSetSeconds >= 0 {
            if sunSetSeconds < currentSeconds || currentSeconds < sunRiseSeconds {
                decision.lightMoonPollution = true
            }
        }
        if checkAstroDawn && astronomicalDawnSeconds >= 0 && sunRiseSeconds >= 0 {
            if astronomicalDawnSeconds <= currentSeconds && currentSeconds <= sunRiseSeconds {
                decision.astronomicalDawn = true
            }
        }
        return decision
    }

    /// list_start-time.txt 不在/0件時の既定リスト（NOW, 20:00）
    static func defaultUserTimeList() -> [UserTimeEntry] {
        [
            UserTimeEntry(id: 0, isNow: true, label: "NOW", timeValue: "-"),
            UserTimeEntry(id: 1, isNow: false, label: "20:00", timeValue: "20:00")
        ]
    }

    /// list_start-time.txt をパースする
    static func parseUserTimeList(_ content: String) -> [UserTimeEntry] {
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        let timeRegex = try? NSRegularExpression(pattern: #"^([0-9]+)\s*:\s*([0-9]+)"#)
        let wordRegex = try? NSRegularExpression(pattern: #"^([A-Za-z]+)\s*"#)

        var list: [UserTimeEntry] = []
        var nextID = 0

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let line = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if line.isEmpty || line.hasPrefix("#") {
                continue
            }

            let fullRange = NSRange(line.startIndex..<line.endIndex, in: line)
            if let match = timeRegex?.firstMatch(in: line, range: fullRange),
               let hRange = Range(match.range(at: 1), in: line),
               let mRange = Range(match.range(at: 2), in: line) {
                let hh = parseDecimalNoOctal(String(line[hRange])) % 24
                let mm = parseDecimalNoOctal(String(line[mRange])) % 60
                let formatted = String(format: "%02d:%02d", hh, mm)
                list.append(UserTimeEntry(id: nextID, isNow: false, label: formatted, timeValue: formatted))
                nextID += 1
                continue
            }

            if let match = wordRegex?.firstMatch(in: line, range: fullRange),
               let wRange = Range(match.range(at: 1), in: line),
               String(line[wRange]).lowercased() == "now" {
                list.append(UserTimeEntry(id: nextID, isNow: true, label: "NOW", timeValue: "-"))
                nextID += 1
            }
        }

        return list.isEmpty ? defaultUserTimeList() : list
    }

    /// Sky Image のファイルパスを解決する（絶対パス/ドライブレターは \→/、相対は <scriptDir>/media/<filename>）
    static func resolveSkyImagePath(_ rawFilename: String, scriptDirectory: String) -> String {
        var filename = rawFilename.trimmingCharacters(in: .whitespacesAndNewlines)
        let isDriveAbs = filename.range(of: #"^[A-Za-z]:[/\\]"#, options: .regularExpression) != nil
        if isDriveAbs || filename.hasPrefix("/") || filename.hasPrefix("\\") {
            return filename.replacingOccurrences(of: "\\", with: "/")
        }

        var dir = scriptDirectory
            .trimmingCharacters(in: .whitespacesAndNewlines)
            .replacingOccurrences(of: "\\", with: "/")
        while dir.hasSuffix("/") {
            dir.removeLast()
        }
        filename = filename.replacingOccurrences(of: "\\", with: "/")
        return dir.isEmpty ? "media/\(filename)" : "\(dir)/media/\(filename)"
    }

    /// list_sky-image.txt をパースする（6列未満・空行・#行は無視）
    static func parseSkyImageList(_ content: String, scriptDirectory: String) -> [SkyImageEntry] {
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        var entries: [SkyImageEntry] = []
        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let line = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if line.isEmpty || line.hasPrefix("#") {
                continue
            }
            let cols = line.split(separator: ",", omittingEmptySubsequences: false)
            guard cols.count >= 6 else { continue }

            let id = cols[0].trimmingCharacters(in: .whitespacesAndNewlines)
            let rawFilename = cols[1].trimmingCharacters(in: .whitespacesAndNewlines)
            let frame = cols[2].trimmingCharacters(in: .whitespacesAndNewlines)
            let lon = cols[3].trimmingCharacters(in: .whitespacesAndNewlines)
            let lat = cols[4].trimmingCharacters(in: .whitespacesAndNewlines)
            let angSize = cols[5].trimmingCharacters(in: .whitespacesAndNewlines)
            let s6 = cols.count >= 7 ? cols[6].trimmingCharacters(in: .whitespacesAndNewlines) : ""
            let s7 = cols.count >= 8 ? cols[7].trimmingCharacters(in: .whitespacesAndNewlines) : ""
            let s8 = cols.count >= 9 ? cols[8].trimmingCharacters(in: .whitespacesAndNewlines) : ""

            entries.append(SkyImageEntry(
                id: id,
                rawFilename: rawFilename,
                resolvedPath: resolveSkyImagePath(rawFilename, scriptDirectory: scriptDirectory),
                frame: frame,
                lon: lon,
                lat: lat,
                angSize: angSize,
                rotation: s6.isEmpty ? "0" : s6,
                minRes: s7.isEmpty ? "2.5" : s7,
                maxBright: s8.isEmpty ? "-14" : s8
            ))
        }
        return entries
    }

    static func buildLoadSkyImageCommand(_ entry: SkyImageEntry) -> String {
        let id = escapeDoubleQuoted(entry.id)
        let path = escapeDoubleQuoted(entry.resolvedPath)
        let frame = escapeDoubleQuoted(entry.frame)
        return "core.loadSkyImage(\"\(id)\",\"\(path)\",\(entry.lon),\(entry.lat),\(entry.angSize),\(entry.rotation),\(entry.minRes),\(entry.maxBright),true,\"\(frame)\")"
    }

    static func buildRemoveSkyImageCommand(_ imageID: String) -> String {
        "core.removeSkyImage(\"\(escapeDoubleQuoted(imageID))\")"
    }

    /// media-gui.tcl の display_sky_image 相当の命令列と更新後チェック状態を生成する
    static func buildSkyImageToggleCommands(
        entries: [SkyImageEntry],
        checkedStates: inout [Bool],
        targetIndex: Int,
        newChecked: Bool,
        soloMode: Bool
    ) -> [String] {
        guard targetIndex >= 0 && targetIndex < entries.count && targetIndex < checkedStates.count else {
            return []
        }

        if !newChecked {
            checkedStates[targetIndex] = false
            return [buildRemoveSkyImageCommand(entries[targetIndex].id)]
        }

        checkedStates[targetIndex] = true
        if !soloMode {
            return [buildLoadSkyImageCommand(entries[targetIndex])]
        }

        var commands: [String] = []
        var i = 0
        let count = min(entries.count, checkedStates.count)
        while i < count {
            if i != targetIndex && checkedStates[i] {
                checkedStates[i] = false
                commands.append(buildRemoveSkyImageCommand(entries[i].id))
                break
            }
            i += 1
        }
        commands.append(buildLoadSkyImageCommand(entries[targetIndex]))
        while i < count {
            if i != targetIndex && checkedStates[i] {
                checkedStates[i] = false
                commands.append(buildRemoveSkyImageCommand(entries[i].id))
            }
            i += 1
        }
        return commands
    }

    /// チェック中の Sky Image をすべて解除する命令列を生成し、checkedStates を false に揃える
    static func buildRemoveAllSkyImagesCommands(
        entries: [SkyImageEntry],
        checkedStates: inout [Bool]
    ) -> [String] {
        var commands: [String] = []
        let count = min(entries.count, checkedStates.count)
        for i in 0..<count where checkedStates[i] {
            commands.append(buildRemoveSkyImageCommand(entries[i].id))
            checkedStates[i] = false
        }
        return commands
    }

    // MARK: - Private helpers

    private static func parsePlanetTriple(_ map: [String: String], prefix: String) -> PlanetRiseTransitSet {
        PlanetRiseTransitSet(
            rise: parseHourMinute(map["\(prefix)Rise"] ?? "").formatted,
            transit: parseHourMinute(map["\(prefix)Transit"] ?? "").formatted,
            set: parseHourMinute(map["\(prefix)Set"] ?? "").formatted
        )
    }

    private static func parseDecimalNoOctal(_ raw: String) -> Int {
        var s = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        var negative = false
        if s.hasPrefix("-") {
            negative = true
            s.removeFirst()
        }
        while s.count > 1 && s.hasPrefix("0") {
            s.removeFirst()
        }
        guard let val = Int(s, radix: 10) else { return 0 }
        return negative ? -val : val
    }

    private static func daysInMonth(year: Int, month: Int) -> Int {
        switch month {
        case 1, 3, 5, 7, 8, 10, 12: return 31
        case 4, 6, 9, 11: return 30
        case 2:
            let leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)
            return leap ? 29 : 28
        default:
            return 30
        }
    }

    private static func escapeDoubleQuoted(_ value: String) -> String {
        value
            .replacingOccurrences(of: "\\", with: "\\\\")
            .replacingOccurrences(of: "\"", with: "\\\"")
    }
}
