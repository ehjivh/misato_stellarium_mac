import Foundation

/// Stellarium HTTP API 通信時のエラー定義
enum StellariumClientError: LocalizedError, Sendable {
    case invalidBaseURL(String)
    case emptyInput(String)
    case multiLineDirectScript
    case invalidHTTPResponse
    case httpStatusError(code: Int, body: String)
    case encodingError

    var errorDescription: String? {
        switch self {
        case .invalidBaseURL(let urlString):
            return "Stellarium の URL が不正です: \(urlString)"
        case .emptyInput(let name):
            return "\(name)が空です"
        case .multiLineDirectScript:
            return "direct 送信は1行のみ許可されます（複数行は Stellarium クラッシュの原因になるため送信を中止しました）"
        case .invalidHTTPResponse:
            return "HTTP レスポンスを取得できませんでした"
        case .httpStatusError(let code, let body):
            let trimmed = body.trimmingCharacters(in: .whitespacesAndNewlines)
            if trimmed.isEmpty {
                return "Stellarium API エラー: HTTP \(code)"
            }
            return "Stellarium API エラー: HTTP \(code) (\(trimmed))"
        case .encodingError:
            return "送信データの UTF-8 エンコードに失敗しました"
        }
    }
}

/// Stellarium RemoteControl API（既定 http://localhost:8090）クライアント
/// - POST /api/scripts/run
/// - POST /api/scripts/direct
/// - GET  /api/main/status
actor StellariumClient {
    /// フォーム値でそのまま送る文字。Stellarium の RemoteControl は括弧・引用符をパーセントエンコードすると解釈できないため Tcl 版送信形式に合わせる
    private static let formValueAllowed: CharacterSet = {
        var set = CharacterSet.alphanumerics
        set.insert(charactersIn: "-._~()'\";,:")
        return set
    }()

    /// スクリプト ID 用（パス区切り `/` を維持して Tcl 版送信形式に合わせる）
    private static let scriptIDAllowed: CharacterSet = {
        var set = formValueAllowed
        set.insert(charactersIn: "/")
        return set
    }()

    /// POST /api/scripts/run を実行して .ssc スクリプトを走らせる
    /// - Parameters:
    ///   - baseURL: Stellarium ベース URL（例: http://localhost:8090）
    ///   - scriptDirectory: スクリプトディレクトリ名（例: interstellar-console）
    ///   - scriptFile: スクリプトファイル名（`/` を含む場合はそのまま ID として使用）
    /// - Returns: Stellarium からの応答文字列（正常時は通常 "ok"）
    func runScript(
        baseURL: String,
        scriptDirectory: String,
        scriptFile: String
    ) async throws -> String {
        let trimmedFile = scriptFile.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmedFile.isEmpty else {
            throw StellariumClientError.emptyInput("スクリプト名")
        }

        let trimmedDir = scriptDirectory
            .trimmingCharacters(in: .whitespacesAndNewlines)
            .trimmingCharacters(in: CharacterSet(charactersIn: "/"))

        let scriptID: String
        if trimmedFile.contains("/") || trimmedDir.isEmpty {
            scriptID = trimmedFile
        } else {
            scriptID = "\(trimmedDir)/\(trimmedFile)"
        }

        guard let encodedID = scriptID.addingPercentEncoding(withAllowedCharacters: Self.scriptIDAllowed),
              let body = "id=\(encodedID)".data(using: .utf8) else {
            throw StellariumClientError.encodingError
        }

        let url = try endpointURL(baseURL: baseURL, pathComponents: ["api", "scripts", "run"])
        var request = URLRequest(url: url, timeoutInterval: 15.0)
        request.httpMethod = "POST"
        request.setValue("application/x-www-form-urlencoded; charset=utf-8", forHTTPHeaderField: "Content-Type")
        request.httpBody = body

        let data = try await perform(request)
        return String(data: data, encoding: .utf8)?
            .trimmingCharacters(in: .whitespacesAndNewlines) ?? ""
    }

    /// POST /api/scripts/direct で1行スクリプトを即時実行する
    func runDirect(baseURL: String, code: String) async throws -> String {
        let trimmedCode = code.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmedCode.isEmpty else {
            throw StellariumClientError.emptyInput("スクリプトコード")
        }
        // Tcl 版の注意事項と同様、複数行送信による Stellarium クラッシュを防止する
        if trimmedCode.contains("\n") || trimmedCode.contains("\r") {
            throw StellariumClientError.multiLineDirectScript
        }

        guard let encodedCode = trimmedCode.addingPercentEncoding(withAllowedCharacters: Self.formValueAllowed),
              let body = "code=\(encodedCode)".data(using: .utf8) else {
            throw StellariumClientError.encodingError
        }

        let url = try endpointURL(baseURL: baseURL, pathComponents: ["api", "scripts", "direct"])
        var request = URLRequest(url: url, timeoutInterval: 15.0)
        request.httpMethod = "POST"
        request.setValue("application/x-www-form-urlencoded; charset=utf-8", forHTTPHeaderField: "Content-Type")
        request.httpBody = body

        let data = try await perform(request)
        return String(data: data, encoding: .utf8)?
            .trimmingCharacters(in: .whitespacesAndNewlines) ?? ""
    }

    /// GET /api/main/status を取得する
    func fetchStatus(baseURL: String) async throws -> StellariumStatusResponse {
        let url = try endpointURL(baseURL: baseURL, pathComponents: ["api", "main", "status"])
        var request = URLRequest(url: url, timeoutInterval: 5.0)
        request.httpMethod = "GET"

        let data = try await perform(request)
        let rawJSON = String(data: data, encoding: .utf8)
            ?? String(decoding: data, as: UTF8.self)
        // HTML 等の非 JSON 応答を正常扱いしないようオブジェクト形式であることを確認する
        let jsonObject = try JSONSerialization.jsonObject(with: data, options: [])
        guard jsonObject is [String: Any] else {
            throw StellariumClientError.invalidHTTPResponse
        }
        let status = (try? JSONDecoder().decode(StellariumStatus.self, from: data)) ?? .empty
        return StellariumStatusResponse(status: status, rawJSON: rawJSON, fetchedAt: Date())
    }

    /// ISC Info Server（既定 8091）から結果ファイル・list_sky-image.txt 等を GET で取得する
    func fetchInfoServerText(
        stellariumBaseURL: String,
        infoServerPort: UInt16,
        fileName: String
    ) async throws -> String {
        let trimmedBase = stellariumBaseURL
            .trimmingCharacters(in: .whitespacesAndNewlines)
            .trimmingCharacters(in: CharacterSet(charactersIn: "/"))
        guard let baseComponents = URLComponents(string: trimmedBase),
              let host = baseComponents.host,
              !host.isEmpty else {
            throw StellariumClientError.invalidBaseURL(stellariumBaseURL)
        }

        let cleanName = fileName
            .trimmingCharacters(in: .whitespacesAndNewlines)
            .trimmingCharacters(in: CharacterSet(charactersIn: "/"))
        guard !cleanName.isEmpty else {
            throw StellariumClientError.emptyInput("ファイル名")
        }

        var infoComponents = URLComponents()
        infoComponents.scheme = "http"
        infoComponents.host = host
        infoComponents.port = Int(infoServerPort == 0 ? 8091 : infoServerPort)
        infoComponents.path = "/\(cleanName)"

        guard let url = infoComponents.url else {
            throw StellariumClientError.invalidBaseURL("\(host):\(infoServerPort)")
        }

        var request = URLRequest(url: url, timeoutInterval: 5.0)
        request.httpMethod = "GET"

        let data = try await perform(request)
        return String(data: data, encoding: .utf8) ?? String(decoding: data, as: UTF8.self)
    }

    /// HTTP リクエストを実行し、ステータスコード 2xx 以外をエラーとして扱う
    private func perform(_ request: URLRequest) async throws -> Data {
        let (data, response) = try await URLSession.shared.data(for: request)
        guard let httpResponse = response as? HTTPURLResponse else {
            throw StellariumClientError.invalidHTTPResponse
        }
        guard (200...299).contains(httpResponse.statusCode) else {
            let body = String(data: data, encoding: .utf8) ?? ""
            throw StellariumClientError.httpStatusError(code: httpResponse.statusCode, body: body)
        }
        return data
    }

    /// ベース URL を検証し、API パスを安全に結合する
    private func endpointURL(baseURL: String, pathComponents: [String]) throws -> URL {
        let trimmed = baseURL
            .trimmingCharacters(in: .whitespacesAndNewlines)
            .trimmingCharacters(in: CharacterSet(charactersIn: "/"))

        guard let components = URLComponents(string: trimmed),
              let scheme = components.scheme?.lowercased(),
              scheme == "http" || scheme == "https",
              let host = components.host,
              !host.isEmpty,
              var url = components.url else {
            throw StellariumClientError.invalidBaseURL(baseURL)
        }

        for segment in pathComponents {
            url.appendPathComponent(segment)
        }
        return url
    }
}
