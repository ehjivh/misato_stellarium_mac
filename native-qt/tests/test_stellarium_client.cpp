#include "network/StellariumClient.h"

#include <QtTest>

class TestStellariumClient : public QObject {
    Q_OBJECT

private slots:
    void urlBuilders();
    void runScriptBodyEncoding();
    void directScriptBodyEncoding();
    void validateDirectLine();
    void scriptFileDetection();
    void parseMainStatus();
};

void TestStellariumClient::urlBuilders()
{
    QCOMPARE(isc::stellarium::buildStatusUrl(QStringLiteral("localhost"), 8090).toString(),
             QStringLiteral("http://localhost:8090/api/main/status"));
    QCOMPARE(isc::stellarium::buildRunScriptUrl(QStringLiteral("http://192.0.2.10/"), 8095).toString(),
             QStringLiteral("http://192.0.2.10:8095/api/scripts/run"));
    QCOMPARE(isc::stellarium::buildDirectScriptUrl(QStringLiteral("127.0.0.1"), 8090).toString(),
             QStringLiteral("http://127.0.0.1:8090/api/scripts/direct"));
}

void TestStellariumClient::runScriptBodyEncoding()
{
    // scriptDir が結合され、スラッシュは Tcl 版送信形式に合わせてそのまま送る
    QCOMPARE(isc::stellarium::buildRunScriptBody(QStringLiteral("interstellar-console"),
                                                 QStringLiteral("setCardinal.ssc")),
             QByteArrayLiteral("id=interstellar-console/setCardinal.ssc"));

    // すでに相対パスを含む場合は scriptDir を二重付与しない
    QCOMPARE(isc::stellarium::buildRunScriptBody(QStringLiteral("interstellar-console"),
                                                 QStringLiteral("custom/foo.ssc")),
             QByteArrayLiteral("id=custom/foo.ssc"));

    // scriptDir 末尾スラッシュを正規化
    QCOMPARE(isc::stellarium::buildRunScriptBody(QStringLiteral("isc/"),
                                                 QStringLiteral("unsetFlagGridLines.ssc")),
             QByteArrayLiteral("id=isc/unsetFlagGridLines.ssc"));
}

void TestStellariumClient::directScriptBodyEncoding()
{
    const QByteArray encoded = isc::stellarium::buildDirectScriptBody(
        QStringLiteral("core.selectObjectByName(\"ベガ+1&2=3\", true)"));

    QVERIFY(encoded.startsWith("code="));
    // +, &, =, 空白, 日本語がそのまま残らずパーセントエンコードされていること
    QVERIFY(!encoded.contains('+'));
    QVERIFY(!encoded.contains('&'));
    QVERIFY(!encoded.contains(' '));
    QCOMPARE(encoded.count('='), 1);

    const QString decoded = QUrl::fromPercentEncoding(encoded.mid(5));
    QCOMPARE(decoded, QStringLiteral("core.selectObjectByName(\"ベガ+1&2=3\", true)"));
}

void TestStellariumClient::validateDirectLine()
{
    QString reason;
    QVERIFY(isc::stellarium::validateDirectCodeLine(
        QStringLiteral("ConstellationMgr.setFlagLines(true)"), &reason));

    QVERIFY(!isc::stellarium::validateDirectCodeLine(QStringLiteral("   "), &reason));
    QVERIFY(!reason.isEmpty());

    reason.clear();
    QVERIFY(!isc::stellarium::validateDirectCodeLine(QStringLiteral("a();\nb();"), &reason));
    QVERIFY(reason.contains(QStringLiteral("複数行")));

    reason.clear();
    QVERIFY(!isc::stellarium::validateDirectCodeLine(QStringLiteral("a();\r\nb();"), &reason));
    QVERIFY(!reason.isEmpty());
}

void TestStellariumClient::scriptFileDetection()
{
    QVERIFY(isc::stellarium::isScriptFileName(QStringLiteral("setCardinal.ssc")));
    QVERIFY(isc::stellarium::isScriptFileName(QStringLiteral("setCardinal.SSC ")));
    QVERIFY(!isc::stellarium::isScriptFileName(QStringLiteral("ConstellationMgr.setFlagLines(true)")));
}

void TestStellariumClient::parseMainStatus()
{
    const QByteArray json = R"({
        "time": {
            "local": "2026-12-20T20:00:00+09:00",
            "utc": "2026-12-20T11:00:00Z"
        },
        "location": {
            "name": "Misato Observatory",
            "planet": "Earth",
            "latitude": 34.1919,
            "longitude": 135.1899,
            "altitude": 420
        },
        "selectioninfo": "<h2>Vega (&alpha; Lyr)</h2><br>等級: 0.03"
    })";

    const isc::MainStatusSummary summary = isc::stellarium::parseMainStatusJson(json);
    QVERIFY(summary.valid);
    QCOMPARE(summary.localTime, QStringLiteral("2026-12-20T20:00:00+09:00"));
    QCOMPARE(summary.utcTime, QStringLiteral("2026-12-20T11:00:00Z"));
    QCOMPARE(summary.locationName, QStringLiteral("Misato Observatory"));
    QCOMPARE(summary.planet, QStringLiteral("Earth"));
    QVERIFY(summary.hasLocationCoords);
    QCOMPARE(summary.latitude, 34.1919);
    QCOMPARE(summary.longitude, 135.1899);
    QCOMPARE(summary.altitude, 420.0);
    QCOMPARE(summary.selectedObjectTitle, QStringLiteral("Vega (&alpha; Lyr)"));
    QVERIFY(summary.selectionInfoPlain.contains(QStringLiteral("等級: 0.03")));

    const isc::MainStatusSummary broken = isc::stellarium::parseMainStatusJson(QByteArrayLiteral("{broken"));
    QVERIFY(!broken.valid);
    QVERIFY(!broken.parseError.isEmpty());
}

QTEST_MAIN(TestStellariumClient)
#include "test_stellarium_client.moc"
