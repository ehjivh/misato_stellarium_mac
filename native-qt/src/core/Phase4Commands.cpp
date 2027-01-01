#include "core/Phase4Commands.h"

#include <QMap>
#include <QRegularExpression>
#include <QtGlobal>
#include <cmath>

namespace isc::phase4 {
namespace {

struct OrbitColorEntry {
    const char *key;
    const char *formattedLine;
    const char *expectedValue;
};

constexpr OrbitColorEntry kOrbitColorEntries[] = {
    {"earth_orbit_color",   "earth_orbit_color   = 0.0,0.5,1.0", "0.0,0.5,1.0"},
    {"jupiter_orbit_color", "jupiter_orbit_color = 0.3,0.2,0.0", "0.3,0.2,0.0"},
    {"mars_orbit_color",    "mars_orbit_color    = 0.4,0.1,0.1", "0.4,0.1,0.1"},
    {"mercury_orbit_color", "mercury_orbit_color = 0.3,0.7,1.0", "0.3,0.7,1.0"},
    {"moon_orbits_color",   "moon_orbits_color   = 0.5,0.5,0.5", "0.5,0.5,0.5"},
    {"neptune_orbit_color", "neptune_orbit_color = 0.0,0.0,0.8", "0.0,0.0,0.8"},
    {"saturn_orbit_color",  "saturn_orbit_color  = 0.3,0.3,0.2", "0.3,0.3,0.2"},
    {"uranus_orbit_color",  "uranus_orbit_color  = 0.0,0.1,0.7", "0.0,0.1,0.7"},
    {"venus_orbit_color",   "venus_orbit_color   = 1.0,0.7,0.3", "1.0,0.7,0.3"}
};

struct TranslationPair {
    const char *ja;
    const char *en;
};

// transl.ja.tcl / transl.en.tcl 準拠の 1 対 1 双方向変換テーブル
constexpr TranslationPair kUiTranslations[] = {
    // Selection タブ
    {"一般", "General"},
    {"星座 春", "Spring"},
    {"星座 夏", "Summer"},
    {"星座 秋", "Autumn"},
    {"星座 冬", "Winter"},
    {"天体", "Obj"},
    {"情報", "Info"},
    {"設定", "Conf"},

    // 上部 GUI バー / 共通
    {"終", "Exit"},
    {"日時", "Date"},
    {"編集", "Edit"},
    {"フォルダを開く", "Open Folder"},
    {"外部Editor", "Ext.Editor"},
    {"クリップボードへコピー", "Copy to Clipboard"},
    {"キャンセル", "Cancel"},
    {"接続", "Connect"},
    {"閉じる", "Close"},
    {"再読込", "Refresh"},
    {"全Off", "AL.Off"},

    // General
    {"初期設定", "Initialize"},
    {"時刻レート", "Time Rate"},
    {"太陽系・光害", "Light Pollution"},
    {"大気", "Atmosphere"},
    {"天の川 光量", "Milky Way Intensity"},
    {"星表現（絶対）", "StarScl:Abs"},
    {"星表現（相対）", "StarScl:Rel"},
    {"流星群名", "Meteor Mkr"},
    {"流星 ZHR", "Meteor ZHR"},
    {"方角", "Cardinal"},
    {"風景（透）", "Land. Tr"},
    {"場所", "Loc."},
    {"最小FPS", "Min.FPS"},
    {"方角切替", "Change Azim."},
    {"秒", "S"},
    {"時計", "Clock"},
    {"調整", "Adj."},

    // Constellation
    {"星座名称", "Con.Labels"},
    {"星座線", "Constel.Lines"},
    {"星座絵", "Constel.Art"},
    {"星座境界線", "Con.Boundaries"},
    {"アステリズム名称", "Asterism Labels"},
    {"アステリズム", "Asterism"},
    {"星座 選択", "Select Constel."},
    {"黄道帯", "Zodiac"},
    {"恒星 名称", "Stellar Labels"},

    // Solar System
    {"太陽系 表示", "Solar System"},
    {"太陽系 天体名称", "Object Labels"},
    {"軌道", "Orbits"},
    {"地球 軌道", "Earth Orbit"},
    {"天体 表示サイズ", "Object Scale"},

    // Grid Lines
    {"座標線 表示", "Grid Lines"},
    {"高度方位", "Azimuthal Grid"},
    {"黄経/黄緯", "Ecliptic Grid"},
    {"黄道", "Ecliptic Line"},
    {"赤経/赤緯", "Equator Grid"},
    {"天の赤道", "Equator Line"},
    {"太陽 日周運動", "Sun Diurnal Motion"},
    {"銀経/銀緯", "Galactic Grid"},
    {"銀河面", "Galactic Equator"},

    // Objects
    {"星雲/星団 一覧", "DSO List"},
    {"位置表示", "Show Hints"},
    {"カタログ選択", "Select a Catalog"},
    {"ヒント", "Hints"},
    {"ラベル", "Labels"},
    {"天体 個別", "Obj.Individual"},
    {"星雲/星団写真表示", "Show DSO Photos"},
    {"リセット", "Reset"},
    {"マーカー", "Marker"},
    {"天体選択", "Select Object"},
    {"移動&ズーム(度)", "Move&Zoom (deg)"},
    {"視野円(度)", "FOV (deg)"},

    // Config & フェーズ4操作
    {"設定ファイル編集", "Edit Config Files"},
    {"接続・表示設定 (Qt 版)", "Connection & Display (Qt)"},
    {"設定を保存・適用", "Save & Apply"},
    {"起動モード", "Launch Mode"},
    {"UI言語", "UI Language"},
    {"ホスト追従", "Sync Host Mode"},
    {"常駐スケジューラを有効化", "Enable Scheduler"},
    {"起動時にconfig.iniを準備", "Prepare config.ini on Startup"},
    {"Stellariumプロセスを管理", "Manage Stellarium Process"},
    {"Stellarium実行ファイル", "Stellarium Executable"},
    {"黒マスク (w,h,x,y)", "Black Mask (w,h,x,y)"},
    {"config.ini準備を実行", "Prepare config.ini"},
    {"Stellarium起動", "Launch Stellarium"},
    {"Stellarium終了", "Kill Stellarium"},
    {"ウィンドウ最大化", "Maximize Window"},
    {"ウィンドウ最小化", "Minimize Window"},
    {"ウィンドウ復帰", "Restore Window"},
    {"黒マスク表示/非表示", "Toggle Black Mask"},

    // 待機・終了メニュー
    {"全終了", "Exit All"},
    {"Navi/Dome切替", "Switch Navi/Dome"},
    {"GUI再起動", "Restart GUI"},
    {"Screen最小化", "Hide Screen"},
    {"GUI最小化", "Hide GUI"},
    {"操作へ戻る", "Return to Operations"},

    // DatePanel / MediaPanel
    {"スクリーン日時", "Screen DateTime"},
    {"スクリーンUTC", "Screen UTC"},
    {"天文薄明", "Astron.Twilight"},
    {"即送信", "Immediat"},
    {"取消", "Cancl"},
    {"コンパクト表示", "Shrink"},
    {"PC日付時刻", "PC DateTime"},
    {"薄明・月明・光害を制御", "Twilight/Poll. Ctrl"},
    {"朝薄明で太陽系ON", "Turn Sol.Sys ON when Astr.Dawn"},
    {"ユーザ時刻送信", "Send User's Time"},
    {"本日日付も送信", "Send with Today's Date"},
    {"画像選択", "Select Images"},
    {"1つだけ表示", "Show only one image"}
};

bool parseStrictInt(const QString &text, int *outValue)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }
    bool ok = false;
    const int val = trimmed.toInt(&ok);
    if (!ok) {
        return false;
    }
    if (outValue) {
        *outValue = val;
    }
    return true;
}

bool parseStrictDouble(const QString &text, double *outValue)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }
    bool ok = false;
    const double val = trimmed.toDouble(&ok);
    if (!ok || !std::isfinite(val)) {
        return false;
    }
    if (outValue) {
        *outValue = val;
    }
    return true;
}

bool parsePortStrict(const QString &text, quint16 *outPort)
{
    int value = 0;
    if (!parseStrictInt(text, &value)) {
        return false;
    }
    if (value < 1 || value > 65535) {
        return false;
    }
    if (outPort) {
        *outPort = static_cast<quint16>(value);
    }
    return true;
}

QString formatIniSection(const QString &sectionName, const QStringList &lines)
{
    QString block = QStringLiteral("[%1]\n").arg(sectionName);
    for (const QString &line : lines) {
        block += line + QLatin1Char('\n');
    }
    return block;
}

} // namespace

TargetPlatform currentPlatform()
{
#if defined(Q_OS_WIN)
    return TargetPlatform::Windows;
#elif defined(Q_OS_MACOS)
    return TargetPlatform::MacOS;
#else
    return TargetPlatform::Other;
#endif
}

InitialSettingsValues parseInitialSettingsText(const QString &content)
{
    InitialSettingsValues values;
    const QStringList lines = content.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        QString line = rawLine;
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const QStringList cols = trimmed.split(QLatin1Char(','));
        if (cols.size() < 2) {
            continue;
        }
        const QString key = cols.at(0).trimmed();
        const QString val = cols.at(1).trimmed();
        if (val.isEmpty()) {
            continue;
        }
        if (key == QLatin1String("AppLanguage")) {
            values.appLanguage = val;
        } else if (key == QLatin1String("FlagSaveAppLanguage")) {
            values.flagSaveAppLanguage = (val.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0);
        } else if (key == QLatin1String("SkyCulture")) {
            values.skyCulture = val;
        }
    }
    return values;
}

int extractStellariumMajorVersion(const QString &versionString)
{
    static const QRegularExpression re(QStringLiteral(R"(^([0-9]+))"));
    const QRegularExpressionMatch match = re.match(versionString.trimmed());
    if (!match.hasMatch()) {
        return -1;
    }
    bool ok = false;
    const int major = match.captured(1).toInt(&ok);
    return ok ? major : -1;
}

ConfigIniPrepareResult prepareConfigIni(const QString &existingText,
                                        const InitialSettingsValues &initSettings)
{
    ConfigIniPrepareResult result;
    result.outputText = existingText;

    // セクション名 -> (キー名 -> 最後に出現した値)
    QMap<QString, QMap<QString, QString>> sectionValues;
    QString currentSection;

    static const QRegularExpression sectionRe(QStringLiteral(R"(^\[([^\[\]]+)\]$)"));
    const QStringList lines = existingText.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        QString line = rawLine;
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#')) || trimmed.startsWith(QLatin1Char(';'))) {
            continue;
        }
        const QRegularExpressionMatch secMatch = sectionRe.match(trimmed);
        if (secMatch.hasMatch()) {
            currentSection = secMatch.captured(1).trimmed();
            continue;
        }
        const int eqPos = trimmed.indexOf(QLatin1Char('='));
        if (eqPos <= 0 || currentSection.isEmpty()) {
            continue;
        }
        const QString key = trimmed.left(eqPos).trimmed();
        const QString val = trimmed.mid(eqPos + 1).trimmed();
        sectionValues[currentSection].insert(key, val);
    }

    const QString detectedVersion = sectionValues.value(QStringLiteral("main"))
                                        .value(QStringLiteral("version"))
                                        .trimmed();
    if (!detectedVersion.isEmpty()) {
        result.stellariumVersion = detectedVersion;
        result.stellariumMajorVersion = extractStellariumMajorVersion(detectedVersion);
    }

    const auto hasExpected = [&sectionValues](const QString &section,
                                              const QString &key,
                                              const QString &expected) -> bool {
        const auto secIt = sectionValues.constFind(section);
        if (secIt == sectionValues.constEnd()) {
            return false;
        }
        const auto keyIt = secIt->constFind(key);
        if (keyIt == secIt->constEnd()) {
            return false;
        }
        return keyIt.value() == expected;
    };

    const QString effectiveAppLang = initSettings.appLanguage.trimmed().isEmpty()
        ? QStringLiteral("system")
        : initSettings.appLanguage.trimmed();
    const QString effectiveSkyCulture = initSettings.skyCulture.trimmed().isEmpty()
        ? QStringLiteral("japanese_misato-art")
        : initSettings.skyCulture.trimmed();

    QStringList appendBlocks;

    // [plugins_load_at_startup]
    {
        QStringList missing;
        if (!hasExpected(QStringLiteral("plugins_load_at_startup"),
                         QStringLiteral("RemoteControl"),
                         QStringLiteral("true"))) {
            missing.append(QStringLiteral("RemoteControl = true"));
            result.appendedItems.append(QStringLiteral("[plugins_load_at_startup] RemoteControl = true"));
        }
        if (!missing.isEmpty()) {
            appendBlocks.append(formatIniSection(QStringLiteral("plugins_load_at_startup"), missing));
        }
    }

    // [RemoteControl]
    {
        QStringList missing;
        if (!hasExpected(QStringLiteral("RemoteControl"),
                         QStringLiteral("autostart"),
                         QStringLiteral("true"))) {
            missing.append(QStringLiteral("autostart = true"));
            result.appendedItems.append(QStringLiteral("[RemoteControl] autostart = true"));
        }
        if (!hasExpected(QStringLiteral("RemoteControl"),
                         QStringLiteral("enable_cors"),
                         QStringLiteral("true"))) {
            missing.append(QStringLiteral("enable_cors = true"));
            result.appendedItems.append(QStringLiteral("[RemoteControl] enable_cors = true"));
        }
        if (!missing.isEmpty()) {
            appendBlocks.append(formatIniSection(QStringLiteral("RemoteControl"), missing));
        }
    }

    // [color]（major < 25 かつ既知の場合のみ）
    if (result.stellariumMajorVersion >= 0 && result.stellariumMajorVersion < 25) {
        QStringList missing;
        for (const OrbitColorEntry &entry : kOrbitColorEntries) {
            if (!hasExpected(QStringLiteral("color"),
                             QString::fromLatin1(entry.key),
                             QString::fromLatin1(entry.expectedValue))) {
                const QString line = QString::fromLatin1(entry.formattedLine);
                missing.append(line);
                result.appendedItems.append(QStringLiteral("[color] %1").arg(line));
            }
        }
        if (!missing.isEmpty()) {
            appendBlocks.append(formatIniSection(QStringLiteral("color"), missing));
        }
    }

    // [localization]
    {
        QStringList missing;
        if (initSettings.flagSaveAppLanguage
            && !hasExpected(QStringLiteral("localization"),
                            QStringLiteral("app_locale"),
                            effectiveAppLang)) {
            const QString line = QStringLiteral("app_locale = %1").arg(effectiveAppLang);
            missing.append(line);
            result.appendedItems.append(QStringLiteral("[localization] %1").arg(line));
        }
        if (!hasExpected(QStringLiteral("localization"),
                         QStringLiteral("sky_culture"),
                         effectiveSkyCulture)) {
            const QString line = QStringLiteral("sky_culture = %1").arg(effectiveSkyCulture);
            missing.append(line);
            result.appendedItems.append(QStringLiteral("[localization] %1").arg(line));
        }
        if (initSettings.flagSaveAppLanguage
            && !hasExpected(QStringLiteral("localization"),
                            QStringLiteral("sky_locale"),
                            effectiveAppLang)) {
            const QString line = QStringLiteral("sky_locale = %1").arg(effectiveAppLang);
            missing.append(line);
            result.appendedItems.append(QStringLiteral("[localization] %1").arg(line));
        }
        if (!missing.isEmpty()) {
            appendBlocks.append(formatIniSection(QStringLiteral("localization"), missing));
        }
    }

    if (!appendBlocks.isEmpty()) {
        QString out = existingText;
        if (!out.isEmpty() && !out.endsWith(QLatin1Char('\n'))) {
            out += QLatin1Char('\n');
        }
        for (const QString &block : appendBlocks) {
            if (!out.isEmpty()) {
                out += QLatin1Char('\n');
            }
            out += block;
        }
        result.outputText = out;
        result.changed = true;
    }

    return result;
}

QStringList evaluateSchedulerTick(int tickPhase,
                                  bool hasLightMoonPollutionFlag,
                                  bool hasAstronomicalDawnFlag)
{
    QStringList scripts;
    if ((tickPhase % 2) == 0) {
        if (hasLightMoonPollutionFlag) {
            scripts.append(QStringLiteral("updateLightMoonPollution.ssc"));
        }
    } else {
        if (hasAstronomicalDawnFlag) {
            scripts.append(QStringLiteral("setSolarSystem.ssc"));
        }
        if (hasLightMoonPollutionFlag) {
            scripts.append(QStringLiteral("updateLightMoonPollution.ssc"));
        }
    }
    return scripts;
}

BlackMaskSpec parseBlackMaskSpec(const QString &spec)
{
    BlackMaskSpec result;
    const QString trimmed = spec.trimmed();
    if (trimmed.isEmpty()) {
        result.errorMessage = QStringLiteral("黒マスク指定が空です（w,h,x,y の形式で指定してください）。");
        return result;
    }
    const QStringList parts = trimmed.split(QLatin1Char(','));
    if (parts.size() != 4) {
        result.errorMessage = QStringLiteral("黒マスク指定は w,h,x,y の 4 整数で指定してください: %1").arg(trimmed);
        return result;
    }

    int w = 0;
    int h = 0;
    int x = 0;
    int y = 0;
    if (!parseStrictInt(parts.at(0), &w)
        || !parseStrictInt(parts.at(1), &h)
        || !parseStrictInt(parts.at(2), &x)
        || !parseStrictInt(parts.at(3), &y)) {
        result.errorMessage = QStringLiteral("黒マスク指定に整数以外の値が含まれています: %1").arg(trimmed);
        return result;
    }
    if (w <= 0 || h <= 0) {
        result.errorMessage = QStringLiteral("黒マスクの幅・高さは正の整数で指定してください: %1").arg(trimmed);
        return result;
    }

    result.valid = true;
    result.width = w;
    result.height = h;
    result.x = x;
    result.y = y;
    return result;
}

DateMonitorConfig parseDateMonitorConfig(const QString &content)
{
    DateMonitorConfig cfg;
    const QStringList lines = content.split(QLatin1Char('\n'));
    static const QRegularExpression wsRe(QStringLiteral(R"(\s+)"));

    for (const QString &rawLine : lines) {
        QString line = rawLine;
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const int eqPos = trimmed.indexOf(QLatin1Char('='));
        if (eqPos > 0) {
            const QString key = trimmed.left(eqPos).trimmed();
            const QString val = trimmed.mid(eqPos + 1).trimmed();
            int intVal = 0;
            double dblVal = 0.0;
            if (key == QLatin1String("FONT_SIZE") && parseStrictInt(val, &intVal) && intVal > 0) {
                cfg.fontSize = intVal;
            } else if (key == QLatin1String("RADIUS_FOR_PLACING_CHARS") && parseStrictDouble(val, &dblVal) && dblVal > 0.0) {
                cfg.radiusForPlacingChars = dblVal;
            } else if (key == QLatin1String("ANGLE_BETWEEN_TWO_CHARS") && parseStrictDouble(val, &dblVal)) {
                cfg.angleBetweenTwoChars = dblVal;
            } else if (key == QLatin1String("RADIUS_FOR_SHADOW") && parseStrictDouble(val, &dblVal)) {
                cfg.radiusForShadow = dblVal;
            } else if (key == QLatin1String("ANGLE_FOR_SHADOW") && parseStrictDouble(val, &dblVal)) {
                cfg.angleForShadow = dblVal;
            } else if (key == QLatin1String("ORIENTATION_A") && parseStrictInt(val, &intVal)) {
                cfg.orientationA = intVal;
            } else if (key == QLatin1String("POS_X_FOR_SCREEN_A") && parseStrictInt(val, &intVal)) {
                cfg.posXScreenA = intVal;
            } else if (key == QLatin1String("POS_Y_FOR_SCREEN_A") && parseStrictInt(val, &intVal)) {
                cfg.posYScreenA = intVal;
            } else if (key == QLatin1String("ORIENTATION_B") && parseStrictInt(val, &intVal)) {
                cfg.orientationB = intVal;
            } else if (key == QLatin1String("POS_X_FOR_SCREEN_B") && parseStrictInt(val, &intVal)) {
                cfg.posXScreenB = intVal;
            } else if (key == QLatin1String("POS_Y_FOR_SCREEN_B") && parseStrictInt(val, &intVal)) {
                cfg.posYScreenB = intVal;
            }
            continue;
        }

        const QStringList tokens = trimmed.split(wsRe, Qt::SkipEmptyParts);
        if (tokens.size() >= 2 && tokens.at(0) == QLatin1String("source")) {
            cfg.ignoredSourceLines.append(trimmed);
        }
    }
    return cfg;
}

HostListParseResult parseHostListText(const QString &content)
{
    HostListParseResult result;
    const QStringList lines = content.split(QLatin1Char('\n'));

    for (const QString &rawLine : lines) {
        QString line = rawLine;
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QStringList cols = trimmed.split(QLatin1Char(','));
        const QString hostname = cols.at(0).trimmed();
        if (hostname.isEmpty()) {
            ++result.invalidLineCount;
            continue;
        }

        RemoteHostEntry entry;
        entry.hostname = hostname;

        if (cols.size() >= 2) {
            const QString p0Text = cols.at(1).trimmed();
            if (!p0Text.isEmpty()) {
                if (!parsePortStrict(p0Text, &entry.port0)) {
                    ++result.invalidLineCount;
                    continue;
                }
            }
        }
        if (cols.size() >= 3) {
            const QString p1Text = cols.at(2).trimmed();
            if (!p1Text.isEmpty()) {
                if (!parsePortStrict(p1Text, &entry.port1)) {
                    ++result.invalidLineCount;
                    continue;
                }
            }
        }
        if (cols.size() >= 4) {
            entry.description = cols.mid(3).join(QLatin1Char(',')).trimmed();
        }

        result.entries.append(entry);
    }

    return result;
}

int parseRemoteIdResponse(const QString &responseText)
{
    const QString trimmed = responseText.trimmed();
    if (trimmed.size() != 1) {
        return 0;
    }
    const QChar ch = trimmed.at(0);
    if (ch >= QLatin1Char('1') && ch <= QLatin1Char('9')) {
        return ch.unicode() - QLatin1Char('0').unicode();
    }
    return 0;
}

double normalizeAzimuth(double az)
{
    if (!std::isfinite(az)) {
        return az;
    }
    double normalized = std::fmod(az, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    if (normalized >= 360.0 || std::fabs(normalized) < 1e-12) {
        normalized = 0.0;
    }
    return normalized;
}

int adjustAzChangeDuration(int current, int delta)
{
    int value = current + delta;
    if (value < 0) {
        value = 0;
    } else if (value > 99) {
        value = 99;
    }
    return value;
}

DomeAzimuthCommandResult buildDomeAzimuthCommand(double currentAltitude,
                                                 double targetAzimuth,
                                                 int durationSec)
{
    DomeAzimuthCommandResult result;
    if (!std::isfinite(currentAltitude)) {
        result.errorMessage = QStringLiteral("高度の値が NaN または非有限のため方角切替を中止しました。");
        return result;
    }
    if (!std::isfinite(targetAzimuth)) {
        result.errorMessage = QStringLiteral("方位角の値が NaN または非有限のため方角切替を中止しました。");
        return result;
    }

    double alt = currentAltitude;
    QString altStr;
    if (alt > 89.99999) {
        alt = 89.99999;
        altStr = QStringLiteral("89.99999");
    } else if (alt >= 89.9995) {
        altStr = QString::number(alt, 'f', 5);
    } else {
        if (std::fabs(alt) < 1e-12) {
            alt = 0.0;
        }
        altStr = QString::number(alt, 'f', 3);
    }

    const double normAz = normalizeAzimuth(targetAzimuth);
    const QString azStr = QString::number(normAz, 'f', 2);
    const int clampedDuration = adjustAzChangeDuration(durationSec, 0);

    result.valid = true;
    result.normalizedAzimuth = normAz;
    result.command = QStringLiteral("core.moveToAltAzi('%1','%2',%3)")
                         .arg(altStr, azStr)
                         .arg(clampedDuration);
    return result;
}

bool parseClockMode(const QString &input, ClockMode *outMode)
{
    const QString normalized = input.trimmed().toLower();
    ClockMode mode = ClockMode::Off;
    if (normalized == QLatin1String("off")) {
        mode = ClockMode::Off;
    } else if (normalized == QLatin1String("a")) {
        mode = ClockMode::A;
    } else if (normalized == QLatin1String("b")) {
        mode = ClockMode::B;
    } else if (normalized == QLatin1String("on")
               || normalized == QLatin1String("ab")
               || normalized == QLatin1String("/ab")) {
        mode = ClockMode::AB;
    } else if (input.trimmed() == QStringLiteral("調整")
               || normalized == QLatin1String("adj.")
               || normalized == QLatin1String("adj")
               || normalized == QLatin1String("grid")
               || normalized == QLatin1String("config")) {
        mode = ClockMode::Grid;
    } else {
        return false;
    }
    if (outMode) {
        *outMode = mode;
    }
    return true;
}

QString clockModeToString(ClockMode mode)
{
    switch (mode) {
    case ClockMode::Off:
        return QStringLiteral("Off");
    case ClockMode::A:
        return QStringLiteral("A");
    case ClockMode::B:
        return QStringLiteral("B");
    case ClockMode::AB:
        return QStringLiteral("ON");
    case ClockMode::Grid:
        return QStringLiteral("調整");
    }
    return QStringLiteral("Off");
}

QString translateUiText(const QString &text, const QString &targetLang)
{
    const QString lang = targetLang.trimmed().toLower();
    if (lang != QLatin1String("en") && lang != QLatin1String("ja")) {
        return text;
    }
    for (const TranslationPair &pair : kUiTranslations) {
        const QString ja = QString::fromUtf8(pair.ja);
        const QString en = QString::fromUtf8(pair.en);
        if (lang == QLatin1String("en") && text == ja) {
            return en;
        }
        if (lang == QLatin1String("ja") && text == en) {
            return ja;
        }
    }
    return text;
}

bool hasUiTranslation(const QString &text)
{
    for (const TranslationPair &pair : kUiTranslations) {
        if (text == QString::fromUtf8(pair.ja) || text == QString::fromUtf8(pair.en)) {
            return true;
        }
    }
    return false;
}

QString defaultStellariumExecutablePath(TargetPlatform platform)
{
    switch (platform) {
    case TargetPlatform::Windows:
        return QStringLiteral("C:/Program Files/Stellarium/stellarium.exe");
    case TargetPlatform::MacOS:
        return QStringLiteral("/Applications/Stellarium.app/Contents/MacOS/stellarium");
    case TargetPlatform::Other:
        return QStringLiteral("stellarium");
    }
    return QStringLiteral("stellarium");
}

CommandSpec buildLaunchStellariumCommand(TargetPlatform platform,
                                         const QString &customExecutablePath,
                                         bool fullscreen)
{
    CommandSpec spec;
    const QString trimmedCustom = customExecutablePath.trimmed();
    spec.program = trimmedCustom.isEmpty()
        ? defaultStellariumExecutablePath(platform)
        : trimmedCustom;
    spec.arguments = {
        QStringLiteral("--full-screen"),
        fullscreen ? QStringLiteral("yes") : QStringLiteral("no")
    };
    return spec;
}

CommandSpec buildKillStellariumCommand(TargetPlatform platform)
{
    CommandSpec spec;
    if (platform == TargetPlatform::Windows) {
        spec.program = QStringLiteral("taskkill");
        spec.arguments = {
            QStringLiteral("/F"),
            QStringLiteral("/im"),
            QStringLiteral("stellarium.exe")
        };
    } else {
        // stellarium 本体のみを終了対象とし、wish / tclsh 等は対象にしない
        spec.program = QStringLiteral("pkill");
        spec.arguments = {
            QStringLiteral("-x"),
            QStringLiteral("stellarium")
        };
    }
    return spec;
}

CommandSpec buildWindowControlCommand(TargetPlatform platform, WindowAction action)
{
    CommandSpec spec;

    if (platform == TargetPlatform::MacOS) {
        // system-proc.tcl 準拠の AppleScript（System Events 経由）
        QStringList scriptLines;
        switch (action) {
        case WindowAction::Maximize:
            scriptLines = {
                QStringLiteral("tell application \"System Events\""),
                QStringLiteral("  tell process \"stellarium\""),
                QStringLiteral("    set visible to true"),
                QStringLiteral("    set frontmost to true"),
                QStringLiteral("    try"),
                QStringLiteral("      set value of attribute \"AXFullScreen\" of window 1 to true"),
                QStringLiteral("    end try"),
                QStringLiteral("  end tell"),
                QStringLiteral("end tell")
            };
            break;
        case WindowAction::Minimize:
            scriptLines = {
                QStringLiteral("tell application \"System Events\""),
                QStringLiteral("  set visible of process \"stellarium\" to false"),
                QStringLiteral("end tell")
            };
            break;
        case WindowAction::Restore:
            scriptLines = {
                QStringLiteral("tell application \"System Events\""),
                QStringLiteral("  tell process \"stellarium\""),
                QStringLiteral("    set visible to true"),
                QStringLiteral("    set frontmost to true"),
                QStringLiteral("  end tell"),
                QStringLiteral("end tell")
            };
            break;
        }
        spec.program = QStringLiteral("osascript");
        for (const QString &line : scriptLines) {
            spec.arguments.append(QStringLiteral("-e"));
            spec.arguments.append(line);
        }
        return spec;
    }

    if (platform == TargetPlatform::Windows) {
        int showFlag = 9;
        bool foreground = true;
        switch (action) {
        case WindowAction::Maximize:
            showFlag = 3;
            foreground = true;
            break;
        case WindowAction::Minimize:
            showFlag = 6;
            foreground = false;
            break;
        case WindowAction::Restore:
            showFlag = 9;
            foreground = true;
            break;
        }
        const QString fgPart = foreground
            ? QStringLiteral("; [void][IscWin32]::SetForegroundWindow($p.MainWindowHandle)")
            : QString();
        const QString psScript = QStringLiteral(
            "Add-Type 'using System; using System.Runtime.InteropServices; public class IscWin32 { [DllImport(\"user32.dll\")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow); [DllImport(\"user32.dll\")] public static extern bool SetForegroundWindow(IntPtr hWnd); }'; "
            "$p = Get-Process -Name stellarium -ErrorAction SilentlyContinue | Select-Object -First 1; "
            "if ($p -and $p.MainWindowHandle -ne [IntPtr]::Zero) { [void][IscWin32]::ShowWindow($p.MainWindowHandle, %1)%2 }")
                                     .arg(showFlag)
                                     .arg(fgPart);

        spec.program = QStringLiteral("powershell.exe");
        spec.arguments = {
            QStringLiteral("-NoLogo"),
            QStringLiteral("-NoProfile"),
            QStringLiteral("-WindowStyle"),
            QStringLiteral("Hidden"),
            QStringLiteral("-Command"),
            psScript
        };
        return spec;
    }

    spec.errorMessage = QStringLiteral("この OS では Stellarium ウィンドウ制御に対応していません。");
    return spec;
}

CommandSpec buildExternalEditorCommand(TargetPlatform platform, const QString &filePath)
{
    CommandSpec spec;
    const QString trimmed = filePath.trimmed();
    if (trimmed.isEmpty()) {
        spec.errorMessage = QStringLiteral("開くファイルパスが空です。");
        return spec;
    }

    switch (platform) {
    case TargetPlatform::Windows:
        spec.program = QStringLiteral("notepad.exe");
        spec.arguments = {trimmed};
        break;
    case TargetPlatform::MacOS:
        spec.program = QStringLiteral("open");
        spec.arguments = {QStringLiteral("-a"), QStringLiteral("TextEdit"), trimmed};
        break;
    case TargetPlatform::Other:
        // Tcl 版（local-config.tcl）準拠で emacs を使用
        spec.program = QStringLiteral("emacs");
        spec.arguments = {trimmed};
        break;
    }
    return spec;
}

} // namespace isc::phase4
