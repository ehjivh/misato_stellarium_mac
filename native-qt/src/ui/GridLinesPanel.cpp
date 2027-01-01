#include "ui/GridLinesPanel.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {

GridLinesPanel::GridLinesPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Grid Lines"), parent)
{
    Q_UNUSED(onLog);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 座標線 表示
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [client]() {
            if (client) client->sendCommands(commands::buildResetGridLinesCommands());
        }, this));
        row->addWidget(new QLabel(QStringLiteral("座標線 表示"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }

    // 座標線 ON/Off（既存実結線：setFlagGridLines.ssc / unsetFlagGridLines.ssc）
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

    const auto addDirectFlagRow = [this, layout, client](const QString &title, const QString &methodName) {
        layout->addWidget(new QLabel(title, this));
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [client, methodName]() {
            if (client) client->sendDirectCode(QStringLiteral("%1(false)").arg(methodName));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [client, methodName]() {
            if (client) client->sendDirectCode(QStringLiteral("%1(true)").arg(methodName));
        }, this));
        layout->addLayout(row);
    };

    addDirectFlagRow(QStringLiteral("高度方位"), QStringLiteral("GridLinesMgr.setFlagAzimuthalGrid"));
    addDirectFlagRow(QStringLiteral("黄経/黄緯"), QStringLiteral("GridLinesMgr.setFlagEclipticGrid"));

    // 黄道（DATE / Unset / SET）
    layout->addWidget(new QLabel(QStringLiteral("黄道"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("DATE"), [client]() {
            if (!client) return;
            client->sendCommands({
                QStringLiteral("GridLinesMgr.setFlagEclipticLine(true)"),
                QStringLiteral("setEclipticDateLabels.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [client]() {
            if (!client) return;
            client->sendCommands({
                QStringLiteral("unsetEclipticDateLabels.ssc"),
                QStringLiteral("GridLinesMgr.setFlagEclipticLine(false)")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [client]() {
            if (!client) return;
            client->sendCommands({
                QStringLiteral("unsetEclipticDateLabels.ssc"),
                QStringLiteral("GridLinesMgr.setFlagEclipticLine(true)")
            });
        }, this));
        layout->addLayout(row);
    }

    addDirectFlagRow(QStringLiteral("赤経/赤緯"), QStringLiteral("GridLinesMgr.setFlagEquatorGrid"));
    addDirectFlagRow(QStringLiteral("天の赤道"), QStringLiteral("GridLinesMgr.setFlagEquatorLine"));

    // 太陽 日周運動
    layout->addWidget(new QLabel(QStringLiteral("太陽 日周運動"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [client]() {
            if (client) client->runScript(QStringLiteral("unsetSunDiurnalMotion.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [client]() {
            if (client) client->runScript(QStringLiteral("setSunDiurnalMotion.ssc"));
        }, this));
        layout->addLayout(row);
    }

    addDirectFlagRow(QStringLiteral("銀経/銀緯"), QStringLiteral("GridLinesMgr.setFlagGalacticGrid"));
    addDirectFlagRow(QStringLiteral("銀河面"), QStringLiteral("GridLinesMgr.setFlagGalacticEquatorLine"));

    layout->addStretch(1);
}

} // namespace isc::ui
