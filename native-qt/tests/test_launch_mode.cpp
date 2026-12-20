#include "core/AppSettings.h"
#include "core/LaunchMode.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class TestLaunchMode : public QObject {
    Q_OBJECT

private slots:
    void defaultArguments();
    void validModes();
    void helpOption();
    void invalidArguments();
    void settingsRoundTrip();
    void defaultIoDirectoryUsesAppDataLocation();
};

void TestLaunchMode::defaultArguments()
{
    const isc::LaunchOptions opts = isc::parseLaunchArguments({QStringLiteral("interstellar-console")});
    QCOMPARE(opts.mode, isc::LaunchMode::Gui);
    QVERIFY(!opts.modeSpecified);
    QVERIFY(!opts.showHelp);
    QVERIFY(opts.errorMessage.isEmpty());
}

void TestLaunchMode::validModes()
{
    const auto o1 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode"), QStringLiteral("navi")});
    QCOMPARE(o1.mode, isc::LaunchMode::Navi);
    QVERIFY(o1.modeSpecified);
    QVERIFY(isc::isHostMode(o1.mode));

    const auto o2 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode=dome")});
    QCOMPARE(o2.mode, isc::LaunchMode::Dome);
    QVERIFY(o2.modeSpecified);
    QVERIFY(isc::isHostMode(o2.mode));

    const auto o3 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode"), QStringLiteral("GUI")});
    QCOMPARE(o3.mode, isc::LaunchMode::Gui);
    QVERIFY(o3.modeSpecified);
    QVERIFY(isc::isHostMode(o3.mode));

    const auto o4 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode"), QStringLiteral("remote")});
    QCOMPARE(o4.mode, isc::LaunchMode::Remote);
    QVERIFY(o4.modeSpecified);
    QVERIFY(!isc::isHostMode(o4.mode));
}

void TestLaunchMode::helpOption()
{
    const auto o1 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--help")});
    QVERIFY(o1.showHelp);
    QVERIFY(o1.errorMessage.isEmpty());

    const auto o2 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("-h")});
    QVERIFY(o2.showHelp);
    QVERIFY(o2.errorMessage.isEmpty());
}

void TestLaunchMode::invalidArguments()
{
    const auto o1 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode")});
    QVERIFY(!o1.errorMessage.isEmpty());

    const auto o2 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--mode"), QStringLiteral("invalid")});
    QVERIFY(!o2.errorMessage.isEmpty());

    const auto o3 = isc::parseLaunchArguments({QStringLiteral("app"), QStringLiteral("--unknown")});
    QVERIFY(!o3.errorMessage.isEmpty());
}

void TestLaunchMode::settingsRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString iniPath = tempDir.filePath(QStringLiteral("settings.ini"));

    isc::AppSettingsData saved;
    saved.stellariumHost = QStringLiteral("192.0.2.50");
    saved.stellariumPort = 18090;
    saved.scriptDir = QStringLiteral("custom-isc");
    saved.infoServerPort = 18091;
    saved.ioDirectory = tempDir.filePath(QStringLiteral("io"));
    saved.launchMode = isc::LaunchMode::Dome;
    saved.largeGui = true;
    saved.externalEditor = true;
    saved.appLanguage = QStringLiteral("en_US");
    saved.windowSize = QSize(1440, 900);

    {
        QSettings writer(iniPath, QSettings::IniFormat);
        isc::AppSettingsStore::saveTo(writer, saved);
        writer.sync();
    }

    QSettings reader(iniPath, QSettings::IniFormat);
    const isc::AppSettingsData loaded = isc::AppSettingsStore::loadFrom(reader, QStringLiteral("/fallback"));

    QCOMPARE(loaded.stellariumHost, saved.stellariumHost);
    QCOMPARE(loaded.stellariumPort, saved.stellariumPort);
    QCOMPARE(loaded.scriptDir, saved.scriptDir);
    QCOMPARE(loaded.infoServerPort, saved.infoServerPort);
    QCOMPARE(loaded.ioDirectory, saved.ioDirectory);
    QCOMPARE(loaded.launchMode, saved.launchMode);
    QCOMPARE(loaded.largeGui, saved.largeGui);
    QCOMPARE(loaded.externalEditor, saved.externalEditor);
    QCOMPARE(loaded.appLanguage, saved.appLanguage);
    QCOMPARE(loaded.windowSize, saved.windowSize);
}

void TestLaunchMode::defaultIoDirectoryUsesAppDataLocation()
{
    QCoreApplication::setOrganizationName(QString::fromLatin1(isc::kOrganizationName));
    QCoreApplication::setApplicationName(QString::fromLatin1(isc::kApplicationName));

    const QString expectedBase = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString fallbackBase = expectedBase.isEmpty() ? QDir::homePath() : expectedBase;
    const QString expectedIoDir = QDir::cleanPath(QDir(fallbackBase).filePath(QStringLiteral("isc_io")));
    const QString actualIoDir = QDir::cleanPath(isc::AppSettingsStore::defaultIoDirectory());
    QCOMPARE(actualIoDir, expectedIoDir);

    const QString appDir = QDir::cleanPath(QCoreApplication::applicationDirPath());
    if (!expectedBase.isEmpty() && QDir::cleanPath(expectedBase) != appDir) {
        const QString appDirPrefix = appDir.endsWith(QLatin1Char('/')) ? appDir : appDir + QLatin1Char('/');
        QVERIFY(!actualIoDir.startsWith(appDirPrefix));
    }

    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString emptyIniPath = tempDir.filePath(QStringLiteral("empty.ini"));
    QSettings emptySettings(emptyIniPath, QSettings::IniFormat);
    const isc::AppSettingsData fallbackLoaded = isc::AppSettingsStore::loadFrom(emptySettings, actualIoDir);
    QCOMPARE(fallbackLoaded.ioDirectory, actualIoDir);

    const QString customIniPath = tempDir.filePath(QStringLiteral("custom.ini"));
    const QString customIoDir = tempDir.filePath(QStringLiteral("custom_isc_io"));
    isc::AppSettingsData customSaved;
    customSaved.ioDirectory = customIoDir;
    {
        QSettings writer(customIniPath, QSettings::IniFormat);
        isc::AppSettingsStore::saveTo(writer, customSaved);
        writer.sync();
    }
    QSettings reader(customIniPath, QSettings::IniFormat);
    const isc::AppSettingsData customLoaded = isc::AppSettingsStore::loadFrom(reader, actualIoDir);
    QCOMPARE(customLoaded.ioDirectory, customIoDir);
}

QTEST_MAIN(TestLaunchMode)
#include "test_launch_mode.moc"
