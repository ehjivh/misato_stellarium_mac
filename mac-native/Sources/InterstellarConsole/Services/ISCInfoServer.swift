import Darwin
import Foundation
import Network

/// ISC Info Server（HTTP 8091）の稼働状態
enum ISCInfoServerState: Equatable, Sendable {
    case stopped
    case starting
    case running(port: UInt16, rootPath: String)
    case failed(String)

    var summaryText: String {
        switch self {
        case .stopped:
            return "停止中"
        case .starting:
            return "起動中..."
        case .running(let port, _):
            return "稼働中 (:\(port))"
        case .failed(let message):
            return "エラー: \(message)"
        }
    }
}

/// iscserv.tcl 互換の簡易 HTTP/1.0 サーバ（既定ポート 8091）
/// - GET /               : 疎通確認（"ok\r\n"）
/// - GET /new_remote_id  : isc_remote/1..9 の排他制御ファイルでリモート ID（1〜9）を割当
/// - GET /<path>         : serverRoot 配下の結果ファイル等をバイナリ透過（CRLF→LF 正規化）で配信
/// - 上記以外のメソッド   : 501 Not Implemented Error
final class ISCInfoServer: @unchecked Sendable {
    private static let maxRequestBytes = 65_536
    private static let crlfDelimiter = Data([0x0D, 0x0A, 0x0D, 0x0A])
    private static let lfDelimiter = Data([0x0A, 0x0A])

    /// すべてのソケット処理・リモート ID 割当を直列化して競合を防ぐ
    private let queue = DispatchQueue(label: "jp.misato.interstellar-console-native.info-server")
    private var listener: NWListener?
    private var serverRootURL: URL?
    private var listeningPort: UInt16 = 8091

    private let onStateChange: @Sendable (ISCInfoServerState) -> Void
    private let onLog: @Sendable (String) -> Void

    init(
        onStateChange: @escaping @Sendable (ISCInfoServerState) -> Void,
        onLog: @escaping @Sendable (String) -> Void
    ) {
        self.onStateChange = onStateChange
        self.onLog = onLog
    }

    deinit {
        listener?.cancel()
    }

    /// サーバを起動する（稼働中の場合は再起動する）
    func start(port: UInt16, rootPath: String) {
        queue.async { [weak self] in
            guard let self = self else { return }
            self.stopOnQueue(emitStoppedState: false)

            guard port > 0, let nwPort = NWEndpoint.Port(rawValue: port) else {
                let message = "無効なポート番号です: \(port)"
                self.onStateChange(.failed(message))
                self.onLog("[8091] \(message)")
                return
            }

            let expandedPath = (rootPath as NSString).expandingTildeInPath
            let trimmedPath = expandedPath.trimmingCharacters(in: .whitespacesAndNewlines)
            guard !trimmedPath.isEmpty else {
                let message = "server_root が空です"
                self.onStateChange(.failed(message))
                self.onLog("[8091] \(message)")
                return
            }

            let rootURL = URL(fileURLWithPath: trimmedPath, isDirectory: true)
            self.serverRootURL = rootURL
            self.listeningPort = port
            self.onStateChange(.starting)

            do {
                try self.prepareRemoteDirectory(rootURL: rootURL)
            } catch {
                // 起動自体は継続せず明示的に失敗を通知（ディレクトリ作成権限不足等）
                let message = "isc_remote 準備に失敗しました: \(error.localizedDescription)"
                self.onStateChange(.failed(message))
                self.onLog("[8091] \(message)")
                return
            }

            do {
                let parameters = NWParameters.tcp
                parameters.allowLocalEndpointReuse = true
                let newListener = try NWListener(using: parameters, on: nwPort)

                newListener.stateUpdateHandler = { [weak self] state in
                    guard let self = self else { return }
                    switch state {
                    case .ready:
                        self.onStateChange(.running(port: port, rootPath: rootURL.path))
                        self.onLog("[8091] ISC Info Server 起動: port=\(port), root=\(rootURL.path)")
                    case .failed(let error):
                        let message = "待ち受け失敗: \(error.localizedDescription)"
                        self.onStateChange(.failed(message))
                        self.onLog("[8091] \(message)")
                        // cancel() で .cancelled が飛び .stopped に上書きされるのを防ぐ
                        self.listener?.stateUpdateHandler = nil
                        self.listener?.newConnectionHandler = nil
                        self.listener?.cancel()
                        self.listener = nil
                    case .cancelled:
                        self.onStateChange(.stopped)
                    case .waiting(let error):
                        self.onLog("[8091] 待機中: \(error.localizedDescription)")
                    default:
                        break
                    }
                }

                newListener.newConnectionHandler = { [weak self] connection in
                    self?.handleNewConnection(connection)
                }

                self.listener = newListener
                newListener.start(queue: self.queue)
            } catch {
                let message = "NWListener 生成に失敗しました: \(error.localizedDescription)"
                self.onStateChange(.failed(message))
                self.onLog("[8091] \(message)")
            }
        }
    }

    /// サーバを停止する
    func stop() {
        queue.async { [weak self] in
            self?.stopOnQueue(emitStoppedState: true)
        }
    }

    private func stopOnQueue(emitStoppedState: Bool) {
        if let existing = listener {
            existing.stateUpdateHandler = nil
            existing.newConnectionHandler = nil
            existing.cancel()
            listener = nil
            onLog("[8091] ISC Info Server を停止しました")
        }
        if emitStoppedState {
            onStateChange(.stopped)
        }
    }

    /// iscserv.tcl と同様、起動時に isc_remote ディレクトリを作成し 1〜9 を掃除する
    private func prepareRemoteDirectory(rootURL: URL) throws {
        let fm = FileManager.default
        let remoteDir = rootURL.appendingPathComponent("isc_remote", isDirectory: true)
        try fm.createDirectory(at: remoteDir, withIntermediateDirectories: true)

        for id in 1...9 {
            let fileURL = remoteDir.appendingPathComponent(String(id), isDirectory: false)
            if fm.fileExists(atPath: fileURL.path) {
                try? fm.removeItem(at: fileURL)
            }
        }
    }

    /// 新規接続の受付とヘッダ受信開始
    private func handleNewConnection(_ connection: NWConnection) {
        connection.start(queue: queue)
        receiveRequest(on: connection, buffer: Data())
    }

    /// HTTP リクエストヘッダ終端（CRLFCRLF / LFLF）まで受信する
    private func receiveRequest(on connection: NWConnection, buffer: Data) {
        connection.receive(minimumIncompleteLength: 1, maximumLength: 16_384) { [weak self] content, _, isComplete, error in
            guard let self = self else {
                connection.cancel()
                return
            }

            if let error = error {
                self.onLog("[8091] 受信エラー: \(error.localizedDescription)")
                connection.cancel()
                return
            }

            var accumulated = buffer
            if let content = content {
                accumulated.append(content)
            }

            let hasHeaderEnd =
                accumulated.range(of: Self.crlfDelimiter) != nil ||
                accumulated.range(of: Self.lfDelimiter) != nil

            if hasHeaderEnd || isComplete || accumulated.count >= Self.maxRequestBytes {
                let clientIP = self.extractClientAddress(from: connection.endpoint)
                let responseData = self.buildResponse(for: accumulated, clientAddress: clientIP)
                self.sendAndClose(responseData, on: connection)
                return
            }

            self.receiveRequest(on: connection, buffer: accumulated)
        }
    }

    /// 応答を送信し、完了後に接続を閉じる（HTTP/1.0）
    private func sendAndClose(_ data: Data, on connection: NWConnection) {
        connection.send(
            content: data,
            contentContext: .finalMessage,
            isComplete: true,
            completion: .contentProcessed { _ in
                connection.cancel()
            }
        )
    }

    /// リクエストを解析して iscserv.tcl 互換の HTTP/1.0 レスポンスを生成する
    private func buildResponse(for requestData: Data, clientAddress: String) -> Data {
        guard !requestData.isEmpty else {
            return makeNotImplementedResponse()
        }

        // ヘッダの1行目（リクエストライン）を取得
        let requestText = String(decoding: requestData, as: UTF8.self)
        let firstLine = requestText
            .split(whereSeparator: { $0 == "\r" || $0 == "\n" })
            .first
            .map { String($0).trimmingCharacters(in: .whitespaces) } ?? ""

        let parts = firstLine.split(separator: " ", omittingEmptySubsequences: true)
        guard parts.count >= 2 else {
            onLog("[8091] 501 ERROR: 不正なリクエストライン '\(firstLine)'")
            return makeNotImplementedResponse()
        }

        let method = String(parts[0])
        let requestPath = String(parts[1])

        guard method == "GET" else {
            onLog("[8091] 501 ERROR: 未対応メソッド '\(method) \(requestPath)'")
            return makeNotImplementedResponse()
        }

        if requestPath == "/" {
            onLog("[8091] 200 GET: info")
            return makeOKResponse(body: Data("ok\r\n".utf8))
        }

        if requestPath == "/new_remote_id" {
            let assignedID = allocateRemoteID(for: clientAddress)
            onLog("[8091] 200 GET: /new_remote_id = \(assignedID) (\(clientAddress))")
            return makeOKResponse(body: Data("\(assignedID)\n".utf8))
        }

        guard let rootURL = serverRootURL,
              let targetURL = resolveFileURL(for: requestPath, rootURL: rootURL) else {
            onLog("[8091] 404 ERROR: '\(requestPath)'")
            return makeNotFoundResponse()
        }

        do {
            let rawData = try Data(contentsOf: targetURL)
            let normalized = normalizeLineEndingsToLF(rawData)
            return makeOKResponse(body: normalized)
        } catch {
            onLog("[8091] 404 ERROR: '\(targetURL.path)'")
            return makeNotFoundResponse()
        }
    }

    /// iscserv.tcl の /new_remote_id と互換な 1〜9 排他割当
    /// 同一 IP が既に登録済みなら同じ ID を再利用し、空きがなければ空文字を返す
    private func allocateRemoteID(for clientAddress: String) -> String {
        guard let rootURL = serverRootURL else {
            return ""
        }

        let remoteDir = rootURL.appendingPathComponent("isc_remote", isDirectory: true)
        try? FileManager.default.createDirectory(at: remoteDir, withIntermediateDirectories: true)

        // 既存スロットの検索
        for id in 1...9 {
            let fileURL = remoteDir.appendingPathComponent(String(id), isDirectory: false)
            if let existing = try? String(contentsOf: fileURL, encoding: .utf8) {
                let firstLine = existing
                    .split(whereSeparator: { $0 == "\r" || $0 == "\n" })
                    .first
                    .map { String($0).trimmingCharacters(in: .whitespaces) } ?? ""
                if firstLine == clientAddress {
                    return String(id)
                }
            }
        }

        // O_CREAT | O_EXCL で原子的に新規スロットを確保
        let payload = Data("\(clientAddress)\n".utf8)
        for id in 1...9 {
            let fileURL = remoteDir.appendingPathComponent(String(id), isDirectory: false)
            let fd = Darwin.open(fileURL.path, O_WRONLY | O_CREAT | O_EXCL, mode_t(0o644))
            if fd >= 0 {
                let writeOK = writeAll(payload, to: fd)
                Darwin.close(fd)
                if writeOK {
                    return String(id)
                }
            }
        }

        return ""
    }

    /// ファイルディスクリプタへ全バイトを確実に書き込む
    private func writeAll(_ data: Data, to fd: Int32) -> Bool {
        let total = data.count
        var written = 0
        return data.withUnsafeBytes { rawBuffer in
            guard let baseAddress = rawBuffer.baseAddress else {
                return total == 0
            }
            while written < total {
                let result = Darwin.write(fd, baseAddress.advanced(by: written), total - written)
                if result <= 0 {
                    return false
                }
                written += result
            }
            return true
        }
    }

    /// serverRoot 外へのパストラバーサルを拒否しつつファイル URL を解決する
    private func resolveFileURL(for requestPath: String, rootURL: URL) -> URL? {
        // クエリ文字列があれば切り離す
        let pathWithoutQuery: String
        if let queryIndex = requestPath.firstIndex(of: "?") {
            pathWithoutQuery = String(requestPath[..<queryIndex])
        } else {
            pathWithoutQuery = requestPath
        }

        guard pathWithoutQuery.hasPrefix("/") else {
            return nil
        }

        let decodedPath = pathWithoutQuery.removingPercentEncoding ?? pathWithoutQuery
        guard !decodedPath.contains("\0") else {
            return nil
        }

        let relativePath = String(decodedPath.dropFirst())
        guard !relativePath.isEmpty, !relativePath.hasPrefix("/") else {
            return nil
        }

        let canonicalRoot = rootURL.standardizedFileURL.resolvingSymlinksInPath()
        let candidate = canonicalRoot
            .appendingPathComponent(relativePath)
            .standardizedFileURL
            .resolvingSymlinksInPath()

        let rootPrefix = canonicalRoot.path.hasSuffix("/") ? canonicalRoot.path : canonicalRoot.path + "/"
        guard candidate.path.hasPrefix(rootPrefix) else {
            return nil
        }

        var isDirectory: ObjCBool = false
        guard FileManager.default.fileExists(atPath: candidate.path, isDirectory: &isDirectory),
              !isDirectory.boolValue else {
            return nil
        }

        return candidate
    }

    /// バイナリ安全に CRLF→LF 変換し、非空かつ末尾改行なしの場合は LF を補う（iscserv.tcl 互換）
    private func normalizeLineEndingsToLF(_ data: Data) -> Data {
        guard !data.isEmpty else {
            return data
        }

        var output = Data()
        output.reserveCapacity(data.count + 1)

        var index = data.startIndex
        while index < data.endIndex {
            let byte = data[index]
            let nextIndex = data.index(after: index)
            if byte == 0x0D && nextIndex < data.endIndex && data[nextIndex] == 0x0A {
                output.append(0x0A)
                index = data.index(after: nextIndex)
            } else {
                output.append(byte)
                index = nextIndex
            }
        }

        if let last = output.last, last != 0x0A {
            output.append(0x0A)
        }
        return output
    }

    /// NWEndpoint からクライアント IP アドレス文字列を取り出す（IPv4-mapped IPv6 は IPv4 に正規化）
    private func extractClientAddress(from endpoint: NWEndpoint) -> String {
        switch endpoint {
        case .hostPort(let host, _):
            switch host {
            case .ipv4(let address):
                let bytes = Array(address.rawValue)
                guard bytes.count == 4 else { return "unknown" }
                return "\(bytes[0]).\(bytes[1]).\(bytes[2]).\(bytes[3])"
            case .ipv6(let address):
                let bytes = Array(address.rawValue)
                if bytes.count == 16 &&
                    bytes[0..<10].allSatisfy({ $0 == 0 }) &&
                    bytes[10] == 0xFF &&
                    bytes[11] == 0xFF {
                    return "\(bytes[12]).\(bytes[13]).\(bytes[14]).\(bytes[15])"
                }
                let raw = address.debugDescription
                if let zoneIndex = raw.firstIndex(of: "%") {
                    return String(raw[..<zoneIndex])
                }
                return raw
            case .name(let hostname, _):
                return hostname
            @unknown default:
                return String(describing: host)
            }
        default:
            return "unknown"
        }
    }

    private func makeOKResponse(body: Data) -> Data {
        var data = Data(
            "HTTP/1.0 200 OK\r\nServer: ISC Info Server\r\nContent-Type: text/plain\r\nContent-Length: \(body.count)\r\n\r\n".utf8
        )
        data.append(body)
        return data
    }

    private func makeNotFoundResponse() -> Data {
        Data("HTTP/1.0 404 Not Found\r\n\r\n".utf8)
    }

    private func makeNotImplementedResponse() -> Data {
        Data("HTTP/1.0 501 Not Implemented Error\r\n\r\n".utf8)
    }
}
