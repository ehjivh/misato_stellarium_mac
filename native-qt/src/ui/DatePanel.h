#pragma once

#include "core/AppSettings.h"
#include "core/DateMediaCommands.h"
#include "network/StellariumClient.h"
#include "ui/PanelHelpers.h"

#include <QDialog>
#include <QVector>

class QCheckBox;
class QCloseEvent;
class QEvent;
class QGridLayout;
class QGroupBox;
class QHideEvent;
class QLabel;
class QLineEdit;
class QShowEvent;
class QTimer;

namespace isc::ui {

// date-gui.tcl 同等の日時設定・天文時刻表示ダイアログ
class DatePanel : public QDialog {
    Q_OBJECT

public:
    static constexpr int kBaseUpdateCycleMs = 500;
    static constexpr int kHalfUpdateCycleMs = 250;

    DatePanel(const AppSettingsData &settings,
              StellariumClient *client,
              const LogCallback &onLog,
              QWidget *parent = nullptr);

    void updateSettings(const AppSettingsData &settings);
    void applyTheme();
    void stopPollingAndClearFlags();
    void setStandbyMode(bool standby);
    void setEditFileCallback(const std::function<void(const QString &)> &cb);

signals:
    void lastDateSent(const QString &isoDateTime);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void updateWindowTitle();
    void updateModeDependentUi();
    void setInputMode(bool active);
    void setLogText(const QString &text, bool forwardToMainLog = false);

    void onPollTick();
    void onStatusPolled(const MainStatusSummary &summary);
    void onStatusPollFailed(const QString &errorMessage);

    void adjustDateTime(int offYear, int offMonth, int offDay, int offSec);
    void sendLocalDateTime();
    void cancelInput();
    void setPcDate();
    void setPcTime();
    void onUserTimeClicked(const datemedia::UserTimeEntry &entry);

    void updatePcClockLabels();
    void applyPlanetsViewMode(bool detailed);
    void applySunPlanetsInfo(const datemedia::SunPlanetsInfo &info);
    void applyMoonInfo(const datemedia::MoonInfo &info);
    void fetchSunPlanetsFromServer();
    void fetchMoonFromServer();
    void pollRemoteCounters();
    void writeHostCounterFile(const QString &fileName, int value);

    void evaluateAndSyncSchedulerFlags(bool flagDo);
    void clearSchedulerFlags();
    void syncSingleFlagFile(const QString &fileName, bool shouldExist);

    void reloadUserTimePresets();

    AppSettingsData settings_;
    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    std::function<void(const QString &)> editFileCb_;

    QTimer *pollTimer_ = nullptr;
    bool standbyMode_ = false;

    // 入力モード・設定フラグ（ダイアログ開閉をまたいで保持）
    bool duringInput_ = false;
    bool immediateInput_ = false;
    bool sendTodayWithUserTime_ = true;
    bool flagLightMoonPollution_ = false;
    bool flagAstronomicalDawn_ = false;
    bool planetsDetailed_ = false;

    // 現在日時・場所・ポーリングカウンタ
    QString currentLocalDate_ = QStringLiteral("0000-00-00");
    QString currentLocalTime_ = QStringLiteral("00:00:00");
    int currentLocalSeconds_ = 0;
    QString currentPlanet_ = QStringLiteral("-");
    QString currentLon_ = QStringLiteral("0.0");
    QString currentLat_ = QStringLiteral("0.0");
    QString currentAlt_ = QStringLiteral("0m");

    datemedia::SunPlanetsInfo sunPlanetsInfo_;
    datemedia::MoonInfo moonInfo_;

    int delayedComputeCounter_ = 0;
    bool needsInitialFetch_ = false;
    int hostSunPlanetsCounter_ = 0;
    int hostMoonCounter_ = 0;
    QString remoteSunPlanetsCounter_;
    QString remoteMoonCounter_;
    bool schedulerPendingUpdate_ = false;
    bool hasSeenStatus_ = false;

    // UI 部品
    QLineEdit *localDateEdit_ = nullptr;
    QLineEdit *localTimeEdit_ = nullptr;
    QLabel *planetLabel_ = nullptr;
    QLabel *lonLabel_ = nullptr;
    QLabel *latLabel_ = nullptr;
    QLabel *altLabel_ = nullptr;
    QLabel *utcDateLabel_ = nullptr;
    QLabel *utcTimeLabel_ = nullptr;
    QLabel *sunRiseLabel_ = nullptr;
    QLabel *sunSetLabel_ = nullptr;
    QLabel *dawnLabel_ = nullptr;
    QLabel *duskLabel_ = nullptr;
    QLabel *moonAgeLabel_ = nullptr;
    QLabel *moonRiseLabel_ = nullptr;
    QLabel *moonSetLabel_ = nullptr;

    QCheckBox *immediateCheck_ = nullptr;

    QGroupBox *planetsCompactGroup_ = nullptr;
    QGroupBox *planetsDetailGroup_ = nullptr;
    QLabel *compactVenusRise_ = nullptr;
    QLabel *compactVenusSet_ = nullptr;
    QLabel *compactJupiterRise_ = nullptr;
    QLabel *compactJupiterSet_ = nullptr;
    QLabel *compactSaturnRise_ = nullptr;
    QLabel *compactSaturnSet_ = nullptr;

    QLabel *detailMercury_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailVenus_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailMars_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailJupiter_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailSaturn_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailUranus_[3] = {nullptr, nullptr, nullptr};
    QLabel *detailNeptune_[3] = {nullptr, nullptr, nullptr};

    QLabel *pcDateLabel_ = nullptr;
    QLabel *pcTimeLabel_ = nullptr;

    QGroupBox *schedulingGroup_ = nullptr;
    QCheckBox *lightMoonCheck_ = nullptr;
    QCheckBox *astroDawnCheck_ = nullptr;

    QCheckBox *sendTodayCheck_ = nullptr;
    QWidget *userTimeGridHost_ = nullptr;
    QGridLayout *userTimeGrid_ = nullptr;

    QLineEdit *logEdit_ = nullptr;
};

} // namespace isc::ui
