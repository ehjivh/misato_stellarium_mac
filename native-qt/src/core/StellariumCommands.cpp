#include "core/StellariumCommands.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QStandardPaths>
#include <cmath>

namespace isc::commands {
namespace {

// misato-gui.tcl の hr_str（ハイフン 67 文字）
const QString &horizontalRule()
{
    static const QString kRule(67, QLatin1Char('-'));
    return kRule;
}

QString formatNumberFixed(double value, int decimals)
{
    // "-0.0" 等の負のゼロ表記を避ける
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

QString escapeDoubleQuoted(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return escaped;
}

QString decodeNumericEntities(const QString &input)
{
    QString out = input;

    static const QRegularExpression hexRegex(QStringLiteral(R"(&#x([0-9A-Fa-f]+);)"));
    QRegularExpressionMatchIterator hexIt = hexRegex.globalMatch(out);
    QList<QRegularExpressionMatch> hexMatches;
    while (hexIt.hasNext()) {
        hexMatches.append(hexIt.next());
    }
    for (int i = hexMatches.size() - 1; i >= 0; --i) {
        const auto &m = hexMatches.at(i);
        bool ok = false;
        const uint codePoint = m.captured(1).toUInt(&ok, 16);
        if (ok && codePoint <= 0x10FFFFu) {
            out.replace(m.capturedStart(0), m.capturedLength(0), QString::fromUcs4(&codePoint, 1));
        }
    }

    static const QRegularExpression decRegex(QStringLiteral(R"(&#([0-9]+);)"));
    QRegularExpressionMatchIterator decIt = decRegex.globalMatch(out);
    QList<QRegularExpressionMatch> decMatches;
    while (decIt.hasNext()) {
        decMatches.append(decIt.next());
    }
    for (int i = decMatches.size() - 1; i >= 0; --i) {
        const auto &m = decMatches.at(i);
        bool ok = false;
        const uint codePoint = m.captured(1).toUInt(&ok, 10);
        if (ok && codePoint <= 0x10FFFFu) {
            out.replace(m.capturedStart(0), m.capturedLength(0), QString::fromUcs4(&codePoint, 1));
        }
    }

    return out;
}

QString decodeHtmlEntities(const QString &input)
{
    QString text = decodeNumericEntities(input);

    // 主要な名前付きエンティティを置換（&amp; は多重展開防止のため最後に処理）
    static const QPair<QLatin1String, const char16_t *> kEntities[] = {
        {QLatin1String("&alpha;"), u"α"},
        {QLatin1String("&beta;"), u"β"},
        {QLatin1String("&gamma;"), u"γ"},
        {QLatin1String("&delta;"), u"δ"},
        {QLatin1String("&epsilon;"), u"ε"},
        {QLatin1String("&zeta;"), u"ζ"},
        {QLatin1String("&eta;"), u"η"},
        {QLatin1String("&theta;"), u"θ"},
        {QLatin1String("&iota;"), u"ι"},
        {QLatin1String("&kappa;"), u"κ"},
        {QLatin1String("&lambda;"), u"λ"},
        {QLatin1String("&mu;"), u"μ"},
        {QLatin1String("&nu;"), u"ν"},
        {QLatin1String("&xi;"), u"ξ"},
        {QLatin1String("&omicron;"), u"ο"},
        {QLatin1String("&pi;"), u"π"},
        {QLatin1String("&rho;"), u"ρ"},
        {QLatin1String("&sigma;"), u"σ"},
        {QLatin1String("&tau;"), u"τ"},
        {QLatin1String("&upsilon;"), u"υ"},
        {QLatin1String("&phi;"), u"φ"},
        {QLatin1String("&chi;"), u"χ"},
        {QLatin1String("&psi;"), u"ψ"},
        {QLatin1String("&omega;"), u"ω"},
        {QLatin1String("&nbsp;"), u" "},
        {QLatin1String("&lt;"), u"<"},
        {QLatin1String("&gt;"), u">"},
        {QLatin1String("&quot;"), u"\""},
        {QLatin1String("&apos;"), u"'"},
        {QLatin1String("&deg;"), u"°"},
        {QLatin1String("&plusmn;"), u"±"},
        {QLatin1String("&times;"), u"×"},
        {QLatin1String("&minus;"), u"−"},
        {QLatin1String("&prime;"), u"′"},
        {QLatin1String("&Prime;"), u"″"},
        {QLatin1String("&hellip;"), u"…"},
    };

    for (const auto &entry : kEntities) {
        text.replace(entry.first, QString::fromUtf16(entry.second));
    }
    text.replace(QLatin1String("&amp;"), QLatin1String("&"));
    return text;
}

void appendUniquePath(QStringList &list, const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    const QString cleaned = QDir::cleanPath(trimmed);
    if (!list.contains(cleaned)) {
        list.append(cleaned);
    }
}

} // namespace

QString formatSelectionInfoHtml(const QString &html)
{
    if (html.isEmpty()) {
        return QString();
    }

    QString text = html;
    text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    static const QRegularExpression hrRegex(QStringLiteral(R"(<hr\b[^>]*>)"),
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression brRegex(QStringLiteral(R"(<br\s*/?>)"),
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression blockEndRegex(QStringLiteral(R"(</(?:h[0-9]|p|div|tr|li)>)"),
                                                  QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression tagRegex(QStringLiteral(R"(<[^>]+>)"));
    static const QRegularExpression multiNewlineRegex(QStringLiteral(R"(\n{3,})"));

    text.replace(hrRegex, QStringLiteral("\n%1\n").arg(horizontalRule()));
    text.replace(brRegex, QStringLiteral("\n"));
    text.replace(blockEndRegex, QStringLiteral("\n"));
    text.replace(QLatin1String("<sup>"), QLatin1String("^"), Qt::CaseInsensitive);
    text.replace(QLatin1String("<sub>"), QLatin1String("_"), Qt::CaseInsensitive);
    text.remove(tagRegex);

    text = decodeHtmlEntities(text);

    // 各行末の不要な空白を取り除く
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString &line : lines) {
        while (!line.isEmpty() && (line.endsWith(QLatin1Char(' ')) || line.endsWith(QLatin1Char('\t')))) {
            line.chop(1);
        }
    }
    text = lines.join(QLatin1Char('\n'));
    text.replace(multiNewlineRegex, QStringLiteral("\n\n"));
    return text.trimmed();
}

QVector<ObjectListEntry> parseObjectListText(const QString &content)
{
    QVector<ObjectListEntry> entries;
    QString normalized = content;
    normalized.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const QStringList lines = normalized.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QStringList parts = line.split(QLatin1Char(','));
        if (parts.size() >= 2) {
            const QString label = parts.at(0).trimmed();
            const QString target = parts.at(1).trimmed();
            if (label.isEmpty() && target.isEmpty()) {
                continue;
            }
            ObjectListEntry entry;
            entry.label = label.isEmpty() ? target : label;
            entry.target = target.isEmpty() ? label : target;
            entries.append(entry);
        } else if (line == QLatin1String("-")) {
            ObjectListEntry spacer;
            spacer.isSpacer = true;
            entries.append(spacer);
        } else {
            ObjectListEntry entry;
            entry.label = line;
            entry.target = line;
            entries.append(entry);
        }
    }
    return entries;
}

QStringList buildDataFileSearchPaths(const QString &ioDirectory, const QString &scriptDir)
{
    QStringList dirs;
    const QString trimmedIo = ioDirectory.trimmed();
    QString trimmedScript = scriptDir.trimmed();
    while (trimmedScript.endsWith(QLatin1Char('/'))) {
        trimmedScript.chop(1);
    }

    if (!trimmedIo.isEmpty()) {
        appendUniquePath(dirs, trimmedIo);
        if (!trimmedScript.isEmpty()) {
            appendUniquePath(dirs, QDir(trimmedIo).filePath(QStringLiteral("scripts/%1").arg(trimmedScript)));
        }
    }

    if (!trimmedScript.isEmpty() && QFileInfo(trimmedScript).isAbsolute()) {
        appendUniquePath(dirs, trimmedScript);
    }

    const QString home = QDir::homePath();
    if (!trimmedScript.isEmpty()) {
#if defined(Q_OS_MACOS)
        appendUniquePath(dirs, QDir(home).filePath(
                                   QStringLiteral("Library/Application Support/Stellarium/scripts/%1").arg(trimmedScript)));
#elif defined(Q_OS_WIN)
        const QString appData = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        if (!appData.isEmpty()) {
            appendUniquePath(dirs, QDir(appData).filePath(
                                       QStringLiteral("Stellarium/scripts/%1").arg(trimmedScript)));
        }
        appendUniquePath(dirs, QStringLiteral("C:/Program Files/Stellarium/scripts/%1").arg(trimmedScript));
#else
        appendUniquePath(dirs, QDir(home).filePath(
                                   QStringLiteral(".stellarium/scripts/%1").arg(trimmedScript)));
#endif
    }

    appendUniquePath(dirs, QDir::currentPath());
    if (!trimmedScript.isEmpty()) {
        appendUniquePath(dirs, QDir::current().filePath(trimmedScript));
    }

    return dirs;
}

QString resolveDataFile(const QString &fileName, const QStringList &searchDirs)
{
    const QString trimmed = fileName.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    for (const QString &dir : searchDirs) {
        if (dir.trimmed().isEmpty()) {
            continue;
        }
        const QString candidate = QDir(dir).filePath(trimmed);
        const QFileInfo info(candidate);
        if (info.exists() && info.isFile()) {
            return info.filePath();
        }
    }
    return QString();
}

bool loadObjectListFile(const QString &filePath, QVector<ObjectListEntry> *outEntries)
{
    if (!outEntries) {
        return false;
    }
    outEntries->clear();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QString content = QString::fromUtf8(file.readAll());
    *outEntries = parseObjectListText(content);
    return true;
}

QMap<QString, QString> parseKeyValueCsv(const QString &content)
{
    QMap<QString, QString> result;
    QString normalized = content;
    normalized.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const QStringList lines = normalized.split(QLatin1Char('\n'));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const QStringList parts = line.split(QLatin1Char(','));
        if (parts.size() == 2) {
            const QString key = parts.at(0).trimmed();
            const QString value = parts.at(1).trimmed();
            if (!key.isEmpty()) {
                result.insert(key, value);
            }
        }
    }
    return result;
}

QStringList starLabelGroupKeys(const QString &groupName)
{
    static const QStringList kSolarSystem = {
        QStringLiteral("Sun"), QStringLiteral("Moon"), QStringLiteral("Mercury"),
        QStringLiteral("Venus"), QStringLiteral("Earth"), QStringLiteral("Mars"),
        QStringLiteral("Jupiter"), QStringLiteral("Saturn"), QStringLiteral("Uranus"),
        QStringLiteral("Neptune"), QStringLiteral("Pluto")
    };
    static const QStringList kSpring = {
        QStringLiteral("Polaris"), QStringLiteral("Mizar"), QStringLiteral("Spica"),
        QStringLiteral("Arcturus"), QStringLiteral("Regulus"), QStringLiteral("Denebola"),
        QStringLiteral("CorCaroli"), QStringLiteral("RigilKentaurus"), QStringLiteral("Acrux")
    };
    static const QStringList kSummer = {
        QStringLiteral("Polaris"), QStringLiteral("Vega"), QStringLiteral("Altair"),
        QStringLiteral("Deneb"), QStringLiteral("Albireo"), QStringLiteral("Antares")
    };
    static const QStringList kAutumn = {
        QStringLiteral("Polaris"), QStringLiteral("Fomalhaut"), QStringLiteral("Diphda"),
        QStringLiteral("Alpheratz"), QStringLiteral("Mira")
    };
    static const QStringList kWinter = {
        QStringLiteral("Polaris"), QStringLiteral("M45"), QStringLiteral("Betelgeuse"),
        QStringLiteral("Rigel"), QStringLiteral("Sirius"), QStringLiteral("Procyon"),
        QStringLiteral("Pollux"), QStringLiteral("Castor"), QStringLiteral("Capella"),
        QStringLiteral("Aldebaran"), QStringLiteral("Canopus")
    };

    if (groupName == QLatin1String("solarsystem")) {
        return kSolarSystem;
    }
    if (groupName == QLatin1String("spring")) {
        return kSpring;
    }
    if (groupName == QLatin1String("summer")) {
        return kSummer;
    }
    if (groupName == QLatin1String("autumn")) {
        return kAutumn;
    }
    if (groupName == QLatin1String("winter")) {
        return kWinter;
    }
    if (groupName == QLatin1String("fixedstars")) {
        QStringList all;
        all << kSpring << kSummer << kAutumn << kWinter;
        return all;
    }
    return {};
}

QStringList buildStarLabelCommands(const QMap<QString, QString> &labelIds,
                                   const QStringList &starKeys,
                                   bool show,
                                   const QString &appLanguage)
{
    QStringList commands;

    // 対象キーおよび言語バリアント（key.xxx）をすべて非表示にする
    for (const QString &key : starKeys) {
        const QString prefix = key + QLatin1Char('.');
        for (auto it = labelIds.constBegin(); it != labelIds.constEnd(); ++it) {
            if (it.key().startsWith(prefix)) {
                commands.append(QStringLiteral("LabelMgr.setLabelShow(%1,false)").arg(it.value()));
            }
        }
        if (labelIds.contains(key)) {
            commands.append(QStringLiteral("LabelMgr.setLabelShow(%1,false)").arg(labelIds.value(key)));
        }
    }

    if (!show) {
        return commands;
    }

    for (const QString &key : starKeys) {
        QStringList candidates;
        if (appLanguage == QLatin1String("KANA")) {
            candidates << (key + QStringLiteral(".ja^"))
                       << (key + QStringLiteral(".ja"))
                       << key;
        } else if (appLanguage == QLatin1String("ja_JP")) {
            candidates << (key + QStringLiteral(".ja"))
                       << key;
        } else {
            const QString langShort = appLanguage.left(2);
            if (!langShort.isEmpty()) {
                candidates << (key + QLatin1Char('.') + langShort);
            }
            candidates << key;
        }

        for (const QString &candidate : candidates) {
            if (labelIds.contains(candidate)) {
                commands.append(QStringLiteral("LabelMgr.setLabelShow(%1,true)").arg(labelIds.value(candidate)));
                break;
            }
        }
    }

    return commands;
}

QString constellationEnglishName(const QString &nativeName)
{
    // misato-gui.tcl の asarr_native_to_english と同一の変換表
    static const QHash<QString, QString> kTable = {
        {QStringLiteral("Aquila"), QStringLiteral("Eagle")},
        {QStringLiteral("Andromeda"), QStringLiteral("Andromeda")},
        {QStringLiteral("Sculptor"), QStringLiteral("Sculptor")},
        {QStringLiteral("Ara"), QStringLiteral("Altar")},
        {QStringLiteral("Libra"), QStringLiteral("Scales")},
        {QStringLiteral("Cetus"), QStringLiteral("Whale")},
        {QStringLiteral("Aries"), QStringLiteral("Ram")},
        {QStringLiteral("Scutum"), QStringLiteral("Shield")},
        {QStringLiteral("Pyxis"), QStringLiteral("Mariner Compass")},
        {QStringLiteral("Bootes"), QStringLiteral("Bootes")},
        {QStringLiteral("Caelum"), QStringLiteral("Engraving Tool")},
        {QStringLiteral("Chamaeleon"), QStringLiteral("Chameleon")},
        {QStringLiteral("Cancer"), QStringLiteral("Crab")},
        {QStringLiteral("Capricornus"), QStringLiteral("Capricornus")},
        {QStringLiteral("Carina"), QStringLiteral("Keel")},
        {QStringLiteral("Cassiopeia"), QStringLiteral("Cassiopeia")},
        {QStringLiteral("Centaurus"), QStringLiteral("Centaur")},
        {QStringLiteral("Cepheus"), QStringLiteral("Cepheus")},
        {QStringLiteral("Coma Berenices"), QStringLiteral("Bernice's Hair")},
        {QStringLiteral("Canes Venatici"), QStringLiteral("Hunting Dogs")},
        {QStringLiteral("Auriga"), QStringLiteral("Charioteer")},
        {QStringLiteral("Columba"), QStringLiteral("Dove")},
        {QStringLiteral("Circinus"), QStringLiteral("Drawing Compass")},
        {QStringLiteral("Crater"), QStringLiteral("Cup")},
        {QStringLiteral("Corona Australis"), QStringLiteral("Southern Crown")},
        {QStringLiteral("Corona Borealis"), QStringLiteral("Northern Crown")},
        {QStringLiteral("Corvus"), QStringLiteral("Crow")},
        {QStringLiteral("Crux"), QStringLiteral("Southern Cross")},
        {QStringLiteral("Cygnus"), QStringLiteral("Swan")},
        {QStringLiteral("Delphinus"), QStringLiteral("Dolphin")},
        {QStringLiteral("Dorado"), QStringLiteral("Swordfish")},
        {QStringLiteral("Draco"), QStringLiteral("Dragon")},
        {QStringLiteral("Norma"), QStringLiteral("Carpenter's Square")},
        {QStringLiteral("Eridanus"), QStringLiteral("Eridanus")},
        {QStringLiteral("Sagitta"), QStringLiteral("Arrow")},
        {QStringLiteral("Fornax"), QStringLiteral("Furnace")},
        {QStringLiteral("Gemini"), QStringLiteral("Twins")},
        {QStringLiteral("Camelopardalis"), QStringLiteral("Giraffe")},
        {QStringLiteral("Canis Major"), QStringLiteral("Greater Dog")},
        {QStringLiteral("Ursa Major"), QStringLiteral("Great Bear")},
        {QStringLiteral("Grus"), QStringLiteral("Crane")},
        {QStringLiteral("Hercules"), QStringLiteral("Hercules")},
        {QStringLiteral("Horologium"), QStringLiteral("Clock")},
        {QStringLiteral("Hydra"), QStringLiteral("Water Snake")},
        {QStringLiteral("Hydrus"), QStringLiteral("Lesser Water Snake")},
        {QStringLiteral("Indus"), QStringLiteral("Indian")},
        {QStringLiteral("Lacerta"), QStringLiteral("Lizard")},
        {QStringLiteral("Monoceros"), QStringLiteral("Unicorn")},
        {QStringLiteral("Lepus"), QStringLiteral("Hare")},
        {QStringLiteral("Leo"), QStringLiteral("Lion")},
        {QStringLiteral("Lupus"), QStringLiteral("Wolf")},
        {QStringLiteral("Lynx"), QStringLiteral("Lynx")},
        {QStringLiteral("Lyra"), QStringLiteral("Lyre")},
        {QStringLiteral("Antlia"), QStringLiteral("Air Pump")},
        {QStringLiteral("Microscopium"), QStringLiteral("Microscope")},
        {QStringLiteral("Musca"), QStringLiteral("Fly")},
        {QStringLiteral("Octans"), QStringLiteral("Octant")},
        {QStringLiteral("Apus"), QStringLiteral("Bird of Paradise")},
        {QStringLiteral("Ophiuchus"), QStringLiteral("Serpent Bearer")},
        {QStringLiteral("Orion"), QStringLiteral("Orion")},
        {QStringLiteral("Pavo"), QStringLiteral("Peacock")},
        {QStringLiteral("Pegasus"), QStringLiteral("Pegasus")},
        {QStringLiteral("Pictor"), QStringLiteral("Painter's Easel")},
        {QStringLiteral("Perseus"), QStringLiteral("Perseus")},
        {QStringLiteral("Equuleus"), QStringLiteral("Little Horse")},
        {QStringLiteral("Canis Minor"), QStringLiteral("Lesser Dog")},
        {QStringLiteral("Leo Minor"), QStringLiteral("Lesser Lion")},
        {QStringLiteral("Vulpecula"), QStringLiteral("Fox")},
        {QStringLiteral("Ursa Minor"), QStringLiteral("Lesser Bear")},
        {QStringLiteral("Phoenix"), QStringLiteral("Phoenix")},
        {QStringLiteral("Pisces"), QStringLiteral("Fishes")},
        {QStringLiteral("Piscis Austrinus"), QStringLiteral("Southern Fish")},
        {QStringLiteral("Volans"), QStringLiteral("Flying Fish")},
        {QStringLiteral("Puppis"), QStringLiteral("Stern")},
        {QStringLiteral("Reticulum"), QStringLiteral("Reticle")},
        {QStringLiteral("Sagittarius"), QStringLiteral("Archer")},
        {QStringLiteral("Scorpius"), QStringLiteral("Scorpion")},
        {QStringLiteral("Serpens"), QStringLiteral("Serpent")},
        {QStringLiteral("Sextans"), QStringLiteral("Sextant")},
        {QStringLiteral("Mensa"), QStringLiteral("Table Mountain")},
        {QStringLiteral("Taurus"), QStringLiteral("Bull")},
        {QStringLiteral("Telescopium"), QStringLiteral("Telescope")},
        {QStringLiteral("Tucana"), QStringLiteral("Toucan")},
        {QStringLiteral("Triangulum"), QStringLiteral("Triangle")},
        {QStringLiteral("Triangulum Australe"), QStringLiteral("Southern Triangle")},
        {QStringLiteral("Aquarius"), QStringLiteral("Water Bearer")},
        {QStringLiteral("Virgo"), QStringLiteral("Maiden")},
        {QStringLiteral("Vela"), QStringLiteral("Sails")}
    };

    const auto it = kTable.constFind(nativeName);
    return (it != kTable.constEnd()) ? it.value() : nativeName;
}

QStringList buildConstellationCommands(const QStringList &nativeNames, bool select, int majorVersion)
{
    const QString func = select ? QStringLiteral("ConstellationMgr.selectConstellation")
                                : QStringLiteral("ConstellationMgr.deselectConstellation");
    QStringList commands;

    for (const QString &nativeName : nativeNames) {
        if (majorVersion >= 25) {
            if (nativeName == QLatin1String("Bootes")) {
                // skycultures の差異（Boötes / Bootes）に対応するため両方送信する
                commands.append(QStringLiteral("%1(\"%2\")").arg(func, QString::fromUtf8("Bo\xC3\xB6tes")));
            }
            const QString english = constellationEnglishName(nativeName);
            commands.append(QStringLiteral("%1(\"%2\")").arg(func, escapeDoubleQuoted(english)));
        } else {
            commands.append(QStringLiteral("%1(\"%2\")").arg(func, escapeDoubleQuoted(nativeName)));
        }
    }

    return commands;
}

QStringList buildAsterismCommands(const QString &asterismName, bool select)
{
    const QString escaped = escapeDoubleQuoted(asterismName);
    if (select) {
        return {
            QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
            QStringLiteral("AsterismMgr.selectAsterism(\"%1\")").arg(escaped),
            QStringLiteral("AsterismMgr.setFlagLines(true)")
        };
    }
    return {
        QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
        QStringLiteral("AsterismMgr.deselectAsterism(\"%1\")").arg(escaped)
    };
}

QString buildSelectObjectCommand(const QString &objectName)
{
    return QStringLiteral("core.selectObjectByName(\"%1\",true)").arg(escapeDoubleQuoted(objectName.trimmed()));
}

QString buildSetDateCommand(const QString &isoDateTime)
{
    return QStringLiteral("core.setDate(\"%1\",\"local\")").arg(escapeDoubleQuoted(isoDateTime.trimmed()));
}

QString buildSetObserverLocationCommand(const QString &lon,
                                        const QString &lat,
                                        const QString &alt,
                                        const QString &planet)
{
    return QStringLiteral("core.setObserverLocation(%1,%2,%3,0.0,\"Our Observatory\",\"%4\")")
        .arg(lon.trimmed(), lat.trimmed(), alt.trimmed(), escapeDoubleQuoted(planet.trimmed()));
}

QString buildMoveToAltAziCommand(double alt, double az, double duration)
{
    const double clampedAlt = adjustClamped(alt, 0.0, 0.0, 90.0);
    const double wrappedAz = wrapAzimuth(az);
    const QString altStr = (clampedAlt > 89.99999)
        ? QStringLiteral("89.99999")
        : formatNumberFixed(clampedAlt, 3);
    const QString azStr = formatNumberFixed(wrappedAz, 2);
    const QString durStr = (duration == 0.0) ? QStringLiteral("0.0") : QString::number(duration);
    return QStringLiteral("core.moveToAltAzi(\"%1\",\"%2\",%3)").arg(altStr, azStr, durStr);
}

QString buildCatalogFilterCommand(bool ngc, bool ic, bool messier)
{
    const int mask = (ngc ? 1 : 0) | (ic ? 2 : 0) | (messier ? 4 : 0);
    return QStringLiteral("NebulaMgr.setCatalogFilters(%1)").arg(mask);
}

QStringList buildAppLanguageCommands(const QString &selectedLang,
                                     bool isDomeMode,
                                     const QString &previousSentLang,
                                     QString *outEffectiveLang)
{
    const QString trimmed = selectedLang.trimmed();
    const QString effective = (trimmed == QLatin1String("KANA")) ? QStringLiteral("ja_JP") : trimmed;
    if (outEffectiveLang) {
        *outEffectiveLang = effective;
    }

    QStringList commands;
    commands.append(QStringLiteral("core.setAppLanguage(\"%1\")").arg(escapeDoubleQuoted(effective)));
    if (isDomeMode && previousSentLang != effective) {
        commands.append(QStringLiteral("updateCardinal.ssc"));
    }
    return commands;
}

QStringList buildGuiInfoCommands(const QString &mode)
{
    if (mode == QLatin1String("Off")) {
        return {
            QStringLiteral("StelMovementMgr.setFlagEnableMouseZooming(false)"),
            QStringLiteral("StelMovementMgr.setFlagEnableMouseNavigation(false)"),
            QStringLiteral("core.setSelectedObjectMarkerVisible(false)"),
            QStringLiteral("core.setGuiVisible(false)"),
            QStringLiteral("core.setSelectedObjectInfo(\"None\")")
        };
    }

    QString infoLevel = QStringLiteral("None");
    if (mode == QLatin1String("INFO1")) {
        infoLevel = QStringLiteral("ShortInfo");
    } else if (mode == QLatin1String("2")) {
        infoLevel = QStringLiteral("DefaultInfo");
    } else if (mode == QLatin1String("3")) {
        infoLevel = QStringLiteral("AllInfo");
    }

    return {
        QStringLiteral("StelMovementMgr.setFlagEnableMouseZooming(true)"),
        QStringLiteral("StelMovementMgr.setFlagEnableMouseNavigation(true)"),
        QStringLiteral("core.setSelectedObjectMarkerVisible(true)"),
        QStringLiteral("core.setGuiVisible(true)"),
        QStringLiteral("core.setSelectedObjectInfo(\"%1\")").arg(infoLevel)
    };
}

QStringList buildDsoZoomCommands(const QString &fovLabel, bool isDomeMode)
{
    QStringList commands;
    if (isDomeMode) {
        commands.append(QStringLiteral("LandscapeMgr.setFlagLandscape(false)"));
        commands.append(QStringLiteral("core.setSelectedObjectMarkerVisible(false)"));
    }
    commands.append(QStringLiteral("moveZoomToSelectedFov%1.ssc").arg(fovLabel.trimmed()));
    return commands;
}

QStringList buildResetConstellationCommands()
{
    return {
        QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
        QStringLiteral("AsterismMgr.deselectAsterisms()"),
        QStringLiteral("AsterismMgr.deselectAsterisms()"),
        QStringLiteral("ConstellationMgr.setFlagZodiac(false)"),
        QStringLiteral("StarMgr.setFlagLabels(false)"),
        QStringLiteral("StarMgr.setLabelsAmount(0.0)"),
        QStringLiteral("ConstellationMgr.setFlagBoundaries(false)"),
        QStringLiteral("ConstellationMgr.setFlagArt(false)"),
        QStringLiteral("ConstellationMgr.setFlagLines(false)"),
        QStringLiteral("ConstellationMgr.setFlagLabels(false)"),
        QStringLiteral("unsetConstellationAll.ssc")
    };
}

QStringList buildResetSolarSystemCommands(int initMoonScale, int initSunScale)
{
    return {
        QStringLiteral("SolarSystem.setFlagLabels(false)"),
        QStringLiteral("SolarSystem.setLabelsAmount(0.0)"),
        QStringLiteral("unsetEarthOrbitLabels.ssc"),
        QStringLiteral("unsetEarthOrbit.ssc"),
        QStringLiteral("initPlanetaryOrbits.ssc"),
        QStringLiteral("SolarSystem.setFlagPlanetScale(false)"),
        QStringLiteral("SolarSystem.setPlanetScale(1)"),
        QStringLiteral("SolarSystem.setFlagDrawMoonHalo(false)"),
        QStringLiteral("SolarSystem.setFlagMoonScale(true)"),
        QStringLiteral("SolarSystem.setMoonScale(%1)").arg(initMoonScale),
        QStringLiteral("SolarSystem.setFlagDrawSunHalo(false)"),
        QStringLiteral("SolarSystem.setFlagSunScale(true)"),
        QStringLiteral("SolarSystem.setSunScale(%1)").arg(initSunScale)
    };
}

QStringList buildResetGridLinesCommands()
{
    return {
        QStringLiteral("GridLinesMgr.setFlagGridlines(false)"),
        QStringLiteral("GridLinesMgr.setFlagAzimuthalGrid(false)"),
        QStringLiteral("GridLinesMgr.setFlagEclipticGrid(false)"),
        QStringLiteral("unsetEclipticDateLabels.ssc"),
        QStringLiteral("GridLinesMgr.setFlagEclipticLine(false)"),
        QStringLiteral("GridLinesMgr.setFlagEquatorGrid(false)"),
        QStringLiteral("GridLinesMgr.setFlagEquatorLine(false)"),
        QStringLiteral("unsetSunDiurnalMotion.ssc"),
        QStringLiteral("GridLinesMgr.setFlagGalacticGrid(false)"),
        QStringLiteral("GridLinesMgr.setFlagGalacticEquatorLine(false)")
    };
}

QStringList buildInitAllCommands(bool isDomeMode)
{
    QStringList commands = {
        QStringLiteral("core.setTimeRate(0.0)"),
        QStringLiteral("core.setMinFps(10.0)"),
        QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
        QStringLiteral("AsterismMgr.deselectAsterisms()"),
        QStringLiteral("AsterismMgr.deselectAsterisms()"),
        QStringLiteral("StelSkyDrawer.setAbsoluteStarScale(0.0)"),
        QStringLiteral("MilkyWay.setIntensity(0.0)"),
        QStringLiteral("ZodiacalLight.setIntensity(0.0)"),
        QStringLiteral("StelSkyLayerMgr.setFlagShow(false)"),
        QStringLiteral("unsetSolarSystem.ssc"),
        QStringLiteral("unsetConstellationAll.ssc"),
        QStringLiteral("ConstellationMgr.setFlagZodiac(false)"),
        QStringLiteral("MilkyWay.setFlagShow(false)"),
        QStringLiteral("ZodiacalLight.setFlagShow(false)"),
        QStringLiteral("SolarSystem.setFlagLabels(false)"),
        QStringLiteral("SolarSystem.setFlagOrbits(false)"),
        QStringLiteral("StarMgr.setFlagLabels(false)"),
        QStringLiteral("NebulaMgr.setFlagShow(false)"),
        QStringLiteral("SpecialMarkersMgr.setFlagFOVCircularMarker(false)"),
        QStringLiteral("LandscapeMgr.setFlagLandscape(false)"),
        QStringLiteral("LandscapeMgr.setFlagAtmosphere(false)"),
        QStringLiteral("unsetCardinal.ssc"),
        QStringLiteral("core.setSelectedObjectMarkerVisible(false)"),
        QStringLiteral("core.setSelectedObjectInfo(\"None\")"),
        QStringLiteral("SporadicMeteorMgr.setFlagShow(false)"),
        QStringLiteral("MeteorShowers.setEnableMarker(false)"),
        QStringLiteral("unsetFlagGridLines.ssc"),
        QStringLiteral("unsetEarthOrbit.ssc"),
        QStringLiteral("unsetEarthOrbitLabels.ssc"),
        QStringLiteral("unsetEclipticDateLabels.ssc"),
        QStringLiteral("unsetSunDiurnalMotion.ssc"),
        isDomeMode ? QStringLiteral("setFlagDomeMode.ssc") : QStringLiteral("unsetFlagDomeMode.ssc"),
        QStringLiteral("localInitLocation.ssc"),
        QStringLiteral("LandscapeMgr.setFlagLandscape(false)"),
    };
    if (isDomeMode) {
        commands.append(QStringLiteral("updateCardinal.ssc"));
    }
    commands.append(QStringLiteral("localInitView.ssc"));
    commands.append(QStringLiteral("LandscapeMgr.setFlagAtmosphere(true)"));
    commands.append(QStringLiteral("StelSkyDrawer.setLightPollutionLuminance(0.01)"));
    commands.append(QStringLiteral("localInitSettings.ssc"));
    commands.append(QStringLiteral("setLightPollution.ssc"));
    commands.append(QStringLiteral("setLandscape.ssc"));
    return commands;
}

double adjustClamped(double current, double delta, double minVal, double maxVal)
{
    double v = current + delta;
    if (v < minVal) {
        v = minVal;
    } else if (v > maxVal) {
        v = maxVal;
    }
    return v;
}

double adjustMultiplied(double current, double factor, double minVal, double maxVal)
{
    double v = current * factor;
    if (v < minVal) {
        v = minVal;
    } else if (v > maxVal) {
        v = maxVal;
    }
    return v;
}

double wrapLongitude(double value)
{
    double v = value;
    while (v > 180.0) {
        v = -180.0 + (v - 180.0);
    }
    while (v < -180.0) {
        v = 180.0 - (-180.0 - v);
    }
    return v;
}

double wrapAzimuth(double value)
{
    double v = value;
    while (v < 0.0) {
        v += 360.0;
    }
    while (v >= 360.0) {
        v -= 360.0;
    }
    return v;
}

double stepMinFps(double current, double delta)
{
    double v = current;
    if (delta > 0.0) {
        v = (current < 2.0) ? (current + delta) : (current + delta + delta);
    } else if (delta < 0.0) {
        v = (current < 3.0) ? (current + delta) : (current + delta + delta);
    }
    if (v < 1.0) {
        v = 1.0;
    }
    return v;
}

bool isHttpUrl(const QString &input)
{
    const QString lower = input.trimmed().toLower();
    return lower.startsWith(QLatin1String("http://")) || lower.startsWith(QLatin1String("https://"));
}

} // namespace isc::commands
