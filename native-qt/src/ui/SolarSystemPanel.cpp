#include "ui/SolarSystemPanel.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>
#include <QVector>
#include <cmath>

namespace isc::ui {
namespace {

constexpr int kInitMoonScale = 4;
constexpr int kInitSunScale = 4;

QString formatZeroSafe(double value, int decimals)
{
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

struct BodyEntry {
    QString label;
    QString key;
};

} // namespace

SolarSystemPanel::SolarSystemPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Solar System"), parent)
    , client_(client)
{
    Q_UNUSED(onLog);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(3);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期値 + 太陽系 表示
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [this]() {
            if (labelsAmountEdit_) labelsAmountEdit_->setText(QStringLiteral("0.0"));
            if (planetScaleEdit_) planetScaleEdit_->setText(QStringLiteral("1"));
            if (moonScaleEdit_) moonScaleEdit_->setText(QString::number(kInitMoonScale));
            if (sunScaleEdit_) sunScaleEdit_->setText(QString::number(kInitSunScale));
            if (client_) {
                client_->sendCommands(commands::buildResetSolarSystemCommands(kInitMoonScale, kInitSunScale));
            }
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(QStringLiteral("solarsystem")));
            }
        }, this));
        row->addWidget(new QLabel(QStringLiteral("太陽系 表示"), this));
        row->addStretch(1);
        layout->addLayout(row);
    }
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(QStringLiteral("solarsystem")));
            }
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetSolarSystem.ssc"),
                QStringLiteral("updateLightMoonPollution.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("setSolarSystem.ssc"),
                QStringLiteral("updateLightMoonPollution.ssc")
            });
        }, this));
        layout->addLayout(row);
    }

    // 太陽系 天体名称
    layout->addWidget(new QLabel(QStringLiteral("太陽系 天体名称"), this));
    {
        const auto applyLabelsAmount = [this](double value, bool show) {
            const double clamped = show ? commands::adjustClamped(value, 0.0, 0.0, 100.0) : 0.0;
            const QString formatted = formatZeroSafe(clamped, 1);
            labelsAmountEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectLines({
                    QStringLiteral("SolarSystem.setFlagLabels(%1)")
                        .arg(show ? QStringLiteral("true") : QStringLiteral("false")),
                    QStringLiteral("SolarSystem.setLabelsAmount(%1)").arg(formatted)
                });
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [applyLabelsAmount]() {
            applyLabelsAmount(0.0, false);
        }, this));
        labelsAmountEdit_ = makeEntry(QStringLiteral("0.0"), 50, this);
        connect(labelsAmountEdit_, &QLineEdit::returnPressed, this, [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(labelsAmountEdit_, 0.0), true);
        });
        row->addWidget(labelsAmountEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(labelsAmountEdit_, 0.0) - 0.5, true);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyLabelsAmount]() {
            applyLabelsAmount(readEntryDouble(labelsAmountEdit_, 0.0) + 0.5, true);
        }, this));
        layout->addLayout(row);
    }

    // 軌道（v25以降・v25未満の両ボタン群を misato-gui.tcl に準拠して結線）
    layout->addWidget(makeSectionHeader(QStringLiteral("軌道"), this));
    {
        auto *row1 = new QHBoxLayout();
        row1->setSpacing(2);
        row1->addWidget(makeWiredButton(QStringLiteral("Unset"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetEarthOrbitLabels.ssc"),
                QStringLiteral("unsetEarthOrbit.ssc"),
                QStringLiteral("initPlanetaryOrbits.ssc")
            });
        }, this));
        row1->addWidget(makeWiredButton(QStringLiteral("全"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("initPlanetaryOrbits.ssc"),
                QStringLiteral("setMercuryOrbit.ssc"),
                QStringLiteral("setVenusOrbit.ssc"),
                QStringLiteral("setEarthOrbit.ssc"),
                QStringLiteral("setMarsOrbit.ssc"),
                QStringLiteral("setJupiterOrbit.ssc"),
                QStringLiteral("setSaturnOrbit.ssc"),
                QStringLiteral("setUranusOrbit.ssc"),
                QStringLiteral("setNeptuneOrbit.ssc"),
                QStringLiteral("setMoonsOrbits.ssc")
            });
        }, this));
        row1->addWidget(makeWiredButton(QStringLiteral("惑"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("initPlanetaryOrbits.ssc"),
                QStringLiteral("setMercuryOrbit.ssc"),
                QStringLiteral("setVenusOrbit.ssc"),
                QStringLiteral("setEarthOrbit.ssc"),
                QStringLiteral("setMarsOrbit.ssc"),
                QStringLiteral("setJupiterOrbit.ssc"),
                QStringLiteral("setSaturnOrbit.ssc"),
                QStringLiteral("setUranusOrbit.ssc"),
                QStringLiteral("setNeptuneOrbit.ssc")
            });
        }, this));
        row1->addWidget(makeWiredButton(QStringLiteral("SET"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("SolarSystem.setOrbitColorStyle(\"one_color\")"),
                QStringLiteral("setPlanetaryOrbits.ssc")
            });
        }, this));
        row1->addWidget(makeWiredButton(QStringLiteral("色"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("setPlanetaryOrbits.ssc"),
                QStringLiteral("SolarSystem.setOrbitColorStyle(\"major_planets_minor_types\")")
            });
        }, this));
        row1->addWidget(makeWiredButton(QStringLiteral("月"), [this]() {
            if (client_) client_->runScript(QStringLiteral("setMoonsOrbits.ssc"));
        }, this));
        layout->addLayout(row1);

        auto *row2 = new QHBoxLayout();
        row2->setSpacing(2);
        const QVector<BodyEntry> planetOrbits = {
            {QStringLiteral("水"), QStringLiteral("setMercuryOrbit.ssc")},
            {QStringLiteral("金"), QStringLiteral("setVenusOrbit.ssc")},
            {QStringLiteral("火"), QStringLiteral("setMarsOrbit.ssc")},
            {QStringLiteral("木"), QStringLiteral("setJupiterOrbit.ssc")},
            {QStringLiteral("土"), QStringLiteral("setSaturnOrbit.ssc")},
            {QStringLiteral("天"), QStringLiteral("setUranusOrbit.ssc")},
            {QStringLiteral("海"), QStringLiteral("setNeptuneOrbit.ssc")}
        };
        for (const BodyEntry &orbit : planetOrbits) {
            const QString script = orbit.key;
            row2->addWidget(makeWiredButton(orbit.label, [this, script]() {
                if (client_) client_->runScript(script);
            }, this));
        }
        layout->addLayout(row2);
    }

    // 地球 軌道
    layout->addWidget(new QLabel(QStringLiteral("地球 軌道"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Unset"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetEarthOrbitLabels.ssc"),
                QStringLiteral("unsetEarthOrbit.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("SET"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetEarthOrbitLabels.ssc"),
                QStringLiteral("setEarthOrbit.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("DATE"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("setEarthOrbit.ssc"),
                QStringLiteral("setEarthOrbitLabels.ssc")
            });
        }, this));
        layout->addLayout(row);
    }

    // 天体 表示サイズ
    layout->addWidget(makeSectionHeader(QStringLiteral("天体 表示サイズ"), this));
    {
        const auto applyPlanetScale = [this](double value, bool enabled) {
            const double clamped = enabled ? commands::adjustClamped(value, 0.0, 1.0, 6400.0) : 1.0;
            const QString formatted = formatZeroSafe(clamped, 0);
            planetScaleEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectLines({
                    QStringLiteral("SolarSystem.setFlagPlanetScale(%1)")
                        .arg(enabled ? QStringLiteral("true") : QStringLiteral("false")),
                    QStringLiteral("SolarSystem.setPlanetScale(%1)").arg(formatted)
                });
            }
        };
        auto *pRow = new QHBoxLayout();
        pRow->setSpacing(2);
        pRow->addWidget(new QLabel(QStringLiteral("惑星"), this));
        pRow->addWidget(makeWiredButton(QStringLiteral("惑1x"), [applyPlanetScale]() {
            applyPlanetScale(1.0, false);
        }, this));
        pRow->addWidget(makeWiredButton(QStringLiteral("400x"), [applyPlanetScale]() {
            applyPlanetScale(400.0, true);
        }, this));
        planetScaleEdit_ = makeEntry(QStringLiteral("1"), 48, this);
        connect(planetScaleEdit_, &QLineEdit::returnPressed, this, [this, applyPlanetScale]() {
            applyPlanetScale(readEntryDouble(planetScaleEdit_, 1.0), true);
        });
        pRow->addWidget(planetScaleEdit_);
        pRow->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyPlanetScale]() {
            applyPlanetScale(commands::adjustMultiplied(readEntryDouble(planetScaleEdit_, 1.0), 0.5, 1.0, 6400.0), true);
        }, this));
        pRow->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyPlanetScale]() {
            applyPlanetScale(commands::adjustMultiplied(readEntryDouble(planetScaleEdit_, 1.0), 2.0, 1.0, 6400.0), true);
        }, this));
        layout->addLayout(pRow);

        const auto applyMoonScale = [this](double value, bool use1xScript) {
            const double clamped = use1xScript ? 1.0 : commands::adjustClamped(value, 0.0, 1.0, 128.0);
            const QString formatted = formatZeroSafe(clamped, 0);
            moonScaleEdit_->setText(formatted);
            if (!client_) return;
            if (use1xScript) {
                client_->runScript(QStringLiteral("setMoonScale1x.ssc"));
            } else {
                client_->sendDirectLines({
                    QStringLiteral("SolarSystem.setFlagDrawMoonHalo(false)"),
                    QStringLiteral("SolarSystem.setFlagMoonScale(true)"),
                    QStringLiteral("SolarSystem.setMoonScale(%1)").arg(formatted)
                });
            }
        };
        auto *mRow = new QHBoxLayout();
        mRow->setSpacing(2);
        mRow->addWidget(new QLabel(QStringLiteral("月"), this));
        mRow->addWidget(makeWiredButton(QStringLiteral("月1x"), [applyMoonScale]() {
            applyMoonScale(1.0, true);
        }, this));
        mRow->addWidget(makeWiredButton(QStringLiteral("初"), [applyMoonScale]() {
            applyMoonScale(kInitMoonScale, false);
        }, this));
        moonScaleEdit_ = makeEntry(QString::number(kInitMoonScale), 48, this);
        connect(moonScaleEdit_, &QLineEdit::returnPressed, this, [this, applyMoonScale]() {
            applyMoonScale(readEntryDouble(moonScaleEdit_, kInitMoonScale), false);
        });
        mRow->addWidget(moonScaleEdit_);
        mRow->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyMoonScale]() {
            applyMoonScale(commands::adjustMultiplied(readEntryDouble(moonScaleEdit_, kInitMoonScale), 0.5, 1.0, 128.0), false);
        }, this));
        mRow->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyMoonScale]() {
            applyMoonScale(commands::adjustMultiplied(readEntryDouble(moonScaleEdit_, kInitMoonScale), 2.0, 1.0, 128.0), false);
        }, this));
        layout->addLayout(mRow);

        const auto applySunScale = [this](double value, bool use1xScript) {
            const double clamped = use1xScript ? 1.0 : commands::adjustClamped(value, 0.0, 1.0, 128.0);
            const QString formatted = formatZeroSafe(clamped, 0);
            sunScaleEdit_->setText(formatted);
            if (!client_) return;
            if (use1xScript) {
                client_->runScript(QStringLiteral("setSunScale1x.ssc"));
            } else {
                client_->sendDirectLines({
                    QStringLiteral("SolarSystem.setFlagDrawSunHalo(false)"),
                    QStringLiteral("SolarSystem.setFlagSunScale(true)"),
                    QStringLiteral("SolarSystem.setSunScale(%1)").arg(formatted)
                });
            }
        };
        auto *sRow = new QHBoxLayout();
        sRow->setSpacing(2);
        sRow->addWidget(new QLabel(QStringLiteral("太陽"), this));
        sRow->addWidget(makeWiredButton(QStringLiteral("太1x"), [applySunScale]() {
            applySunScale(1.0, true);
        }, this));
        sRow->addWidget(makeWiredButton(QStringLiteral("初"), [applySunScale]() {
            applySunScale(kInitSunScale, false);
        }, this));
        sunScaleEdit_ = makeEntry(QString::number(kInitSunScale), 48, this);
        connect(sunScaleEdit_, &QLineEdit::returnPressed, this, [this, applySunScale]() {
            applySunScale(readEntryDouble(sunScaleEdit_, kInitSunScale), false);
        });
        sRow->addWidget(sunScaleEdit_);
        sRow->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applySunScale]() {
            applySunScale(commands::adjustMultiplied(readEntryDouble(sunScaleEdit_, kInitSunScale), 0.5, 1.0, 128.0), false);
        }, this));
        sRow->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applySunScale]() {
            applySunScale(commands::adjustMultiplied(readEntryDouble(sunScaleEdit_, kInitSunScale), 2.0, 1.0, 128.0), false);
        }, this));
        layout->addLayout(sRow);
    }

    // 名称個別（10天体）
    layout->addWidget(makeSectionHeader(QStringLiteral("名称個別"), this));
    {
        auto *allRow = new QHBoxLayout();
        allRow->setSpacing(2);
        allRow->addWidget(makeWiredButton(QStringLiteral("全Off"), [this]() {
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(QStringLiteral("solarsystem")));
            }
        }, this));
        allRow->addWidget(makeWiredButton(QStringLiteral("全ON"), [this]() {
            if (starLabelCb_) {
                starLabelCb_(true, commands::starLabelGroupKeys(QStringLiteral("solarsystem")));
            }
        }, this));
        layout->addLayout(allRow);
    }

    const QVector<BodyEntry> bodies = {
        {QStringLiteral("太陽"), QStringLiteral("Sun")},
        {QStringLiteral("月"), QStringLiteral("Moon")},
        {QStringLiteral("水星"), QStringLiteral("Mercury")},
        {QStringLiteral("金星"), QStringLiteral("Venus")},
        {QStringLiteral("地球"), QStringLiteral("Earth")},
        {QStringLiteral("火星"), QStringLiteral("Mars")},
        {QStringLiteral("木星"), QStringLiteral("Jupiter")},
        {QStringLiteral("土星"), QStringLiteral("Saturn")},
        {QStringLiteral("天王星"), QStringLiteral("Uranus")},
        {QStringLiteral("海王星"), QStringLiteral("Neptune")}
    };
    for (const BodyEntry &body : bodies) {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(new QLabel(body.label, this));
        row->addStretch(1);
        const QString key = body.key;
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

void SolarSystemPanel::setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb)
{
    starLabelCb_ = cb;
}

double SolarSystemPanel::readEntryDouble(QLineEdit *edit, double fallback) const
{
    if (!edit) {
        return fallback;
    }
    bool ok = false;
    const double value = edit->text().trimmed().toDouble(&ok);
    return ok ? value : fallback;
}

} // namespace isc::ui
