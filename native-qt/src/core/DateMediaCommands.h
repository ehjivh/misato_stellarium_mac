#pragma once

#include <QMap>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVector>

namespace isc::datemedia {

// ISO 8601 日時文字列（例: "2026-12-20T20:00:00+09:00"）から抽出した日付・時刻
struct IsoDateTimeParts {
    bool valid = false;
    QString date;       // "YYYY-MM-DD"
    QString time;       // "HH:MM:SS"
    int secondsOfDay = 0;
};

// 日時 +/- 調整の結果
struct DateTimeAdjustResult {
    bool valid = false;
    QString date;       // "YYYY-MM-DD"
    QString time;       // "HH:MM:SS"
};

// 惑星の出・南中・没時刻（"HH:MM" または "--:--"）
struct PlanetRiseTransitSet {
    QString rise = QStringLiteral("--:--");
    QString transit = QStringLiteral("--:--");
    QString set = QStringLiteral("--:--");
};

// _tmp_SunPlanetsTime.isc.txt のパース結果
struct SunPlanetsInfo {
    bool hasValidData = false;
    QString sunRise = QStringLiteral("--:--");
    QString sunSet = QStringLiteral("--:--");
    QString astronomicalDawn = QStringLiteral("--:--");
    QString astronomicalDusk = QStringLiteral("--:--");
    int sunRiseSeconds = -1;
    int sunSetSeconds = -1;
    int astronomicalDawnSeconds = -1;

    PlanetRiseTransitSet mercury;
    PlanetRiseTransitSet venus;
    PlanetRiseTransitSet mars;
    PlanetRiseTransitSet jupiter;
    PlanetRiseTransitSet saturn;
    PlanetRiseTransitSet uranus;
    PlanetRiseTransitSet neptune;
};

// _tmp_MoonTime.isc.txt のパース結果
struct MoonInfo {
    bool hasValidTimes = false;
    QString moonRise = QStringLiteral("--:--");
    QString moonSet = QStringLiteral("--:--");
    QString moonTransit = QStringLiteral("--:--");
    bool hasValidAge = false;
    QString moonAge = QStringLiteral("-");
};

// スケジューラフラグ判定結果
struct SchedulerFlagDecision {
    bool lightMoonPollution = false;
    bool astronomicalDawn = false;
};

// list_start-time.txt の 1 要素
struct UserTimeEntry {
    bool isNow = false;
    QString label;      // "NOW" または "HH:MM"
    QString timeValue;  // "-"（NOW）または "HH:MM"
};

// list_sky-image.txt の 1 要素
struct SkyImageEntry {
    QString id;
    QString rawFilename;
    QString resolvedPath;
    QString frame;
    QString lon;
    QString lat;
    QString angSize;
    QString rotation;   // 既定 "0"
    QString minRes;     // 既定 "2.5"
    QString maxBright;  // 既定 "-14"
};

// ISO 日時文字列からローカル/UTC 日付・時刻と 0:00 からの秒数を抽出する
IsoDateTimeParts parseIsoDateTime(const QString &iso);

// "H:M" / "HH:MM:SS" 形式から "HH:MM" と秒数を抽出する（無効時は false / "--:--" / -1）
bool parseHourMinute(const QString &raw, QString *outFormatted, int *outSeconds);

// 日付入力のサニタイズ（'/'→'-'、数字と'-'以外を除去）
QString sanitizeDateInput(const QString &raw);

// 時刻入力のサニタイズ（'-'→':'、数字と':'以外を除去）
QString sanitizeTimeInput(const QString &raw);

// core.setDate("YYYY-MM-DDTHH:MM:SS","local") の direct 1 行を生成する
QString buildSetLocalDateTimeCommand(const QString &rawDate, const QString &rawTime);

// date-gui.tcl の set_ldatetime_by_ymds 相当の日時 +/- 調整・正規化
DateTimeAdjustResult adjustLocalDateTime(const QString &currentDate,
                                         const QString &currentTime,
                                         int offYear,
                                         int offMonth,
                                         int offDay,
                                         int offSec);

// _tmp_SunPlanetsTime.isc.txt をパースする（有効キー0件時は hasValidData=false）
SunPlanetsInfo parseSunPlanetsInfoCsv(const QString &content);

// _tmp_MoonTime.isc.txt をパースする（出/没/南中すべて無効時は hasValidTimes=false）
MoonInfo parseMoonInfoCsv(const QString &content);

// date-gui.tcl の update_flags_for_scheduler 相当の判定
SchedulerFlagDecision evaluateSchedulerFlags(bool flagDo,
                                             bool checkLightMoon,
                                             bool checkAstroDawn,
                                             int currentSeconds,
                                             int sunRiseSeconds,
                                             int sunSetSeconds,
                                             int astronomicalDawnSeconds);

// list_start-time.txt をパースする
QVector<UserTimeEntry> parseUserTimeList(const QString &content);

// list_start-time.txt 不在/0件時の既定リスト（NOW, 20:00）
QVector<UserTimeEntry> defaultUserTimeList();

// Sky Image のファイルパスを解決する（絶対パス/ドライブレターは \→/、相対は <scriptDir>/media/<filename>）
QString resolveSkyImagePath(const QString &rawFilename, const QString &scriptDir);

// list_sky-image.txt をパースする（6列未満・空行・#行は無視）
QVector<SkyImageEntry> parseSkyImageList(const QString &content, const QString &scriptDir);

// core.loadSkyImage(...) の direct 1 行を生成する（Tcl 送信ワイヤー形式 '"' 準拠）
QString buildLoadSkyImageCommand(const SkyImageEntry &entry);

// core.removeSkyImage(...) の direct 1 行を生成する
QString buildRemoveSkyImageCommand(const QString &imageId);

// media-gui.tcl の display_sky_image 相当の命令列と更新後チェック状態を生成する
QStringList buildSkyImageToggleCommands(const QVector<SkyImageEntry> &entries,
                                        QVector<bool> &checkedStates,
                                        int targetIndex,
                                        bool newChecked,
                                        bool soloMode);

// チェック中の Sky Image をすべて解除する命令列を生成し、checkedStates を false に揃える
QStringList buildRemoveAllSkyImagesCommands(const QVector<SkyImageEntry> &entries,
                                            QVector<bool> &checkedStates);

// ISC Info Server（8091）のファイル GET URL を組み立てる
QUrl buildInfoServerFileUrl(const QString &host, quint16 infoServerPort, const QString &fileName);

} // namespace isc::datemedia
