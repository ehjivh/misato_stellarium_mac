import Foundation

/// 設定ファイル（settings.json）の読み書きを担当するストア
struct SettingsStore: Sendable {
    /// 設定ファイルの保存先 URL
    /// ~/Library/Application Support/Stellarium/isc-mac-native/settings.json
    let settingsURL: URL

    init(settingsURL: URL = SettingsStore.defaultSettingsURL) {
        self.settingsURL = settingsURL
    }

    static var defaultSettingsURL: URL {
        FileManager.default.homeDirectoryForCurrentUser
            .appendingPathComponent("Library")
            .appendingPathComponent("Application Support")
            .appendingPathComponent("Stellarium")
            .appendingPathComponent("isc-mac-native")
            .appendingPathComponent("settings.json")
    }

    /// 設定を読み込む。ファイル未作成時は既定値を返す。
    func load() throws -> AppSettings {
        guard FileManager.default.fileExists(atPath: settingsURL.path) else {
            return .default
        }
        let data = try Data(contentsOf: settingsURL)
        let decoder = JSONDecoder()
        return try decoder.decode(AppSettings.self, from: data)
    }

    /// 設定を JSON として原子的に保存する
    func save(_ settings: AppSettings) throws {
        let directoryURL = settingsURL.deletingLastPathComponent()
        try FileManager.default.createDirectory(
            at: directoryURL,
            withIntermediateDirectories: true
        )
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
        let data = try encoder.encode(settings)
        try data.write(to: settingsURL, options: .atomic)
    }
}
