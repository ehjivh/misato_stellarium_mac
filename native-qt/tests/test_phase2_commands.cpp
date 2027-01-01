#include "core/StellariumCommands.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class TestPhase2Commands : public QObject {
    Q_OBJECT

private slots:
    void formatSelectionInfoHtml();
    void parseObjectListText();
    void resolveAndLoadDataFile();
    void parseKeyValueCsvAndStarLabels();
    void constellationCommands();
    void asterismCommands();
    void numericAndCommandBuilders();
};

void TestPhase2Commands::formatSelectionInfoHtml()
{
    const QString html = QStringLiteral(
        "<h2>Vega (&alpha; Lyr)</h2><br/>"
        "赤緯: +38&deg;47&prime;01&Prime; (&delta;) &amp; &phi;<hr>"
        "<p>等級: 0.03<sup>m</sup><sub>V</sub> &nbsp; &lt;test&gt; &#176; &#x03B1;</p>\r\n"
        "<br><br><br>末尾   ");

    const QString formatted = isc::commands::formatSelectionInfoHtml(html);
    const QString expectedHr(67, QLatin1Char('-'));

    QVERIFY(formatted.contains(QStringLiteral("Vega (α Lyr)")));
    QVERIFY(formatted.contains(QStringLiteral("赤緯: +38°47′01″ (δ) & φ")));
    QVERIFY(formatted.contains(expectedHr));
    QVERIFY(formatted.contains(QStringLiteral("等級: 0.03^m_V   <test> ° α")));
    QVERIFY(!formatted.contains(QStringLiteral("<h2>")));
    QVERIFY(!formatted.contains(QStringLiteral("<br")));
    QVERIFY(!formatted.contains(QStringLiteral("&alpha;")));
    QVERIFY(!formatted.contains(QStringLiteral("\n\n\n")));
    QVERIFY(formatted.endsWith(QStringLiteral("末尾")));
}

void TestPhase2Commands::parseObjectListText()
{
    const QString content = QStringLiteral(
        "# コメント行\r\n"
        "\r\n"
        "オリオン大星雲, M42\r\n"
        "-\n"
        "M31\n"
        "  スバル ,  M45  \n");

    const auto entries = isc::commands::parseObjectListText(content);
    QCOMPARE(entries.size(), 4);

    QCOMPARE(entries.at(0).label, QStringLiteral("オリオン大星雲"));
    QCOMPARE(entries.at(0).target, QStringLiteral("M42"));
    QVERIFY(!entries.at(0).isSpacer);

    QVERIFY(entries.at(1).isSpacer);

    QCOMPARE(entries.at(2).label, QStringLiteral("M31"));
    QCOMPARE(entries.at(2).target, QStringLiteral("M31"));
    QVERIFY(!entries.at(2).isSpacer);

    QCOMPARE(entries.at(3).label, QStringLiteral("スバル"));
    QCOMPARE(entries.at(3).target, QStringLiteral("M45"));
    QVERIFY(!entries.at(3).isSpacer);
}

void TestPhase2Commands::resolveAndLoadDataFile()
{
    QTemporaryDir dir1;
    QTemporaryDir dir2;
    QVERIFY(dir1.isValid());
    QVERIFY(dir2.isValid());

    const QString fileInDir1 = QDir(dir1.path()).filePath(QStringLiteral("objects_spring.txt"));
    const QString fileInDir2 = QDir(dir2.path()).filePath(QStringLiteral("objects_spring.txt"));

    {
        QFile f(fileInDir1);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("M104,M104\n");
    }
    {
        QFile f(fileInDir2);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("M87,M87\n");
    }

    const QString resolved = isc::commands::resolveDataFile(
        QStringLiteral("objects_spring.txt"), {dir1.path(), dir2.path()});
    QCOMPARE(resolved, fileInDir1);

    const QString missing = isc::commands::resolveDataFile(
        QStringLiteral("objects_missing.txt"), {dir1.path(), dir2.path()});
    QVERIFY(missing.isEmpty());

    QVector<isc::commands::ObjectListEntry> loaded;
    QVERIFY(isc::commands::loadObjectListFile(resolved, &loaded));
    QCOMPARE(loaded.size(), 1);
    QCOMPARE(loaded.at(0).label, QStringLiteral("M104"));
    QCOMPARE(loaded.at(0).target, QStringLiteral("M104"));
}

void TestPhase2Commands::parseKeyValueCsvAndStarLabels()
{
    const QString csv = QStringLiteral(
        "# ラベルID\n"
        "Polaris,1\n"
        "Polaris.ja,2\n"
        "Polaris.ja^,3\n"
        "Polaris.en,4\n"
        "Vega.ja,10\n");
    const QMap<QString, QString> ids = isc::commands::parseKeyValueCsv(csv);
    QCOMPARE(ids.size(), 5);
    QCOMPARE(ids.value(QStringLiteral("Polaris.ja^")), QStringLiteral("3"));

    // KANA は .ja^ を優先し、事前に全バリアントを false にする
    const QStringList kanaCmds = isc::commands::buildStarLabelCommands(
        ids, {QStringLiteral("Polaris")}, true, QStringLiteral("KANA"));
    QVERIFY(kanaCmds.contains(QStringLiteral("LabelMgr.setLabelShow(1,false)")));
    QVERIFY(kanaCmds.contains(QStringLiteral("LabelMgr.setLabelShow(2,false)")));
    QVERIFY(kanaCmds.contains(QStringLiteral("LabelMgr.setLabelShow(3,false)")));
    QVERIFY(kanaCmds.contains(QStringLiteral("LabelMgr.setLabelShow(4,false)")));
    QVERIFY(kanaCmds.contains(QStringLiteral("LabelMgr.setLabelShow(3,true)")));
    QCOMPARE(kanaCmds.last(), QStringLiteral("LabelMgr.setLabelShow(3,true)"));

    // ja_JP は .ja を優先
    const QStringList jaCmds = isc::commands::buildStarLabelCommands(
        ids, {QStringLiteral("Polaris")}, true, QStringLiteral("ja_JP"));
    QCOMPARE(jaCmds.last(), QStringLiteral("LabelMgr.setLabelShow(2,true)"));

    // en_US は .en を優先
    const QStringList enCmds = isc::commands::buildStarLabelCommands(
        ids, {QStringLiteral("Polaris")}, true, QStringLiteral("en_US"));
    QCOMPARE(enCmds.last(), QStringLiteral("LabelMgr.setLabelShow(4,true)"));

    // Off は true 命令を含まない
    const QStringList offCmds = isc::commands::buildStarLabelCommands(
        ids, {QStringLiteral("Polaris")}, false, QStringLiteral("ja_JP"));
    for (const QString &cmd : offCmds) {
        QVERIFY(cmd.endsWith(QStringLiteral(",false)")));
    }

    QCOMPARE(isc::commands::starLabelGroupKeys(QStringLiteral("solarsystem")).size(), 11);
    QCOMPARE(isc::commands::starLabelGroupKeys(QStringLiteral("winter")).size(), 11);
}

void TestPhase2Commands::constellationCommands()
{
    // v25+ では英語名変換
    const QStringList uma = isc::commands::buildConstellationCommands(
        {QStringLiteral("Ursa Major")}, true, 25);
    QCOMPARE(uma, QStringList{QStringLiteral("ConstellationMgr.selectConstellation(\"Great Bear\")")});

    // Bootes は Boötes と Bootes の 2 命令
    const QStringList boo = isc::commands::buildConstellationCommands(
        {QStringLiteral("Bootes")}, true, 25);
    QCOMPARE(boo.size(), 2);
    QCOMPARE(boo.at(0), QString::fromUtf8("ConstellationMgr.selectConstellation(\"Bo\xC3\xB6tes\")"));
    QCOMPARE(boo.at(1), QStringLiteral("ConstellationMgr.selectConstellation(\"Bootes\")"));

    // アルゴ船座は 4 星座
    const QStringList argo = isc::commands::buildConstellationCommands(
        {QStringLiteral("Carina"), QStringLiteral("Puppis"),
         QStringLiteral("Vela"), QStringLiteral("Pyxis")},
        false, 25);
    QCOMPARE(argo.size(), 4);
    QCOMPARE(argo.at(0), QStringLiteral("ConstellationMgr.deselectConstellation(\"Keel\")"));
    QCOMPARE(argo.at(1), QStringLiteral("ConstellationMgr.deselectConstellation(\"Stern\")"));
    QCOMPARE(argo.at(2), QStringLiteral("ConstellationMgr.deselectConstellation(\"Sails\")"));
    QCOMPARE(argo.at(3), QStringLiteral("ConstellationMgr.deselectConstellation(\"Mariner Compass\")"));

    // v24 以前はネイティブ名そのまま
    const QStringList legacy = isc::commands::buildConstellationCommands(
        {QStringLiteral("Ursa Major")}, true, 24);
    QCOMPARE(legacy, QStringList{QStringLiteral("ConstellationMgr.selectConstellation(\"Ursa Major\")")});
}

void TestPhase2Commands::asterismCommands()
{
    const QStringList onCmds = isc::commands::buildAsterismCommands(
        QStringLiteral("Big Dipper (Plough)"), true);
    QCOMPARE(onCmds.size(), 3);
    QCOMPARE(onCmds.at(0), QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"));
    QCOMPARE(onCmds.at(1), QStringLiteral("AsterismMgr.selectAsterism(\"Big Dipper (Plough)\")"));
    QCOMPARE(onCmds.at(2), QStringLiteral("AsterismMgr.setFlagLines(true)"));

    const QStringList offCmds = isc::commands::buildAsterismCommands(
        QStringLiteral("Teapot"), false);
    QCOMPARE(offCmds.size(), 2);
    QCOMPARE(offCmds.at(0), QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"));
    QCOMPARE(offCmds.at(1), QStringLiteral("AsterismMgr.deselectAsterism(\"Teapot\")"));
}

void TestPhase2Commands::numericAndCommandBuilders()
{
    QCOMPARE(isc::commands::buildMoveToAltAziCommand(90.0, -10.0, 0.0),
             QStringLiteral("core.moveToAltAzi(\"89.99999\",\"350.00\",0.0)"));
    QCOMPARE(isc::commands::buildMoveToAltAziCommand(45.5, 370.0, 0.0),
             QStringLiteral("core.moveToAltAzi(\"45.500\",\"10.00\",0.0)"));

    QCOMPARE(isc::commands::wrapLongitude(185.0), -175.0);
    QCOMPARE(isc::commands::wrapLongitude(-185.0), 175.0);

    QCOMPARE(isc::commands::stepMinFps(1.0, 1.0), 2.0);
    QCOMPARE(isc::commands::stepMinFps(2.0, 1.0), 4.0);
    QCOMPARE(isc::commands::stepMinFps(4.0, -1.0), 2.0);
    QCOMPARE(isc::commands::stepMinFps(2.0, -1.0), 1.0);
    QCOMPARE(isc::commands::stepMinFps(1.0, -1.0), 1.0);

    QCOMPARE(isc::commands::adjustMultiplied(4.0, 2.0, 1.0, 128.0), 8.0);
    QCOMPARE(isc::commands::adjustMultiplied(128.0, 2.0, 1.0, 128.0), 128.0);
    QCOMPARE(isc::commands::adjustMultiplied(1.0, 0.5, 1.0, 128.0), 1.0);

    QCOMPARE(isc::commands::buildCatalogFilterCommand(true, false, true),
             QStringLiteral("NebulaMgr.setCatalogFilters(5)"));

    QString effectiveLang;
    const QStringList langCmds = isc::commands::buildAppLanguageCommands(
        QStringLiteral("KANA"), true, QStringLiteral("en_US"), &effectiveLang);
    QCOMPARE(effectiveLang, QStringLiteral("ja_JP"));
    QCOMPARE(langCmds, (QStringList{
        QStringLiteral("core.setAppLanguage(\"ja_JP\")"),
        QStringLiteral("updateCardinal.ssc")
    }));

    const QStringList guiOff = isc::commands::buildGuiInfoCommands(QStringLiteral("Off"));
    QCOMPARE(guiOff.size(), 5);
    QCOMPARE(guiOff.last(), QStringLiteral("core.setSelectedObjectInfo(\"None\")"));

    const QStringList guiInfo3 = isc::commands::buildGuiInfoCommands(QStringLiteral("3"));
    QCOMPARE(guiInfo3.size(), 5);
    QCOMPARE(guiInfo3.last(), QStringLiteral("core.setSelectedObjectInfo(\"AllInfo\")"));

    const QStringList domeZoom = isc::commands::buildDsoZoomCommands(QStringLiteral("0.3"), true);
    QCOMPARE(domeZoom.size(), 3);
    QCOMPARE(domeZoom.last(), QStringLiteral("moveZoomToSelectedFov0.3.ssc"));

    const QStringList naviZoom = isc::commands::buildDsoZoomCommands(QStringLiteral("8"), false);
    QCOMPARE(naviZoom, QStringList{QStringLiteral("moveZoomToSelectedFov8.ssc")});

    QCOMPARE(isc::commands::buildSelectObjectCommand(QStringLiteral(" M42 ")),
             QStringLiteral("core.selectObjectByName(\"M42\",true)"));
    QCOMPARE(isc::commands::buildSetDateCommand(QStringLiteral("2026-12-20T20:00:00")),
             QStringLiteral("core.setDate(\"2026-12-20T20:00:00\",\"local\")"));
    QCOMPARE(isc::commands::buildSetObserverLocationCommand(
                 QStringLiteral("135.18989563"), QStringLiteral("34.19189835"),
                 QStringLiteral("0"), QStringLiteral("Earth")),
             QStringLiteral("core.setObserverLocation(135.18989563,34.19189835,0,0.0,\"Our Observatory\",\"Earth\")"));

    QVERIFY(isc::commands::isHttpUrl(QStringLiteral("https://stellarium.org/doc/head/scripting.html")));
    QVERIFY(isc::commands::isHttpUrl(QStringLiteral("http://example.com")));
    QVERIFY(!isc::commands::isHttpUrl(QStringLiteral("setCardinal.ssc")));
}

QTEST_MAIN(TestPhase2Commands)
#include "test_phase2_commands.moc"
