import Foundation

/// Stellarium GET /api/main/status の主要フィールドを柔軟に受けるモデル
/// バージョン差異（v0 系〜v25 以降）による型揺れ・欠落でデコード全体が失敗しないよう、
/// すべて Optional かつ耐障害 init(from:) を用いる。
struct StellariumStatus: Decodable, Sendable {
    struct TimeInfo: Decodable, Sendable {
        let jday: Double?
        let deltaT: Double?
        let local: String?
        let utc: String?
        let timerate: Double?
        let timeZone: String?
        let isTimeNow: Bool?
        let gmtShift: Double?

        enum CodingKeys: String, CodingKey {
            case jday, deltaT, local, utc, timerate, timeZone, isTimeNow, gmtShift
        }

        init(from decoder: Decoder) throws {
            let container = try decoder.container(keyedBy: CodingKeys.self)
            self.jday = try? container.decodeIfPresent(Double.self, forKey: .jday)
            self.deltaT = try? container.decodeIfPresent(Double.self, forKey: .deltaT)
            self.local = try? container.decodeIfPresent(String.self, forKey: .local)
            self.utc = try? container.decodeIfPresent(String.self, forKey: .utc)
            self.timerate = try? container.decodeIfPresent(Double.self, forKey: .timerate)
            self.timeZone = try? container.decodeIfPresent(String.self, forKey: .timeZone)
            self.isTimeNow = try? container.decodeIfPresent(Bool.self, forKey: .isTimeNow)
            self.gmtShift = try? container.decodeIfPresent(Double.self, forKey: .gmtShift)
        }
    }

    struct LocationInfo: Decodable, Sendable {
        let name: String?
        let planet: String?
        let region: String?
        let latitude: Double?
        let longitude: Double?
        let altitude: Double?

        enum CodingKeys: String, CodingKey {
            case name, planet, region, latitude, longitude, altitude
        }

        init(from decoder: Decoder) throws {
            let container = try decoder.container(keyedBy: CodingKeys.self)
            self.name = try? container.decodeIfPresent(String.self, forKey: .name)
            self.planet = try? container.decodeIfPresent(String.self, forKey: .planet)
            self.region = try? container.decodeIfPresent(String.self, forKey: .region)
            self.latitude = try? container.decodeIfPresent(Double.self, forKey: .latitude)
            self.longitude = try? container.decodeIfPresent(Double.self, forKey: .longitude)
            self.altitude = try? container.decodeIfPresent(Double.self, forKey: .altitude)
        }
    }

    struct ViewInfo: Decodable, Sendable {
        let fov: Double?

        enum CodingKeys: String, CodingKey {
            case fov
        }

        init(from decoder: Decoder) throws {
            let container = try decoder.container(keyedBy: CodingKeys.self)
            self.fov = try? container.decodeIfPresent(Double.self, forKey: .fov)
        }
    }

    let selectioninfo: String?
    let time: TimeInfo?
    let location: LocationInfo?
    let view: ViewInfo?

    enum CodingKeys: String, CodingKey {
        case selectioninfo, time, location, view
    }

    init(
        selectioninfo: String? = nil,
        time: TimeInfo? = nil,
        location: LocationInfo? = nil,
        view: ViewInfo? = nil
    ) {
        self.selectioninfo = selectioninfo
        self.time = time
        self.location = location
        self.view = view
    }

    init(from decoder: Decoder) throws {
        let container = try decoder.container(keyedBy: CodingKeys.self)
        self.selectioninfo = try? container.decodeIfPresent(String.self, forKey: .selectioninfo)
        self.time = try? container.decodeIfPresent(TimeInfo.self, forKey: .time)
        self.location = try? container.decodeIfPresent(LocationInfo.self, forKey: .location)
        self.view = try? container.decodeIfPresent(ViewInfo.self, forKey: .view)
    }

    /// 空ステータス
    static let empty = StellariumStatus()
}

/// /api/main/status の生 JSON と構造化結果をまとめた戻り値
struct StellariumStatusResponse: Sendable {
    /// デコード済みのステータス情報
    let status: StellariumStatus
    /// デバッグ・フェーズ1確認用の生 JSON 文字列
    let rawJSON: String
    /// 取得時刻
    let fetchedAt: Date
}
