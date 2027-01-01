#include "ui/DatePanel.h"

#include "core/StellariumCommands.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QPushButton>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <functional>

namespace isc::ui {
namespace {

constexpr const char *kSunPlanetsFile = "_tmp_SunPlanetsTime.isc.txt";
constexpr const char *kMoonFile = "_tmp_MoonTime.isc.txt";
constexpr const char *kCountSunPlanetsFile = "_tmp_count_sunplanets_info.isc.txt";
constexpr const char *kCountMoonFile = "_tmp_count_moon_info.isc.txt";
constexpr const char *kFlagLightMoonFile = "flag_light_moon_pollution";
constexpr const char *kFlagAstroDawnFile = "flag_astronomical_dawn";
constexpr const char *kStartTimeListFile = "list_start-time.txt";

QLabel *makeCenteredValueLabel(const QString &initial, QWidget *parent)
{
    auto *label = new QLabel(initial, parent);
    label->setAlignment(Qt::AlignCenter);
    return label;
}

void setPlanetTripleLabels(QLabel *labels[3], const datemedia::PlanetRiseTransitSet &rts)
{
    if (labels[0]) labels[0]->setText(rts.rise);
    if (labels[1]) labels[1]->setText(rts.transit);
    if (labels[2]) labels[2]->setText(rts.set);
}

QWidget *buildDigitAdjustColumn(const QStringList &plusLabels,
                                const QVector<std::function<void()>> &plusCallbacks,
                                const QVector<std::function<void()>> &minusCallbacks,
                                const QString &role,
                                QWidget *parent)
{
    auto *box = new QWidget(parent);
    auto *grid = new QGridLayout(box);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(2);

    const int count = plusLabels.size();
    for (int i = 0; i < count; ++i) {
        auto *plusBtn = makeWiredButton(QStringLiteral("+"), plusCallbacks.at(i), box);
        plusBtn->setProperty("role", role);
        plusBtn->setToolTip(QStringLiteral("+%1").arg(plusLabels.at(i)));
        grid->addWidget(plusBtn, 0, i);

        auto *minusBtn = makeWiredButton(QStringLiteral("-"), minusCallbacks.at(i), box);
        minusBtn->setProperty("role", role);
        minusBtn->setToolTip(QStringLiteral("-%1").arg(plusLabels.at(i)));
        grid->addWidget(minusBtn, 1, i);
    }
    return box;
}

} // namespace

DatePanel::DatePanel(const AppSettingsData &settings,
                     StellariumClient *client,
                     const LogCallback &onLog,
                     QWidget *parent)
    : QDialog(parent)
    , settings_(settings)
    , client_(client)
    , onLog_(onLog)
    , flagLightMoonPollution_(isHostMode(settings.launchMode))
    , flagAstronomicalDawn_(isHostMode(settings.launchMode))
{
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose, false);

    buildUi();
    applyTheme();
    updateWindowTitle();
    updateModeDependentUi();
    applyPlanetsViewMode(false);
    setInputMode(false);
    updatePcClockLabels();
    reloadUserTimePresets();

    pollTimer_ = new QTimer(this);
    pollTimer_->setInterval(kBaseUpdateCycleMs);
    connect(pollTimer_, &QTimer::timeout, this, &DatePanel::onPollTick);

    if (client_) {
        connect(client_, &StellariumClient::statusPolled, this, &DatePanel::onStatusPolled);
        connect(client_, &StellariumClient::statusPollFailed, this, &DatePanel::onStatusPollFailed);
    }
}

void DatePanel::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(6);

    auto *topColumns = new QHBoxLayout();
    topColumns->setSpacing(6);

    auto *leftCol = new QVBoxLayout();
    leftCol->setSpacing(6);
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(6);

    // === Date Time Info ===
    auto *infoGroup = new QGroupBox(QStringLiteral("Date Time Info"), this);
    auto *infoGrid = new QGridLayout(infoGroup);
    infoGrid->setContentsMargins(6, 10, 6, 6);
    infoGrid->setHorizontalSpacing(6);
    infoGrid->setVerticalSpacing(3);

    infoGrid->addWidget(new QLabel(QStringLiteral("スクリーン日時"), infoGroup), 0, 0);
    localDateEdit_ = new QLineEdit(currentLocalDate_, infoGroup);
    localDateEdit_->setAlignment(Qt::AlignCenter);
    localDateEdit_->setReadOnly(true);
    localDateEdit_->setProperty("inputActive", false);
    localDateEdit_->installEventFilter(this);
    connect(localDateEdit_, &QLineEdit::returnPressed, this, &DatePanel::sendLocalDateTime);
    infoGrid->addWidget(localDateEdit_, 0, 1, 1, 2);

    localTimeEdit_ = new QLineEdit(currentLocalTime_, infoGroup);
    localTimeEdit_->setAlignment(Qt::AlignCenter);
    localTimeEdit_->setReadOnly(true);
    localTimeEdit_->setProperty("inputActive", false);
    localTimeEdit_->installEventFilter(this);
    connect(localTimeEdit_, &QLineEdit::returnPressed, this, &DatePanel::sendLocalDateTime);
    infoGrid->addWidget(localTimeEdit_, 0, 3, 1, 2);

    auto *locRow = new QHBoxLayout();
    locRow->setSpacing(6);
    locRow->addWidget(new QLabel(QStringLiteral("場所 ("), infoGroup));
    planetLabel_ = new QLabel(currentPlanet_, infoGroup);
    locRow->addWidget(planetLabel_);
    locRow->addWidget(new QLabel(QStringLiteral(")"), infoGroup));
    lonLabel_ = new QLabel(currentLon_, infoGroup);
    latLabel_ = new QLabel(currentLat_, infoGroup);
    altLabel_ = new QLabel(currentAlt_, infoGroup);
    locRow->addWidget(lonLabel_);
    locRow->addWidget(latLabel_);
    locRow->addWidget(altLabel_);
    locRow->addStretch(1);
    infoGrid->addLayout(locRow, 1, 0, 1, 5);

    infoGrid->addWidget(new QLabel(QStringLiteral("スクリーンUTC"), infoGroup), 2, 0);
    utcDateLabel_ = makeCenteredValueLabel(QStringLiteral("0000-00-00"), infoGroup);
    utcTimeLabel_ = makeCenteredValueLabel(QStringLiteral("00:00:00"), infoGroup);
    infoGrid->addWidget(utcDateLabel_, 2, 1, 1, 2);
    infoGrid->addWidget(utcTimeLabel_, 2, 3, 1, 2);

    infoGrid->addWidget(new QLabel(QStringLiteral("太陽"), infoGroup), 3, 0);
    infoGrid->addWidget(new QLabel(QStringLiteral("出"), infoGroup), 3, 1, Qt::AlignRight);
    sunRiseLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(sunRiseLabel_, 3, 2);
    infoGrid->addWidget(new QLabel(QStringLiteral("没"), infoGroup), 3, 3, Qt::AlignRight);
    sunSetLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(sunSetLabel_, 3, 4);

    infoGrid->addWidget(new QLabel(QStringLiteral("天文薄明"), infoGroup), 4, 0);
    infoGrid->addWidget(new QLabel(QStringLiteral("始"), infoGroup), 4, 1, Qt::AlignRight);
    dawnLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(dawnLabel_, 4, 2);
    infoGrid->addWidget(new QLabel(QStringLiteral("終"), infoGroup), 4, 3, Qt::AlignRight);
    duskLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(duskLabel_, 4, 4);

    auto *moonTitleRow = new QHBoxLayout();
    moonTitleRow->setSpacing(2);
    moonTitleRow->addWidget(new QLabel(QStringLiteral("月 (月齢"), infoGroup));
    moonAgeLabel_ = new QLabel(QStringLiteral("-"), infoGroup);
    moonTitleRow->addWidget(moonAgeLabel_);
    moonTitleRow->addWidget(new QLabel(QStringLiteral(")"), infoGroup));
    moonTitleRow->addStretch(1);
    infoGrid->addLayout(moonTitleRow, 5, 0);
    infoGrid->addWidget(new QLabel(QStringLiteral("出"), infoGroup), 5, 1, Qt::AlignRight);
    moonRiseLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(moonRiseLabel_, 5, 2);
    infoGrid->addWidget(new QLabel(QStringLiteral("没"), infoGroup), 5, 3, Qt::AlignRight);
    moonSetLabel_ = makeCenteredValueLabel(QStringLiteral("--:--"), infoGroup);
    infoGrid->addWidget(moonSetLabel_, 5, 4);

    leftCol->addWidget(infoGroup);

    // === Set Date Time ===
    auto *setGroup = new QGroupBox(QStringLiteral("Set Date Time"), this);
    auto *setLayout = new QHBoxLayout(setGroup);
    setLayout->setContentsMargins(6, 10, 6, 6);
    setLayout->setSpacing(4);

    auto *ctrlCol = new QVBoxLayout();
    ctrlCol->setSpacing(2);
    immediateCheck_ = new QCheckBox(QStringLiteral("即送信"), setGroup);
    immediateCheck_->setChecked(immediateInput_);
    connect(immediateCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        immediateInput_ = checked;
    });
    ctrlCol->addWidget(immediateCheck_);

    auto *sendCancelRow = new QHBoxLayout();
    sendCancelRow->setSpacing(3);
    sendCancelRow->addWidget(makeWiredButton(QStringLiteral("SEND"), [this]() {
        sendLocalDateTime();
    }, setGroup));
    sendCancelRow->addWidget(makeWiredButton(QStringLiteral("取消"), [this]() {
        cancelInput();
    }, setGroup));
    ctrlCol->addLayout(sendCancelRow);
    setLayout->addLayout(ctrlCol);

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("1000年"), QStringLiteral("100年"), QStringLiteral("10年"), QStringLiteral("1年")},
        {
            [this]() { adjustDateTime(1000, 0, 0, 0); },
            [this]() { adjustDateTime(100, 0, 0, 0); },
            [this]() { adjustDateTime(10, 0, 0, 0); },
            [this]() { adjustDateTime(1, 0, 0, 0); }
        },
        {
            [this]() { adjustDateTime(-1000, 0, 0, 0); },
            [this]() { adjustDateTime(-100, 0, 0, 0); },
            [this]() { adjustDateTime(-10, 0, 0, 0); },
            [this]() { adjustDateTime(-1, 0, 0, 0); }
        },
        QStringLiteral("dateAdjust"),
        setGroup));

    setLayout->addWidget(new QLabel(QStringLiteral("-"), setGroup));

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("10月"), QStringLiteral("1月")},
        {
            [this]() { adjustDateTime(0, 10, 0, 0); },
            [this]() { adjustDateTime(0, 1, 0, 0); }
        },
        {
            [this]() { adjustDateTime(0, -10, 0, 0); },
            [this]() { adjustDateTime(0, -1, 0, 0); }
        },
        QStringLiteral("dateAdjust"),
        setGroup));

    setLayout->addWidget(new QLabel(QStringLiteral("-"), setGroup));

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("10日"), QStringLiteral("1日")},
        {
            [this]() { adjustDateTime(0, 0, 10, 0); },
            [this]() { adjustDateTime(0, 0, 1, 0); }
        },
        {
            [this]() { adjustDateTime(0, 0, -10, 0); },
            [this]() { adjustDateTime(0, 0, -1, 0); }
        },
        QStringLiteral("dateAdjust"),
        setGroup));

    setLayout->addWidget(new QLabel(QStringLiteral("T"), setGroup));

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("10時間"), QStringLiteral("1時間")},
        {
            [this]() { adjustDateTime(0, 0, 0, 36000); },
            [this]() { adjustDateTime(0, 0, 0, 3600); }
        },
        {
            [this]() { adjustDateTime(0, 0, 0, -36000); },
            [this]() { adjustDateTime(0, 0, 0, -3600); }
        },
        QStringLiteral("timeAdjust"),
        setGroup));

    setLayout->addWidget(new QLabel(QStringLiteral(":"), setGroup));

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("10分"), QStringLiteral("1分")},
        {
            [this]() { adjustDateTime(0, 0, 0, 600); },
            [this]() { adjustDateTime(0, 0, 0, 60); }
        },
        {
            [this]() { adjustDateTime(0, 0, 0, -600); },
            [this]() { adjustDateTime(0, 0, 0, -60); }
        },
        QStringLiteral("timeAdjust"),
        setGroup));

    setLayout->addWidget(new QLabel(QStringLiteral(":"), setGroup));

    setLayout->addWidget(buildDigitAdjustColumn(
        {QStringLiteral("10秒"), QStringLiteral("1秒")},
        {
            [this]() { adjustDateTime(0, 0, 0, 10); },
            [this]() { adjustDateTime(0, 0, 0, 1); }
        },
        {
            [this]() { adjustDateTime(0, 0, 0, -10); },
            [this]() { adjustDateTime(0, 0, 0, -1); }
        },
        QStringLiteral("timeAdjust"),
        setGroup));

    leftCol->addWidget(setGroup);

    // === Planets Rise/Transit/Set（コンパクト） ===
    planetsCompactGroup_ = new QGroupBox(QStringLiteral("Planets Rise/Set"), this);
    auto *compactLayout = new QHBoxLayout(planetsCompactGroup_);
    compactLayout->setContentsMargins(6, 10, 6, 6);
    compactLayout->setSpacing(6);
    compactLayout->addWidget(makeWiredButton(QStringLiteral("詳"), [this]() {
        applyPlanetsViewMode(true);
    }, planetsCompactGroup_));

    auto addCompactPlanet = [compactLayout, this](const QString &name, QLabel **riseOut, QLabel **setOut) {
        compactLayout->addWidget(new QLabel(name, planetsCompactGroup_));
        *riseOut = makeCenteredValueLabel(QStringLiteral("--:--"), planetsCompactGroup_);
        *setOut = makeCenteredValueLabel(QStringLiteral("--:--"), planetsCompactGroup_);
        compactLayout->addWidget(*riseOut);
        compactLayout->addWidget(*setOut);
    };
    addCompactPlanet(QStringLiteral("金"), &compactVenusRise_, &compactVenusSet_);
    addCompactPlanet(QStringLiteral("木"), &compactJupiterRise_, &compactJupiterSet_);
    addCompactPlanet(QStringLiteral("土"), &compactSaturnRise_, &compactSaturnSet_);
    compactLayout->addStretch(1);
    leftCol->addWidget(planetsCompactGroup_);

    // === Planets Rise/Transit/Set（詳細） ===
    planetsDetailGroup_ = new QGroupBox(QStringLiteral("Planets Rise/Transit/Set"), this);
    auto *detailLayout = new QHBoxLayout(planetsDetailGroup_);
    detailLayout->setContentsMargins(6, 10, 6, 6);
    detailLayout->setSpacing(10);

    auto *detailLeft = new QGridLayout();
    detailLeft->setHorizontalSpacing(6);
    detailLeft->setVerticalSpacing(2);
    detailLeft->addWidget(new QLabel(QStringLiteral("惑星"), planetsDetailGroup_), 0, 0);
    detailLeft->addWidget(makeCenteredValueLabel(QStringLiteral("出"), planetsDetailGroup_), 0, 1);
    detailLeft->addWidget(makeCenteredValueLabel(QStringLiteral("南中"), planetsDetailGroup_), 0, 2);
    detailLeft->addWidget(makeCenteredValueLabel(QStringLiteral("没"), planetsDetailGroup_), 0, 3);

    auto fillPlanetRow = [](QGridLayout *grid, int row, const QString &name, QLabel *out[3], QWidget *parent) {
        grid->addWidget(new QLabel(name, parent), row, 0);
        for (int c = 0; c < 3; ++c) {
            out[c] = makeCenteredValueLabel(QStringLiteral("--:--"), parent);
            grid->addWidget(out[c], row, c + 1);
        }
    };
    fillPlanetRow(detailLeft, 1, QStringLiteral("水星"), detailMercury_, planetsDetailGroup_);
    fillPlanetRow(detailLeft, 2, QStringLiteral("金星"), detailVenus_, planetsDetailGroup_);
    fillPlanetRow(detailLeft, 3, QStringLiteral("火星"), detailMars_, planetsDetailGroup_);
    detailLeft->addWidget(makeWiredButton(QStringLiteral("コンパクト表示"), [this]() {
        applyPlanetsViewMode(false);
    }, planetsDetailGroup_), 4, 0, 1, 4);

    auto *detailRight = new QGridLayout();
    detailRight->setHorizontalSpacing(6);
    detailRight->setVerticalSpacing(2);
    detailRight->addWidget(new QLabel(QStringLiteral("惑星"), planetsDetailGroup_), 0, 0);
    detailRight->addWidget(makeCenteredValueLabel(QStringLiteral("出"), planetsDetailGroup_), 0, 1);
    detailRight->addWidget(makeCenteredValueLabel(QStringLiteral("南中"), planetsDetailGroup_), 0, 2);
    detailRight->addWidget(makeCenteredValueLabel(QStringLiteral("没"), planetsDetailGroup_), 0, 3);
    fillPlanetRow(detailRight, 1, QStringLiteral("木星"), detailJupiter_, planetsDetailGroup_);
    fillPlanetRow(detailRight, 2, QStringLiteral("土星"), detailSaturn_, planetsDetailGroup_);
    fillPlanetRow(detailRight, 3, QStringLiteral("天王星"), detailUranus_, planetsDetailGroup_);
    fillPlanetRow(detailRight, 4, QStringLiteral("海王星"), detailNeptune_, planetsDetailGroup_);

    detailLayout->addLayout(detailLeft);
    detailLayout->addLayout(detailRight);
    leftCol->addWidget(planetsDetailGroup_);

    // === Scheduling / Automatic Parameter Adjustment（Host のみ表示） ===
    schedulingGroup_ = new QGroupBox(QStringLiteral("Scheduling / Automatic Parameter Adjustment"), this);
    auto *schedLayout = new QVBoxLayout(schedulingGroup_);
    schedLayout->setContentsMargins(6, 10, 6, 6);
    schedLayout->setSpacing(3);

    auto *schedChecksRow = new QHBoxLayout();
    schedChecksRow->setSpacing(8);
    lightMoonCheck_ = new QCheckBox(QStringLiteral("薄明・月明・光害を制御"), schedulingGroup_);
    lightMoonCheck_->setChecked(flagLightMoonPollution_);
    connect(lightMoonCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        flagLightMoonPollution_ = checked;
        if (!checked) {
            syncSingleFlagFile(QString::fromLatin1(kFlagLightMoonFile), false);
        }
    });
    schedChecksRow->addWidget(lightMoonCheck_);

    astroDawnCheck_ = new QCheckBox(QStringLiteral("朝薄明で太陽系ON"), schedulingGroup_);
    astroDawnCheck_->setChecked(flagAstronomicalDawn_);
    connect(astroDawnCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        flagAstronomicalDawn_ = checked;
        if (!checked) {
            syncSingleFlagFile(QString::fromLatin1(kFlagAstroDawnFile), false);
        }
    });
    schedChecksRow->addWidget(astroDawnCheck_);
    schedChecksRow->addStretch(1);
    schedLayout->addLayout(schedChecksRow);

    auto *schedNote = new QLabel(
        QStringLiteral("※フラグファイル（flag_light_moon_pollution / flag_astronomical_dawn）を IO ディレクトリ直下で制御します。設定で常駐スケジューラを有効にすると連動実行します（既存 isc-scheduler 併用時は OFF にしてください）。"),
        schedulingGroup_);
    schedNote->setWordWrap(true);
    schedLayout->addWidget(schedNote);
    leftCol->addWidget(schedulingGroup_);

    leftCol->addStretch(1);

    // === PC Info（右カラム上） ===
    auto *pcGroup = new QGroupBox(QStringLiteral("PC Info"), this);
    pcGroup->setProperty("role", QStringLiteral("pcInfo"));
    auto *pcLayout = new QVBoxLayout(pcGroup);
    pcLayout->setContentsMargins(6, 10, 6, 6);
    pcLayout->setSpacing(4);

    auto *pcTitle = new QLabel(QStringLiteral("PC日付時刻"), pcGroup);
    pcTitle->setProperty("role", QStringLiteral("pcInfo"));
    pcLayout->addWidget(pcTitle);

    auto *pcDateRow = new QHBoxLayout();
    pcDateRow->addWidget(makeWiredButton(QStringLiteral("SET"), [this]() {
        setPcDate();
    }, pcGroup));
    pcDateLabel_ = new QLabel(QStringLiteral("0000-00-00"), pcGroup);
    pcDateLabel_->setProperty("role", QStringLiteral("pcInfo"));
    pcDateRow->addWidget(pcDateLabel_, 1);
    pcLayout->addLayout(pcDateRow);

    auto *pcTimeRow = new QHBoxLayout();
    pcTimeRow->addWidget(makeWiredButton(QStringLiteral("SET"), [this]() {
        setPcTime();
    }, pcGroup));
    pcTimeLabel_ = new QLabel(QStringLiteral("00:00:00"), pcGroup);
    pcTimeLabel_->setProperty("role", QStringLiteral("pcInfo"));
    pcTimeRow->addWidget(pcTimeLabel_, 1);
    pcLayout->addLayout(pcTimeRow);

    rightCol->addWidget(pcGroup);

    // === List of User's Time（右カラム下） ===
    auto *userTimeGroup = new QGroupBox(QStringLiteral("List of User's Time"), this);
    auto *userTimeLayout = new QVBoxLayout(userTimeGroup);
    userTimeLayout->setContentsMargins(6, 10, 6, 6);
    userTimeLayout->setSpacing(4);

    auto *utHeaderRow = new QHBoxLayout();
    utHeaderRow->addWidget(new QLabel(QStringLiteral("ユーザ時刻送信"), userTimeGroup), 1);
    utHeaderRow->addWidget(makeWiredButton(QStringLiteral("編集"), [this]() {
        if (editFileCb_) {
            editFileCb_(QString::fromLatin1(kStartTimeListFile));
        } else if (onLog_) {
            onLog_(QStringLiteral("編集コールバック未設定: %1").arg(QString::fromLatin1(kStartTimeListFile)));
        }
    }, userTimeGroup));
    userTimeLayout->addLayout(utHeaderRow);

    sendTodayCheck_ = new QCheckBox(QStringLiteral("本日日付も送信"), userTimeGroup);
    sendTodayCheck_->setChecked(sendTodayWithUserTime_);
    connect(sendTodayCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        sendTodayWithUserTime_ = checked;
    });
    userTimeLayout->addWidget(sendTodayCheck_);

    userTimeGridHost_ = new QWidget(userTimeGroup);
    userTimeGrid_ = new QGridLayout(userTimeGridHost_);
    userTimeGrid_->setContentsMargins(0, 0, 0, 0);
    userTimeGrid_->setSpacing(3);
    userTimeLayout->addWidget(userTimeGridHost_);
    userTimeLayout->addStretch(1);

    rightCol->addWidget(userTimeGroup, 1);

    topColumns->addLayout(leftCol, 1);
    topColumns->addLayout(rightCol);
    root->addLayout(topColumns, 1);

    // === 下部 Log 欄 ===
    auto *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(4);
    bottomRow->addWidget(new QLabel(QStringLiteral("Log"), this));
    logEdit_ = new QLineEdit(QStringLiteral("-"), this);
    logEdit_->setReadOnly(true);
    bottomRow->addWidget(logEdit_, 1);
    bottomRow->addWidget(makeWiredButton(QStringLiteral("閉じる"), [this]() {
        close();
    }, this));
    root->addLayout(bottomRow);
}

void DatePanel::updateSettings(const AppSettingsData &settings)
{
    const bool wasHost = isHostMode(settings_.launchMode);
    settings_ = settings;
    const bool nowHost = isHostMode(settings_.launchMode);
    if (wasHost && !nowHost) {
        clearSchedulerFlags();
        flagLightMoonPollution_ = false;
        flagAstronomicalDawn_ = false;
    } else if (!wasHost && nowHost) {
        flagLightMoonPollution_ = true;
        flagAstronomicalDawn_ = true;
    }
    if (lightMoonCheck_) lightMoonCheck_->setChecked(flagLightMoonPollution_);
    if (astroDawnCheck_) astroDawnCheck_->setChecked(flagAstronomicalDawn_);
    updateWindowTitle();
    updateModeDependentUi();
    reloadUserTimePresets();
}

void DatePanel::applyTheme()
{
    setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));
    if (localDateEdit_) theme::refreshWidgetStyle(localDateEdit_);
    if (localTimeEdit_) theme::refreshWidgetStyle(localTimeEdit_);
}

void DatePanel::stopPollingAndClearFlags()
{
    if (pollTimer_ && pollTimer_->isActive()) {
        pollTimer_->stop();
    }
    if (isHostMode(settings_.launchMode)) {
        clearSchedulerFlags();
    }
}

void DatePanel::setStandbyMode(bool standby)
{
    standbyMode_ = standby;
    if (pollTimer_) {
        pollTimer_->setInterval(standby ? 5000 : kBaseUpdateCycleMs);
    }
    if (standby && isHostMode(settings_.launchMode)) {
        clearSchedulerFlags();
    }
}

void DatePanel::setEditFileCallback(const std::function<void(const QString &)> &cb)
{
    editFileCb_ = cb;
}

void DatePanel::updateWindowTitle()
{
    QString title = QStringLiteral("Interstellar Console Qt :: date time");
    if (isHostMode(settings_.launchMode)) {
        title += QStringLiteral(" (Host)");
    } else {
        title += QStringLiteral(" (%1)").arg(stellarium::buildBaseUrl(
                                                  settings_.stellariumHost, settings_.stellariumPort)
                                                  .toString());
    }
    setWindowTitle(title);
}

void DatePanel::updateModeDependentUi()
{
    if (schedulingGroup_) {
        schedulingGroup_->setVisible(isHostMode(settings_.launchMode));
    }
}

void DatePanel::setInputMode(bool active)
{
    duringInput_ = active;
    if (localDateEdit_) {
        localDateEdit_->setReadOnly(!active);
        localDateEdit_->setProperty("inputActive", active);
        theme::refreshWidgetStyle(localDateEdit_);
    }
    if (localTimeEdit_) {
        localTimeEdit_->setReadOnly(!active);
        localTimeEdit_->setProperty("inputActive", active);
        theme::refreshWidgetStyle(localTimeEdit_);
    }
}

void DatePanel::setLogText(const QString &text, bool forwardToMainLog)
{
    if (logEdit_) {
        logEdit_->setText(text);
    }
    if (forwardToMainLog && onLog_) {
        onLog_(QStringLiteral("[日時] %1").arg(text));
    }
}

bool DatePanel::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == localDateEdit_ || watched == localTimeEdit_)
        && event->type() == QEvent::MouseButtonPress) {
        if (!duringInput_) {
            setInputMode(true);
        }
    }
    return QDialog::eventFilter(watched, event);
}

void DatePanel::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    updateWindowTitle();
    updateModeDependentUi();
    reloadUserTimePresets();
    updatePcClockLabels();
    hasSeenStatus_ = false;
    needsInitialFetch_ = true;
    delayedComputeCounter_ = 0;

    if (isHostMode(settings_.launchMode)) {
        writeHostCounterFile(QString::fromLatin1(kCountSunPlanetsFile), hostSunPlanetsCounter_);
        writeHostCounterFile(QString::fromLatin1(kCountMoonFile), hostMoonCounter_);
    }

    if (pollTimer_ && !pollTimer_->isActive()) {
        pollTimer_->start();
    }
    onPollTick();
}

void DatePanel::hideEvent(QHideEvent *event)
{
    stopPollingAndClearFlags();
    QDialog::hideEvent(event);
}

void DatePanel::closeEvent(QCloseEvent *event)
{
    stopPollingAndClearFlags();
    QDialog::closeEvent(event);
}

void DatePanel::onPollTick()
{
    updatePcClockLabels();
    if (client_) {
        client_->fetchMainStatusSilent();
    }
}

void DatePanel::onStatusPollFailed(const QString &errorMessage)
{
    setLogText(errorMessage, false);
}

void DatePanel::onStatusPolled(const MainStatusSummary &summary)
{
    if (!summary.valid) {
        return;
    }

    bool dateOrSiteChanged = false;
    bool hourChanged = false;
    bool timeChanged = false;

    const datemedia::IsoDateTimeParts localParts = datemedia::parseIsoDateTime(summary.localTime);
    if (localParts.valid) {
        if (!hasSeenStatus_ || localParts.time != currentLocalTime_) {
            const int prevHour = currentLocalSeconds_ / 3600;
            const int newHour = localParts.secondsOfDay / 3600;
            if (hasSeenStatus_ && prevHour != newHour) {
                hourChanged = true;
            }
            timeChanged = true;
            currentLocalTime_ = localParts.time;
            currentLocalSeconds_ = localParts.secondsOfDay;
        }
        if (!hasSeenStatus_ || localParts.date != currentLocalDate_) {
            currentLocalDate_ = localParts.date;
            dateOrSiteChanged = true;
        }
    }

    if (summary.hasLocationCoords || !summary.planet.isEmpty()) {
        const QString newAlt = QStringLiteral("%1m").arg(QString::number(summary.altitude, 'f', 0));
        const QString newLon = QStringLiteral("%1%2")
                                   .arg(summary.longitude >= 0.0 ? QStringLiteral("+") : QString())
                                   .arg(QString::number(summary.longitude, 'f', 4));
        const QString newLat = QStringLiteral("%1%2")
                                   .arg(summary.latitude >= 0.0 ? QStringLiteral("+") : QString())
                                   .arg(QString::number(summary.latitude, 'f', 4));
        const QString newPlanet = summary.planet.isEmpty() ? QStringLiteral("-") : summary.planet;
        if (newAlt != currentAlt_ || newLon != currentLon_ || newLat != currentLat_ || newPlanet != currentPlanet_) {
            currentAlt_ = newAlt;
            currentLon_ = newLon;
            currentLat_ = newLat;
            currentPlanet_ = newPlanet;
            if (altLabel_) altLabel_->setText(currentAlt_);
            if (lonLabel_) lonLabel_->setText(currentLon_);
            if (latLabel_) latLabel_->setText(currentLat_);
            if (planetLabel_) planetLabel_->setText(currentPlanet_);
            dateOrSiteChanged = true;
        }
    }

    const datemedia::IsoDateTimeParts utcParts = datemedia::parseIsoDateTime(summary.utcTime);
    if (utcParts.valid) {
        if (utcDateLabel_) utcDateLabel_->setText(utcParts.date);
        if (utcTimeLabel_) utcTimeLabel_->setText(utcParts.time);
    }

    if (!duringInput_) {
        if (localDateEdit_) localDateEdit_->setText(currentLocalDate_);
        if (localTimeEdit_) localTimeEdit_->setText(currentLocalTime_);
    }

    hasSeenStatus_ = true;

    if (hourChanged) {
        if (delayedComputeCounter_ > 0 && delayedComputeCounter_ < 100) {
            delayedComputeCounter_ = 3;
        } else {
            delayedComputeCounter_ = 103;
        }
    }
    if (dateOrSiteChanged || needsInitialFetch_) {
        delayedComputeCounter_ = 3;
    }

    const bool hostMode = isHostMode(settings_.launchMode);
    if (hostMode) {
        if (delayedComputeCounter_ == 2) {
            if (client_) {
                // date-gui.tcl 準拠: 太陽・月・惑星情報更新に続けてグリッド更新 4 本を実行
                client_->sendCommands({
                    QStringLiteral("getSunPlanetsTime.ssc"),
                    QStringLiteral("getMoonTime.ssc"),
                    QStringLiteral("updateEclipticDateLabels.ssc"),
                    QStringLiteral("updateSunDiurnalMotion.ssc"),
                    QStringLiteral("updateEarthOrbit.ssc"),
                    QStringLiteral("updateEarthOrbitLabels.ssc")
                });
            }
        } else if (delayedComputeCounter_ == 102) {
            if (client_) {
                client_->runScript(QStringLiteral("getMoonTime.ssc"));
            }
        } else if (delayedComputeCounter_ == 1) {
            fetchSunPlanetsFromServer();
            fetchMoonFromServer();
            ++hostSunPlanetsCounter_;
            writeHostCounterFile(QString::fromLatin1(kCountSunPlanetsFile), hostSunPlanetsCounter_);
        } else if (delayedComputeCounter_ == 101) {
            fetchMoonFromServer();
            ++hostMoonCounter_;
            writeHostCounterFile(QString::fromLatin1(kCountMoonFile), hostMoonCounter_);
        }

        const bool flagDo = !standbyMode_ && (timeChanged || dateOrSiteChanged || needsInitialFetch_);
        schedulerPendingUpdate_ = flagDo;
        evaluateAndSyncSchedulerFlags(flagDo);
    } else {
        if (needsInitialFetch_) {
            fetchSunPlanetsFromServer();
            fetchMoonFromServer();
        }
        pollRemoteCounters();
    }

    needsInitialFetch_ = false;
    if (delayedComputeCounter_ > 0) {
        --delayedComputeCounter_;
        if (delayedComputeCounter_ == 100) {
            delayedComputeCounter_ = 0;
        }
    }
}

void DatePanel::adjustDateTime(int offYear, int offMonth, int offDay, int offSec)
{
    setInputMode(true);
    const datemedia::DateTimeAdjustResult res = datemedia::adjustLocalDateTime(
        localDateEdit_->text(), localTimeEdit_->text(), offYear, offMonth, offDay, offSec);
    if (!res.valid) {
        setLogText(QStringLiteral("日時の解析に失敗したため調整をスキップしました。"), true);
        return;
    }
    localDateEdit_->setText(res.date);
    localTimeEdit_->setText(res.time);
    if (immediateInput_) {
        sendLocalDateTime();
    }
}

void DatePanel::sendLocalDateTime()
{
    if (!duringInput_) {
        return;
    }
    const QString sanitizedDate = datemedia::sanitizeDateInput(localDateEdit_->text());
    const QString sanitizedTime = datemedia::sanitizeTimeInput(localTimeEdit_->text());
    localDateEdit_->setText(sanitizedDate);
    localTimeEdit_->setText(sanitizedTime);

    const QString iso = sanitizedDate + QLatin1Char('T') + sanitizedTime;
    const QString cmd = datemedia::buildSetLocalDateTimeCommand(sanitizedDate, sanitizedTime);
    setLogText(cmd, false);

    if (client_) {
        client_->sendDirectCode(cmd);
    }
    emit lastDateSent(iso);
    setInputMode(false);

    if (isHostMode(settings_.launchMode) && flagLightMoonPollution_) {
        QTimer::singleShot(kHalfUpdateCycleMs, this, [this]() {
            if (client_ && isHostMode(settings_.launchMode) && flagLightMoonPollution_) {
                client_->runScript(QStringLiteral("updateLightMoonPollution.ssc"));
            }
        });
    }
}

void DatePanel::cancelInput()
{
    setInputMode(false);
    if (localDateEdit_) localDateEdit_->setText(currentLocalDate_);
    if (localTimeEdit_) localTimeEdit_->setText(currentLocalTime_);
}

void DatePanel::setPcDate()
{
    setInputMode(true);
    localDateEdit_->setText(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd")));
    if (immediateInput_) {
        sendLocalDateTime();
    }
}

void DatePanel::setPcTime()
{
    setInputMode(true);
    localTimeEdit_->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));
    if (immediateInput_) {
        sendLocalDateTime();
    }
}

void DatePanel::onUserTimeClicked(const datemedia::UserTimeEntry &entry)
{
    setInputMode(true);
    const QDateTime now = QDateTime::currentDateTime();
    if (sendTodayWithUserTime_) {
        localDateEdit_->setText(now.toString(QStringLiteral("yyyy-MM-dd")));
    }
    if (entry.isNow) {
        localTimeEdit_->setText(now.toString(QStringLiteral("HH:mm:ss")));
    } else {
        localTimeEdit_->setText(QStringLiteral("%1:00").arg(entry.timeValue));
    }
    // set_start_time 準拠: 即送信チェックの状態に関わらず無条件で送信する
    sendLocalDateTime();
}

void DatePanel::updatePcClockLabels()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (pcDateLabel_) {
        pcDateLabel_->setText(now.toString(QStringLiteral("yyyy-MM-dd")));
    }
    if (pcTimeLabel_) {
        pcTimeLabel_->setText(now.toString(QStringLiteral("HH:mm:ss")));
    }
}

void DatePanel::applyPlanetsViewMode(bool detailed)
{
    planetsDetailed_ = detailed;
    if (planetsCompactGroup_) planetsCompactGroup_->setVisible(!detailed);
    if (planetsDetailGroup_) planetsDetailGroup_->setVisible(detailed);
    adjustSize();
}

void DatePanel::applySunPlanetsInfo(const datemedia::SunPlanetsInfo &info)
{
    if (!info.hasValidData) {
        return;
    }
    sunPlanetsInfo_ = info;
    if (sunRiseLabel_) sunRiseLabel_->setText(info.sunRise);
    if (sunSetLabel_) sunSetLabel_->setText(info.sunSet);
    if (dawnLabel_) dawnLabel_->setText(info.astronomicalDawn);
    if (duskLabel_) duskLabel_->setText(info.astronomicalDusk);

    if (compactVenusRise_) compactVenusRise_->setText(info.venus.rise);
    if (compactVenusSet_) compactVenusSet_->setText(info.venus.set);
    if (compactJupiterRise_) compactJupiterRise_->setText(info.jupiter.rise);
    if (compactJupiterSet_) compactJupiterSet_->setText(info.jupiter.set);
    if (compactSaturnRise_) compactSaturnRise_->setText(info.saturn.rise);
    if (compactSaturnSet_) compactSaturnSet_->setText(info.saturn.set);

    setPlanetTripleLabels(detailMercury_, info.mercury);
    setPlanetTripleLabels(detailVenus_, info.venus);
    setPlanetTripleLabels(detailMars_, info.mars);
    setPlanetTripleLabels(detailJupiter_, info.jupiter);
    setPlanetTripleLabels(detailSaturn_, info.saturn);
    setPlanetTripleLabels(detailUranus_, info.uranus);
    setPlanetTripleLabels(detailNeptune_, info.neptune);

    if (isHostMode(settings_.launchMode) && isVisible()) {
        evaluateAndSyncSchedulerFlags(schedulerPendingUpdate_);
    }
}

void DatePanel::applyMoonInfo(const datemedia::MoonInfo &info)
{
    if (info.hasValidTimes) {
        moonInfo_.hasValidTimes = true;
        moonInfo_.moonRise = info.moonRise;
        moonInfo_.moonSet = info.moonSet;
        moonInfo_.moonTransit = info.moonTransit;
        if (moonRiseLabel_) moonRiseLabel_->setText(info.moonRise);
        if (moonSetLabel_) moonSetLabel_->setText(info.moonSet);
    }
    if (info.hasValidAge) {
        moonInfo_.hasValidAge = true;
        moonInfo_.moonAge = info.moonAge;
        if (moonAgeLabel_) moonAgeLabel_->setText(info.moonAge);
    }
}

void DatePanel::fetchSunPlanetsFromServer()
{
    if (!client_) {
        return;
    }
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QString::fromLatin1(kSunPlanetsFile),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                setLogText(error, false);
                return;
            }
            const datemedia::SunPlanetsInfo info = datemedia::parseSunPlanetsInfoCsv(body);
            if (!info.hasValidData) {
                setLogText(QStringLiteral("%1 に有効なデータがありません（表示を維持）。")
                               .arg(QString::fromLatin1(kSunPlanetsFile)), false);
                return;
            }
            applySunPlanetsInfo(info);
        });
}

void DatePanel::fetchMoonFromServer()
{
    if (!client_) {
        return;
    }
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QString::fromLatin1(kMoonFile),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                setLogText(error, false);
                return;
            }
            const datemedia::MoonInfo info = datemedia::parseMoonInfoCsv(body);
            applyMoonInfo(info);
        });
}

void DatePanel::pollRemoteCounters()
{
    if (!client_) {
        return;
    }
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QString::fromLatin1(kCountSunPlanetsFile),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                setLogText(error, false);
                return;
            }
            const QString cnt = body.trimmed();
            if (!cnt.isEmpty() && cnt != remoteSunPlanetsCounter_) {
                remoteSunPlanetsCounter_ = cnt;
                fetchSunPlanetsFromServer();
            }
        });
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QString::fromLatin1(kCountMoonFile),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                setLogText(error, false);
                return;
            }
            const QString cnt = body.trimmed();
            if (!cnt.isEmpty() && cnt != remoteMoonCounter_) {
                remoteMoonCounter_ = cnt;
                fetchMoonFromServer();
            }
        });
}

void DatePanel::writeHostCounterFile(const QString &fileName, int value)
{
    if (!isHostMode(settings_.launchMode) || settings_.ioDirectory.trimmed().isEmpty()) {
        return;
    }
    QDir dir(settings_.ioDirectory);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        setLogText(QStringLiteral("IO ディレクトリを作成できません: %1").arg(settings_.ioDirectory), true);
        return;
    }
    const QString path = dir.filePath(fileName);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setLogText(QStringLiteral("カウンタファイル書込失敗: %1").arg(path), true);
        return;
    }
    file.write(QByteArray::number(value) + "\r\n");
    file.close();
}

void DatePanel::evaluateAndSyncSchedulerFlags(bool flagDo)
{
    if (!isHostMode(settings_.launchMode)) {
        return;
    }
    const datemedia::SchedulerFlagDecision decision = datemedia::evaluateSchedulerFlags(
        flagDo,
        flagLightMoonPollution_,
        flagAstronomicalDawn_,
        currentLocalSeconds_,
        sunPlanetsInfo_.sunRiseSeconds,
        sunPlanetsInfo_.sunSetSeconds,
        sunPlanetsInfo_.astronomicalDawnSeconds);

    syncSingleFlagFile(QString::fromLatin1(kFlagLightMoonFile), decision.lightMoonPollution);
    syncSingleFlagFile(QString::fromLatin1(kFlagAstroDawnFile), decision.astronomicalDawn);
}

void DatePanel::clearSchedulerFlags()
{
    syncSingleFlagFile(QString::fromLatin1(kFlagLightMoonFile), false);
    syncSingleFlagFile(QString::fromLatin1(kFlagAstroDawnFile), false);
}

void DatePanel::syncSingleFlagFile(const QString &fileName, bool shouldExist)
{
    if (!isHostMode(settings_.launchMode) || settings_.ioDirectory.trimmed().isEmpty()) {
        return;
    }
    const QString path = QDir(settings_.ioDirectory).filePath(fileName);
    const bool exists = QFile::exists(path);
    if (shouldExist && !exists) {
        QDir dir(settings_.ioDirectory);
        if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
            setLogText(QStringLiteral("フラグファイル作成用の IO ディレクトリ作成に失敗: %1")
                           .arg(settings_.ioDirectory), true);
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            setLogText(QStringLiteral("フラグファイル作成失敗: %1").arg(path), true);
            return;
        }
        file.close();
    } else if (!shouldExist && exists) {
        if (!QFile::remove(path)) {
            setLogText(QStringLiteral("フラグファイル削除失敗: %1").arg(path), true);
        }
    }
}

void DatePanel::reloadUserTimePresets()
{
    if (!userTimeGrid_ || !userTimeGridHost_) {
        return;
    }
    while (QLayoutItem *item = userTimeGrid_->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    QVector<datemedia::UserTimeEntry> entries;
    const QStringList dirs = commands::buildDataFileSearchPaths(settings_.ioDirectory, settings_.scriptDir);
    const QString filePath = commands::resolveDataFile(QString::fromLatin1(kStartTimeListFile), dirs);
    if (!filePath.isEmpty()) {
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly)) {
            entries = datemedia::parseUserTimeList(QString::fromUtf8(file.readAll()));
            file.close();
        } else {
            entries = datemedia::defaultUserTimeList();
            setLogText(QStringLiteral("%1 の読込に失敗したため既定値を使用します。").arg(filePath), false);
        }
    } else {
        entries = datemedia::defaultUserTimeList();
    }

    constexpr int kCols = 3;
    const int rem = entries.size() % kCols;
    const int paddedCount = (rem == 0) ? entries.size() : (entries.size() + kCols - rem);
    for (int i = 0; i < paddedCount; ++i) {
        QPushButton *btn = nullptr;
        if (i < entries.size()) {
            const datemedia::UserTimeEntry entry = entries.at(i);
            btn = makeWiredButton(entry.label, [this, entry]() {
                onUserTimeClicked(entry);
            }, userTimeGridHost_);
        } else {
            btn = new QPushButton(QStringLiteral("--:--"), userTimeGridHost_);
            btn->setEnabled(false);
        }
        userTimeGrid_->addWidget(btn, i / kCols, i % kCols);
    }
}

} // namespace isc::ui
