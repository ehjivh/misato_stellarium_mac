#include "ui/GridLinesPanel.h"

#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {

GridLinesPanel::GridLinesPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Grid Lines"), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 座標線 表示
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("Grid Lines 初期値")));
        row->addWidget(new QLabel(QStringLiteral("座標線 表示"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }

    // 座標線 ON/Off（フェーズ1で実結線：setFlagGridLines.ssc / unsetFlagGridLines.ssc）
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [client]() {
            if (client) client->runScript(QStringLiteral("unsetFlagGridLines.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [client]() {
            if (client) client->runScript(QStringLiteral("setFlagGridLines.ssc"));
        }, this));
        layout->addLayout(row);
    }

    const auto addSetUnsetRow = [this, layout, onLog](const QString &title, bool includeDate = false) {
        layout->addWidget(new QLabel(title, this));
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        if (includeDate) {
            row->addWidget(makeStubButton(QStringLiteral("DATE"), onLog, this, QStringLiteral("%1 DATE").arg(title)));
        }
        row->addWidget(makeStubButton(QStringLiteral("Unset"), onLog, this, QStringLiteral("%1 Unset").arg(title)));
        row->addWidget(makeStubButton(QStringLiteral("SET"), onLog, this, QStringLiteral("%1 SET").arg(title)));
        layout->addLayout(row);
    };

    addSetUnsetRow(QStringLiteral("高度方位"));
    addSetUnsetRow(QStringLiteral("黄経/黄緯"));
    addSetUnsetRow(QStringLiteral("黄道"), true);
    addSetUnsetRow(QStringLiteral("赤経/赤緯"));
    addSetUnsetRow(QStringLiteral("天の赤道"));
    addSetUnsetRow(QStringLiteral("太陽 日周運動"));
    addSetUnsetRow(QStringLiteral("銀経/銀緯"));
    addSetUnsetRow(QStringLiteral("銀河面"));

    layout->addStretch(1);
}

} // namespace isc::ui
