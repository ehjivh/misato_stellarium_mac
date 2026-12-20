#include "ui/ConstellationPanel.h"

#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {

ConstellationPanel::ConstellationPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Constellation"), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 星座名称
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("Constellation 初期値")));
        row->addWidget(new QLabel(QStringLiteral("星座名称"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }

    // 星座名称 ON/Off（実結線）
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [client]() {
            if (client) client->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLabels(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [client]() {
            if (client) client->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLabels(true)"));
        }, this));
        layout->addLayout(row);
    }

    // 星座線 ON/Off（実結線）
    layout->addWidget(new QLabel(QStringLiteral("星座線"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [client]() {
            if (client) client->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLines(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [client]() {
            if (client) client->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLines(true)"));
        }, this));
        layout->addLayout(row);
    }

    // 星座絵 Off / 1〜5（実結線）
    layout->addWidget(new QLabel(QStringLiteral("星座絵"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [client]() {
            if (client) client->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagArt(false)"));
        }, this));
        for (int level = 1; level <= 5; ++level) {
            const QString intensity = QString::number(level * 0.1, 'f', 1);
            row->addWidget(makeWiredButton(QString::number(level), [client, intensity]() {
                if (!client) return;
                client->sendDirectLines({
                    QStringLiteral("ConstellationMgr.setFlagArt(true)"),
                    QStringLiteral("ConstellationMgr.setArtIntensity(%1)").arg(intensity)
                });
            }, this));
        }
        layout->addLayout(row);
    }

    // 星座境界線
    layout->addWidget(new QLabel(QStringLiteral("星座境界線"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("星座境界線 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("星座境界線 ON")));
        layout->addLayout(row);
    }

    // アステリズム名称
    layout->addWidget(new QLabel(QStringLiteral("アステリズム名称"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("アステリズム名称 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("アステリズム名称 ON")));
        layout->addLayout(row);
    }

    // アステリズム
    layout->addWidget(new QLabel(QStringLiteral("アステリズム"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("アステリズム Off")));
        row->addWidget(makeStubButton(QStringLiteral("全"), onLog, this, QStringLiteral("アステリズム 全")));
        layout->addLayout(row);
    }

    // 星座 選択
    layout->addWidget(new QLabel(QStringLiteral("星座 選択"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("全88"), onLog, this, QStringLiteral("星座選択 全88")));
        row->addWidget(makeStubButton(QStringLiteral("黄12"), onLog, this, QStringLiteral("星座選択 黄12")));
        row->addWidget(makeStubButton(QStringLiteral("Unset"), onLog, this, QStringLiteral("星座選択 Unset")));
        layout->addLayout(row);
    }

    // 黄道帯
    layout->addWidget(new QLabel(QStringLiteral("黄道帯"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("黄道帯 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("黄道帯 ON")));
        layout->addLayout(row);
    }

    // 恒星 名称
    layout->addWidget(new QLabel(QStringLiteral("恒星 名称"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("恒星 名称 Off")));
        row->addWidget(makeEntry(QStringLiteral("0.0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("恒星 名称 -0.1")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("恒星 名称 +0.1")));
        layout->addLayout(row);
    }

    layout->addStretch(1);
}

} // namespace isc::ui
