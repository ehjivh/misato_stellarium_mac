#include "ui/SeasonalPanels.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>

namespace isc::ui {
namespace {

struct NamedTargets {
    QString label;
    QStringList targets;
};

struct NamedTarget {
    QString label;
    QString target;
};

QString seasonTitlePrefix(Season season)
{
    switch (season) {
    case Season::Spring:
        return QStringLiteral("Spring");
    case Season::Summer:
        return QStringLiteral("Summer");
    case Season::Autumn:
        return QStringLiteral("Autumn");
    case Season::Winter:
        return QStringLiteral("Winter");
    }
    return QStringLiteral("Season");
}

QString seasonGroupName(Season season)
{
    switch (season) {
    case Season::Spring:
        return QStringLiteral("spring");
    case Season::Summer:
        return QStringLiteral("summer");
    case Season::Autumn:
        return QStringLiteral("autumn");
    case Season::Winter:
        return QStringLiteral("winter");
    }
    return QString();
}

// misato-gui.tcl の update_constellations 引数に対応
QVector<NamedTargets> constellationsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            {QStringLiteral("おおぐま座"), {QStringLiteral("Ursa Major")}},
            {QStringLiteral("こぐま座"), {QStringLiteral("Ursa Minor")}},
            {QStringLiteral("しし座"), {QStringLiteral("Leo")}},
            {QStringLiteral("うしかい座"), {QStringLiteral("Bootes")}},
            {QStringLiteral("おとめ座"), {QStringLiteral("Virgo")}},
            {QStringLiteral("からす座"), {QStringLiteral("Corvus")}},
            {QStringLiteral("かに座"), {QStringLiteral("Cancer")}},
            {QStringLiteral("かみのけ座"), {QStringLiteral("Coma Berenices")}},
            {QStringLiteral("りょうけん座"), {QStringLiteral("Canes Venatici")}},
            {QStringLiteral("うみへび座"), {QStringLiteral("Hydra")}},
            {QStringLiteral("コップ座"), {QStringLiteral("Crater")}},
            {QStringLiteral("ケンタウルス座"), {QStringLiteral("Centaurus")}},
            {QStringLiteral("みなみじゅうじ座"), {QStringLiteral("Crux")}}
        };
    case Season::Summer:
        return {
            {QStringLiteral("はくちょう座"), {QStringLiteral("Cygnus")}},
            {QStringLiteral("こと座"), {QStringLiteral("Lyra")}},
            {QStringLiteral("わし座"), {QStringLiteral("Aquila")}},
            {QStringLiteral("さそり座"), {QStringLiteral("Scorpius")}},
            {QStringLiteral("いて座"), {QStringLiteral("Sagittarius")}},
            {QStringLiteral("てんびん座"), {QStringLiteral("Libra")}},
            {QStringLiteral("ヘルクレス座"), {QStringLiteral("Hercules")}},
            {QStringLiteral("かんむり座"), {QStringLiteral("Corona Borealis")}},
            {QStringLiteral("へびつかい座"), {QStringLiteral("Ophiuchus")}},
            {QStringLiteral("へび座"), {QStringLiteral("Serpens")}},
            {QStringLiteral("りゅう座"), {QStringLiteral("Draco")}},
            {QStringLiteral("いるか座"), {QStringLiteral("Delphinus")}},
            {QStringLiteral("おおかみ座"), {QStringLiteral("Lupus")}}
        };
    case Season::Autumn:
        return {
            {QStringLiteral("カシオペヤ座"), {QStringLiteral("Cassiopeia")}},
            {QStringLiteral("ペガスス座"), {QStringLiteral("Pegasus")}},
            {QStringLiteral("アンドロメダ座"), {QStringLiteral("Andromeda")}},
            {QStringLiteral("ペルセウス座"), {QStringLiteral("Perseus")}},
            {QStringLiteral("ケフェウス座"), {QStringLiteral("Cepheus")}},
            {QStringLiteral("うお座"), {QStringLiteral("Pisces")}},
            {QStringLiteral("くじら座"), {QStringLiteral("Cetus")}},
            {QStringLiteral("みなみのうお座"), {QStringLiteral("Piscis Austrinus")}},
            {QStringLiteral("みずがめ座"), {QStringLiteral("Aquarius")}},
            {QStringLiteral("おひつじ座"), {QStringLiteral("Aries")}},
            {QStringLiteral("やぎ座"), {QStringLiteral("Capricornus")}},
            {QStringLiteral("つる座"), {QStringLiteral("Grus")}},
            {QStringLiteral("ちょうこくしつ座"), {QStringLiteral("Sculptor")}}
        };
    case Season::Winter:
        return {
            {QStringLiteral("オリオン座"), {QStringLiteral("Orion")}},
            {QStringLiteral("おおいぬ座"), {QStringLiteral("Canis Major")}},
            {QStringLiteral("こいぬ座"), {QStringLiteral("Canis Minor")}},
            {QStringLiteral("ふたご座"), {QStringLiteral("Gemini")}},
            {QStringLiteral("おうし座"), {QStringLiteral("Taurus")}},
            {QStringLiteral("ぎょしゃ座"), {QStringLiteral("Auriga")}},
            {QStringLiteral("うさぎ座"), {QStringLiteral("Lepus")}},
            {QStringLiteral("はと座"), {QStringLiteral("Columba")}},
            {QStringLiteral("いっかくじゅう座"), {QStringLiteral("Monoceros")}},
            {QStringLiteral("きりん座"), {QStringLiteral("Camelopardalis")}},
            {QStringLiteral("やまねこ座"), {QStringLiteral("Lynx")}},
            {QStringLiteral("とも座"), {QStringLiteral("Puppis")}},
            {QStringLiteral("りゅうこつ座"), {QStringLiteral("Carina")}},
            {QStringLiteral("アルゴ船座"), {QStringLiteral("Carina"), QStringLiteral("Puppis"),
                                              QStringLiteral("Vela"), QStringLiteral("Pyxis")}}
        };
    }
    return {};
}

// misato-gui.tcl の update_asterisms 引数に対応
QVector<NamedTarget> asterismsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            {QStringLiteral("北斗七星"), QStringLiteral("Big Dipper (Plough)")},
            {QStringLiteral("北斗七星5倍線"), QStringLiteral("Big Dipper to Polaris")},
            {QStringLiteral("春の大三角"), QStringLiteral("Spring Triangle")},
            {QStringLiteral("春の大曲線"), QStringLiteral("Spring Curve")},
            {QStringLiteral("春のDiamond"), QStringLiteral("Great Diamond")},
            {QStringLiteral("乙女座のＬ"), QStringLiteral("L of Virgo")},
            {QStringLiteral("カシオペヤ座5倍線"), QStringLiteral("Cassiopeia to Polaris")}
        };
    case Season::Summer:
        return {
            {QStringLiteral("北斗七星"), QStringLiteral("Big Dipper (Plough)")},
            {QStringLiteral("北斗七星5倍線"), QStringLiteral("Big Dipper to Polaris")},
            {QStringLiteral("夏の大三角"), QStringLiteral("Summer Triangle")},
            {QStringLiteral("北十字"), QStringLiteral("Northern Cross")},
            {QStringLiteral("ティーポット"), QStringLiteral("Teapot")},
            {QStringLiteral("南斗六星"), QStringLiteral("Milk Dipper")},
            {QStringLiteral("カシオペヤ座5倍線"), QStringLiteral("Cassiopeia to Polaris")}
        };
    case Season::Autumn:
        return {
            {QStringLiteral("北斗七星"), QStringLiteral("Big Dipper (Plough)")},
            {QStringLiteral("北斗七星5倍線"), QStringLiteral("Big Dipper to Polaris")},
            {QStringLiteral("秋の四辺形"), QStringLiteral("Great Square of Pegasus")},
            {QStringLiteral("四辺形から北極星"), QStringLiteral("Great Square to Polaris")},
            {QStringLiteral("メドゥーサの首"), QStringLiteral("Head of Medusa Gorgon")},
            {QStringLiteral("カシオペヤ座5倍線"), QStringLiteral("Cassiopeia to Polaris")}
        };
    case Season::Winter:
        return {
            {QStringLiteral("北斗七星"), QStringLiteral("Big Dipper (Plough)")},
            {QStringLiteral("北斗七星5倍線"), QStringLiteral("Big Dipper to Polaris")},
            {QStringLiteral("冬の大三角"), QStringLiteral("Winter Triangle")},
            {QStringLiteral("冬のダイヤモンド"), QStringLiteral("Winter Hexagon (Winter Circle)")},
            {QStringLiteral("カシオペヤ座5倍線"), QStringLiteral("Cassiopeia to Polaris")}
        };
    }
    return {};
}

// misato-gui.tcl の update_star_labels 引数に対応
QVector<NamedTarget> starsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            {QStringLiteral("北極星"), QStringLiteral("Polaris")},
            {QStringLiteral("ミザール"), QStringLiteral("Mizar")},
            {QStringLiteral("アークトゥルス"), QStringLiteral("Arcturus")},
            {QStringLiteral("スピカ"), QStringLiteral("Spica")},
            {QStringLiteral("レグルス"), QStringLiteral("Regulus")},
            {QStringLiteral("デネボラ"), QStringLiteral("Denebola")},
            {QStringLiteral("コル・カロリ"), QStringLiteral("CorCaroli")},
            {QStringLiteral("リギル・ケンタウルス"), QStringLiteral("RigilKentaurus")},
            {QStringLiteral("アクルックス"), QStringLiteral("Acrux")}
        };
    case Season::Summer:
        return {
            {QStringLiteral("北極星"), QStringLiteral("Polaris")},
            {QStringLiteral("アンタレス"), QStringLiteral("Antares")},
            {QStringLiteral("ベガ"), QStringLiteral("Vega")},
            {QStringLiteral("アルタイル"), QStringLiteral("Altair")},
            {QStringLiteral("デネブ"), QStringLiteral("Deneb")},
            {QStringLiteral("アルビレオ"), QStringLiteral("Albireo")}
        };
    case Season::Autumn:
        return {
            {QStringLiteral("北極星"), QStringLiteral("Polaris")},
            {QStringLiteral("ミラ"), QStringLiteral("Mira")},
            {QStringLiteral("フォーマルハウト"), QStringLiteral("Fomalhaut")},
            {QStringLiteral("デネブ・カイトス"), QStringLiteral("Diphda")},
            {QStringLiteral("アルフェラッツ"), QStringLiteral("Alpheratz")}
        };
    case Season::Winter:
        return {
            {QStringLiteral("北極星"), QStringLiteral("Polaris")},
            {QStringLiteral("すばる"), QStringLiteral("M45")},
            {QStringLiteral("ベテルギウス"), QStringLiteral("Betelgeuse")},
            {QStringLiteral("リゲル"), QStringLiteral("Rigel")},
            {QStringLiteral("シリウス"), QStringLiteral("Sirius")},
            {QStringLiteral("プロキオン"), QStringLiteral("Procyon")},
            {QStringLiteral("ポルックス"), QStringLiteral("Pollux")},
            {QStringLiteral("カストル"), QStringLiteral("Castor")},
            {QStringLiteral("カペラ"), QStringLiteral("Capella")},
            {QStringLiteral("アルデバラン"), QStringLiteral("Aldebaran")},
            {QStringLiteral("カノープス"), QStringLiteral("Canopus")}
        };
    }
    return {};
}

} // namespace

SeasonConstellationPanel::SeasonConstellationPanel(Season season,
                                                   StellariumClient *client,
                                                   const LogCallback &onLog,
                                                   QWidget *parent)
    : QGroupBox(QStringLiteral("%1 Constel.").arg(seasonTitlePrefix(season)), parent)
{
    Q_UNUSED(onLog);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    const QVector<NamedTargets> items = constellationsForSeason(season);
    for (const NamedTargets &item : items) {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        auto *label = new QLabel(item.label, this);
        row->addWidget(label, 1);

        const QStringList targets = item.targets;
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [client, targets]() {
            if (!client) return;
            client->sendDirectLines(commands::buildConstellationCommands(targets, false));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [client, targets]() {
            if (!client) return;
            client->sendDirectLines(commands::buildConstellationCommands(targets, true));
        }, this));
        layout->addLayout(row);
    }
    layout->addStretch(1);
}

SeasonAsterismStarPanel::SeasonAsterismStarPanel(Season season,
                                                 StellariumClient *client,
                                                 const LogCallback &onLog,
                                                 QWidget *parent)
    : QGroupBox(QStringLiteral("%1 Asterism/Stars").arg(seasonTitlePrefix(season)), parent)
{
    Q_UNUSED(onLog);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    layout->addWidget(makeSectionHeader(QStringLiteral("アステリズム"), this));
    const QVector<NamedTarget> asterisms = asterismsForSeason(season);
    for (const NamedTarget &item : asterisms) {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(new QLabel(item.label, this), 1);

        const QString target = item.target;
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [client, target]() {
            if (!client) return;
            client->sendDirectLines(commands::buildAsterismCommands(target, false));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [client, target]() {
            if (!client) return;
            client->sendDirectLines(commands::buildAsterismCommands(target, true));
        }, this));
        layout->addLayout(row);
    }

    layout->addWidget(makeSectionHeader(QStringLiteral("恒星個別ラベル"), this));
    {
        const QString groupName = seasonGroupName(season);
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("全Off"), [this, groupName]() {
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(groupName));
            }
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("全ON"), [this, groupName]() {
            if (starLabelCb_) {
                starLabelCb_(true, commands::starLabelGroupKeys(groupName));
            }
        }, this));
        layout->addLayout(row);
    }

    const QVector<NamedTarget> stars = starsForSeason(season);
    for (const NamedTarget &item : stars) {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(new QLabel(item.label, this), 1);

        const QString key = item.target;
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this, key]() {
            if (starLabelCb_) {
                starLabelCb_(false, {key});
            }
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this, key]() {
            if (starLabelCb_) {
                starLabelCb_(true, {key});
            }
        }, this));
        layout->addLayout(row);
    }
    layout->addStretch(1);
}

void SeasonAsterismStarPanel::setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb)
{
    starLabelCb_ = cb;
}

} // namespace isc::ui
