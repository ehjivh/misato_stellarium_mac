#include "ui/GeneralPanel.h"

#include "network/StellariumClient.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {

GeneralPanel::GeneralPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("General"), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期設定
    layout->addWidget(makeSectionHeader(QStringLiteral("初期設定"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("全"), onLog, this, QStringLiteral("初期設定 全")));
        row->addWidget(makeStubButton(QStringLiteral("VIEW"), onLog, this, QStringLiteral("初期設定 VIEW")));
        row->addWidget(makeStubButton(QStringLiteral("場所"), onLog, this, QStringLiteral("初期設定 場所")));
        row->addWidget(makeStubButton(QStringLiteral("20時"), onLog, this, QStringLiteral("初期設定 20時")));
        layout->addLayout(row);
    }

    // 時刻レート（日周運動）
    layout->addWidget(new QLabel(QStringLiteral("時刻レート"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("０"), onLog, this, QStringLiteral("時刻レート 0")));
        row->addWidget(makeStubButton(QStringLiteral("実"), onLog, this, QStringLiteral("時刻レート 実")));
        row->addWidget(makeEntry(QStringLiteral("1"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("時刻レート -20")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("時刻レート +20")));
        layout->addLayout(row);
    }

    // 太陽系・光害
    layout->addWidget(new QLabel(QStringLiteral("太陽系・光害"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("光害 ON")));
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("光害 Off")));
        row->addWidget(makeStubButton(QStringLiteral("太陽系OFF"), onLog, this, QStringLiteral("太陽系OFF")));
        layout->addLayout(row);
    }

    // 大気
    layout->addWidget(new QLabel(QStringLiteral("大気"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("FOG"), onLog, this, QStringLiteral("大気 FOG")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("大気 ON")));
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("大気 Off")));
        layout->addLayout(row);
    }

    // 天の川 光量
    layout->addWidget(new QLabel(QStringLiteral("天の川 光量"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("天の川 初期値")));
        row->addWidget(makeEntry(QStringLiteral("1.0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("天の川 -0.1")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("天の川 +0.1")));
        layout->addLayout(row);
    }

    // 星表現（絶対）
    layout->addWidget(new QLabel(QStringLiteral("星表現（絶対）"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("星表現(絶対) 初期値")));
        row->addWidget(makeEntry(QStringLiteral("1.00"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("星表現(絶対) -0.05")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("星表現(絶対) +0.05")));
        layout->addLayout(row);
    }

    // 星表現（相対）
    layout->addWidget(new QLabel(QStringLiteral("星表現（相対）"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("星表現(相対) 初期値")));
        row->addWidget(makeEntry(QStringLiteral("1.00"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("星表現(相対) -0.05")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("星表現(相対) +0.05")));
        layout->addLayout(row);
    }

    // 流星群名・流星 ZHR
    layout->addWidget(new QLabel(QStringLiteral("流星群名"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("流星群名 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("流星群名 ON")));
        layout->addLayout(row);
    }
    layout->addWidget(new QLabel(QStringLiteral("流星 ZHR"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("0"), onLog, this, QStringLiteral("流星 ZHR 0")));
        row->addWidget(makeEntry(QStringLiteral("0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("<"), onLog, this, QStringLiteral("流星 ZHR -1000")));
        row->addWidget(makeStubButton(QStringLiteral(">"), onLog, this, QStringLiteral("流星 ZHR +1000")));
        layout->addLayout(row);
    }

    // 方角（フェーズ1で実結線：setCardinal.ssc / unsetCardinal.ssc）
    layout->addWidget(new QLabel(QStringLiteral("方角"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [client]() {
            if (client) client->runScript(QStringLiteral("unsetCardinal.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [client]() {
            if (client) client->runScript(QStringLiteral("setCardinal.ssc"));
        }, this));
        layout->addLayout(row);
    }

    // 風景（透）
    layout->addWidget(new QLabel(QStringLiteral("風景（透）"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("風景 初期値")));
        row->addWidget(makeEntry(QStringLiteral("1.0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("風景 ON")));
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("風景 Off")));
        layout->addLayout(row);
    }

    // 視点（Navi/GUI 時）
    naviViewGroup_ = new QWidget(this);
    {
        auto *v = new QVBoxLayout(naviViewGroup_);
        v->setContentsMargins(0, 2, 0, 2);
        v->setSpacing(2);
        v->addWidget(makeSectionHeader(QStringLiteral("VIEW"), naviViewGroup_));
        auto *r1 = new QHBoxLayout();
        r1->setSpacing(2);
        r1->addWidget(makeStubButton(QStringLiteral("北"), onLog, naviViewGroup_, QStringLiteral("VIEW 北")));
        r1->addWidget(makeStubButton(QStringLiteral("東"), onLog, naviViewGroup_, QStringLiteral("VIEW 東")));
        r1->addWidget(makeStubButton(QStringLiteral("南"), onLog, naviViewGroup_, QStringLiteral("VIEW 南")));
        r1->addWidget(makeStubButton(QStringLiteral("西"), onLog, naviViewGroup_, QStringLiteral("VIEW 西")));
        r1->addWidget(makeStubButton(QStringLiteral("↑"), onLog, naviViewGroup_, QStringLiteral("VIEW ↑")));
        v->addLayout(r1);
        auto *r2 = new QHBoxLayout();
        r2->setSpacing(2);
        r2->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, naviViewGroup_, QStringLiteral("VIEW 初期値")));
        r2->addWidget(makeStubButton(QStringLiteral("−"), onLog, naviViewGroup_, QStringLiteral("VIEW −")));
        r2->addWidget(makeStubButton(QStringLiteral("+"), onLog, naviViewGroup_, QStringLiteral("VIEW +")));
        r2->addWidget(makeStubButton(QStringLiteral("←"), onLog, naviViewGroup_, QStringLiteral("VIEW ←")));
        r2->addWidget(makeStubButton(QStringLiteral("→"), onLog, naviViewGroup_, QStringLiteral("VIEW →")));
        r2->addWidget(makeStubButton(QStringLiteral("↓"), onLog, naviViewGroup_, QStringLiteral("VIEW ↓")));
        v->addLayout(r2);
    }
    layout->addWidget(naviViewGroup_);

    // 方角切替（Dome 時）
    domeViewGroup_ = new QWidget(this);
    {
        auto *v = new QVBoxLayout(domeViewGroup_);
        v->setContentsMargins(0, 2, 0, 2);
        v->setSpacing(2);
        v->addWidget(makeSectionHeader(QStringLiteral("方角切替"), domeViewGroup_));
        auto *r1 = new QHBoxLayout();
        r1->setSpacing(2);
        r1->addWidget(makeEntry(QStringLiteral("10"), 52, domeViewGroup_));
        r1->addWidget(new QLabel(QStringLiteral("秒"), domeViewGroup_));
        r1->addWidget(makeStubButton(QStringLiteral("＜"), onLog, domeViewGroup_, QStringLiteral("方角切替秒 ＜")));
        r1->addWidget(makeStubButton(QStringLiteral("＞"), onLog, domeViewGroup_, QStringLiteral("方角切替秒 ＞")));
        v->addLayout(r1);
        auto *r2 = new QHBoxLayout();
        r2->setSpacing(2);
        r2->addWidget(makeStubButton(QStringLiteral("0"), onLog, domeViewGroup_, QStringLiteral("方角 0")));
        r2->addWidget(makeStubButton(QStringLiteral("90"), onLog, domeViewGroup_, QStringLiteral("方角 90")));
        r2->addWidget(makeStubButton(QStringLiteral("180"), onLog, domeViewGroup_, QStringLiteral("方角 180")));
        r2->addWidget(makeStubButton(QStringLiteral("270"), onLog, domeViewGroup_, QStringLiteral("方角 270")));
        v->addLayout(r2);
    }
    layout->addWidget(domeViewGroup_);

    // 場所
    layout->addWidget(makeSectionHeader(QStringLiteral("場所"), this));
    {
        auto *planetCombo = new QComboBox(this);
        planetCombo->addItems({
            QStringLiteral("Earth"),
            QStringLiteral("Moon"),
            QStringLiteral("Mercury"),
            QStringLiteral("Venus"),
            QStringLiteral("Mars"),
            QStringLiteral("Jupiter"),
            QStringLiteral("Saturn"),
            QStringLiteral("Uranus"),
            QStringLiteral("Neptune")
        });
        layout->addWidget(planetCombo);

        auto *altRow = new QHBoxLayout();
        altRow->setSpacing(2);
        altRow->addWidget(new QLabel(QStringLiteral("高"), this));
        altRow->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("高度 初")));
        altRow->addWidget(makeEntry(QStringLiteral("0"), 58, this));
        altRow->addWidget(new QLabel(QStringLiteral("m"), this));
        layout->addLayout(altRow);

        auto *latRow = new QHBoxLayout();
        latRow->setSpacing(2);
        latRow->addWidget(new QLabel(QStringLiteral("緯度"), this));
        latRow->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("緯度 初")));
        latRow->addWidget(makeEntry(QStringLiteral("34.14"), 58, this));
        latRow->addWidget(makeStubButton(QStringLiteral("Ｓ"), onLog, this, QStringLiteral("緯度 Ｓ")));
        latRow->addWidget(makeStubButton(QStringLiteral("Ｎ"), onLog, this, QStringLiteral("緯度 Ｎ")));
        layout->addLayout(latRow);

        auto *lonRow = new QHBoxLayout();
        lonRow->setSpacing(2);
        lonRow->addWidget(new QLabel(QStringLiteral("経度"), this));
        lonRow->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("経度 初")));
        lonRow->addWidget(makeEntry(QStringLiteral("135.40"), 58, this));
        lonRow->addWidget(makeStubButton(QStringLiteral("Ｗ"), onLog, this, QStringLiteral("経度 Ｗ")));
        lonRow->addWidget(makeStubButton(QStringLiteral("Ｅ"), onLog, this, QStringLiteral("経度 Ｅ")));
        layout->addLayout(lonRow);
    }

    // 最小FPS
    layout->addWidget(new QLabel(QStringLiteral("最小FPS"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("最小FPS 初")));
        row->addWidget(makeEntry(QStringLiteral("18"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("最小FPS -1.0")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("最小FPS +1.0")));
        layout->addLayout(row);
    }

    // 時計
    layout->addWidget(new QLabel(QStringLiteral("時計"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("時計 Off")));
        row->addWidget(makeStubButton(QStringLiteral("A"), onLog, this, QStringLiteral("時計 A")));
        row->addWidget(makeStubButton(QStringLiteral("B"), onLog, this, QStringLiteral("時計 B")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("時計 ON")));
        row->addWidget(makeStubButton(QStringLiteral("調整"), onLog, this, QStringLiteral("時計 調整")));
        layout->addLayout(row);
    }

    layout->addStretch(1);
    setDomeMode(false);
}

void GeneralPanel::setDomeMode(bool domeMode)
{
    if (naviViewGroup_) {
        naviViewGroup_->setVisible(!domeMode);
    }
    if (domeViewGroup_) {
        domeViewGroup_->setVisible(domeMode);
    }
}

} // namespace isc::ui
