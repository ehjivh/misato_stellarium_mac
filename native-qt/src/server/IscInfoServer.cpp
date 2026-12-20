#include "server/IscInfoServer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

namespace isc {
namespace {

constexpr int kMaxRequestBytes = 16 * 1024;
constexpr int kRequestTimeoutMs = 5000;
constexpr int kMinRemoteId = 1;
constexpr int kMaxRemoteId = 9;

QByteArray detectContentType(const QString &filePath)
{
    const QString lower = filePath.toLower();
    if (lower.endsWith(QLatin1String(".json"))) {
        return QByteArrayLiteral("application/json; charset=utf-8");
    }
    if (lower.endsWith(QLatin1String(".html")) || lower.endsWith(QLatin1String(".htm"))) {
        return QByteArrayLiteral("text/html; charset=utf-8");
    }
    return QByteArrayLiteral("text/plain; charset=utf-8");
}

} // namespace

IscInfoServer::IscInfoServer(QObject *parent)
    : QObject(parent)
{
    connect(&server_, &QTcpServer::newConnection, this, &IscInfoServer::onNewConnection);
}

IscInfoServer::~IscInfoServer()
{
    stop();
}

bool IscInfoServer::start(quint16 port,
                          const QString &ioDirectory,
                          QString *errorMessage,
                          const QHostAddress &bindAddress)
{
    stop();

    ioDirectory_ = QDir::cleanPath(ioDirectory);
    if (ioDirectory_.isEmpty()) {
        const QString msg = QStringLiteral("IO ディレクトリが空です。");
        if (errorMessage) *errorMessage = msg;
        emit logMessage(msg);
        return false;
    }

    QDir rootDir(ioDirectory_);
    if (!rootDir.exists() && !rootDir.mkpath(QStringLiteral("."))) {
        const QString msg = QStringLiteral("IO ディレクトリを作成できません: %1").arg(ioDirectory_);
        if (errorMessage) *errorMessage = msg;
        emit logMessage(msg);
        return false;
    }

    canonicalIoRoot_ = QFileInfo(ioDirectory_).canonicalFilePath();
    if (canonicalIoRoot_.isEmpty()) {
        canonicalIoRoot_ = QDir::cleanPath(rootDir.absolutePath());
    }

    cleanupRemoteIds();

    if (!server_.listen(bindAddress, port)) {
        const QString msg = QStringLiteral("ISC Info Server の起動に失敗しました（ポート %1）: %2")
                                .arg(port)
                                .arg(server_.errorString());
        if (errorMessage) *errorMessage = msg;
        emit logMessage(msg);
        return false;
    }

    emit logMessage(QStringLiteral("ISC Info Server 起動: ポート %1 / IO: %2")
                        .arg(server_.serverPort())
                        .arg(canonicalIoRoot_));
    return true;
}

void IscInfoServer::stop()
{
    if (server_.isListening()) {
        server_.close();
    }
    const auto sockets = buffers_.keys();
    for (QTcpSocket *socket : sockets) {
        socket->abort();
        socket->deleteLater();
    }
    buffers_.clear();
}

bool IscInfoServer::isListening() const
{
    return server_.isListening();
}

quint16 IscInfoServer::serverPort() const
{
    return server_.serverPort();
}

QString IscInfoServer::normalizeClientAddress(const QHostAddress &address)
{
    bool converted = false;
    const QHostAddress v4(address.toIPv4Address(&converted));
    if (converted) {
        return v4.toString();
    }
    return address.toString();
}

void IscInfoServer::cleanupRemoteIds()
{
    QDir rootDir(ioDirectory_);
    rootDir.mkpath(QStringLiteral("isc_remote"));
    QDir remoteDir(rootDir.filePath(QStringLiteral("isc_remote")));
    for (int i = kMinRemoteId; i <= kMaxRemoteId; ++i) {
        remoteDir.remove(QString::number(i));
    }
}

QString IscInfoServer::allocateRemoteId(const QString &clientIp)
{
    if (ioDirectory_.isEmpty() || clientIp.trimmed().isEmpty()) {
        return QString();
    }

    QDir rootDir(ioDirectory_);
    rootDir.mkpath(QStringLiteral("isc_remote"));
    const QString remoteDirPath = rootDir.filePath(QStringLiteral("isc_remote"));
    const QString normalizedIp = clientIp.trimmed();

    // 1. 同一 IP に割当済みの ID があればそれを返す
    for (int i = kMinRemoteId; i <= kMaxRemoteId; ++i) {
        const QString filePath = remoteDirPath + QLatin1Char('/') + QString::number(i);
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QString recorded = QString::fromUtf8(file.readLine()).trimmed();
        file.close();
        if (recorded == normalizedIp) {
            return QString::number(i);
        }
    }

    // 2. 空きスロットへ排他作成（NewOnly）で書き込む
    for (int i = kMinRemoteId; i <= kMaxRemoteId; ++i) {
        const QString filePath = remoteDirPath + QLatin1Char('/') + QString::number(i);
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
            continue;
        }
        const QByteArray payload = normalizedIp.toUtf8() + '\n';
        file.write(payload);
        file.close();
        return QString::number(i);
    }

    // 1〜9 がすべて他 IP で使用中
    return QString();
}

bool IscInfoServer::resolveSafeFilePath(const QString &requestTarget, QString *resolvedPath) const
{
    if (canonicalIoRoot_.isEmpty()) {
        return false;
    }

    // クエリ文字列とフラグメントを除去する
    QString rawPath = requestTarget;
    const int queryIdx = rawPath.indexOf(QLatin1Char('?'));
    if (queryIdx >= 0) {
        rawPath = rawPath.left(queryIdx);
    }
    const int hashIdx = rawPath.indexOf(QLatin1Char('#'));
    if (hashIdx >= 0) {
        rawPath = rawPath.left(hashIdx);
    }

    if (!rawPath.startsWith(QLatin1Char('/'))) {
        return false;
    }

    // デコード前後どちらでもトラバーサルや制御文字を弾く
    const QString decoded = QUrl::fromPercentEncoding(rawPath.toUtf8());
    const auto isSuspicious = [](const QString &p) {
        if (p.contains(QChar('\0')) || p.contains(QLatin1Char('\\'))) {
            return true;
        }
        const QStringList segments = p.split(QLatin1Char('/'));
        return segments.contains(QStringLiteral(".."));
    };
    if (isSuspicious(rawPath) || isSuspicious(decoded)) {
        return false;
    }

    QString relative = decoded;
    while (relative.startsWith(QLatin1Char('/'))) {
        relative.remove(0, 1);
    }
    if (relative.isEmpty()) {
        return false;
    }

    const QString candidatePath = QDir(canonicalIoRoot_).filePath(relative);
    const QFileInfo info(candidatePath);
    if (!info.exists() || !info.isFile()) {
        return false;
    }

    const QString canonicalCandidate = info.canonicalFilePath();
    if (canonicalCandidate.isEmpty()) {
        return false;
    }

    QString rootPrefix = canonicalIoRoot_;
    if (!rootPrefix.endsWith(QLatin1Char('/'))) {
        rootPrefix += QLatin1Char('/');
    }
    if (!canonicalCandidate.startsWith(rootPrefix)) {
        return false;
    }

    if (resolvedPath) {
        *resolvedPath = canonicalCandidate;
    }
    return true;
}

void IscInfoServer::onNewConnection()
{
    while (server_.hasPendingConnections()) {
        QTcpSocket *socket = server_.nextPendingConnection();
        buffers_.insert(socket, QByteArray());

        auto *timer = new QTimer(socket);
        timer->setSingleShot(true);
        connect(timer, &QTimer::timeout, socket, [socket]() {
            if (socket->state() == QAbstractSocket::ConnectedState) {
                socket->abort();
            }
        });
        timer->start(kRequestTimeoutMs);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
            onSocketReadyRead(socket);
        });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() {
            buffers_.remove(socket);
            socket->deleteLater();
        });
    }
}

void IscInfoServer::onSocketReadyRead(QTcpSocket *socket)
{
    if (!buffers_.contains(socket)) {
        return;
    }

    QByteArray &buffer = buffers_[socket];
    buffer.append(socket->readAll());

    const int crlfEnd = buffer.indexOf("\r\n\r\n");
    const int lfEnd = buffer.indexOf("\n\n");
    if (crlfEnd < 0 && lfEnd < 0) {
        if (buffer.size() > kMaxRequestBytes) {
            sendResponse(socket, 501, "Not Implemented", "text/plain", "Request too large\r\n");
        }
        return;
    }

    const QByteArray requestData = buffer;
    buffers_.remove(socket);
    handleHttpRequest(socket, requestData);
}

void IscInfoServer::handleHttpRequest(QTcpSocket *socket, const QByteArray &requestData)
{
    const int lineEnd = requestData.indexOf('\n');
    const QByteArray firstLine = (lineEnd >= 0 ? requestData.left(lineEnd) : requestData).trimmed();
    const QList<QByteArray> parts = firstLine.split(' ');

    if (parts.size() < 2) {
        sendResponse(socket, 501, "Not Implemented", "text/plain", "");
        emit logMessage(QStringLiteral("InfoServer 501: 不正なリクエスト行"));
        return;
    }

    const QByteArray method = parts.at(0).trimmed();
    const QString target = QString::fromUtf8(parts.at(1).trimmed());

    if (method != "GET") {
        sendResponse(socket, 501, "Not Implemented", "text/plain", "");
        emit logMessage(QStringLiteral("InfoServer 501: %1 %2").arg(QString::fromLatin1(method), target));
        return;
    }

    if (target == QLatin1String("/")) {
        sendResponse(socket, 200, "OK", "text/plain", "ok\r\n");
        return;
    }

    if (target == QLatin1String("/new_remote_id")) {
        const QString clientIp = normalizeClientAddress(socket->peerAddress());
        const QString assignedId = allocateRemoteId(clientIp);
        const QByteArray body = assignedId.toUtf8() + '\n';
        sendResponse(socket, 200, "OK", "text/plain", body);
        emit logMessage(QStringLiteral("InfoServer 200 GET /new_remote_id -> '%1' (%2)").arg(assignedId, clientIp));
        return;
    }

    QString resolvedPath;
    if (!resolveSafeFilePath(target, &resolvedPath)) {
        sendResponse(socket, 404, "Not Found", "text/plain", "");
        emit logMessage(QStringLiteral("InfoServer 404 GET %1").arg(target));
        return;
    }

    QFile file(resolvedPath);
    if (!file.open(QIODevice::ReadOnly)) {
        sendResponse(socket, 404, "Not Found", "text/plain", "");
        emit logMessage(QStringLiteral("InfoServer 404 読込失敗: %1").arg(target));
        return;
    }

    const QByteArray content = file.readAll();
    file.close();
    sendResponse(socket, 200, "OK", detectContentType(resolvedPath), content);
}

void IscInfoServer::sendResponse(QTcpSocket *socket,
                                 int statusCode,
                                 const QByteArray &reasonPhrase,
                                 const QByteArray &contentType,
                                 const QByteArray &body)
{
    QByteArray response;
    response += "HTTP/1.0 " + QByteArray::number(statusCode) + ' ' + reasonPhrase + "\r\n";
    response += "Server: ISC Info Server\r\n";
    response += "Content-Type: " + contentType + "\r\n";
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "Connection: close\r\n";
    response += "\r\n";
    response += body;

    socket->write(response);
    socket->flush();
    socket->disconnectFromHost();
}

} // namespace isc
