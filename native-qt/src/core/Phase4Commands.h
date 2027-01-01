#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace isc::phase4 {

// コマンド仕様生成の対象 OS 種別
enum class TargetPlatform {
    Windows,
    MacOS,
    Other
};

TargetPlatform currentPlatform();

// initialSettings.isc.txt から読み込む config.ini 準備用パラメータ
struct InitialSettingsValues {
    QString appLanguage = QStringLiteral("system");
    bool flagSaveAppLanguage = false;
    QString skyCulture = QStringLiteral("japanese_misato-art");
};

// config.ini 変換結果
struct ConfigIniPrepareResult {
    QString outputText;
    bool changed = false;
    QString stellariumVersion = QStringLiteral("unknown");
    int stellariumMajorVersion = -1;
    QStringList appendedItems;
};

// black-mask "w,h,x,y" のパース結果
struct BlackMaskSpec {
    bool valid = false;
    int width = 0;
    int height = 0;
    int x = 0;
    int y = 0;
    QString errorMessage;
};

// date-monitor_conf.txt の設定値（既定値は date-monitor.tcl 準拠）
struct DateMonitorConfig {
    int fontSize = 24;
    double radiusForPlacingChars = 1630.0;
    double angleBetweenTwoChars = 1.2;
    double radiusForShadow = 1.5;
    double angleForShadow = 0.07;
    int orientationA = -1;
    int posXScreenA = 50;
    int posYScreenA = 100;
    int orientationB = -1;
    int posXScreenB = 50;
    int posYScreenB = 100;
    QStringList ignoredSourceLines;
};

// list_host.txt の 1 エントリ
struct RemoteHostEntry {
    QString hostname;
    quint16 port0 = 8090;
    quint16 port1 = 8091;
    QString description;
};

struct HostListParseResult {
    QVector<RemoteHostEntry> entries;
    int invalidLineCount = 0;
};

// Dome 方角切替コマンド生成結果
struct DomeAzimuthCommandResult {
    bool valid = false;
    QString command;
    double normalizedAzimuth = 0.0;
    QString errorMessage;
};

// 時計オーバーレイの動作モード
enum class ClockMode {
    Off,
    A,
    B,
    AB,
    Grid
};

// OS 別ウィンドウ制御アクション
enum class WindowAction {
    Maximize,
    Minimize,
    Restore
};

// 外部プロセス実行用のコマンド仕様（実行はしない）
struct CommandSpec {
    QString program;
    QStringList arguments;
    QString errorMessage;
    bool valid() const { return !program.isEmpty() && errorMessage.isEmpty(); }
};

inline constexpr int kDefaultAzChangeDuration = 5;

// initialSettings.isc.txt の内容をパースする
InitialSettingsValues parseInitialSettingsText(const QString &content);

// バージョン文字列先頭からメジャー番号を抽出する（不明・不正時は -1）
int extractStellariumMajorVersion(const QString &versionString);

// config.ini の不足項目だけを末尾へ追記する（既存行不変・冪等）
ConfigIniPrepareResult prepareConfigIni(const QString &existingText,
                                        const InitialSettingsValues &initSettings);

// スケジューラの 1 tick 分（0.25秒周期の位相 0/1）で実行すべき .ssc 一覧を返す
// 位相 0: flag_light_moon_pollution -> updateLightMoonPollution.ssc
// 位相 1: flag_astronomical_dawn -> setSolarSystem.ssc, 続けて flag_light_moon_pollution -> updateLightMoonPollution.ssc
QStringList evaluateSchedulerTick(int tickPhase,
                                  bool hasLightMoonPollutionFlag,
                                  bool hasAstronomicalDawnFlag);

// "w,h,x,y" 形式の黒マスク指定を検証付きでパースする（w, h は正の整数）
BlackMaskSpec parseBlackMaskSpec(const QString &spec);

// date-monitor_conf.txt の内容をパースする（source 行は無視して記録のみ）
DateMonitorConfig parseDateMonitorConfig(const QString &content);

// list_host.txt の内容をパースする（不正ポートの行は 8090/8091 へフォールバックせず無効行として数える）
HostListParseResult parseHostListText(const QString &content);

// GET /new_remote_id の応答テキストを解析する（1..9 のみ有効、その他は 0）
int parseRemoteIdResponse(const QString &responseText);

// 方位角を [0, 360) へ正規化する（NaN/非有限はそのまま返す）
double normalizeAzimuth(double az);

// 方角切替秒数を [0, 99] にクランプして増減する
int adjustAzChangeDuration(int current, int delta);

// 現在高度を保って方角切替の 1 行 direct コマンドを生成する
// 高度 > 89.99999 は 89.99999 に丸め、NaN/非有限値はエラーを返す
DomeAzimuthCommandResult buildDomeAzimuthCommand(double currentAltitude,
                                                 double targetAzimuth,
                                                 int durationSec);

// 時計モード文字列（Off / A / B / ON / ab / 調整 / grid 等）を解釈する
bool parseClockMode(const QString &input, ClockMode *outMode);
QString clockModeToString(ClockMode mode);

// 主要 UI ラベルの ja <-> en 双方向変換（未知文字列はそのまま返す）
QString translateUiText(const QString &text, const QString &targetLang);
bool hasUiTranslation(const QString &text);

// OS 別コマンド仕様生成
QString defaultStellariumExecutablePath(TargetPlatform platform);
CommandSpec buildLaunchStellariumCommand(TargetPlatform platform,
                                         const QString &customExecutablePath,
                                         bool fullscreen);
CommandSpec buildKillStellariumCommand(TargetPlatform platform);
CommandSpec buildWindowControlCommand(TargetPlatform platform, WindowAction action);
CommandSpec buildExternalEditorCommand(TargetPlatform platform, const QString &filePath);

} // namespace isc::phase4
