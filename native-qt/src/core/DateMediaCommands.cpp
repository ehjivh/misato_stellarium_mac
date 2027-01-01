#include "core/DateMediaCommands.h"

#include "core/StellariumCommands.h"

#include <QDate>
#include <QRegularExpression>

namespace isc::datemedia {
namespace {

QString normalizeHost(const QString &rawHost)
{
    QString host = rawHost.trimmed();
    if (host.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
        host = host.mid(7);
    } else if (host.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)) {
        host = host.mid(8);
    }
    const int slashIdx = host.indexOf(QLatin1Char('/'));
    if (slashIdx >= 0) {
        host = host.left(slashIdx);
    }
    // IPv6 リテラル [::1]:8090 形式と IPv4/ホスト名 host:8090 形式の両方からポートを除去
    if (host.startsWith(QLatin1Char('['))) {
        const int closeIdx = host.indexOf(QLatin1Char(']'));
        if (closeIdx > 1) {
            host = host.mid(1, closeIdx - 1);
        }
    } else {
        const int colonIdx = host.lastIndexOf(QLatin1Char(':'));
        if (colonIdx > 0 && host.indexOf(QLatin1Char(':')) == colonIdx) {
            host = host.left(colonIdx);
        }
    }
    if (host.isEmpty()) {
        host = QStringLiteral("localhost");
    }
    return host;
}

QString escapeDoubleQuoted(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return escaped;
}

int parseDecimalNoOctal(const QString &raw)
{
    QString s = raw.trimmed();
    bool negative = false;
    if (s.startsWith(QLatin1Char('-'))) {
        negative = true;
        s.remove(0, 1);
    }
    int i = 0;
    while (i + 1 < s.size() && s.at(i) == QLatin1Char('0')) {
        ++i;
    }
    bool ok = false;
    const int val = s.mid(i).toInt(&ok, 10);
    if (!ok) {
        return 0;
    }
    return negative ? -val : val;
}

PlanetRiseTransitSet parsePlanetTriple(const QMap<QString, QString> &map, const QString &prefix)
{
    PlanetRiseTransitSet rts;
    parseHourMinute(map.value(prefix + QStringLiteral("Rise")), &rts.rise, nullptr);
    parseHourMinute(map.value(prefix + QStringLiteral("Transit")), &rts.transit, nullptr);
    parseHourMinute(map.value(prefix + QStringLiteral("Set")), &rts.set, nullptr);
    return rts;
}

} // namespace

IsoDateTimeParts parseIsoDateTime(const QString &iso)
{
    IsoDateTimeParts result;
    const QString trimmed = iso.trimmed();
    static const QRegularExpression re(
        QStringLiteral(R"(^(-?\d+-\d{2}-\d{2})T(\d{2}):(\d{2}):(\d{2}))"));
    const QRegularExpressionMatch match = re.match(trimmed);
    if (!match.hasMatch()) {
        return result;
    }

    const int hh = match.captured(2).toInt();
    const int mm = match.captured(3).toInt();
    const int ss = match.captured(4).toInt();
    result.valid = true;
    result.date = match.captured(1);
    result.time = QStringLiteral("%1:%2:%3")
                      .arg(hh, 2, 10, QLatin1Char('0'))
                      .arg(mm, 2, 10, QLatin1Char('0'))
                      .arg(ss, 2, 10, QLatin1Char('0'));
    result.secondsOfDay = hh * 3600 + mm * 60 + ss;
    return result;
}

bool parseHourMinute(const QString &raw, QString *outFormatted, int *outSeconds)
{
    static const QRegularExpression re(QStringLiteral(R"(([0-9]+):([0-9]+))"));
    const QRegularExpressionMatch match = re.match(raw.trimmed());
    if (!match.hasMatch()) {
        if (outFormatted) {
            *outFormatted = QStringLiteral("--:--");
        }
        if (outSeconds) {
            *outSeconds = -1;
        }
        return false;
    }

    const int hh = parseDecimalNoOctal(match.captured(1));
    const int mm = parseDecimalNoOctal(match.captured(2));
    if (outFormatted) {
        *outFormatted = QStringLiteral("%1:%2")
                            .arg(hh, 2, 10, QLatin1Char('0'))
                            .arg(mm, 2, 10, QLatin1Char('0'));
    }
    if (outSeconds) {
        *outSeconds = hh * 3600 + mm * 60;
    }
    return true;
}

QString sanitizeDateInput(const QString &raw)
{
    QString s = raw;
    s.replace(QLatin1Char('/'), QLatin1Char('-'));
    static const QRegularExpression nonDate(QStringLiteral(R"([^-0-9])"));
    s.remove(nonDate);
    return s;
}

QString sanitizeTimeInput(const QString &raw)
{
    QString s = raw;
    s.replace(QLatin1Char('-'), QLatin1Char(':'));
    static const QRegularExpression nonTime(QStringLiteral(R"([^:0-9])"));
    s.remove(nonTime);
    return s;
}

QString buildSetLocalDateTimeCommand(const QString &rawDate, const QString &rawTime)
{
    const QString d = sanitizeDateInput(rawDate);
    const QString t = sanitizeTimeInput(rawTime);
    return commands::buildSetDateCommand(d + QLatin1Char('T') + t);
}

DateTimeAdjustResult adjustLocalDateTime(const QString &currentDate,
                                         const QString &currentTime,
                                         int offYear,
                                         int offMonth,
                                         int offDay,
                                         int offSec)
{
    DateTimeAdjustResult result;

    QString dateIn = currentDate.trimmed();
    static const QRegularExpression leadingNonDate(QStringLiteral(R"(^[^-0-9]+)"));
    dateIn.remove(leadingNonDate);

    QString timeIn = currentTime.trimmed();
    static const QRegularExpression leadingNonTime(QStringLiteral(R"(^[^0-9]+)"));
    timeIn.remove(leadingNonTime);

    // date-gui.tcl 準拠: 西暦0年以下は 0001-01-01 扱い
    if (dateIn.isEmpty() || dateIn.startsWith(QLatin1Char('-')) || dateIn.startsWith(QLatin1String("0000"))) {
        dateIn = QStringLiteral("0001-01-01");
    }

    const QStringList dParts = dateIn.split(QLatin1Char('-'));
    const QStringList tParts = timeIn.split(QLatin1Char(':'));
    if (dParts.size() < 3 || tParts.size() < 3) {
        return result;
    }

    int year = parseDecimalNoOctal(dParts.at(0));
    int month = parseDecimalNoOctal(dParts.at(1));
    int day = parseDecimalNoOctal(dParts.at(2));
    int hour = parseDecimalNoOctal(tParts.at(0));
    int minute = parseDecimalNoOctal(tParts.at(1));
    int second = parseDecimalNoOctal(tParts.at(2));

    if (year < 1) {
        year = 1;
        month = 1;
        day = 1;
    } else if (year > 9999) {
        year = 9999;
    }
    if (month < 1) {
        month = 1;
    } else if (month > 12) {
        month = 12;
    }
    QDate date(year, month, 1);
    const int maxDay = date.daysInMonth();
    if (day < 1) {
        day = 1;
    } else if (day > maxDay) {
        day = maxDay;
    }
    date.setDate(year, month, day);
    if (!date.isValid()) {
        return result;
    }

    // 時刻の正規化・繰り上がり・借り
    if (offSec != 0) {
        qint64 totalSec = static_cast<qint64>(hour) * 3600 + static_cast<qint64>(minute) * 60
                          + static_cast<qint64>(second) + static_cast<qint64>(offSec);
        qint64 diffDay = 0;
        while (totalSec < 0) {
            totalSec += 86400;
            --diffDay;
        }
        if (totalSec >= 86400) {
            diffDay += totalSec / 86400;
            totalSec %= 86400;
        }
        hour = static_cast<int>(totalSec / 3600);
        minute = static_cast<int>((totalSec % 3600) / 60);
        second = static_cast<int>(totalSec % 60);
        offDay += static_cast<int>(diffDay);
    }

    // 日付の加算（日 → 月 → 年、年を [1, 9999] へクランプ）
    if (offDay != 0) {
        date = date.addDays(offDay);
    }
    if (offMonth != 0) {
        date = date.addMonths(offMonth);
    }
    if (offYear != 0) {
        int newYear = date.year() + offYear;
        if (newYear < 1) {
            newYear = 1;
        } else if (newYear > 9999) {
            newYear = 9999;
        }
        const int clampedMonth = date.month();
        const int maxDayInTarget = QDate(newYear, clampedMonth, 1).daysInMonth();
        const int clampedDay = qMin(date.day(), maxDayInTarget);
        date.setDate(newYear, clampedMonth, clampedDay);
    }

    if (!date.isValid()) {
        date.setDate(1, 1, 1);
    } else if (date.year() < 1) {
        date.setDate(1, date.month(), date.day());
    } else if (date.year() > 9999) {
        date.setDate(9999, date.month(), date.day());
    }

    result.valid = true;
    result.date = QStringLiteral("%1-%2-%3")
                      .arg(date.year(), 4, 10, QLatin1Char('0'))
                      .arg(date.month(), 2, 10, QLatin1Char('0'))
                      .arg(date.day(), 2, 10, QLatin1Char('0'));
    result.time = QStringLiteral("%1:%2:%3")
                      .arg(hour, 2, 10, QLatin1Char('0'))
                      .arg(minute, 2, 10, QLatin1Char('0'))
                      .arg(second, 2, 10, QLatin1Char('0'));
    return result;
}

SunPlanetsInfo parseSunPlanetsInfoCsv(const QString &content)
{
    SunPlanetsInfo info;
    const QMap<QString, QString> map = commands::parseKeyValueCsv(content);
    if (map.isEmpty()) {
        return info;
    }

    // Stellarium バグ対策（Tcl 準拠）: 空文字でも "-" でもない値が 0 件なら無効扱い
    int validCount = 0;
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        const QString val = it.value().trimmed();
        if (!val.isEmpty() && val != QLatin1String("-")) {
            ++validCount;
        }
    }
    if (validCount == 0) {
        return info;
    }

    info.hasValidData = true;
    parseHourMinute(map.value(QStringLiteral("SunRise")), &info.sunRise, &info.sunRiseSeconds);
    parseHourMinute(map.value(QStringLiteral("SunSet")), &info.sunSet, &info.sunSetSeconds);
    parseHourMinute(map.value(QStringLiteral("AstronomicalDawn")),
                    &info.astronomicalDawn,
                    &info.astronomicalDawnSeconds);
    parseHourMinute(map.value(QStringLiteral("AstronomicalDusk")),
                    &info.astronomicalDusk,
                    nullptr);

    info.mercury = parsePlanetTriple(map, QStringLiteral("Mercury"));
    info.venus = parsePlanetTriple(map, QStringLiteral("Venus"));
    info.mars = parsePlanetTriple(map, QStringLiteral("Mars"));
    info.jupiter = parsePlanetTriple(map, QStringLiteral("Jupiter"));
    info.saturn = parsePlanetTriple(map, QStringLiteral("Saturn"));
    info.uranus = parsePlanetTriple(map, QStringLiteral("Uranus"));
    info.neptune = parsePlanetTriple(map, QStringLiteral("Neptune"));
    return info;
}

MoonInfo parseMoonInfoCsv(const QString &content)
{
    MoonInfo info;
    const QMap<QString, QString> map = commands::parseKeyValueCsv(content);
    if (map.isEmpty()) {
        return info;
    }

    QString riseFmt;
    QString setFmt;
    QString transitFmt;
    const bool hasRise = parseHourMinute(map.value(QStringLiteral("MoonRise")), &riseFmt, nullptr);
    const bool hasSet = parseHourMinute(map.value(QStringLiteral("MoonSet")), &setFmt, nullptr);
    const bool hasTransit = parseHourMinute(map.value(QStringLiteral("MoonTransit")), &transitFmt, nullptr);

    // Stellarium バグ対策（Tcl 準拠）: 出/没/南中すべて非一致なら時刻は維持する
    if (hasRise || hasSet || hasTransit) {
        info.hasValidTimes = true;
        info.moonRise = hasRise ? riseFmt : QStringLiteral("--:--");
        info.moonSet = hasSet ? setFmt : QStringLiteral("--:--");
        info.moonTransit = hasTransit ? transitFmt : QStringLiteral("--:--");
    }

    const QString rawAge = map.value(QStringLiteral("MoonAge")).trimmed();
    static const QRegularExpression ageRe(QStringLiteral(R"(^[0-9.]+$)"));
    if (ageRe.match(rawAge).hasMatch()) {
        bool ok = false;
        const double ageVal = rawAge.toDouble(&ok);
        if (ok) {
            info.hasValidAge = true;
            info.moonAge = QString::number(ageVal, 'f', 1);
        }
    } else if (!rawAge.isEmpty()) {
        info.hasValidAge = true;
        info.moonAge = QStringLiteral("-");
    }

    return info;
}

SchedulerFlagDecision evaluateSchedulerFlags(bool flagDo,
                                             bool checkLightMoon,
                                             bool checkAstroDawn,
                                             int currentSeconds,
                                             int sunRiseSeconds,
                                             int sunSetSeconds,
                                             int astronomicalDawnSeconds)
{
    SchedulerFlagDecision decision;
    if (!flagDo) {
        return decision;
    }

    if (checkLightMoon && sunRiseSeconds >= 0 && sunSetSeconds >= 0) {
        if (sunSetSeconds < currentSeconds || currentSeconds < sunRiseSeconds) {
            decision.lightMoonPollution = true;
        }
    }

    if (checkAstroDawn && astronomicalDawnSeconds >= 0 && sunRiseSeconds >= 0) {
        if (astronomicalDawnSeconds <= currentSeconds && currentSeconds <= sunRiseSeconds) {
            decision.astronomicalDawn = true;
        }
    }

    return decision;
}

QVector<UserTimeEntry> defaultUserTimeList()
{
    UserTimeEntry nowEntry;
    nowEntry.isNow = true;
    nowEntry.label = QStringLiteral("NOW");
    nowEntry.timeValue = QStringLiteral("-");

    UserTimeEntry preset;
    preset.isNow = false;
    preset.label = QStringLiteral("20:00");
    preset.timeValue = QStringLiteral("20:00");

    return {nowEntry, preset};
}

QVector<UserTimeEntry> parseUserTimeList(const QString &content)
{
    QVector<UserTimeEntry> list;
    QString normalized = content;
    normalized.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    static const QRegularExpression timeRe(QStringLiteral(R"(^([0-9]+)\s*:\s*([0-9]+))"));
    static const QRegularExpression wordRe(QStringLiteral(R"(^([A-Za-z]+)\s*)"));

    const QStringList lines = normalized.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QRegularExpressionMatch timeMatch = timeRe.match(line);
        if (timeMatch.hasMatch()) {
            const int hh = parseDecimalNoOctal(timeMatch.captured(1)) % 24;
            const int mm = parseDecimalNoOctal(timeMatch.captured(2)) % 60;
            const QString formatted = QStringLiteral("%1:%2")
                                          .arg(hh, 2, 10, QLatin1Char('0'))
                                          .arg(mm, 2, 10, QLatin1Char('0'));
            UserTimeEntry entry;
            entry.isNow = false;
            entry.label = formatted;
            entry.timeValue = formatted;
            list.append(entry);
            continue;
        }

        const QRegularExpressionMatch wordMatch = wordRe.match(line);
        if (wordMatch.hasMatch() && wordMatch.captured(1).compare(QLatin1String("now"), Qt::CaseInsensitive) == 0) {
            UserTimeEntry entry;
            entry.isNow = true;
            entry.label = QStringLiteral("NOW");
            entry.timeValue = QStringLiteral("-");
            list.append(entry);
        }
    }

    if (list.isEmpty()) {
        return defaultUserTimeList();
    }
    return list;
}

QString resolveSkyImagePath(const QString &rawFilename, const QString &scriptDir)
{
    QString filename = rawFilename.trimmed();
    static const QRegularExpression driveAbsRe(QStringLiteral(R"(^[A-Za-z]:[/\\])"));
    if (driveAbsRe.match(filename).hasMatch()
        || filename.startsWith(QLatin1Char('/'))
        || filename.startsWith(QLatin1Char('\\'))) {
        filename.replace(QLatin1Char('\\'), QLatin1Char('/'));
        return filename;
    }

    QString dir = scriptDir.trimmed();
    dir.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (dir.endsWith(QLatin1Char('/'))) {
        dir.chop(1);
    }
    filename.replace(QLatin1Char('\\'), QLatin1Char('/'));

    if (dir.isEmpty()) {
        return QStringLiteral("media/%1").arg(filename);
    }
    return QStringLiteral("%1/media/%2").arg(dir, filename);
}

QVector<SkyImageEntry> parseSkyImageList(const QString &content, const QString &scriptDir)
{
    QVector<SkyImageEntry> entries;
    QString normalized = content;
    normalized.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const QStringList lines = normalized.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QStringList cols = line.split(QLatin1Char(','));
        if (cols.size() < 6) {
            continue;
        }

        SkyImageEntry entry;
        entry.id = cols.at(0).trimmed();
        entry.rawFilename = cols.at(1).trimmed();
        entry.resolvedPath = resolveSkyImagePath(entry.rawFilename, scriptDir);
        entry.frame = cols.at(2).trimmed();
        entry.lon = cols.at(3).trimmed();
        entry.lat = cols.at(4).trimmed();
        entry.angSize = cols.at(5).trimmed();

        const QString s6 = (cols.size() >= 7) ? cols.at(6).trimmed() : QString();
        const QString s7 = (cols.size() >= 8) ? cols.at(7).trimmed() : QString();
        const QString s8 = (cols.size() >= 9) ? cols.at(8).trimmed() : QString();
        entry.rotation = s6.isEmpty() ? QStringLiteral("0") : s6;
        entry.minRes = s7.isEmpty() ? QStringLiteral("2.5") : s7;
        entry.maxBright = s8.isEmpty() ? QStringLiteral("-14") : s8;

        entries.append(entry);
    }
    return entries;
}

QString buildLoadSkyImageCommand(const SkyImageEntry &entry)
{
    return QStringLiteral("core.loadSkyImage(\"%1\",\"%2\",%3,%4,%5,%6,%7,%8,true,\"%9\")")
        .arg(escapeDoubleQuoted(entry.id),
             escapeDoubleQuoted(entry.resolvedPath),
             entry.lon,
             entry.lat,
             entry.angSize,
             entry.rotation,
             entry.minRes,
             entry.maxBright,
             escapeDoubleQuoted(entry.frame));
}

QString buildRemoveSkyImageCommand(const QString &imageId)
{
    return QStringLiteral("core.removeSkyImage(\"%1\")").arg(escapeDoubleQuoted(imageId));
}

QStringList buildSkyImageToggleCommands(const QVector<SkyImageEntry> &entries,
                                        QVector<bool> &checkedStates,
                                        int targetIndex,
                                        bool newChecked,
                                        bool soloMode)
{
    QStringList commands;
    if (targetIndex < 0 || targetIndex >= entries.size() || targetIndex >= checkedStates.size()) {
        return commands;
    }

    if (!newChecked) {
        checkedStates[targetIndex] = false;
        commands.append(buildRemoveSkyImageCommand(entries.at(targetIndex).id));
        return commands;
    }

    checkedStates[targetIndex] = true;
    if (!soloMode) {
        commands.append(buildLoadSkyImageCommand(entries.at(targetIndex)));
        return commands;
    }

    // media-gui.tcl の display_sky_image と同順:
    // 既存の最初の 1 件を remove -> 新規を load -> 残りの既存チェックを remove
    int i = 0;
    for (; i < entries.size() && i < checkedStates.size(); ++i) {
        if (i != targetIndex && checkedStates.at(i)) {
            checkedStates[i] = false;
            commands.append(buildRemoveSkyImageCommand(entries.at(i).id));
            break;
        }
    }
    commands.append(buildLoadSkyImageCommand(entries.at(targetIndex)));
    for (; i < entries.size() && i < checkedStates.size(); ++i) {
        if (i != targetIndex && checkedStates.at(i)) {
            checkedStates[i] = false;
            commands.append(buildRemoveSkyImageCommand(entries.at(i).id));
        }
    }
    return commands;
}

QStringList buildRemoveAllSkyImagesCommands(const QVector<SkyImageEntry> &entries,
                                            QVector<bool> &checkedStates)
{
    QStringList commands;
    const int count = qMin(entries.size(), checkedStates.size());
    for (int i = 0; i < count; ++i) {
        if (checkedStates.at(i)) {
            commands.append(buildRemoveSkyImageCommand(entries.at(i).id));
            checkedStates[i] = false;
        }
    }
    return commands;
}

QUrl buildInfoServerFileUrl(const QString &host, quint16 infoServerPort, const QString &fileName)
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(normalizeHost(host));
    url.setPort(static_cast<int>(infoServerPort == 0 ? 8091 : infoServerPort));

    QString cleanName = fileName.trimmed();
    while (cleanName.startsWith(QLatin1Char('/'))) {
        cleanName.remove(0, 1);
    }
    url.setPath(QLatin1Char('/') + cleanName);
    return url;
}

} // namespace isc::datemedia
