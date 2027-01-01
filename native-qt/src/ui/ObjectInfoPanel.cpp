#include "ui/ObjectInfoPanel.h"

#include "core/StellariumCommands.h"

#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace isc::ui {

ObjectInfoPanel::ObjectInfoPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Object Info"), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    infoEdit_ = new QPlainTextEdit(this);
    infoEdit_->setReadOnly(true);
    infoEdit_->setPlaceholderText(QStringLiteral("Reload を押すと GET /api/main/status の結果をここに表示します。"));
    layout->addWidget(infoEdit_, 1);

    auto *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(4);

    auto *reloadButton = makeWiredButton(QStringLiteral("Reload"), [client]() {
        if (client) client->fetchMainStatus();
    }, this);
    reloadButton->setProperty("role", QStringLiteral("reload"));
    buttonRow->addWidget(reloadButton);

    auto *copyButton = makeWiredButton(QStringLiteral("クリップボードへコピー"), [this, onLog]() {
        if (auto *clipboard = QApplication::clipboard()) {
            clipboard->setText(infoEdit_->toPlainText());
            if (onLog) {
                onLog(QStringLiteral("Object Info をクリップボードへコピーしました。"));
            }
        }
    }, this);
    buttonRow->addWidget(copyButton);

    layout->addLayout(buttonRow);
}

void ObjectInfoPanel::setStatusSummary(const MainStatusSummary &summary)
{
    QString text;
    if (!summary.localTime.isEmpty()) {
        text += QStringLiteral("日時 (local): %1\n").arg(summary.localTime);
    }
    if (!summary.utcTime.isEmpty()) {
        text += QStringLiteral("日時 (utc): %1\n").arg(summary.utcTime);
    }
    if (!summary.locationName.isEmpty() || !summary.planet.isEmpty()) {
        text += QStringLiteral("場所: %1 (%2)\n").arg(summary.locationName, summary.planet);
    }
    const QString formattedSelection = !summary.selectionInfoHtml.isEmpty()
        ? commands::formatSelectionInfoHtml(summary.selectionInfoHtml)
        : summary.selectionInfoPlain;
    if (!formattedSelection.isEmpty()) {
        text += QStringLiteral("\n--- 選択天体情報 ---\n%1\n").arg(formattedSelection);
    } else {
        text += QStringLiteral("\n（選択天体情報なし）\n");
    }
    infoEdit_->setPlainText(text);
}

QString ObjectInfoPanel::infoText() const
{
    return infoEdit_->toPlainText();
}

} // namespace isc::ui
