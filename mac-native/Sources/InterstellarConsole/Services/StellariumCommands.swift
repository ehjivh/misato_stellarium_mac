import Foundation

/// 直列コマンドキューへ積む 1 命令（.ssc スクリプト実行 または direct 1行）
enum StellariumCommand: Equatable, Sendable {
    case script(String)
    case direct(String)

    /// 末尾が .ssc（大文字小文字無視）なら script、それ以外は direct として分類する
    static func classify(_ raw: String) -> StellariumCommand {
        let trimmed = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        if trimmed.lowercased().hasSuffix(".ssc") {
            return .script(trimmed)
        }
        return .direct(trimmed)
    }

    var displayText: String {
        switch self {
        case .script(let file): return file
        case .direct(let code): return code
        }
    }
}

/// objects_*.txt / list_fov-circular.txt の 1 要素
struct ObjectListEntry: Identifiable, Equatable, Sendable {
    let id: Int
    let label: String
    let target: String
    let isSpacer: Bool
}

/// Tcl 版 misato-gui.tcl に準拠したコマンド生成・HTML整形・ファイル読込の純粋関数群
enum StellariumCommands {
    /// misato-gui.tcl の hr_str（ハイフン 67 文字）
    private static let horizontalRule = String(repeating: "-", count: 67)

    // MARK: - 数値・文字列ユーティリティ

    static func formatFixed(_ value: Double, decimals: Int) -> String {
        let threshold = pow(10.0, Double(-(decimals + 2)))
        let normalized = abs(value) < threshold ? 0.0 : value
        return String(format: "%.\(decimals)f", normalized)
    }

    static func parseDouble(_ text: String, fallback: Double) -> Double {
        let trimmed = text.trimmingCharacters(in: .whitespacesAndNewlines)
        return Double(trimmed) ?? fallback
    }

    static func adjustClamped(_ current: Double, delta: Double, min minVal: Double, max maxVal: Double) -> Double {
        let value = current + delta
        if value < minVal { return minVal }
        if value > maxVal { return maxVal }
        return value
    }

    static func adjustMultiplied(_ current: Double, factor: Double, min minVal: Double, max maxVal: Double) -> Double {
        let value = current * factor
        if value < minVal { return minVal }
        if value > maxVal { return maxVal }
        return value
    }

    static func wrapLongitude(_ value: Double) -> Double {
        var v = value
        while v > 180.0 {
            v = -180.0 + (v - 180.0)
        }
        while v < -180.0 {
            v = 180.0 - (-180.0 - v)
        }
        return v
    }

    static func wrapAzimuth(_ value: Double) -> Double {
        var v = value
        while v < 0.0 {
            v += 360.0
        }
        while v >= 360.0 {
            v -= 360.0
        }
        return v
    }

    static func stepMinFps(_ current: Double, delta: Double) -> Double {
        var v = current
        if delta > 0.0 {
            v = current < 2.0 ? (current + delta) : (current + delta + delta)
        } else if delta < 0.0 {
            v = current < 3.0 ? (current + delta) : (current + delta + delta)
        }
        return max(v, 1.0)
    }

    static func isHTTPURL(_ input: String) -> Bool {
        let lower = input.trimmingCharacters(in: .whitespacesAndNewlines).lowercased()
        return lower.hasPrefix("http://") || lower.hasPrefix("https://")
    }

    private static func escapeDoubleQuoted(_ value: String) -> String {
        value
            .replacingOccurrences(of: "\\", with: "\\\\")
            .replacingOccurrences(of: "\"", with: "\\\"")
    }

    // MARK: - selectioninfo HTML 整形

    /// GET /api/main/status の selectioninfo（HTML）をプレーンテキストへ整形する
    static func formatSelectionInfoHTML(_ html: String) -> String {
        guard !html.isEmpty else { return "" }

        var text = html
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")

        text = replaceRegex(text, pattern: #"<hr\b[^>]*>"#, with: "\n\(horizontalRule)\n", caseInsensitive: true)
        text = replaceRegex(text, pattern: #"<br\s*/?>"#, with: "\n", caseInsensitive: true)
        text = replaceRegex(text, pattern: #"</(?:h[0-9]|p|div|tr|li)>"#, with: "\n", caseInsensitive: true)
        text = text.replacingOccurrences(of: "<sup>", with: "^", options: .caseInsensitive)
        text = text.replacingOccurrences(of: "<sub>", with: "_", options: .caseInsensitive)
        text = replaceRegex(text, pattern: #"<[^>]+>"#, with: "", caseInsensitive: false)

        text = decodeHTMLEntities(text)

        let trimmedLines = text.split(separator: "\n", omittingEmptySubsequences: false).map { line -> String in
            var s = String(line)
            while s.hasSuffix(" ") || s.hasSuffix("\t") {
                s.removeLast()
            }
            return s
        }
        text = trimmedLines.joined(separator: "\n")
        text = replaceRegex(text, pattern: #"\n{3,}"#, with: "\n\n", caseInsensitive: false)
        return text.trimmingCharacters(in: .whitespacesAndNewlines)
    }

    private static func replaceRegex(
        _ input: String,
        pattern: String,
        with template: String,
        caseInsensitive: Bool
    ) -> String {
        let options: NSRegularExpression.Options = caseInsensitive ? [.caseInsensitive] : []
        guard let regex = try? NSRegularExpression(pattern: pattern, options: options) else {
            return input
        }
        let range = NSRange(input.startIndex..<input.endIndex, in: input)
        return regex.stringByReplacingMatches(in: input, options: [], range: range, withTemplate: template)
    }

    private static func decodeNumericEntities(_ input: String) -> String {
        var out = input

        if let hexRegex = try? NSRegularExpression(pattern: #"&#x([0-9A-Fa-f]+);"#) {
            let matches = hexRegex.matches(in: out, range: NSRange(out.startIndex..<out.endIndex, in: out))
            for match in matches.reversed() {
                guard let fullRange = Range(match.range(at: 0), in: out),
                      let digitsRange = Range(match.range(at: 1), in: out),
                      let value = UInt32(out[digitsRange], radix: 16),
                      let scalar = Unicode.Scalar(value) else {
                    continue
                }
                out.replaceSubrange(fullRange, with: String(scalar))
            }
        }

        if let decRegex = try? NSRegularExpression(pattern: #"&#([0-9]+);"#) {
            let matches = decRegex.matches(in: out, range: NSRange(out.startIndex..<out.endIndex, in: out))
            for match in matches.reversed() {
                guard let fullRange = Range(match.range(at: 0), in: out),
                      let digitsRange = Range(match.range(at: 1), in: out),
                      let value = UInt32(out[digitsRange], radix: 10),
                      let scalar = Unicode.Scalar(value) else {
                    continue
                }
                out.replaceSubrange(fullRange, with: String(scalar))
            }
        }

        return out
    }

    private static func decodeHTMLEntities(_ input: String) -> String {
        var text = decodeNumericEntities(input)
        // 多重展開防止のため &amp; は最後に置換する
        let table: [(String, String)] = [
            ("&alpha;", "α"), ("&beta;", "β"), ("&gamma;", "γ"), ("&delta;", "δ"),
            ("&epsilon;", "ε"), ("&zeta;", "ζ"), ("&eta;", "η"), ("&theta;", "θ"),
            ("&iota;", "ι"), ("&kappa;", "κ"), ("&lambda;", "λ"), ("&mu;", "μ"),
            ("&nu;", "ν"), ("&xi;", "ξ"), ("&omicron;", "ο"), ("&pi;", "π"),
            ("&rho;", "ρ"), ("&sigma;", "σ"), ("&tau;", "τ"), ("&upsilon;", "υ"),
            ("&phi;", "φ"), ("&chi;", "χ"), ("&psi;", "ψ"), ("&omega;", "ω"),
            ("&nbsp;", " "), ("&lt;", "<"), ("&gt;", ">"),
            ("&quot;", "\""), ("&apos;", "'"),
            ("&deg;", "°"), ("&plusmn;", "±"), ("&times;", "×"),
            ("&minus;", "−"), ("&prime;", "′"), ("&Prime;", "″"), ("&hellip;", "…")
        ]
        for (entity, replacement) in table {
            text = text.replacingOccurrences(of: entity, with: replacement)
        }
        text = text.replacingOccurrences(of: "&amp;", with: "&")
        return text
    }

    // MARK: - objects_*.txt / CSV 読込

    /// objects_*.txt / list_fov-circular.txt をパースしてボタン定義一覧を返す
    static func parseObjectListText(_ content: String) -> [ObjectListEntry] {
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")
        var entries: [ObjectListEntry] = []
        var nextID = 0

        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let line = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if line.isEmpty || line.hasPrefix("#") {
                continue
            }

            let parts = line.split(separator: ",", omittingEmptySubsequences: false)
            if parts.count >= 2 {
                let label = parts[0].trimmingCharacters(in: .whitespacesAndNewlines)
                let target = parts[1].trimmingCharacters(in: .whitespacesAndNewlines)
                if label.isEmpty && target.isEmpty {
                    continue
                }
                entries.append(ObjectListEntry(
                    id: nextID,
                    label: label.isEmpty ? target : label,
                    target: target.isEmpty ? label : target,
                    isSpacer: false
                ))
            } else if line == "-" {
                entries.append(ObjectListEntry(id: nextID, label: "", target: "", isSpacer: true))
            } else {
                entries.append(ObjectListEntry(id: nextID, label: line, target: line, isSpacer: false))
            }
            nextID += 1
        }
        return entries
    }

    /// データファイルの探索ディレクトリ一覧（IO ディレクトリ / scripts 配下 / カレントディレクトリ）
    static func searchDirectories(ioDirectory: String, scriptDirectory: String) -> [String] {
        var dirs: [String] = []
        func appendUnique(_ path: String) {
            let trimmed = path.trimmingCharacters(in: .whitespacesAndNewlines)
            guard !trimmed.isEmpty else { return }
            let standardized = (trimmed as NSString).standardizingPath
            if !dirs.contains(standardized) {
                dirs.append(standardized)
            }
        }

        let trimmedIO = ioDirectory.trimmingCharacters(in: .whitespacesAndNewlines)
        var trimmedScript = scriptDirectory.trimmingCharacters(in: .whitespacesAndNewlines)
        while trimmedScript.hasSuffix("/") {
            trimmedScript.removeLast()
        }

        if !trimmedIO.isEmpty {
            appendUnique(trimmedIO)
            if !trimmedScript.isEmpty {
                appendUnique((trimmedIO as NSString).appendingPathComponent("scripts/\(trimmedScript)"))
            }
        }

        if !trimmedScript.isEmpty && (trimmedScript as NSString).isAbsolutePath {
            appendUnique(trimmedScript)
        }

        if !trimmedScript.isEmpty {
            let defaultScripts = FileManager.default.homeDirectoryForCurrentUser
                .appendingPathComponent("Library")
                .appendingPathComponent("Application Support")
                .appendingPathComponent("Stellarium")
                .appendingPathComponent("scripts")
                .appendingPathComponent(trimmedScript)
                .path
            appendUnique(defaultScripts)
        }

        let cwd = FileManager.default.currentDirectoryPath
        appendUnique(cwd)
        if !trimmedScript.isEmpty {
            appendUnique((cwd as NSString).appendingPathComponent(trimmedScript))
        }

        return dirs
    }

    static func resolveDataFile(_ fileName: String, in searchDirs: [String]) -> String? {
        let trimmed = fileName.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty else { return nil }
        let fm = FileManager.default
        for dir in searchDirs {
            let candidate = (dir as NSString).appendingPathComponent(trimmed)
            var isDir: ObjCBool = false
            if fm.fileExists(atPath: candidate, isDirectory: &isDir), !isDir.boolValue {
                return candidate
            }
        }
        return nil
    }

    static func loadObjectList(fileName: String, ioDirectory: String, scriptDirectory: String) -> (found: Bool, entries: [ObjectListEntry]) {
        let dirs = searchDirectories(ioDirectory: ioDirectory, scriptDirectory: scriptDirectory)
        guard let path = resolveDataFile(fileName, in: dirs),
              let content = try? String(contentsOfFile: path, encoding: .utf8) else {
            return (false, [])
        }
        return (true, parseObjectListText(content))
    }

    static func parseKeyValueCSV(_ content: String) -> [String: String] {
        let normalized = content
            .replacingOccurrences(of: "\r\n", with: "\n")
            .replacingOccurrences(of: "\r", with: "\n")
        var result: [String: String] = [:]
        for rawLine in normalized.split(separator: "\n", omittingEmptySubsequences: false) {
            let line = rawLine.trimmingCharacters(in: .whitespacesAndNewlines)
            if line.isEmpty || line.hasPrefix("#") {
                continue
            }
            let parts = line.split(separator: ",", omittingEmptySubsequences: false)
            if parts.count == 2 {
                let key = parts[0].trimmingCharacters(in: .whitespacesAndNewlines)
                let value = parts[1].trimmingCharacters(in: .whitespacesAndNewlines)
                if !key.isEmpty {
                    result[key] = value
                }
            }
        }
        return result
    }

    // MARK: - 星個別ラベル

    static func starLabelGroupKeys(_ groupName: String) -> [String] {
        let solarSystem = ["Sun", "Moon", "Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"]
        let spring = ["Polaris", "Mizar", "Spica", "Arcturus", "Regulus", "Denebola", "CorCaroli", "RigilKentaurus", "Acrux"]
        let summer = ["Polaris", "Vega", "Altair", "Deneb", "Albireo", "Antares"]
        let autumn = ["Polaris", "Fomalhaut", "Diphda", "Alpheratz", "Mira"]
        let winter = ["Polaris", "M45", "Betelgeuse", "Rigel", "Sirius", "Procyon", "Pollux", "Castor", "Capella", "Aldebaran", "Canopus"]

        switch groupName {
        case "solarsystem": return solarSystem
        case "spring": return spring
        case "summer": return summer
        case "autumn": return autumn
        case "winter": return winter
        case "fixedstars": return spring + summer + autumn + winter
        default: return []
        }
    }

    static func buildStarLabelCommands(
        labelIDs: [String: String],
        starKeys: [String],
        show: Bool,
        appLanguage: String
    ) -> [StellariumCommand] {
        var commands: [StellariumCommand] = []

        for key in starKeys {
            let prefix = "\(key)."
            for (k, v) in labelIDs where k.hasPrefix(prefix) {
                commands.append(.direct("LabelMgr.setLabelShow(\(v),false)"))
            }
            if let v = labelIDs[key] {
                commands.append(.direct("LabelMgr.setLabelShow(\(v),false)"))
            }
        }

        guard show else { return commands }

        for key in starKeys {
            var candidates: [String] = []
            if appLanguage == "KANA" {
                candidates = ["\(key).ja^", "\(key).ja", key]
            } else if appLanguage == "ja_JP" {
                candidates = ["\(key).ja", key]
            } else {
                let short = String(appLanguage.prefix(2))
                if !short.isEmpty {
                    candidates.append("\(key).\(short)")
                }
                candidates.append(key)
            }
            for candidate in candidates {
                if let id = labelIDs[candidate] {
                    commands.append(.direct("LabelMgr.setLabelShow(\(id),true)"))
                    break
                }
            }
        }

        return commands
    }

    // MARK: - 星座・アステリズム

    /// misato-gui.tcl の asarr_native_to_english と同一の変換表
    private static let constellationEnglishMap: [String: String] = [
        "Aquila": "Eagle", "Andromeda": "Andromeda", "Sculptor": "Sculptor",
        "Ara": "Altar", "Libra": "Scales", "Cetus": "Whale", "Aries": "Ram",
        "Scutum": "Shield", "Pyxis": "Mariner Compass", "Bootes": "Bootes",
        "Caelum": "Engraving Tool", "Chamaeleon": "Chameleon", "Cancer": "Crab",
        "Capricornus": "Capricornus", "Carina": "Keel", "Cassiopeia": "Cassiopeia",
        "Centaurus": "Centaur", "Cepheus": "Cepheus", "Coma Berenices": "Bernice's Hair",
        "Canes Venatici": "Hunting Dogs", "Auriga": "Charioteer", "Columba": "Dove",
        "Circinus": "Drawing Compass", "Crater": "Cup", "Corona Australis": "Southern Crown",
        "Corona Borealis": "Northern Crown", "Corvus": "Crow", "Crux": "Southern Cross",
        "Cygnus": "Swan", "Delphinus": "Dolphin", "Dorado": "Swordfish", "Draco": "Dragon",
        "Norma": "Carpenter's Square", "Eridanus": "Eridanus", "Sagitta": "Arrow",
        "Fornax": "Furnace", "Gemini": "Twins", "Camelopardalis": "Giraffe",
        "Canis Major": "Greater Dog", "Ursa Major": "Great Bear", "Grus": "Crane",
        "Hercules": "Hercules", "Horologium": "Clock", "Hydra": "Water Snake",
        "Hydrus": "Lesser Water Snake", "Indus": "Indian", "Lacerta": "Lizard",
        "Monoceros": "Unicorn", "Lepus": "Hare", "Leo": "Lion", "Lupus": "Wolf",
        "Lynx": "Lynx", "Lyra": "Lyre", "Antlia": "Air Pump", "Microscopium": "Microscope",
        "Musca": "Fly", "Octans": "Octant", "Apus": "Bird of Paradise",
        "Ophiuchus": "Serpent Bearer", "Orion": "Orion", "Pavo": "Peacock",
        "Pegasus": "Pegasus", "Pictor": "Painter's Easel", "Perseus": "Perseus",
        "Equuleus": "Little Horse", "Canis Minor": "Lesser Dog", "Leo Minor": "Lesser Lion",
        "Vulpecula": "Fox", "Ursa Minor": "Lesser Bear", "Phoenix": "Phoenix",
        "Pisces": "Fishes", "Piscis Austrinus": "Southern Fish", "Volans": "Flying Fish",
        "Puppis": "Stern", "Reticulum": "Reticle", "Sagittarius": "Archer",
        "Scorpius": "Scorpion", "Serpens": "Serpent", "Sextans": "Sextant",
        "Mensa": "Table Mountain", "Taurus": "Bull", "Telescopium": "Telescope",
        "Tucana": "Toucan", "Triangulum": "Triangle", "Triangulum Australe": "Southern Triangle",
        "Aquarius": "Water Bearer", "Virgo": "Maiden", "Vela": "Sails"
    ]

    static func constellationEnglishName(_ nativeName: String) -> String {
        constellationEnglishMap[nativeName] ?? nativeName
    }

    static func constellationCommands(nativeNames: [String], select: Bool, majorVersion: Int = 25) -> [StellariumCommand] {
        let fn = select ? "ConstellationMgr.selectConstellation" : "ConstellationMgr.deselectConstellation"
        var result: [StellariumCommand] = []
        for nativeName in nativeNames {
            if majorVersion >= 25 {
                if nativeName == "Bootes" {
                    result.append(.direct("\(fn)(\"Bo\u{00F6}tes\")"))
                }
                let english = escapeDoubleQuoted(constellationEnglishName(nativeName))
                result.append(.direct("\(fn)(\"\(english)\")"))
            } else {
                let escaped = escapeDoubleQuoted(nativeName)
                result.append(.direct("\(fn)(\"\(escaped)\")"))
            }
        }
        return result
    }

    static func asterismCommands(name: String, select: Bool) -> [StellariumCommand] {
        let escaped = escapeDoubleQuoted(name)
        if select {
            return [
                .direct("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
                .direct("AsterismMgr.selectAsterism(\"\(escaped)\")"),
                .direct("AsterismMgr.setFlagLines(true)")
            ]
        }
        return [
            .direct("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
            .direct("AsterismMgr.deselectAsterism(\"\(escaped)\")")
        ]
    }

    // MARK: - 各種コマンドビルダー

    static func selectObjectCommand(_ name: String) -> StellariumCommand {
        .direct("core.selectObjectByName(\"\(escapeDoubleQuoted(name.trimmingCharacters(in: .whitespacesAndNewlines)))\",true)")
    }

    static func setDateCommand(_ isoDateTime: String) -> StellariumCommand {
        .direct("core.setDate(\"\(escapeDoubleQuoted(isoDateTime.trimmingCharacters(in: .whitespacesAndNewlines)))\",\"local\")")
    }

    static func setObserverLocationCommand(lon: String, lat: String, alt: String, planet: String) -> StellariumCommand {
        let l = lon.trimmingCharacters(in: .whitespacesAndNewlines)
        let la = lat.trimmingCharacters(in: .whitespacesAndNewlines)
        let a = alt.trimmingCharacters(in: .whitespacesAndNewlines)
        let p = escapeDoubleQuoted(planet.trimmingCharacters(in: .whitespacesAndNewlines))
        return .direct("core.setObserverLocation(\(l),\(la),\(a),0.0,\"Our Observatory\",\"\(p)\")")
    }

    static func moveToAltAziCommand(alt: Double, az: Double, duration: Double = 0.0) -> StellariumCommand {
        let clampedAlt = adjustClamped(alt, delta: 0.0, min: 0.0, max: 90.0)
        let wrappedAz = wrapAzimuth(az)
        let altStr = clampedAlt > 89.99999 ? "89.99999" : formatFixed(clampedAlt, decimals: 3)
        let azStr = formatFixed(wrappedAz, decimals: 2)
        let durStr = duration == 0.0 ? "0.0" : String(duration)
        return .direct("core.moveToAltAzi(\"\(altStr)\",\"\(azStr)\",\(durStr))")
    }

    static func catalogFilterCommand(ngc: Bool, ic: Bool, messier: Bool) -> StellariumCommand {
        let mask = (ngc ? 1 : 0) | (ic ? 2 : 0) | (messier ? 4 : 0)
        return .direct("NebulaMgr.setCatalogFilters(\(mask))")
    }

    static func appLanguageCommands(
        selectedLang: String,
        isDomeMode: Bool,
        previousSentLang: String
    ) -> (effectiveLang: String, commands: [StellariumCommand]) {
        let trimmed = selectedLang.trimmingCharacters(in: .whitespacesAndNewlines)
        let effective = trimmed == "KANA" ? "ja_JP" : trimmed
        var cmds: [StellariumCommand] = [
            .direct("core.setAppLanguage(\"\(escapeDoubleQuoted(effective))\")")
        ]
        if isDomeMode && previousSentLang != effective {
            cmds.append(.script("updateCardinal.ssc"))
        }
        return (effective, cmds)
    }

    static func guiInfoCommands(mode: String) -> [StellariumCommand] {
        if mode == "Off" {
            return [
                .direct("StelMovementMgr.setFlagEnableMouseZooming(false)"),
                .direct("StelMovementMgr.setFlagEnableMouseNavigation(false)"),
                .direct("core.setSelectedObjectMarkerVisible(false)"),
                .direct("core.setGuiVisible(false)"),
                .direct("core.setSelectedObjectInfo(\"None\")")
            ]
        }
        let infoLevel: String
        switch mode {
        case "INFO1": infoLevel = "ShortInfo"
        case "2": infoLevel = "DefaultInfo"
        case "3": infoLevel = "AllInfo"
        default: infoLevel = "None"
        }
        return [
            .direct("StelMovementMgr.setFlagEnableMouseZooming(true)"),
            .direct("StelMovementMgr.setFlagEnableMouseNavigation(true)"),
            .direct("core.setSelectedObjectMarkerVisible(true)"),
            .direct("core.setGuiVisible(true)"),
            .direct("core.setSelectedObjectInfo(\"\(infoLevel)\")")
        ]
    }

    static func dsoZoomCommands(fovLabel: String, isDomeMode: Bool) -> [StellariumCommand] {
        var cmds: [StellariumCommand] = []
        if isDomeMode {
            cmds.append(.direct("LandscapeMgr.setFlagLandscape(false)"))
            cmds.append(.direct("core.setSelectedObjectMarkerVisible(false)"))
        }
        cmds.append(.script("moveZoomToSelectedFov\(fovLabel.trimmingCharacters(in: .whitespacesAndNewlines)).ssc"))
        return cmds
    }

    static func resetConstellationCommands() -> [StellariumCommand] {
        [
            .direct("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
            .direct("AsterismMgr.deselectAsterisms()"),
            .direct("AsterismMgr.deselectAsterisms()"),
            .direct("ConstellationMgr.setFlagZodiac(false)"),
            .direct("StarMgr.setFlagLabels(false)"),
            .direct("StarMgr.setLabelsAmount(0.0)"),
            .direct("ConstellationMgr.setFlagBoundaries(false)"),
            .direct("ConstellationMgr.setFlagArt(false)"),
            .direct("ConstellationMgr.setFlagLines(false)"),
            .direct("ConstellationMgr.setFlagLabels(false)"),
            .script("unsetConstellationAll.ssc")
        ]
    }

    static func resetSolarSystemCommands(initMoonScale: Int = 4, initSunScale: Int = 4) -> [StellariumCommand] {
        [
            .direct("SolarSystem.setFlagLabels(false)"),
            .direct("SolarSystem.setLabelsAmount(0.0)"),
            .script("unsetEarthOrbitLabels.ssc"),
            .script("unsetEarthOrbit.ssc"),
            .script("initPlanetaryOrbits.ssc"),
            .direct("SolarSystem.setFlagPlanetScale(false)"),
            .direct("SolarSystem.setPlanetScale(1)"),
            .direct("SolarSystem.setFlagDrawMoonHalo(false)"),
            .direct("SolarSystem.setFlagMoonScale(true)"),
            .direct("SolarSystem.setMoonScale(\(initMoonScale))"),
            .direct("SolarSystem.setFlagDrawSunHalo(false)"),
            .direct("SolarSystem.setFlagSunScale(true)"),
            .direct("SolarSystem.setSunScale(\(initSunScale))")
        ]
    }

    static func resetGridLinesCommands() -> [StellariumCommand] {
        [
            .direct("GridLinesMgr.setFlagGridlines(false)"),
            .direct("GridLinesMgr.setFlagAzimuthalGrid(false)"),
            .direct("GridLinesMgr.setFlagEclipticGrid(false)"),
            .script("unsetEclipticDateLabels.ssc"),
            .direct("GridLinesMgr.setFlagEclipticLine(false)"),
            .direct("GridLinesMgr.setFlagEquatorGrid(false)"),
            .direct("GridLinesMgr.setFlagEquatorLine(false)"),
            .script("unsetSunDiurnalMotion.ssc"),
            .direct("GridLinesMgr.setFlagGalacticGrid(false)"),
            .direct("GridLinesMgr.setFlagGalacticEquatorLine(false)")
        ]
    }

    static func initAllCommands(isDomeMode: Bool) -> [StellariumCommand] {
        var cmds: [StellariumCommand] = [
            .direct("core.setTimeRate(0.0)"),
            .direct("core.setMinFps(10.0)"),
            .direct("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
            .direct("AsterismMgr.deselectAsterisms()"),
            .direct("AsterismMgr.deselectAsterisms()"),
            .direct("StelSkyDrawer.setAbsoluteStarScale(0.0)"),
            .direct("MilkyWay.setIntensity(0.0)"),
            .direct("ZodiacalLight.setIntensity(0.0)"),
            .direct("StelSkyLayerMgr.setFlagShow(false)"),
            .script("unsetSolarSystem.ssc"),
            .script("unsetConstellationAll.ssc"),
            .direct("ConstellationMgr.setFlagZodiac(false)"),
            .direct("MilkyWay.setFlagShow(false)"),
            .direct("ZodiacalLight.setFlagShow(false)"),
            .direct("SolarSystem.setFlagLabels(false)"),
            .direct("SolarSystem.setFlagOrbits(false)"),
            .direct("StarMgr.setFlagLabels(false)"),
            .direct("NebulaMgr.setFlagShow(false)"),
            .direct("SpecialMarkersMgr.setFlagFOVCircularMarker(false)"),
            .direct("LandscapeMgr.setFlagLandscape(false)"),
            .direct("LandscapeMgr.setFlagAtmosphere(false)"),
            .script("unsetCardinal.ssc"),
            .direct("core.setSelectedObjectMarkerVisible(false)"),
            .direct("core.setSelectedObjectInfo(\"None\")"),
            .direct("SporadicMeteorMgr.setFlagShow(false)"),
            .direct("MeteorShowers.setEnableMarker(false)"),
            .script("unsetFlagGridLines.ssc"),
            .script("unsetEarthOrbit.ssc"),
            .script("unsetEarthOrbitLabels.ssc"),
            .script("unsetEclipticDateLabels.ssc"),
            .script("unsetSunDiurnalMotion.ssc"),
            .script(isDomeMode ? "setFlagDomeMode.ssc" : "unsetFlagDomeMode.ssc"),
            .script("localInitLocation.ssc"),
            .direct("LandscapeMgr.setFlagLandscape(false)")
        ]
        if isDomeMode {
            cmds.append(.script("updateCardinal.ssc"))
        }
        cmds.append(contentsOf: [
            .script("localInitView.ssc"),
            .direct("LandscapeMgr.setFlagAtmosphere(true)"),
            .direct("StelSkyDrawer.setLightPollutionLuminance(0.01)"),
            .script("localInitSettings.ssc"),
            .script("setLightPollution.ssc"),
            .script("setLandscape.ssc")
        ])
        return cmds
    }
}
