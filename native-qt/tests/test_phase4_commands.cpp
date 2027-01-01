#include "core/AppSettings.h"
#include "core/LaunchMode.h"
#include "core/Phase4Commands.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <limits>

class TestPhase4Commands : public QObject {
    Q_OBJECT

private slots:
    void parseInitialSettingsAndVersion();
    void prepareConfigIniMissingOnlyAndIdempotent();
    void prepareConfigIniMajorVersionOrbitColors();
    void prepareConfigIniFlagSaveAppLanguage();
    void evaluateSchedulerTickPhases();
    void parseBlackMaskSpecValidation();
    void parseDateMonitorConfigAndIgnoreSource();
    void parseHostListTextStrictPorts();
    void parseRemoteIdResponseValidation();
    void domeAzimuthAndDuration();
    void parseClockModeValues();
    void uiTranslationRoundTrip();
    void osCommandSpecs();
    void launchArgumentsPhase4();
    void appSettingsPhase4DefaultsAndRoundTrip();
};

void TestPhase4Commands::parseInitialSettingsAndVersion()
{
    const auto defaults = isc::phase4::parseInitialSettingsText(QString());
    QCOMPARE(defaults.appLanguage, QStringLiteral("system"));
    QVERIFY(!defaults.flagSaveAppLanguage);
    QCOMPARE(defaults.skyCulture, QStringLiteral("japanese_misato-art"));

    const QString csv = QStringLiteral(
        "# comment\n"
        "AppLanguage, ja_JP\n"
        "FlagSaveAppLanguage, TRUE\n"
        "SkyCulture, western\n");
    const auto parsed = isc::phase4::parseInitialSettingsText(csv);
    QCOMPARE(parsed.appLanguage, QStringLiteral("ja_JP"));
    QVERIFY(parsed.flagSaveAppLanguage);
    QCOMPARE(parsed.skyCulture, QStringLiteral("western"));

    QCOMPARE(isc::phase4::extractStellariumMajorVersion(QStringLiteral("25.4-qt5")), 25);
    QCOMPARE(isc::phase4::extractStellariumMajorVersion(QStringLiteral("0.22.2")), 0);
    QCOMPARE(isc::phase4::extractStellariumMajorVersion(QStringLiteral("unknown")), -1);
    QCOMPARE(isc::phase4::extractStellariumMajorVersion(QStringLiteral("")), -1);
}

void TestPhase4Commands::prepareConfigIniMissingOnlyAndIdempotent()
{
    const QString existing = QStringLiteral(
        "[main]\n"
        "version = 25.4\n"
        "custom_key = keep_me\n"
        "\n"
        "[plugins_load_at_startup]\n"
        "RemoteControl = true\n"
        "\n"
        "[RemoteControl]\n"
        "autostart = true\n");

    isc::phase4::InitialSettingsValues init;
    const auto first = isc::phase4::prepareConfigIni(existing, init);
    QVERIFY(first.changed);
    QCOMPARE(first.stellariumVersion, QStringLiteral("25.4"));
    QCOMPARE(first.stellariumMajorVersion, 25);
    // 既存行を書き換えていないこと
    QVERIFY(first.outputText.startsWith(existing));
    // 不足していた項目だけ追記されていること
    QCOMPARE(first.appendedItems.size(), 2);
    QVERIFY(first.outputText.contains(QStringLiteral("enable_cors = true")));
    QVERIFY(first.outputText.contains(QStringLiteral("sky_culture = japanese_misato-art")));
    QVERIFY(!first.outputText.contains(QStringLiteral("earth_orbit_color")));

    // 2 回目適用は冪等（変更なし・同一テキスト）
    const auto second = isc::phase4::prepareConfigIni(first.outputText, init);
    QVERIFY(!second.changed);
    QCOMPARE(second.outputText, first.outputText);
    QVERIFY(second.appendedItems.isEmpty());
}

void TestPhase4Commands::prepareConfigIniMajorVersionOrbitColors()
{
    isc::phase4::InitialSettingsValues init;

    // major < 25 なら軌道色 9 件を追記
    const QString oldIni = QStringLiteral("[main]\nversion = 24.3\n");
    const auto oldRes = isc::phase4::prepareConfigIni(oldIni, init);
    QVERIFY(oldRes.changed);
    QCOMPARE(oldRes.stellariumMajorVersion, 24);
    QVERIFY(oldRes.outputText.contains(QStringLiteral("[color]")));
    QVERIFY(oldRes.outputText.contains(QStringLiteral("earth_orbit_color")));
    QVERIFY(oldRes.outputText.contains(QStringLiteral("venus_orbit_color")));
    QCOMPARE(oldRes.outputText.count(QStringLiteral("_orbit")), 9);
    // 冪等確認
    const auto oldSecond = isc::phase4::prepareConfigIni(oldRes.outputText, init);
    QVERIFY(!oldSecond.changed);
    QCOMPARE(oldSecond.outputText, oldRes.outputText);

    // バージョン不明（major == -1）では軌道色を追記しない
    const auto unkRes = isc::phase4::prepareConfigIni(QString(), init);
    QCOMPARE(unkRes.stellariumVersion, QStringLiteral("unknown"));
    QCOMPARE(unkRes.stellariumMajorVersion, -1);
    QVERIFY(!unkRes.outputText.contains(QStringLiteral("[color]")));
}

void TestPhase4Commands::prepareConfigIniFlagSaveAppLanguage()
{
    const QString base = QStringLiteral("[main]\nversion = 25.4\n");

    isc::phase4::InitialSettingsValues saveFalse;
    saveFalse.appLanguage = QStringLiteral("ja_JP");
    saveFalse.flagSaveAppLanguage = false;
    const auto rFalse = isc::phase4::prepareConfigIni(base, saveFalse);
    QVERIFY(!rFalse.outputText.contains(QStringLiteral("app_locale")));
    QVERIFY(!rFalse.outputText.contains(QStringLiteral("sky_locale")));

    isc::phase4::InitialSettingsValues saveTrue;
    saveTrue.appLanguage = QStringLiteral("ja_JP");
    saveTrue.flagSaveAppLanguage = true;
    const auto rTrue = isc::phase4::prepareConfigIni(base, saveTrue);
    QVERIFY(rTrue.outputText.contains(QStringLiteral("app_locale = ja_JP")));
    QVERIFY(rTrue.outputText.contains(QStringLiteral("sky_locale = ja_JP")));
    QVERIFY(rTrue.outputText.contains(QStringLiteral("sky_culture = japanese_misato-art")));
}

void TestPhase4Commands::evaluateSchedulerTickPhases()
{
    // 位相 0: light のみ判定
    QCOMPARE(isc::phase4::evaluateSchedulerTick(0, false, true), QStringList{});
    QCOMPARE(isc::phase4::evaluateSchedulerTick(0, true, false),
             (QStringList{QStringLiteral("updateLightMoonPollution.ssc")}));
    QCOMPARE(isc::phase4::evaluateSchedulerTick(0, true, true),
             (QStringList{QStringLiteral("updateLightMoonPollution.ssc")}));

    // 位相 1: dawn -> setSolarSystem.ssc の後に light -> updateLightMoonPollution.ssc
    QCOMPARE(isc::phase4::evaluateSchedulerTick(1, false, false), QStringList{});
    QCOMPARE(isc::phase4::evaluateSchedulerTick(1, false, true),
             (QStringList{QStringLiteral("setSolarSystem.ssc")}));
    QCOMPARE(isc::phase4::evaluateSchedulerTick(1, true, true),
             (QStringList{QStringLiteral("setSolarSystem.ssc"),
                          QStringLiteral("updateLightMoonPollution.ssc")}));
}

void TestPhase4Commands::parseBlackMaskSpecValidation()
{
    const auto ok = isc::phase4::parseBlackMaskSpec(QStringLiteral("640,480,-10,+20"));
    QVERIFY(ok.valid);
    QCOMPARE(ok.width, 640);
    QCOMPARE(ok.height, 480);
    QCOMPARE(ok.x, -10);
    QCOMPARE(ok.y, 20);

    QVERIFY(!isc::phase4::parseBlackMaskSpec(QStringLiteral("0,480,0,0")).valid);
    QVERIFY(!isc::phase4::parseBlackMaskSpec(QStringLiteral("640,-1,0,0")).valid);
    QVERIFY(!isc::phase4::parseBlackMaskSpec(QStringLiteral("640,480,0")).valid);
    QVERIFY(!isc::phase4::parseBlackMaskSpec(QStringLiteral("abc,480,0,0")).valid);
    QVERIFY(!isc::phase4::parseBlackMaskSpec(QString()).valid);
}

void TestPhase4Commands::parseDateMonitorConfigAndIgnoreSource()
{
    const auto defCfg = isc::phase4::parseDateMonitorConfig(QString());
    QCOMPARE(defCfg.fontSize, 24);
    QCOMPARE(defCfg.orientationA, -1);
    QCOMPARE(defCfg.orientationB, -1);

    const QString text = QStringLiteral(
        "# comment\n"
        "FONT_SIZE=28\n"
        "RADIUS_FOR_PLACING_CHARS=980\n"
        "ANGLE_BETWEEN_TWO_CHARS=1.45\n"
        "ORIENTATION_A=2\n"
        "POS_X_FOR_SCREEN_A=+50\n"
        "POS_Y_FOR_SCREEN_A=-120\n"
        "source ./date-monitor_conf.big-dome.txt\n");
    const auto cfg = isc::phase4::parseDateMonitorConfig(text);
    QCOMPARE(cfg.fontSize, 28);
    QCOMPARE(cfg.radiusForPlacingChars, 980.0);
    QCOMPARE(cfg.angleBetweenTwoChars, 1.45);
    QCOMPARE(cfg.orientationA, 2);
    QCOMPARE(cfg.posXScreenA, 50);
    QCOMPARE(cfg.posYScreenA, -120);
    QCOMPARE(cfg.ignoredSourceLines.size(), 1);
    QCOMPARE(cfg.ignoredSourceLines.at(0), QStringLiteral("source ./date-monitor_conf.big-dome.txt"));
}

void TestPhase4Commands::parseHostListTextStrictPorts()
{
    const QString text = QStringLiteral(
        "# dummy test hosts (RFC 5737)\n"
        "\n"
        "192.0.2.10, 18090, 18091, Dome PC\n"
        "host.example.local, , , Default Ports\n"
        "192.0.2.20, notaport, 8091, Bad Port0\n"
        "192.0.2.30, 8090, 99999, Bad Port1\n"
        "localhost\n");
    const auto res = isc::phase4::parseHostListText(text);
    QCOMPARE(res.entries.size(), 3);
    QCOMPARE(res.invalidLineCount, 2);

    QCOMPARE(res.entries.at(0).hostname, QStringLiteral("192.0.2.10"));
    QCOMPARE(res.entries.at(0).port0, static_cast<quint16>(18090));
    QCOMPARE(res.entries.at(0).port1, static_cast<quint16>(18091));
    QCOMPARE(res.entries.at(0).description, QStringLiteral("Dome PC"));

    QCOMPARE(res.entries.at(1).hostname, QStringLiteral("host.example.local"));
    QCOMPARE(res.entries.at(1).port0, static_cast<quint16>(8090));
    QCOMPARE(res.entries.at(1).port1, static_cast<quint16>(8091));

    QCOMPARE(res.entries.at(2).hostname, QStringLiteral("localhost"));
    QCOMPARE(res.entries.at(2).port0, static_cast<quint16>(8090));
    QCOMPARE(res.entries.at(2).port1, static_cast<quint16>(8091));
}

void TestPhase4Commands::parseRemoteIdResponseValidation()
{
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral("1\n")), 1);
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral(" 9 ")), 9);
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral("0")), 0);
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral("10")), 0);
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral("")), 0);
    QCOMPARE(isc::phase4::parseRemoteIdResponse(QStringLiteral("abc")), 0);
}

void TestPhase4Commands::domeAzimuthAndDuration()
{
    QCOMPARE(isc::phase4::normalizeAzimuth(-90.0), 270.0);
    QCOMPARE(isc::phase4::normalizeAzimuth(360.0), 0.0);
    QCOMPARE(isc::phase4::normalizeAzimuth(450.5), 90.5);

    QCOMPARE(isc::phase4::adjustAzChangeDuration(5, -10), 0);
    QCOMPARE(isc::phase4::adjustAzChangeDuration(95, 10), 99);
    QCOMPARE(isc::phase4::adjustAzChangeDuration(5, 1), 6);

    const auto zenith = isc::phase4::buildDomeAzimuthCommand(90.0, 270.0, 5);
    QVERIFY(zenith.valid);
    QCOMPARE(zenith.command, QStringLiteral("core.moveToAltAzi('89.99999','270.00',5)"));

    const auto normal = isc::phase4::buildDomeAzimuthCommand(45.5, -90.0, 12);
    QVERIFY(normal.valid);
    QCOMPARE(normal.command, QStringLiteral("core.moveToAltAzi('45.500','270.00',12)"));

    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();
    QVERIFY(!isc::phase4::buildDomeAzimuthCommand(nanVal, 90.0, 5).valid);
    QVERIFY(!isc::phase4::buildDomeAzimuthCommand(45.0, infVal, 5).valid);
}

void TestPhase4Commands::parseClockModeValues()
{
    isc::phase4::ClockMode mode = isc::phase4::ClockMode::Off;
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("Off"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::Off);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("A"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::A);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("b"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::B);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("ON"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::AB);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("/ab"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::AB);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("調整"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::Grid);
    QVERIFY(isc::phase4::parseClockMode(QStringLiteral("grid"), &mode));
    QCOMPARE(mode, isc::phase4::ClockMode::Grid);
    QVERIFY(!isc::phase4::parseClockMode(QStringLiteral("unknown"), &mode));
}

void TestPhase4Commands::uiTranslationRoundTrip()
{
    const QStringList jaSamples = {
        QStringLiteral("終"),
        QStringLiteral("編集"),
        QStringLiteral("フォルダを開く"),
        QStringLiteral("外部Editor"),
        QStringLiteral("方角切替"),
        QStringLiteral("時計"),
        QStringLiteral("調整"),
        QStringLiteral("設定ファイル編集")
    };
    for (const QString &ja : jaSamples) {
        const QString en = isc::phase4::translateUiText(ja, QStringLiteral("en"));
        QVERIFY(en != ja);
        const QString back = isc::phase4::translateUiText(en, QStringLiteral("ja"));
        QCOMPARE(back, ja);
    }

    const QString unknown = QStringLiteral("未登録ラベルXYZ");
    QCOMPARE(isc::phase4::translateUiText(unknown, QStringLiteral("en")), unknown);
    QCOMPARE(isc::phase4::translateUiText(unknown, QStringLiteral("ja")), unknown);
}

void TestPhase4Commands::osCommandSpecs()
{
    using isc::phase4::TargetPlatform;
    using isc::phase4::WindowAction;

    QCOMPARE(isc::phase4::defaultStellariumExecutablePath(TargetPlatform::Windows),
             QStringLiteral("C:/Program Files/Stellarium/stellarium.exe"));
    QCOMPARE(isc::phase4::defaultStellariumExecutablePath(TargetPlatform::MacOS),
             QStringLiteral("/Applications/Stellarium.app/Contents/MacOS/stellarium"));

    const auto launchWin = isc::phase4::buildLaunchStellariumCommand(TargetPlatform::Windows, QString(), true);
    QCOMPARE(launchWin.program, QStringLiteral("C:/Program Files/Stellarium/stellarium.exe"));
    QCOMPARE(launchWin.arguments, (QStringList{QStringLiteral("--full-screen"), QStringLiteral("yes")}));

    const auto killWin = isc::phase4::buildKillStellariumCommand(TargetPlatform::Windows);
    QCOMPARE(killWin.program, QStringLiteral("taskkill"));
    QCOMPARE(killWin.arguments, (QStringList{QStringLiteral("/F"), QStringLiteral("/im"), QStringLiteral("stellarium.exe")}));

    const auto killMac = isc::phase4::buildKillStellariumCommand(TargetPlatform::MacOS);
    QCOMPARE(killMac.program, QStringLiteral("pkill"));
    QCOMPARE(killMac.arguments, (QStringList{QStringLiteral("-x"), QStringLiteral("stellarium")}));

    const auto winMac = isc::phase4::buildWindowControlCommand(TargetPlatform::MacOS, WindowAction::Minimize);
    QVERIFY(winMac.valid());
    QCOMPARE(winMac.program, QStringLiteral("osascript"));
    QVERIFY(winMac.arguments.contains(QStringLiteral("tell application \"System Events\"")));

    const auto winWin = isc::phase4::buildWindowControlCommand(TargetPlatform::Windows, WindowAction::Maximize);
    QVERIFY(winWin.valid());
    QCOMPARE(winWin.program, QStringLiteral("powershell.exe"));
    QVERIFY(winWin.arguments.last().contains(QStringLiteral("ShowWindow")));
    QVERIFY(!winWin.arguments.last().contains(QLatin1Char('\n')));

    const auto winOther = isc::phase4::buildWindowControlCommand(TargetPlatform::Other, WindowAction::Restore);
    QVERIFY(!winOther.valid());

    const auto edWin = isc::phase4::buildExternalEditorCommand(TargetPlatform::Windows, QStringLiteral("a.txt"));
    QCOMPARE(edWin.program, QStringLiteral("notepad.exe"));
    const auto edMac = isc::phase4::buildExternalEditorCommand(TargetPlatform::MacOS, QStringLiteral("a.txt"));
    QCOMPARE(edMac.program, QStringLiteral("open"));
    QCOMPARE(edMac.arguments, (QStringList{QStringLiteral("-a"), QStringLiteral("TextEdit"), QStringLiteral("a.txt")}));
    const auto edOther = isc::phase4::buildExternalEditorCommand(TargetPlatform::Other, QStringLiteral("a.txt"));
    QCOMPARE(edOther.program, QStringLiteral("emacs"));
}

void TestPhase4Commands::launchArgumentsPhase4()
{
    const auto opts = isc::parseLaunchArguments({
        QStringLiteral("app"),
        QStringLiteral("--mode"), QStringLiteral("dome"),
        QStringLiteral("--lang"), QStringLiteral("en"),
        QStringLiteral("--no-fullscreen"),
        QStringLiteral("--black-mask"), QStringLiteral("100,80,10,20"),
        QStringLiteral("--enable-scheduler"),
        QStringLiteral("--prepare"),
        QStringLiteral("--manage-stellarium"),
        QStringLiteral("--kill")
    });
    QVERIFY(opts.errorMessage.isEmpty());
    QCOMPARE(opts.mode, isc::LaunchMode::Dome);
    QVERIFY(opts.uiLanguageSpecified);
    QCOMPARE(opts.uiLanguage, QStringLiteral("en"));
    QVERIFY(opts.noFullscreen);
    QVERIFY(opts.blackMaskSpecified);
    QCOMPARE(opts.blackMaskSpec, QStringLiteral("100,80,10,20"));
    QVERIFY(opts.enableScheduler);
    QVERIFY(opts.prepareOnStartup);
    QVERIFY(opts.manageStellarium);
    QVERIFY(opts.killOnly);

    const auto badLang = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--lang"), QStringLiteral("fr")});
    QVERIFY(!badLang.errorMessage.isEmpty());

    const auto badMask = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--black-mask=0,10,0,0")});
    QVERIFY(!badMask.errorMessage.isEmpty());
}

void TestPhase4Commands::appSettingsPhase4DefaultsAndRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("p4.ini"));

    // 後方互換の安全側既定値確認
    QSettings emptyReader(iniPath, QSettings::IniFormat);
    const auto defaults = isc::AppSettingsStore::loadFrom(emptyReader, QStringLiteral("/io"));
    QCOMPARE(defaults.uiLanguage, QStringLiteral("ja"));
    QVERIFY(!defaults.schedulerEnabled);
    QVERIFY(!defaults.prepareOnStartup);
    QVERIFY(!defaults.manageStellariumProcess);
    QVERIFY(defaults.stellariumExecutablePath.isEmpty());
    QVERIFY(defaults.blackMaskSpec.isEmpty());

    // ラウンドトリップ確認
    isc::AppSettingsData saved;
    saved.uiLanguage = QStringLiteral("en");
    saved.schedulerEnabled = true;
    saved.prepareOnStartup = true;
    saved.manageStellariumProcess = true;
    saved.stellariumExecutablePath = QStringLiteral("/custom/stellarium");
    saved.blackMaskSpec = QStringLiteral("320,240,10,20");
    {
        QSettings writer(iniPath, QSettings::IniFormat);
        isc::AppSettingsStore::saveTo(writer, saved);
        writer.sync();
    }
    QSettings reader(iniPath, QSettings::IniFormat);
    const auto loaded = isc::AppSettingsStore::loadFrom(reader, QStringLiteral("/io"));
    QCOMPARE(loaded.uiLanguage, saved.uiLanguage);
    QCOMPARE(loaded.schedulerEnabled, saved.schedulerEnabled);
    QCOMPARE(loaded.prepareOnStartup, saved.prepareOnStartup);
    QCOMPARE(loaded.manageStellariumProcess, saved.manageStellariumProcess);
    QCOMPARE(loaded.stellariumExecutablePath, saved.stellariumExecutablePath);
    QCOMPARE(loaded.blackMaskSpec, saved.blackMaskSpec);
}

QTEST_MAIN(TestPhase4Commands)
#include "test_phase4_commands.moc"
