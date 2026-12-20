#include "ui/SolarSystemPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

namespace isc::ui {

SolarSystemPanel::SolarSystemPanel(const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Solar System"), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 太陽系 表示
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("Solar System 初期値")));
        row->addWidget(new QLabel(QStringLiteral("太陽系 表示"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("太陽系 表示 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("太陽系 表示 ON")));
        layout->addLayout(row);
    }

    // 太陽系 天体名称
    layout->addWidget(new QLabel(QStringLiteral("太陽系 天体名称"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Unset"), onLog, this, QStringLiteral("太陽系 天体名称 Unset")));
        row->addWidget(makeEntry(QStringLiteral("0.0"), 50, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("太陽系 天体名称 -0.5")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("太陽系 天体名称 +0.5")));
        layout->addLayout(row);
    }

    // 軌道（v25未満 / v25以降の両ボタン群を配置）
    layout->addWidget(makeSectionHeader(QStringLiteral("軌道"), this));
    {
        auto *row1 = new QHBoxLayout();
        row1->setSpacing(2);
        row1->addWidget(makeStubButton(QStringLiteral("Unset"), onLog, this, QStringLiteral("軌道 Unset")));
        row1->addWidget(makeStubButton(QStringLiteral("全"), onLog, this, QStringLiteral("軌道 全")));
        row1->addWidget(makeStubButton(QStringLiteral("惑"), onLog, this, QStringLiteral("軌道 惑")));
        row1->addWidget(makeStubButton(QStringLiteral("SET"), onLog, this, QStringLiteral("軌道 SET")));
        row1->addWidget(makeStubButton(QStringLiteral("色"), onLog, this, QStringLiteral("軌道 色")));
        row1->addWidget(makeStubButton(QStringLiteral("月"), onLog, this, QStringLiteral("軌道 月")));
        layout->addLayout(row1);

        auto *row2 = new QHBoxLayout();
        row2->setSpacing(2);
        for (const QString &planet : {QStringLiteral("水"), QStringLiteral("金"), QStringLiteral("火"),
                                      QStringLiteral("木"), QStringLiteral("土"), QStringLiteral("天"),
                                      QStringLiteral("海")}) {
            row2->addWidget(makeStubButton(planet, onLog, this, QStringLiteral("軌道 %1").arg(planet)));
        }
        layout->addLayout(row2);
    }

    // 地球 軌道
    layout->addWidget(new QLabel(QStringLiteral("地球 軌道"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Unset"), onLog, this, QStringLiteral("地球 軌道 Unset")));
        row->addWidget(makeStubButton(QStringLiteral("SET"), onLog, this, QStringLiteral("地球 軌道 SET")));
        row->addWidget(makeStubButton(QStringLiteral("DATE"), onLog, this, QStringLiteral("地球 軌道 DATE")));
        layout->addLayout(row);
    }

    // 天体 表示サイズ
    layout->addWidget(makeSectionHeader(QStringLiteral("天体 表示サイズ"), this));
    {
        auto *pRow = new QHBoxLayout();
        pRow->setSpacing(2);
        pRow->addWidget(new QLabel(QStringLiteral("惑星"), this));
        pRow->addWidget(makeStubButton(QStringLiteral("惑1x"), onLog, this));
        pRow->addWidget(makeStubButton(QStringLiteral("400x"), onLog, this));
        pRow->addWidget(makeEntry(QStringLiteral("1"), 48, this));
        pRow->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("惑星サイズ ＜")));
        pRow->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("惑星サイズ ＞")));
        layout->addLayout(pRow);

        auto *mRow = new QHBoxLayout();
        mRow->setSpacing(2);
        mRow->addWidget(new QLabel(QStringLiteral("月"), this));
        mRow->addWidget(makeStubButton(QStringLiteral("月1x"), onLog, this));
        mRow->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("月サイズ 初")));
        mRow->addWidget(makeEntry(QStringLiteral("1"), 48, this));
        mRow->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("月サイズ ＜")));
        mRow->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("月サイズ ＞")));
        layout->addLayout(mRow);

        auto *sRow = new QHBoxLayout();
        sRow->setSpacing(2);
        sRow->addWidget(new QLabel(QStringLiteral("太陽"), this));
        sRow->addWidget(makeStubButton(QStringLiteral("太1x"), onLog, this));
        sRow->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("太陽サイズ 初")));
        sRow->addWidget(makeEntry(QStringLiteral("1"), 48, this));
        sRow->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("太陽サイズ ＜")));
        sRow->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("太陽サイズ ＞")));
        layout->addLayout(sRow);
    }

    // 名称個別（10天体）
    layout->addWidget(makeSectionHeader(QStringLiteral("名称個別"), this));
    {
        auto *allRow = new QHBoxLayout();
        allRow->setSpacing(2);
        allRow->addWidget(makeStubButton(QStringLiteral("全Off"), onLog, this, QStringLiteral("太陽系名称 全Off")));
        allRow->addWidget(makeStubButton(QStringLiteral("全ON"), onLog, this, QStringLiteral("太陽系名称 全ON")));
        layout->addLayout(allRow);
    }

    const QStringList bodies = {
        QStringLiteral("太陽"),
        QStringLiteral("月"),
        QStringLiteral("水星"),
        QStringLiteral("金星"),
        QStringLiteral("地球"),
        QStringLiteral("火星"),
        QStringLiteral("木星"),
        QStringLiteral("土星"),
        QStringLiteral("天王星"),
        QStringLiteral("海王星")
    };
    for (const QString &body : bodies) {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(new QLabel(body, this));
        row->addStretch(1);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("%1 名称 Off").arg(body)));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("%1 名称 ON").arg(body)));
        layout->addLayout(row);
    }

    layout->addStretch(1);
}

} // namespace isc::ui
