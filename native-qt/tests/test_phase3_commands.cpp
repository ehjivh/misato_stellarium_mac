#include "core/DateMediaCommands.h"

#include <QtTest>

class TestPhase3Commands : public QObject {
    Q_OBJECT

private slots:
    void parseIsoDateTime();
    void adjustLocalDateTime();
    void sanitizeAndSetDateCommand();
    void parseSunPlanetsInfoCsv();
    void parseMoonInfoCsv();
    void evaluateSchedulerFlags();
    void parseUserTimeList();
    void resolveAndParseSkyImageList();
    void skyImageToggleAndRemoveAll();
    void buildInfoServerFileUrl();
};

void TestPhase3Commands::parseIsoDateTime()
{
    const auto p = isc::datemedia::parseIsoDateTime(QStringLiteral("2026-12-20T20:05:09+09:00"));
    QVERIFY(p.valid);
    QCOMPARE(p.date, QStringLiteral("2026-12-20"));
    QCOMPARE(p.time, QStringLiteral("20:05:09"));
    QCOMPARE(p.secondsOfDay, 20 * 3600 + 5 * 60 + 9);

    const auto bc = isc::datemedia::parseIsoDateTime(QStringLiteral("-0050-03-01T00:00:00Z"));
    QVERIFY(bc.valid);
    QCOMPARE(bc.date, QStringLiteral("-0050-03-01"));
    QCOMPARE(bc.time, QStringLiteral("00:00:00"));
    QCOMPARE(bc.secondsOfDay, 0);

    const auto invalid = isc::datemedia::parseIsoDateTime(QStringLiteral("not-a-date"));
    QVERIFY(!invalid.valid);
}

void TestPhase3Commands::adjustLocalDateTime()
{
    // 秒繰り上がりで日またぎ
    const auto carry = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("2026-12-31"), QStringLiteral("23:59:55"), 0, 0, 0, 10);
    QVERIFY(carry.valid);
    QCOMPARE(carry.date, QStringLiteral("2027-01-01"));
    QCOMPARE(carry.time, QStringLiteral("00:00:05"));

    // 秒借り（マイナス）で前日へ
    const auto borrow = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("2027-01-01"), QStringLiteral("00:00:05"), 0, 0, 0, -10);
    QVERIFY(borrow.valid);
    QCOMPARE(borrow.date, QStringLiteral("2026-12-31"));
    QCOMPARE(borrow.time, QStringLiteral("23:59:55"));

    // 閏日 2/29 から +1 年 -> 平年 2/28 へクランプ
    const auto leap = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("2024-02-29"), QStringLiteral("12:00:00"), 1, 0, 0, 0);
    QVERIFY(leap.valid);
    QCOMPARE(leap.date, QStringLiteral("2025-02-28"));

    // 月加算の月末クランプ
    const auto monthClamp = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("2026-01-31"), QStringLiteral("20:00:00"), 0, 1, 0, 0);
    QVERIFY(monthClamp.valid);
    QCOMPARE(monthClamp.date, QStringLiteral("2026-02-28"));

    // 西暦0年以下は 0001-01-01 扱い、年下限1・上限9999クランプ
    const auto bcClamp = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("-0010-05-05"), QStringLiteral("10:00:00"), -10, 0, 0, 0);
    QVERIFY(bcClamp.valid);
    QCOMPARE(bcClamp.date, QStringLiteral("0001-01-01"));

    const auto maxClamp = isc::datemedia::adjustLocalDateTime(
        QStringLiteral("9950-06-15"), QStringLiteral("10:00:00"), 100, 0, 0, 0);
    QVERIFY(maxClamp.valid);
    QCOMPARE(maxClamp.date, QStringLiteral("9999-06-15"));
}

void TestPhase3Commands::sanitizeAndSetDateCommand()
{
    QCOMPARE(isc::datemedia::sanitizeDateInput(QStringLiteral("2026/12/20 abc")),
             QStringLiteral("2026-12-20"));
    QCOMPARE(isc::datemedia::sanitizeTimeInput(QStringLiteral("20-05-09 xyz")),
             QStringLiteral("20:05:09"));
    QCOMPARE(isc::datemedia::buildSetLocalDateTimeCommand(
                 QStringLiteral("2026/12/20"), QStringLiteral("20-05-09")),
             QStringLiteral("core.setDate(\"2026-12-20T20:05:09\",\"local\")"));
}

void TestPhase3Commands::parseSunPlanetsInfoCsv()
{
    const QString csv = QStringLiteral(
        "SunRise,6:5\n"
        "SunSet,16:55\n"
        "AstronomicalDawn,5:25\n"
        "AstronomicalDusk,18:20\n"
        "MercuryRise,5:10\n"
        "MercuryTransit,10:30\n"
        "MercurySet,15:40\n"
        "VenusRise,-\n"
        "VenusTransit,9:00\n"
        "VenusSet,14:00\n"
        "MarsRise,2:00\n"
        "MarsTransit,7:00\n"
        "MarsSet,12:00\n"
        "JupiterRise,17:05\n"
        "JupiterTransit,23:30\n"
        "JupiterSet,6:00\n"
        "SaturnRise,10:00\n"
        "SaturnTransit,15:00\n"
        "SaturnSet,20:00\n"
        "UranusRise,12:00\n"
        "UranusTransit,18:00\n"
        "UranusSet,23:59\n"
        "NeptuneRise,11:00\n"
        "NeptuneTransit,16:30\n"
        "NeptuneSet,22:00\n");
    const auto info = isc::datemedia::parseSunPlanetsInfoCsv(csv);
    QVERIFY(info.hasValidData);
    QCOMPARE(info.sunRise, QStringLiteral("06:05"));
    QCOMPARE(info.sunRiseSeconds, 6 * 3600 + 5 * 60);
    QCOMPARE(info.sunSet, QStringLiteral("16:55"));
    QCOMPARE(info.astronomicalDawn, QStringLiteral("05:25"));
    QCOMPARE(info.astronomicalDusk, QStringLiteral("18:20"));
    QCOMPARE(info.venus.rise, QStringLiteral("--:--"));
    QCOMPARE(info.venus.transit, QStringLiteral("09:00"));
    QCOMPARE(info.jupiter.set, QStringLiteral("06:00"));
    QCOMPARE(info.neptune.set, QStringLiteral("22:00"));

    // すべて "-" の場合はバグ対策として無効扱い（呼び出し側が既存表示を保持）
    const QString allDash = QStringLiteral("SunRise,-\nSunSet,-\nMoonRise,-\n");
    const auto emptyInfo = isc::datemedia::parseSunPlanetsInfoCsv(allDash);
    QVERIFY(!emptyInfo.hasValidData);
}

void TestPhase3Commands::parseMoonInfoCsv()
{
    const QString csv = QStringLiteral(
        "MoonRise,19:4\n"
        "MoonSet,-\n"
        "MoonTransit,1:10\n"
        "MoonAge,14.27\n");
    const auto info = isc::datemedia::parseMoonInfoCsv(csv);
    QVERIFY(info.hasValidTimes);
    QCOMPARE(info.moonRise, QStringLiteral("19:04"));
    QCOMPARE(info.moonSet, QStringLiteral("--:--"));
    QCOMPARE(info.moonTransit, QStringLiteral("01:10"));
    QVERIFY(info.hasValidAge);
    QCOMPARE(info.moonAge, QStringLiteral("14.3"));

    // 3つとも "-" の場合は時刻無効、月齢のみ有効
    const QString allDash = QStringLiteral(
        "MoonRise,-\nMoonSet,-\nMoonTransit,-\nMoonAge,3.5\n");
    const auto dashInfo = isc::datemedia::parseMoonInfoCsv(allDash);
    QVERIFY(!dashInfo.hasValidTimes);
    QVERIFY(dashInfo.hasValidAge);
    QCOMPARE(dashInfo.moonAge, QStringLiteral("3.5"));

    // 非数値の月齢は "-"
    const auto badAge = isc::datemedia::parseMoonInfoCsv(QStringLiteral("MoonAge,N/A\n"));
    QVERIFY(badAge.hasValidAge);
    QCOMPARE(badAge.moonAge, QStringLiteral("-"));
}

void TestPhase3Commands::evaluateSchedulerFlags()
{
    const int dawn = 5 * 3600;
    const int rise = 7 * 3600;
    const int set = 17 * 3600;

    // flagDo = false なら両方 false
    auto d0 = isc::datemedia::evaluateSchedulerFlags(false, true, true, 6 * 3600, rise, set, dawn);
    QVERIFY(!d0.lightMoonPollution);
    QVERIFY(!d0.astronomicalDawn);

    // 薄明境界 dawn <= t <= rise、光害 t < rise
    auto dDawnStart = isc::datemedia::evaluateSchedulerFlags(true, true, true, dawn, rise, set, dawn);
    QVERIFY(dDawnStart.lightMoonPollution);
    QVERIFY(dDawnStart.astronomicalDawn);

    auto dRiseExact = isc::datemedia::evaluateSchedulerFlags(true, true, true, rise, rise, set, dawn);
    QVERIFY(!dRiseExact.lightMoonPollution); // < sunrise なので境界は false
    QVERIFY(dRiseExact.astronomicalDawn);    // <= sunrise なので境界は true

    // 昼間
    auto dNoon = isc::datemedia::evaluateSchedulerFlags(true, true, true, 12 * 3600, rise, set, dawn);
    QVERIFY(!dNoon.lightMoonPollution);
    QVERIFY(!dNoon.astronomicalDawn);

    // 日没境界 sunset < t
    auto dSetExact = isc::datemedia::evaluateSchedulerFlags(true, true, true, set, rise, set, dawn);
    QVERIFY(!dSetExact.lightMoonPollution);
    auto dNight = isc::datemedia::evaluateSchedulerFlags(true, true, true, set + 1, rise, set, dawn);
    QVERIFY(dNight.lightMoonPollution);
    QVERIFY(!dNight.astronomicalDawn);

    // 無効時刻（-1）は false
    auto dInvalid = isc::datemedia::evaluateSchedulerFlags(true, true, true, 20 * 3600, -1, set, dawn);
    QVERIFY(!dInvalid.lightMoonPollution);
    QVERIFY(!dInvalid.astronomicalDawn);
}

void TestPhase3Commands::parseUserTimeList()
{
    const QString text = QStringLiteral(
        "# List of Start Time\r\n"
        "\r\n"
        "now\n"
        "12:00\n"
        "25:65\n"
        "19:30\n");
    const auto list = isc::datemedia::parseUserTimeList(text);
    QCOMPARE(list.size(), 4);
    QVERIFY(list.at(0).isNow);
    QCOMPARE(list.at(0).label, QStringLiteral("NOW"));
    QCOMPARE(list.at(0).timeValue, QStringLiteral("-"));
    QCOMPARE(list.at(1).timeValue, QStringLiteral("12:00"));
    QCOMPARE(list.at(2).timeValue, QStringLiteral("01:05"));
    QCOMPARE(list.at(3).timeValue, QStringLiteral("19:30"));

    // 空の場合は既定（NOW, 20:00）
    const auto fallback = isc::datemedia::parseUserTimeList(QStringLiteral("# only comment\n"));
    QCOMPARE(fallback.size(), 2);
    QVERIFY(fallback.at(0).isNow);
    QCOMPARE(fallback.at(1).timeValue, QStringLiteral("20:00"));
}

void TestPhase3Commands::resolveAndParseSkyImageList()
{
    QCOMPARE(isc::datemedia::resolveSkyImagePath(
                 QStringLiteral("attention.png"), QStringLiteral("interstellar-console/")),
             QStringLiteral("interstellar-console/media/attention.png"));
    QCOMPARE(isc::datemedia::resolveSkyImagePath(
                 QStringLiteral(R"(C:\my_images\M31.png)"), QStringLiteral("interstellar-console")),
             QStringLiteral("C:/my_images/M31.png"));
    QCOMPARE(isc::datemedia::resolveSkyImagePath(
                 QStringLiteral("/opt/images/saturn.png"), QStringLiteral("interstellar-console")),
             QStringLiteral("/opt/images/saturn.png"));

    const QString csv = QStringLiteral(
        "# comment\n"
        "short,only,four,cols\n"
        "ATTENTION, attention.png, AzAlt, 0,35, 3200, 0, 2.5, -14\n"
        "Saturn View, naoj_saturn-view.gif, AzAlt, 90,35, 6400\n"
        "Inner Planets 02,mitaka-planetary-orbits_svw_earth.gif, AzAlt, 0,30, 5600, -3.0\n");
    const auto list = isc::datemedia::parseSkyImageList(csv, QStringLiteral("interstellar-console"));
    QCOMPARE(list.size(), 3);

    QCOMPARE(list.at(0).id, QStringLiteral("ATTENTION"));
    QCOMPARE(list.at(0).resolvedPath, QStringLiteral("interstellar-console/media/attention.png"));
    QCOMPARE(list.at(0).rotation, QStringLiteral("0"));
    QCOMPARE(list.at(0).minRes, QStringLiteral("2.5"));
    QCOMPARE(list.at(0).maxBright, QStringLiteral("-14"));

    QCOMPARE(list.at(1).id, QStringLiteral("Saturn View"));
    QCOMPARE(list.at(1).rotation, QStringLiteral("0"));
    QCOMPARE(list.at(1).minRes, QStringLiteral("2.5"));
    QCOMPARE(list.at(1).maxBright, QStringLiteral("-14"));

    QCOMPARE(list.at(2).rotation, QStringLiteral("-3.0"));
    QCOMPARE(list.at(2).minRes, QStringLiteral("2.5"));
    QCOMPARE(list.at(2).maxBright, QStringLiteral("-14"));

    QCOMPARE(isc::datemedia::buildLoadSkyImageCommand(list.at(0)),
             QStringLiteral("core.loadSkyImage(\"ATTENTION\",\"interstellar-console/media/attention.png\",0,35,3200,0,2.5,-14,true,\"AzAlt\")"));
    QCOMPARE(isc::datemedia::buildRemoveSkyImageCommand(QStringLiteral("ATTENTION")),
             QStringLiteral("core.removeSkyImage(\"ATTENTION\")"));
}

void TestPhase3Commands::skyImageToggleAndRemoveAll()
{
    const QString csv = QStringLiteral(
        "A, a.png, AzAlt, 0, 30, 100\n"
        "B, b.png, AzAlt, 10, 30, 100\n"
        "C, c.png, AzAlt, 20, 30, 100\n");
    const auto entries = isc::datemedia::parseSkyImageList(csv, QStringLiteral("isc"));
    QVector<bool> checked = {true, false, true};

    // Solo ON で B を選択 -> 既存最初の A を remove -> B を load -> 残りの C を remove
    const QStringList soloCmds = isc::datemedia::buildSkyImageToggleCommands(entries, checked, 1, true, true);
    QCOMPARE(soloCmds.size(), 3);
    QVERIFY(soloCmds.at(0).startsWith(QStringLiteral("core.removeSkyImage(\"A\")")));
    QVERIFY(soloCmds.at(1).startsWith(QStringLiteral("core.loadSkyImage(\"B\"")));
    QVERIFY(soloCmds.at(2).startsWith(QStringLiteral("core.removeSkyImage(\"C\")")));
    QCOMPARE(checked, (QVector<bool>{false, true, false}));

    // 全Off
    checked = {true, true, false};
    const QStringList offCmds = isc::datemedia::buildRemoveAllSkyImagesCommands(entries, checked);
    QCOMPARE(offCmds.size(), 2);
    QCOMPARE(checked, (QVector<bool>{false, false, false}));
}

void TestPhase3Commands::buildInfoServerFileUrl()
{
    QCOMPARE(isc::datemedia::buildInfoServerFileUrl(
                 QStringLiteral("http://192.0.2.5:8090/"), 8091, QStringLiteral("_tmp_MoonTime.isc.txt"))
                 .toString(),
             QStringLiteral("http://192.0.2.5:8091/_tmp_MoonTime.isc.txt"));
    QCOMPARE(isc::datemedia::buildInfoServerFileUrl(
                 QStringLiteral("localhost"), 8095, QStringLiteral("/list_sky-image.txt"))
                 .toString(),
             QStringLiteral("http://localhost:8095/list_sky-image.txt"));
}

QTEST_MAIN(TestPhase3Commands)
#include "test_phase3_commands.moc"
