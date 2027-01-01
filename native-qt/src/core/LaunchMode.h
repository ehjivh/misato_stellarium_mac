#pragma once

#include <QString>
#include <QStringList>

namespace isc {

// Tcl 版ランチャー 4種に対応する起動モード
enum class LaunchMode {
    Navi,
    Dome,
    Gui,
    Remote
};

struct LaunchOptions {
    LaunchMode mode = LaunchMode::Gui;
    bool modeSpecified = false;
    bool showHelp = false;

    // フェーズ4追加引数
    QString uiLanguage;
    bool uiLanguageSpecified = false;
    bool noFullscreen = false;
    QString blackMaskSpec;
    bool blackMaskSpecified = false;
    bool enableScheduler = false;
    bool prepareOnStartup = false;
    bool manageStellarium = false;
    bool killOnly = false;

    QString errorMessage;
};

// コマンドライン引数を解析する（arguments[0] は実行ファイル名として無視する）
LaunchOptions parseLaunchArguments(const QStringList &arguments);

QString launchModeToString(LaunchMode mode);
bool launchModeFromString(const QString &text, LaunchMode *outMode);
QString launchModeDisplayName(LaunchMode mode);
bool isHostMode(LaunchMode mode);
QString launchUsageText(const QString &programName);

} // namespace isc
