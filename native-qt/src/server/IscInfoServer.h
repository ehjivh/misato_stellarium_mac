#pragma once

#include <QHash>
#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QTcpServer>

class QTcpSocket;

namespace isc {

// Tcl 版 iscserv.tcl（ポート 8091）互換の組み込み HTTP サーバ
class IscInfoServer : public QObject {
    Q_OBJECT

public:
    explicit IscInfoServer(QObject *parent = nullptr);
    ~IscInfoServer() override;

    // 指定ポートで待受を開始する。起動時に <ioDirectory>/isc_remote/1..9 を掃除する。
    bool start(quint16 port,
               const QString &ioDirectory,
               QString *errorMessage = nullptr,
               const QHostAddress &bindAddress = QHostAddress::Any);
    void stop();

    bool isListening() const;
    quint16 serverPort() const;
    QString ioDirectory() const { return ioDirectory_; }

    // IPv4-mapped IPv6（::ffff:x.x.x.x）を IPv4 文字列表記へ揃える
    static QString normalizeClientAddress(const QHostAddress &address);

    // isc_remote/1..9 へクライアント IP を排他割当する（同一 IP は既存 ID を返す）
    QString allocateRemoteId(const QString &clientIp);

    // リクエストパスから IO ディレクトリ配下の安全なファイルパスを解決する
    bool resolveSafeFilePath(const QString &requestTarget, QString *resolvedPath) const;

signals:
    void logMessage(const QString &message);

private:
    void onNewConnection();
    void onSocketReadyRead(QTcpSocket *socket);
    void handleHttpRequest(QTcpSocket *socket, const QByteArray &requestData);
    void cleanupRemoteIds();

    static void sendResponse(QTcpSocket *socket,
                             int statusCode,
                             const QByteArray &reasonPhrase,
                             const QByteArray &contentType,
                             const QByteArray &body);

    QTcpServer server_;
    QString ioDirectory_;
    QString canonicalIoRoot_;
    QHash<QTcpSocket *, QByteArray> buffers_;
};

} // namespace isc
