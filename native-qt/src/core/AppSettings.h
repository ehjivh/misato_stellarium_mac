#pragma once

#include "core/LaunchMode.h"

#include <QSettings>
#include <QSize>
#include <QString>

namespace isc {

inline constexpr const char *kOrganizationName = "MisatoObservatory";
inline constexpr const char *kApplicationName = "InterstellarConsoleQt";

struct AppSettingsData {
    QString stellariumHost = QStringLiteral("localhost");
    quint16 stellariumPort = 8090;
    QString scriptDir = QStringLiteral("interstellar-console");
    quint16 infoServerPort = 8091;
    QString ioDirectory;
    LaunchMode launchMode = LaunchMode::Gui;
    bool largeGui = false;
    bool externalEditor = false;
    QString appLanguage = QStringLiteral("ja_JP");
    QSize windowSize = QSize(1280, 860);

    // フェーズ4追加設定（安全側既定値：常駐・プロセス管理・config.ini書換は既定 OFF）
    QString uiLanguage = QStringLiteral("ja");      // ja / en（appLanguage とは別）
    bool schedulerEnabled = false;
    bool prepareOnStartup = false;
    bool manageStellariumProcess = false;
    QString stellariumExecutablePath;               // 空=OS既定パス
    QString blackMaskSpec;                          // "w,h,x,y"
};

// QSettings を用いた設定の読み書き
class AppSettingsStore {
public:
    // MSIX 等の読み取り専用インストール先への書き込みを避けるため、
    // QStandardPaths::AppDataLocation 配下の isc_io を既定値として返す。
    static QString defaultIoDirectory();

    static AppSettingsData load(const QString &defaultIoDirectory);
    static void save(const AppSettingsData &data);

    // テスト用に任意の QSettings へ読み書きする
    static AppSettingsData loadFrom(QSettings &settings, const QString &defaultIoDirectory);
    static void saveTo(QSettings &settings, const AppSettingsData &data);
};

} // namespace isc
