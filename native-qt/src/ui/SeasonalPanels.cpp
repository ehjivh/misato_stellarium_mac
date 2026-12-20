#include "ui/SeasonalPanels.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {
namespace {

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

QStringList constellationsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            QStringLiteral("おおぐま座"),
            QStringLiteral("こぐま座"),
            QStringLiteral("しし座"),
            QStringLiteral("うしかい座"),
            QStringLiteral("おとめ座"),
            QStringLiteral("からす座"),
            QStringLiteral("かに座"),
            QStringLiteral("かみのけ座"),
            QStringLiteral("りょうけん座"),
            QStringLiteral("うみへび座"),
            QStringLiteral("コップ座"),
            QStringLiteral("ケンタウルス座"),
            QStringLiteral("みなみじゅうじ座")
        };
    case Season::Summer:
        return {
            QStringLiteral("はくちょう座"),
            QStringLiteral("こと座"),
            QStringLiteral("わし座"),
            QStringLiteral("さそり座"),
            QStringLiteral("いて座"),
            QStringLiteral("てんびん座"),
            QStringLiteral("ヘルクレス座"),
            QStringLiteral("かんむり座"),
            QStringLiteral("へびつかい座"),
            QStringLiteral("へび座"),
            QStringLiteral("りゅう座"),
            QStringLiteral("いるか座"),
            QStringLiteral("おおかみ座")
        };
    case Season::Autumn:
        return {
            QStringLiteral("カシオペヤ座"),
            QStringLiteral("ペガスス座"),
            QStringLiteral("アンドロメダ座"),
            QStringLiteral("ペルセウス座"),
            QStringLiteral("ケフェウス座"),
            QStringLiteral("うお座"),
            QStringLiteral("くじら座"),
            QStringLiteral("みなみのうお座"),
            QStringLiteral("みずがめ座"),
            QStringLiteral("おひつじ座"),
            QStringLiteral("やぎ座"),
            QStringLiteral("つる座"),
            QStringLiteral("ちょうこくしつ座")
        };
    case Season::Winter:
        return {
            QStringLiteral("オリオン座"),
            QStringLiteral("おおいぬ座"),
            QStringLiteral("こいぬ座"),
            QStringLiteral("ふたご座"),
            QStringLiteral("おうし座"),
            QStringLiteral("ぎょしゃ座"),
            QStringLiteral("うさぎ座"),
            QStringLiteral("はと座"),
            QStringLiteral("いっかくじゅう座"),
            QStringLiteral("きりん座"),
            QStringLiteral("やまねこ座"),
            QStringLiteral("とも座"),
            QStringLiteral("りゅうこつ座"),
            QStringLiteral("アルゴ船座")
        };
    }
    return {};
}

QStringList asterismsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            QStringLiteral("北斗七星"),
            QStringLiteral("北斗七星5倍線"),
            QStringLiteral("春の大三角"),
            QStringLiteral("春の大曲線"),
            QStringLiteral("春のDiamond"),
            QStringLiteral("乙女座のＬ"),
            QStringLiteral("カシオペヤ座5倍線")
        };
    case Season::Summer:
        return {
            QStringLiteral("北斗七星"),
            QStringLiteral("北斗七星5倍線"),
            QStringLiteral("夏の大三角"),
            QStringLiteral("北十字"),
            QStringLiteral("ティーポット"),
            QStringLiteral("南斗六星"),
            QStringLiteral("カシオペヤ座5倍線")
        };
    case Season::Autumn:
        return {
            QStringLiteral("北斗七星"),
            QStringLiteral("北斗七星5倍線"),
            QStringLiteral("秋の四辺形"),
            QStringLiteral("四辺形から北極星"),
            QStringLiteral("メドゥーサの首"),
            QStringLiteral("カシオペヤ座5倍線")
        };
    case Season::Winter:
        return {
            QStringLiteral("北斗七星"),
            QStringLiteral("北斗七星5倍線"),
            QStringLiteral("冬の大三角"),
            QStringLiteral("冬のダイヤモンド"),
            QStringLiteral("カシオペヤ座5倍線")
        };
    }
    return {};
}

QStringList starsForSeason(Season season)
{
    switch (season) {
    case Season::Spring:
        return {
            QStringLiteral("北極星"),
            QStringLiteral("ミザール"),
            QStringLiteral("アークトゥルス"),
            QStringLiteral("スピカ"),
            QStringLiteral("レグルス"),
            QStringLiteral("デネボラ"),
            QStringLiteral("コル・カロリ"),
            QStringLiteral("リギル・ケンタウルス"),
            QStringLiteral("アクルックス")
        };
    case Season::Summer:
        return {
            QStringLiteral("北極星"),
            QStringLiteral("アンタレス"),
            QStringLiteral("ベガ"),
            QStringLiteral("アルタイル"),
            QStringLiteral("デネブ"),
            QStringLiteral("アルビレオ")
        };
    case Season::Autumn:
        return {
            QStringLiteral("北極星"),
            QStringLiteral("ミラ"),
            QStringLiteral("フォーマルハウト"),
            QStringLiteral("デネブ・カイトス"),
            QStringLiteral("アルフェラッツ")
        };
    case Season::Winter:
        return {
            QStringLiteral("北極星"),
            QStringLiteral("すばる"),
            QStringLiteral("ベテルギウス"),
            QStringLiteral("リゲル"),
            QStringLiteral("シリウス"),
            QStringLiteral("プロキオン"),
            QStringLiteral("ポルックス"),
            QStringLiteral("カストル"),
            QStringLiteral("カペラ"),
            QStringLiteral("アルデバラン"),
            QStringLiteral("カノープス")
        };
    }
    return {};
}

} // namespace

SeasonConstellationPanel::SeasonConstellationPanel(Season season, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("%1 Constel.").arg(seasonTitlePrefix(season)), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    const QStringList names = constellationsForSeason(season);
    for (const QString &name : names) {
        layout->addWidget(makeStubButton(name, onLog, this));
    }
    layout->addStretch(1);
}

SeasonAsterismStarPanel::SeasonAsterismStarPanel(Season season, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("%1 Asterism/Stars").arg(seasonTitlePrefix(season)), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    layout->addWidget(makeSectionHeader(QStringLiteral("アステリズム"), this));
    const QStringList asterisms = asterismsForSeason(season);
    for (const QString &name : asterisms) {
        layout->addWidget(makeStubButton(name, onLog, this));
    }

    layout->addWidget(makeSectionHeader(QStringLiteral("恒星個別ラベル"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("全Off"), onLog, this, QStringLiteral("恒星ラベル 全Off")));
        row->addWidget(makeStubButton(QStringLiteral("全ON"), onLog, this, QStringLiteral("恒星ラベル 全ON")));
        layout->addLayout(row);
    }

    const QStringList stars = starsForSeason(season);
    for (const QString &name : stars) {
        layout->addWidget(makeStubButton(name, onLog, this));
    }
    layout->addStretch(1);
}

} // namespace isc::ui
