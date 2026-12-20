#include "server/IscInfoServer.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QHostAddress>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {

struct HttpResponse {
    QByteArray statusLine;
    QByteArray body;
};

HttpResponse sendRawRequest(quint16 port, const QByteArray &rawRequest)
{
    HttpResponse res;
    QTcpSocket socket;
    socket.connectToHost(QHostAddress::LocalHost, port);

    // 同一スレッド上で動く IscInfoServer のイベントループを止めないように非同期待機する
    QElapsedTimer timer;
    timer.start();
    while (socket.state() == QAbstractSocket::ConnectingState && timer.elapsed() < 2000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    if (socket.state() != QAbstractSocket::ConnectedState) {
        return res;
    }

    socket.write(rawRequest);
    socket.flush();

    QByteArray all;
    timer.restart();
    while (timer.elapsed() < 2000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        if (socket.bytesAvailable() > 0) {
            all.append(socket.readAll());
        }
        if (socket.state() == QAbstractSocket::UnconnectedState) {
            all.append(socket.readAll());
            break;
        }
    }

    const int lineEnd = all.indexOf("\r\n");
    if (lineEnd >= 0) {
        res.statusLine = all.left(lineEnd);
    }
    const int headerEnd = all.indexOf("\r\n\r\n");
    if (headerEnd >= 0) {
        res.body = all.mid(headerEnd + 4);
    }
    return res;
}

} // namespace

class TestIscInfoServer : public QObject {
    Q_OBJECT

private slots:
    void endpointsAndSecurity();
    void remoteIdAllocationAndNormalization();
};

void TestIscInfoServer::endpointsAndSecurity()
{
    QTemporaryDir tempRoot;
    QVERIFY(tempRoot.isValid());

    const QString ioDir = tempRoot.filePath(QStringLiteral("io"));
    QDir().mkpath(ioDir + QStringLiteral("/isc_remote"));

    // 起動前ダミーの割当ファイル（起動時に掃除されるべき）
    {
        QFile stale(ioDir + QStringLiteral("/isc_remote/1"));
        QVERIFY(stale.open(QIODevice::WriteOnly));
        stale.write("192.0.2.99\n");
        stale.close();
    }

    // IO ディレクトリ外に秘密ファイル相当を配置（トラバーサル拒否の確認用）
    {
        QFile outside(tempRoot.filePath(QStringLiteral("outside.txt")));
        QVERIFY(outside.open(QIODevice::WriteOnly));
        outside.write("secret-outside");
        outside.close();
    }

    // IO ディレクトリ内に配信対象ファイル（UTF-8 日本語含む）を配置
    const QByteArray sampleContent = QStringLiteral("テスト結果\nOK\n").toUtf8();
    {
        QFile sample(ioDir + QStringLiteral("/sample.txt"));
        QVERIFY(sample.open(QIODevice::WriteOnly));
        sample.write(sampleContent);
        sample.close();
    }

    isc::IscInfoServer server;
    QString errMsg;
    QVERIFY2(server.start(0, ioDir, &errMsg, QHostAddress::LocalHost), qPrintable(errMsg));
    const quint16 port = server.serverPort();
    QVERIFY(port > 0);

    // 起動時に古い isc_remote/1 が掃除されている
    QVERIFY(!QFile::exists(ioDir + QStringLiteral("/isc_remote/1")));

    // GET / -> "ok\r\n"
    {
        const HttpResponse r = sendRawRequest(port, "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r.statusLine.contains("200"));
        QCOMPARE(r.body, QByteArrayLiteral("ok\r\n"));
    }

    // GET /new_remote_id -> 同一 IP では同じ ID ("1\n")
    {
        const HttpResponse r1 = sendRawRequest(port, "GET /new_remote_id HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r1.statusLine.contains("200"));
        QCOMPARE(r1.body, QByteArrayLiteral("1\n"));

        const HttpResponse r2 = sendRawRequest(port, "GET /new_remote_id HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r2.statusLine.contains("200"));
        QCOMPARE(r2.body, QByteArrayLiteral("1\n"));
    }

    // 別 IP として割当すると別 ID ("2") になる
    QCOMPARE(server.allocateRemoteId(QStringLiteral("192.0.2.20")), QStringLiteral("2"));
    QCOMPARE(server.allocateRemoteId(QStringLiteral("192.0.2.20")), QStringLiteral("2"));

    // 正常ファイル配信
    {
        const HttpResponse r = sendRawRequest(port, "GET /sample.txt HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r.statusLine.contains("200"));
        QCOMPARE(r.body, sampleContent);
    }

    // 存在しないファイル -> 404
    {
        const HttpResponse r = sendRawRequest(port, "GET /missing.txt HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r.statusLine.contains("404"));
    }

    // トラバーサル攻撃 -> 404
    {
        const HttpResponse r1 = sendRawRequest(port, "GET /../outside.txt HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r1.statusLine.contains("404"));

        const HttpResponse r2 = sendRawRequest(port, "GET /%2e%2e/outside.txt HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r2.statusLine.contains("404"));

        const HttpResponse r3 = sendRawRequest(port, "GET /sub/../../outside.txt HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r3.statusLine.contains("404"));
    }

    // 非 GET メソッド -> 501
    {
        const HttpResponse r1 = sendRawRequest(port, "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n\r\n");
        QVERIFY(r1.statusLine.contains("501"));

        const HttpResponse r2 = sendRawRequest(port, "PUT /sample.txt HTTP/1.1\r\nHost: localhost\r\nContent-Length: 0\r\n\r\n");
        QVERIFY(r2.statusLine.contains("501"));

        const HttpResponse r3 = sendRawRequest(port, "DELETE / HTTP/1.1\r\nHost: localhost\r\n\r\n");
        QVERIFY(r3.statusLine.contains("501"));
    }
}

void TestIscInfoServer::remoteIdAllocationAndNormalization()
{
    QCOMPARE(isc::IscInfoServer::normalizeClientAddress(QHostAddress(QStringLiteral("::ffff:192.0.2.10"))),
             QStringLiteral("192.0.2.10"));
    QCOMPARE(isc::IscInfoServer::normalizeClientAddress(QHostAddress(QStringLiteral("127.0.0.1"))),
             QStringLiteral("127.0.0.1"));

    QTemporaryDir tempRoot;
    QVERIFY(tempRoot.isValid());
    isc::IscInfoServer server;
    QVERIFY(server.start(0, tempRoot.path(), nullptr, QHostAddress::LocalHost));

    // 1〜9 の排他割当と上限確認
    for (int i = 1; i <= 9; ++i) {
        const QString ip = QStringLiteral("192.0.2.%1").arg(i);
        QCOMPARE(server.allocateRemoteId(ip), QString::number(i));
    }
    // 既存 IP は引き続き同じ ID を返す
    QCOMPARE(server.allocateRemoteId(QStringLiteral("192.0.2.5")), QStringLiteral("5"));
    // 10 台目の別 IP は上限超過で空文字を返す
    QCOMPARE(server.allocateRemoteId(QStringLiteral("192.0.2.100")), QString());
}

QTEST_MAIN(TestIscInfoServer)
#include "test_isc_info_server.moc"
