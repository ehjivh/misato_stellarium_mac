#include "ui/GeneralPanel.h"

#include "core/Phase4Commands.h"
#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>

namespace isc::ui {
namespace {

constexpr double kInitMilkyWay = 1.0;
constexpr double kInitAbsStarScale = 1.0;
constexpr double kInitRelStarScale = 1.0;
constexpr double kInitLandscapeTrans = 0.0;
constexpr double kInitAltitude = 0.0;
constexpr double kInitLatitude = 34.19189835;
constexpr double kInitLongitude = 135.18989563;
constexpr double kInitMinFps = 18.0;
constexpr double kInitViewFov = 190.0;
constexpr double kInitViewAltitude = 90.0;
constexpr double kInitViewAzimuth = 180.0;

QString formatZeroSafe(double value, int decimals)
{
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

} // namespace

GeneralPanel::GeneralPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("General"), parent)
    , client_(client)
    , onLog_(onLog)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 初期設定
    layout->addWidget(makeSectionHeader(QStringLiteral("初期設定"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("全"), [this]() {
            if (!client_) return;
            client_->sendCommands(commands::buildInitAllCommands(domeMode_));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("VIEW"), [this]() {
            if (!client_) return;
            client_->runScript(QStringLiteral("localInitView.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("場所"), [this]() {
            if (!client_) return;
            QStringList cmds = {
                QStringLiteral("localInitLocation.ssc"),
                QStringLiteral("setLandscape.ssc")
            };
            if (domeMode_) {
                cmds.append(QStringLiteral("updateCardinal.ssc"));
            }
            client_->sendCommands(cmds);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("20時"), [this]() {
            if (!client_) return;
            const QString iso = QDateTime::currentDateTime().date().toString(QStringLiteral("yyyy-MM-dd"))
                                + QStringLiteral("T20:00:00");
            if (lastDateUpdatedCb_) {
                lastDateUpdatedCb_(iso);
            }
            client_->sendDirectCode(commands::buildSetDateCommand(iso));
        }, this));
        layout->addLayout(row);
    }

    // 時刻レート（日周運動）
    layout->addWidget(new QLabel(QStringLiteral("時刻レート"), this));
    {
        const auto applyTimeRate = [this](double value) {
            const QString formatted = formatZeroSafe(value, 1);
            timeRateEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("core.setTimeRate(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("０"), [applyTimeRate]() {
            applyTimeRate(0.0);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("実"), [applyTimeRate]() {
            applyTimeRate(1.0);
        }, this));
        timeRateEdit_ = makeEntry(QStringLiteral("0.0"), 52, this);
        connect(timeRateEdit_, &QLineEdit::returnPressed, this, [this, applyTimeRate]() {
            applyTimeRate(readEntryDouble(timeRateEdit_, 0.0));
        });
        row->addWidget(timeRateEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyTimeRate]() {
            applyTimeRate(readEntryDouble(timeRateEdit_, 0.0) - 20.0);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyTimeRate]() {
            applyTimeRate(readEntryDouble(timeRateEdit_, 0.0) + 20.0);
        }, this));
        layout->addLayout(row);
    }

    // 太陽系・光害
    layout->addWidget(new QLabel(QStringLiteral("太陽系・光害"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("setLightPollution.ssc"),
                QStringLiteral("setLandscape.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetLightPollution.ssc"),
                QStringLiteral("setLandscape.ssc")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("太陽系OFF"), [this]() {
            if (starLabelCb_) {
                starLabelCb_(false, commands::starLabelGroupKeys(QStringLiteral("solarsystem")));
            }
            if (!client_) return;
            client_->sendCommands({
                QStringLiteral("unsetSolarSystemLightPollution.ssc"),
                QStringLiteral("setLandscape.ssc")
            });
        }, this));
        layout->addLayout(row);
    }

    // 大気
    layout->addWidget(new QLabel(QStringLiteral("大気"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("FOG"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("LandscapeMgr.setFlagAtmosphere(true)"),
                QStringLiteral("LandscapeMgr.setFlagFog(true)")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("LandscapeMgr.setFlagFog(false)"),
                QStringLiteral("LandscapeMgr.setFlagAtmosphere(true)")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("LandscapeMgr.setFlagFog(false)"),
                QStringLiteral("LandscapeMgr.setFlagAtmosphere(false)")
            });
        }, this));
        layout->addLayout(row);
    }

    // 天の川 光量
    layout->addWidget(new QLabel(QStringLiteral("天の川 光量"), this));
    {
        const auto applyMilkyWay = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 1);
            milkyWayEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("MilkyWay.setIntensity(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [applyMilkyWay]() {
            applyMilkyWay(kInitMilkyWay);
        }, this));
        milkyWayEdit_ = makeEntry(QStringLiteral("1.0"), 52, this);
        connect(milkyWayEdit_, &QLineEdit::returnPressed, this, [this, applyMilkyWay]() {
            applyMilkyWay(readEntryDouble(milkyWayEdit_, kInitMilkyWay));
        });
        row->addWidget(milkyWayEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyMilkyWay]() {
            applyMilkyWay(readEntryDouble(milkyWayEdit_, kInitMilkyWay) - 0.1);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyMilkyWay]() {
            applyMilkyWay(readEntryDouble(milkyWayEdit_, kInitMilkyWay) + 0.1);
        }, this));
        layout->addLayout(row);
    }

    // 星表現（絶対）
    layout->addWidget(new QLabel(QStringLiteral("星表現（絶対）"), this));
    {
        const auto applyAbsScale = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 2);
            absStarEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("StelSkyDrawer.setAbsoluteStarScale(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [applyAbsScale]() {
            applyAbsScale(kInitAbsStarScale);
        }, this));
        absStarEdit_ = makeEntry(QStringLiteral("1.00"), 52, this);
        connect(absStarEdit_, &QLineEdit::returnPressed, this, [this, applyAbsScale]() {
            applyAbsScale(readEntryDouble(absStarEdit_, kInitAbsStarScale));
        });
        row->addWidget(absStarEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyAbsScale]() {
            applyAbsScale(readEntryDouble(absStarEdit_, kInitAbsStarScale) - 0.05);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyAbsScale]() {
            applyAbsScale(readEntryDouble(absStarEdit_, kInitAbsStarScale) + 0.05);
        }, this));
        layout->addLayout(row);
    }

    // 星表現（相対）
    layout->addWidget(new QLabel(QStringLiteral("星表現（相対）"), this));
    {
        const auto applyRelScale = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 2);
            relStarEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("StelSkyDrawer.setRelativeStarScale(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [applyRelScale]() {
            applyRelScale(kInitRelStarScale);
        }, this));
        relStarEdit_ = makeEntry(QStringLiteral("1.00"), 52, this);
        connect(relStarEdit_, &QLineEdit::returnPressed, this, [this, applyRelScale]() {
            applyRelScale(readEntryDouble(relStarEdit_, kInitRelStarScale));
        });
        row->addWidget(relStarEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyRelScale]() {
            applyRelScale(readEntryDouble(relStarEdit_, kInitRelStarScale) - 0.05);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyRelScale]() {
            applyRelScale(readEntryDouble(relStarEdit_, kInitRelStarScale) + 0.05);
        }, this));
        layout->addLayout(row);
    }

    // 流星群名・流星 ZHR
    layout->addWidget(new QLabel(QStringLiteral("流星群名"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("MeteorShowers.setEnableMarker(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("MeteorShowers.setEnableMarker(true)"));
        }, this));
        layout->addLayout(row);
    }
    layout->addWidget(new QLabel(QStringLiteral("流星 ZHR"), this));
    {
        const auto applyZhr = [this](double value, bool show) {
            const double clamped = show ? commands::adjustClamped(value, 0.0, 0.0, 1.0e9) : 0.0;
            const QString formatted = formatZeroSafe(clamped, 0);
            meteorZhrEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectLines({
                    QStringLiteral("SporadicMeteorMgr.setFlagShow(%1)")
                        .arg(show ? QStringLiteral("true") : QStringLiteral("false")),
                    QStringLiteral("SporadicMeteorMgr.setZHR(%1)").arg(formatted)
                });
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("0"), [applyZhr]() {
            applyZhr(0.0, false);
        }, this));
        meteorZhrEdit_ = makeEntry(QStringLiteral("0"), 52, this);
        connect(meteorZhrEdit_, &QLineEdit::returnPressed, this, [this, applyZhr]() {
            applyZhr(readEntryDouble(meteorZhrEdit_, 0.0), true);
        });
        row->addWidget(meteorZhrEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("<"), [this, applyZhr]() {
            applyZhr(readEntryDouble(meteorZhrEdit_, 0.0) - 1000.0, true);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral(">"), [this, applyZhr]() {
            applyZhr(readEntryDouble(meteorZhrEdit_, 0.0) + 1000.0, true);
        }, this));
        layout->addLayout(row);
    }

    // 方角（KANA 時は setCardinalWithRuby.ssc、通常時は setCardinal.ssc）
    layout->addWidget(new QLabel(QStringLiteral("方角"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->runScript(QStringLiteral("unsetCardinal.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (!client_) return;
            const QString script = (appLanguage_ == QLatin1String("KANA"))
                ? QStringLiteral("setCardinalWithRuby.ssc")
                : QStringLiteral("setCardinal.ssc");
            client_->runScript(script);
        }, this));
        layout->addLayout(row);
    }

    // 風景（透）
    layout->addWidget(new QLabel(QStringLiteral("風景（透）"), this));
    {
        const auto applyTransparency = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 1.0);
            const QString formatted = formatZeroSafe(clamped, 1);
            landscapeTransEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("LandscapeMgr.setLandscapeTransparency(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初"), [applyTransparency]() {
            applyTransparency(kInitLandscapeTrans);
        }, this));
        landscapeTransEdit_ = makeEntry(QStringLiteral("0.0"), 52, this);
        connect(landscapeTransEdit_, &QLineEdit::returnPressed, this, [this, applyTransparency]() {
            applyTransparency(readEntryDouble(landscapeTransEdit_, kInitLandscapeTrans));
        });
        row->addWidget(landscapeTransEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("LandscapeMgr.setFlagLandscape(true)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("LandscapeMgr.setFlagLandscape(false)"));
        }, this));
        layout->addLayout(row);
    }

    // 視点（Navi/GUI 時）
    naviViewGroup_ = new QWidget(this);
    {
        const auto syncAndLoad = [this]() {
            if (getViewStateCb_) {
                getViewStateCb_(&viewFov_, &viewAltitude_, &viewAzimuth_);
            }
        };
        const auto applyAz = [this, syncAndLoad](double az, bool relative) {
            syncAndLoad();
            viewAzimuth_ = commands::wrapAzimuth(relative ? (viewAzimuth_ + az) : az);
            if (viewChangedCb_) {
                viewChangedCb_(viewFov_, viewAltitude_, viewAzimuth_);
            }
            if (client_) {
                client_->sendDirectCode(commands::buildMoveToAltAziCommand(viewAltitude_, viewAzimuth_, 0.0));
            }
        };
        const auto applyAlt = [this, syncAndLoad](double delta) {
            syncAndLoad();
            viewAltitude_ = commands::adjustClamped(viewAltitude_, delta, 0.0, 90.0);
            if (viewChangedCb_) {
                viewChangedCb_(viewFov_, viewAltitude_, viewAzimuth_);
            }
            if (client_) {
                client_->sendDirectCode(commands::buildMoveToAltAziCommand(viewAltitude_, viewAzimuth_, 0.0));
            }
        };
        const auto applyFov = [this, syncAndLoad](double delta) {
            syncAndLoad();
            viewFov_ = commands::adjustClamped(viewFov_, delta, 5.0, 360.0);
            if (viewChangedCb_) {
                viewChangedCb_(viewFov_, viewAltitude_, viewAzimuth_);
            }
            if (client_) {
                client_->sendDirectCode(
                    QStringLiteral("StelMovementMgr.zoomTo(%1,0.0)").arg(formatZeroSafe(viewFov_, 2)));
            }
        };

        auto *v = new QVBoxLayout(naviViewGroup_);
        v->setContentsMargins(0, 2, 0, 2);
        v->setSpacing(2);
        v->addWidget(makeSectionHeader(QStringLiteral("VIEW"), naviViewGroup_));
        auto *r1 = new QHBoxLayout();
        r1->setSpacing(2);
        r1->addWidget(makeWiredButton(QStringLiteral("北"), [applyAz]() { applyAz(0.0, false); }, naviViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("東"), [applyAz]() { applyAz(90.0, false); }, naviViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("南"), [applyAz]() { applyAz(180.0, false); }, naviViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("西"), [applyAz]() { applyAz(270.0, false); }, naviViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("↑"), [applyAlt]() { applyAlt(5.0); }, naviViewGroup_));
        v->addLayout(r1);
        auto *r2 = new QHBoxLayout();
        r2->setSpacing(2);
        r2->addWidget(makeWiredButton(QStringLiteral("初期値"), [this]() {
            viewFov_ = kInitViewFov;
            viewAltitude_ = kInitViewAltitude;
            viewAzimuth_ = kInitViewAzimuth;
            if (viewChangedCb_) {
                viewChangedCb_(viewFov_, viewAltitude_, viewAzimuth_);
            }
            if (client_) {
                client_->sendDirectLines({
                    QStringLiteral("StelMovementMgr.zoomTo(%1,0.0)").arg(formatZeroSafe(viewFov_, 2)),
                    commands::buildMoveToAltAziCommand(viewAltitude_, viewAzimuth_, 0.0)
                });
            }
        }, naviViewGroup_));
        // Tcl 版どおり: 「−」はズームアウト（FOV +5.0）、「+」はズームイン（FOV -5.0）
        r2->addWidget(makeWiredButton(QStringLiteral("−"), [applyFov]() { applyFov(5.0); }, naviViewGroup_));
        r2->addWidget(makeWiredButton(QStringLiteral("+"), [applyFov]() { applyFov(-5.0); }, naviViewGroup_));
        r2->addWidget(makeWiredButton(QStringLiteral("←"), [applyAz]() { applyAz(-10.0, true); }, naviViewGroup_));
        r2->addWidget(makeWiredButton(QStringLiteral("→"), [applyAz]() { applyAz(10.0, true); }, naviViewGroup_));
        r2->addWidget(makeWiredButton(QStringLiteral("↓"), [applyAlt]() { applyAlt(-5.0); }, naviViewGroup_));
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
        azChangeDurationEdit_ = makeEntry(QString::number(phase4::kDefaultAzChangeDuration), 52, domeViewGroup_);
        connect(azChangeDurationEdit_, &QLineEdit::returnPressed, this, [this]() {
            updateAzChangeDuration(0);
        });
        r1->addWidget(azChangeDurationEdit_);
        r1->addWidget(new QLabel(QStringLiteral("秒"), domeViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("＜"), [this]() {
            updateAzChangeDuration(-1);
        }, domeViewGroup_));
        r1->addWidget(makeWiredButton(QStringLiteral("＞"), [this]() {
            updateAzChangeDuration(1);
        }, domeViewGroup_));
        v->addLayout(r1);
        auto *r2 = new QHBoxLayout();
        r2->setSpacing(2);
        for (const int az : {0, 90, 180, 270}) {
            r2->addWidget(makeWiredButton(QString::number(az), [this, az]() {
                const int duration = readAzChangeDuration();
                if (domeAzimuthCb_) {
                    domeAzimuthCb_(static_cast<double>(az), duration);
                } else if (onLog_) {
                    onLog_(QStringLiteral("方角切替コールバック未設定: az=%1, sec=%2").arg(az).arg(duration));
                }
            }, domeViewGroup_));
        }
        v->addLayout(r2);
    }
    layout->addWidget(domeViewGroup_);

    // 場所
    layout->addWidget(makeSectionHeader(QStringLiteral("場所"), this));
    {
        planetCombo_ = new QComboBox(this);
        planetCombo_->addItems({
            QStringLiteral("Sun"),
            QStringLiteral("Mercury"),
            QStringLiteral("Venus"),
            QStringLiteral("Earth"),
            QStringLiteral("Moon"),
            QStringLiteral("Mars"),
            QStringLiteral("Jupiter"),
            QStringLiteral("Saturn"),
            QStringLiteral("Uranus"),
            QStringLiteral("Neptune")
        });
        planetCombo_->setCurrentText(QStringLiteral("Earth"));
        connect(planetCombo_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
            sendObserverLocation(true);
        });
        layout->addWidget(planetCombo_);

        const auto applyAltitude = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 1.0e9);
            altitudeEdit_->setText(formatZeroSafe(clamped, 0));
            sendObserverLocation(false);
        };
        auto *altRow = new QHBoxLayout();
        altRow->setSpacing(2);
        altRow->addWidget(new QLabel(QStringLiteral("高"), this));
        altRow->addWidget(makeWiredButton(QStringLiteral("初"), [applyAltitude]() {
            applyAltitude(kInitAltitude);
        }, this));
        altitudeEdit_ = makeEntry(QStringLiteral("0"), 58, this);
        connect(altitudeEdit_, &QLineEdit::returnPressed, this, [this, applyAltitude]() {
            applyAltitude(readEntryDouble(altitudeEdit_, kInitAltitude));
        });
        altRow->addWidget(altitudeEdit_);
        altRow->addWidget(new QLabel(QStringLiteral("m"), this));
        layout->addLayout(altRow);

        const auto applyLatitude = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, -90.0, 90.0);
            latitudeEdit_->setText(formatZeroSafe(clamped, 8));
            sendObserverLocation(false);
        };
        auto *latRow = new QHBoxLayout();
        latRow->setSpacing(2);
        latRow->addWidget(new QLabel(QStringLiteral("緯度"), this));
        latRow->addWidget(makeWiredButton(QStringLiteral("初"), [applyLatitude]() {
            applyLatitude(kInitLatitude);
        }, this));
        latitudeEdit_ = makeEntry(QStringLiteral("34.19189835"), 80, this);
        connect(latitudeEdit_, &QLineEdit::returnPressed, this, [this, applyLatitude]() {
            applyLatitude(readEntryDouble(latitudeEdit_, kInitLatitude));
        });
        latRow->addWidget(latitudeEdit_);
        latRow->addWidget(makeWiredButton(QStringLiteral("Ｓ"), [this, applyLatitude]() {
            applyLatitude(readEntryDouble(latitudeEdit_, kInitLatitude) - 5.0);
        }, this));
        latRow->addWidget(makeWiredButton(QStringLiteral("Ｎ"), [this, applyLatitude]() {
            applyLatitude(readEntryDouble(latitudeEdit_, kInitLatitude) + 5.0);
        }, this));
        layout->addLayout(latRow);

        const auto applyLongitude = [this](double value) {
            const double wrapped = commands::wrapLongitude(value);
            longitudeEdit_->setText(formatZeroSafe(wrapped, 8));
            sendObserverLocation(false);
        };
        auto *lonRow = new QHBoxLayout();
        lonRow->setSpacing(2);
        lonRow->addWidget(new QLabel(QStringLiteral("経度"), this));
        lonRow->addWidget(makeWiredButton(QStringLiteral("初"), [applyLongitude]() {
            applyLongitude(kInitLongitude);
        }, this));
        longitudeEdit_ = makeEntry(QStringLiteral("135.18989563"), 80, this);
        connect(longitudeEdit_, &QLineEdit::returnPressed, this, [this, applyLongitude]() {
            applyLongitude(readEntryDouble(longitudeEdit_, kInitLongitude));
        });
        lonRow->addWidget(longitudeEdit_);
        lonRow->addWidget(makeWiredButton(QStringLiteral("Ｗ"), [this, applyLongitude]() {
            applyLongitude(readEntryDouble(longitudeEdit_, kInitLongitude) - 5.0);
        }, this));
        lonRow->addWidget(makeWiredButton(QStringLiteral("Ｅ"), [this, applyLongitude]() {
            applyLongitude(readEntryDouble(longitudeEdit_, kInitLongitude) + 5.0);
        }, this));
        layout->addLayout(lonRow);
    }

    // 最小FPS
    layout->addWidget(new QLabel(QStringLiteral("最小FPS"), this));
    {
        const auto applyMinFps = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 1.0, 1000.0);
            const QString formatted = formatZeroSafe(clamped, 1);
            minFpsEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("core.setMinFps(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初"), [applyMinFps]() {
            applyMinFps(kInitMinFps);
        }, this));
        minFpsEdit_ = makeEntry(QStringLiteral("18.0"), 52, this);
        connect(minFpsEdit_, &QLineEdit::returnPressed, this, [this, applyMinFps]() {
            applyMinFps(readEntryDouble(minFpsEdit_, kInitMinFps));
        });
        row->addWidget(minFpsEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyMinFps]() {
            applyMinFps(commands::stepMinFps(readEntryDouble(minFpsEdit_, kInitMinFps), -1.0));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyMinFps]() {
            applyMinFps(commands::stepMinFps(readEntryDouble(minFpsEdit_, kInitMinFps), 1.0));
        }, this));
        layout->addLayout(row);
    }

    // 時計（date-monitor.tcl 相当）
    layout->addWidget(new QLabel(QStringLiteral("時計"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        for (const QString &label : {QStringLiteral("Off"), QStringLiteral("A"), QStringLiteral("B"),
                                     QStringLiteral("ON"), QStringLiteral("調整")}) {
            row->addWidget(makeWiredButton(label, [this, label]() {
                if (clockModeCb_) {
                    clockModeCb_(label);
                } else if (onLog_) {
                    onLog_(QStringLiteral("時計コールバック未設定: %1").arg(label));
                }
            }, this));
        }
        layout->addLayout(row);
    }

    layout->addStretch(1);
    setDomeMode(false);
}

void GeneralPanel::setDomeMode(bool domeMode)
{
    domeMode_ = domeMode;
    if (naviViewGroup_) {
        naviViewGroup_->setVisible(!domeMode);
    }
    if (domeViewGroup_) {
        domeViewGroup_->setVisible(domeMode);
    }
}

void GeneralPanel::setAppLanguage(const QString &appLanguage)
{
    appLanguage_ = appLanguage;
}

void GeneralPanel::setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb)
{
    starLabelCb_ = cb;
}

void GeneralPanel::setLastDateUpdatedCallback(const std::function<void(const QString &)> &cb)
{
    lastDateUpdatedCb_ = cb;
}

void GeneralPanel::setViewStateCallbacks(const std::function<void(double, double, double)> &onViewChanged,
                                         const std::function<void(double *, double *, double *)> &getViewState)
{
    viewChangedCb_ = onViewChanged;
    getViewStateCb_ = getViewState;
}

void GeneralPanel::setViewState(double fov, double alt, double az)
{
    viewFov_ = fov;
    viewAltitude_ = alt;
    viewAzimuth_ = az;
}

void GeneralPanel::setDomeAzimuthCallback(const std::function<void(double, int)> &cb)
{
    domeAzimuthCb_ = cb;
}

void GeneralPanel::setClockModeCallback(const std::function<void(const QString &)> &cb)
{
    clockModeCb_ = cb;
}

double GeneralPanel::minFpsValue() const
{
    return readEntryDouble(minFpsEdit_, kInitMinFps);
}

void GeneralPanel::setMinFpsValue(double value)
{
    if (minFpsEdit_) {
        const double clamped = commands::adjustClamped(value, 0.0, 0.1, 1000.0);
        minFpsEdit_->setText(formatZeroSafe(clamped, 1));
    }
}

int GeneralPanel::readAzChangeDuration() const
{
    if (!azChangeDurationEdit_) {
        return phase4::kDefaultAzChangeDuration;
    }
    bool ok = false;
    const int raw = azChangeDurationEdit_->text().trimmed().toInt(&ok);
    const int clamped = phase4::adjustAzChangeDuration(ok ? raw : phase4::kDefaultAzChangeDuration, 0);
    return clamped;
}

void GeneralPanel::updateAzChangeDuration(int delta)
{
    if (!azChangeDurationEdit_) {
        return;
    }
    bool ok = false;
    const int raw = azChangeDurationEdit_->text().trimmed().toInt(&ok);
    const int updated = phase4::adjustAzChangeDuration(ok ? raw : phase4::kDefaultAzChangeDuration, delta);
    azChangeDurationEdit_->setText(QString::number(updated));
}

double GeneralPanel::readEntryDouble(QLineEdit *edit, double fallback) const
{
    if (!edit) {
        return fallback;
    }
    bool ok = false;
    const double value = edit->text().trimmed().toDouble(&ok);
    return ok ? value : fallback;
}

void GeneralPanel::sendObserverLocation(bool includeLandscape)
{
    if (!client_) {
        return;
    }
    const QString cmd = commands::buildSetObserverLocationCommand(
        longitudeEdit_->text(),
        latitudeEdit_->text(),
        altitudeEdit_->text(),
        planetCombo_->currentText());
    if (includeLandscape) {
        client_->sendCommands({cmd, QStringLiteral("setLandscape.ssc")});
    } else {
        client_->sendDirectCode(cmd);
    }
}

} // namespace isc::ui
