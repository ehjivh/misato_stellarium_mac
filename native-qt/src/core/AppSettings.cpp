#include "core/AppSettings.h"

#include <QDir>
#include <QStandardPaths>

namespace isc {
namespace {

constexpr const char *kKeyHost = "connection/host";
constexpr const char *kKeyPort = "connection/port";
constexpr const char *kKeyScriptDir = "connection/scriptDir";
constexpr const char *kKeyInfoServerPort = "server/port";
constexpr const char *kKeyIoDirectory = "server/ioDirectory";
constexpr const char *kKeyMode = "app/mode";
constexpr const char *kKeyLargeGui = "ui/largeGui";
constexpr const char *kKeyExternalEditor = "ui/externalEditor";
constexpr const char *kKeyAppLanguage = "ui/appLanguage";
constexpr const char *kKeyWindowSize = "ui/windowSize";

// フェーズ4追加キー
constexpr const char *kKeyUiLanguage = "ui/uiLanguage";
constexpr const char *kKeySchedulerEnabled = "phase4/schedulerEnabled";
constexpr const char *kKeyPrepareOnStartup = "phase4/prepareOnStartup";
constexpr const char *kKeyManageStellariumProcess = "phase4/manageStellariumProcess";
constexpr const char *kKeyStellariumExecutablePath = "phase4/stellariumExecutablePath";
constexpr const char *kKeyBlackMaskSpec = "phase4/blackMaskSpec";

quint16 readPort(const QSettings &settings, const char *key, quint16 fallback)
{
    bool ok = false;
    const int value = settings.value(QLatin1String(key), fallback).toInt(&ok);
    if (!ok || value <= 0 || value > 65535) {
        return fallback;
    }
    return static_cast<quint16>(value);
}

QString normalizeUiLanguage(const QString &raw)
{
    const QString lowered = raw.trimmed().toLower();
    if (lowered == QLatin1String("en")) {
        return QStringLiteral("en");
    }
    return QStringLiteral("ja");
}

} // namespace

QString AppSettingsStore::defaultIoDirectory()
{
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (baseDir.isEmpty()) {
        baseDir = QDir::homePath();
    }
    return QDir(baseDir).filePath(QStringLiteral("isc_io"));
}

AppSettingsData AppSettingsStore::load(const QString &defaultIoDirectory)
{
    QSettings settings(QString::fromLatin1(kOrganizationName),
                       QString::fromLatin1(kApplicationName));
    return loadFrom(settings, defaultIoDirectory);
}

void AppSettingsStore::save(const AppSettingsData &data)
{
    QSettings settings(QString::fromLatin1(kOrganizationName),
                       QString::fromLatin1(kApplicationName));
    saveTo(settings, data);
    settings.sync();
}

AppSettingsData AppSettingsStore::loadFrom(QSettings &settings, const QString &defaultIoDirectory)
{
    AppSettingsData data;

    const QString host = settings.value(QLatin1String(kKeyHost), data.stellariumHost).toString().trimmed();
    data.stellariumHost = host.isEmpty() ? QStringLiteral("localhost") : host;

    data.stellariumPort = readPort(settings, kKeyPort, 8090);

    const QString scriptDir = settings.value(QLatin1String(kKeyScriptDir), data.scriptDir).toString().trimmed();
    data.scriptDir = scriptDir.isEmpty() ? QStringLiteral("interstellar-console") : scriptDir;

    data.infoServerPort = readPort(settings, kKeyInfoServerPort, 8091);

    const QString ioDir = settings.value(QLatin1String(kKeyIoDirectory), QString()).toString().trimmed();
    data.ioDirectory = ioDir.isEmpty() ? defaultIoDirectory : ioDir;

    LaunchMode mode = LaunchMode::Gui;
    const QString modeText = settings.value(QLatin1String(kKeyMode), QStringLiteral("gui")).toString();
    if (launchModeFromString(modeText, &mode)) {
        data.launchMode = mode;
    }

    data.largeGui = settings.value(QLatin1String(kKeyLargeGui), false).toBool();
    data.externalEditor = settings.value(QLatin1String(kKeyExternalEditor), false).toBool();

    const QString lang = settings.value(QLatin1String(kKeyAppLanguage), data.appLanguage).toString().trimmed();
    if (!lang.isEmpty()) {
        data.appLanguage = lang;
    }

    const QSize size = settings.value(QLatin1String(kKeyWindowSize), data.windowSize).toSize();
    if (size.isValid() && size.width() >= 640 && size.height() >= 480) {
        data.windowSize = size;
    }

    // フェーズ4追加項目（既存設定ファイルに無い場合は既定値へフォールバック）
    data.uiLanguage = normalizeUiLanguage(
        settings.value(QLatin1String(kKeyUiLanguage), data.uiLanguage).toString());
    data.schedulerEnabled = settings.value(QLatin1String(kKeySchedulerEnabled), false).toBool();
    data.prepareOnStartup = settings.value(QLatin1String(kKeyPrepareOnStartup), false).toBool();
    data.manageStellariumProcess = settings.value(QLatin1String(kKeyManageStellariumProcess), false).toBool();
    data.stellariumExecutablePath = settings.value(QLatin1String(kKeyStellariumExecutablePath), QString()).toString().trimmed();
    data.blackMaskSpec = settings.value(QLatin1String(kKeyBlackMaskSpec), QString()).toString().trimmed();

    return data;
}

void AppSettingsStore::saveTo(QSettings &settings, const AppSettingsData &data)
{
    settings.setValue(QLatin1String(kKeyHost), data.stellariumHost.trimmed());
    settings.setValue(QLatin1String(kKeyPort), static_cast<int>(data.stellariumPort));
    settings.setValue(QLatin1String(kKeyScriptDir), data.scriptDir.trimmed());
    settings.setValue(QLatin1String(kKeyInfoServerPort), static_cast<int>(data.infoServerPort));
    settings.setValue(QLatin1String(kKeyIoDirectory), data.ioDirectory.trimmed());
    settings.setValue(QLatin1String(kKeyMode), launchModeToString(data.launchMode));
    settings.setValue(QLatin1String(kKeyLargeGui), data.largeGui);
    settings.setValue(QLatin1String(kKeyExternalEditor), data.externalEditor);
    settings.setValue(QLatin1String(kKeyAppLanguage), data.appLanguage);
    if (data.windowSize.isValid()) {
        settings.setValue(QLatin1String(kKeyWindowSize), data.windowSize);
    }

    settings.setValue(QLatin1String(kKeyUiLanguage), normalizeUiLanguage(data.uiLanguage));
    settings.setValue(QLatin1String(kKeySchedulerEnabled), data.schedulerEnabled);
    settings.setValue(QLatin1String(kKeyPrepareOnStartup), data.prepareOnStartup);
    settings.setValue(QLatin1String(kKeyManageStellariumProcess), data.manageStellariumProcess);
    settings.setValue(QLatin1String(kKeyStellariumExecutablePath), data.stellariumExecutablePath.trimmed());
    settings.setValue(QLatin1String(kKeyBlackMaskSpec), data.blackMaskSpec.trimmed());
}

} // namespace isc
