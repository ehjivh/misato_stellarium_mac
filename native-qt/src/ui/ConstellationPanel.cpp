#include "ui/ConstellationPanel.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>

namespace isc::ui {
namespace {

QString formatZeroSafe(double value, int decimals)
{
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

} // namespace

ConstellationPanel::ConstellationPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Constellation"), parent)
    , client_(client)
{
    Q_UNUSED(onLog);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 星座名称
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [this]() {
            if (stellarLabelsEdit_) {
                stellarLabelsEdit_->setText(QStringLiteral("0.0"));
            }
            if (client_) {
                client_->sendCommands(commands::buildResetConstellationCommands());
            }
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(QStringLiteral("fixedstars")));
            }
        }, this));
        row->addWidget(new QLabel(QStringLiteral("星座名称"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }

    // 星座名称 ON/Off（既存実結線）
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLabels(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLabels(true)"));
        }, this));
        layout->addLayout(row);
    }

    // 星座線 ON/Off（既存実結線）
    layout->addWidget(new QLabel(QStringLiteral("星座線"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLines(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagLines(true)"));
        }, this));
        layout->addLayout(row);
    }

    // 星座絵 Off / 1〜5（既存実結線）
    layout->addWidget(new QLabel(QStringLiteral("星座絵"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagArt(false)"));
        }, this));
        for (int level = 1; level <= 5; ++level) {
            const QString intensity = QString::number(level * 0.1, 'f', 1);
            row->addWidget(makeWiredButton(QString::number(level), [this, intensity]() {
                if (!client_) return;
                client_->sendDirectLines({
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
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagBoundaries(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagBoundaries(true)"));
        }, this));
        layout->addLayout(row);
    }

    // アステリズム名称
    layout->addWidget(new QLabel(QStringLiteral("アステリズム名称"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("AsterismMgr.setFlagLabels(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("AsterismMgr.setFlagLabels(true)"));
        }, this));
        layout->addLayout(row);
    }

    // アステリズム
    layout->addWidget(new QLabel(QStringLiteral("アステリズム"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(true)"),
                QStringLiteral("AsterismMgr.deselectAsterisms()"),
                QStringLiteral("AsterismMgr.deselectAsterisms()")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("全"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("AsterismMgr.setFlagIsolateAsterismSelected(false)"),
                QStringLiteral("AsterismMgr.setFlagLines(true)")
            });
        }, this));
        layout->addLayout(row);
    }

    // 星座 選択
    layout->addWidget(new QLabel(QStringLiteral("星座 選択"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("全88"), [this]() {
            if (client_) client_->runScript(QStringLiteral("setConstellationAll.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("黄12"), [this]() {
            if (client_) client_->runScript(QStringLiteral("setEclipticConstellationAll.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [this]() {
            if (client_) client_->runScript(QStringLiteral("unsetConstellationAll.ssc"));
        }, this));
        layout->addLayout(row);
    }

    // 黄道帯
    layout->addWidget(new QLabel(QStringLiteral("黄道帯"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagZodiac(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("ConstellationMgr.setFlagZodiac(true)"));
        }, this));
        layout->addLayout(row);
    }

    // 恒星 名称
    layout->addWidget(new QLabel(QStringLiteral("恒星 名称"), this));
    {
        const auto applyLabelsAmount = [this](double value, bool show) {
            const double clamped = show ? commands::adjustClamped(value, 0.0, 0.0, 100.0) : 0.0;
            const QString formatted = formatZeroSafe(clamped, 1);
            stellarLabelsEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectLines({
                    QStringLiteral("StarMgr.setFlagLabels(%1)")
                        .arg(show ? QStringLiteral("true") : QStringLiteral("false")),
                    QStringLiteral("StarMgr.setLabelsAmount(%1)").arg(formatted)
                });
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [applyLabelsAmount]() {
            applyLabelsAmount(0.0, false);
        }, this));
        stellarLabelsEdit_ = makeEntry(QStringLiteral("0.0"), 52, this);
        connect(stellarLabelsEdit_, &QLineEdit::returnPressed, this, [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(stellarLabelsEdit_, 0.0), true);
        });
        row->addWidget(stellarLabelsEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(stellarLabelsEdit_, 0.0) - 0.1, true);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(stellarLabelsEdit_, 0.0) + 0.1, true);
        }, this));
        layout->addLayout(row);
    }

    layout->addStretch(1);
}

void ConstellationPanel::setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb)
{
    starLabelCb_ = cb;
}

double ConstellationPanel::readEntryDouble(QLineEdit *edit, double fallback) const
{
    if (!edit) {
        return fallback;
    }
    bool ok = false;
    const double value = edit->text().trimmed().toDouble(&ok);
    return ok ? value : fallback;
}

} // namespace isc::ui
