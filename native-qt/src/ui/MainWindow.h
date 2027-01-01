#pragma once

#include "core/AppSettings.h"
#include "core/Phase4Commands.h"
#include "network/StellariumClient.h"

#include <QMainWindow>
#include <QMap>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QWidget;

namespace isc {
class IscInfoServer;
}

namespace isc::ui {

class BlackMaskWindow;
class ClockWindowController;
class ConfigPanel;
class ConstellationPanel;
class DatePanel;
class GeneralPanel;
class GridLinesPanel;
class IscScheduler;
class MediaPanel;
class ObjectInfoPanel;
class ObjectsPagePanel;
class ObjectsPanel;
class SeasonAsterismStarPanel;
class SeasonConstellationPanel;
class SolarSystemPanel;

// Selection タブ 8種
enum class SelectionTab {
    General = 0,
    Spring = 1,
    Summer = 2,
    Autumn = 3,
    Winter = 4,
    Objects = 5,
    Info = 6,
    Config = 7
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(const AppSettingsData &initialSettings,
               StellariumClient *client,
               IscInfoServer *infoServer,
               bool persistSettings = true,
               QWidget *parent = nullptr);

    // 起動後の副作用処理（スケジューラ開始・Stellarium起動・黒マスク・Remote選択ダイアログ）
    // テスト時のスモーク構築から分離するため main.cpp から明示的に呼ぶ
    void performStartupActions(bool noFullscreen);

    void selectTab(SelectionTab tab);
    SelectionTab currentTab() const { return currentTab_; }

    void appendLog(const QString &message);
    void setMode(LaunchMode mode);
    void applyTheme();
    void applyUiLanguage();

    // テスト・確認用アクセサ
    QPushButton *exitButton() const { return exitButton_; }
    int tabCount() const { return tabButtons_.size(); }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void updateStatusBar();
    void onExecuteCodeField();
    void onStatusReceived(const MainStatusSummary &summary);
    void onApplySettingsRequested();
    void setPanelVisible(QWidget *panel, bool visible);

    void updateStarLabels(bool show, const QStringList &starKeys, bool allowCreateRetry = true);
    bool loadStarLabelIdsFromDisk();
    void selectObjectAndRefresh(const QString &target);
    void reloadObjectListPanels();
    void syncViewState(double fov, double alt, double az, bool fromConfigPanel);
    void openDateDialog();
    void openMediaDialog();

    // フェーズ4処理群
    void openEditFile(const QString &fileName, QWidget *parentForDialog = nullptr);
    void openConfigFolder();
    void runPrepareConfig();
    void runLaunchStellarium(bool fullscreen, bool maximizeAfterDelay = false);
    void runKillStellarium();
    void runWindowControl(phase4::WindowAction action);
    void toggleBlackMask();
    void handleDomeAzimuth(double targetAzimuth, int durationSec);
    void handleClockMode(const QString &modeText);
    void syncSchedulerState();
    void openStandbyExitMenu();
    bool showUrgentExitMenu();
    void restartSelfWithMode(LaunchMode nextMode);
    void restoreMinFpsAttempt(double backupMinFps);
    void promptAndConnectRemoteHost();
    void requestRemoteIdAndSync();
    void syncHostDomeMode();
    void translateWidgetTree(QWidget *root);
    void cleanupBeforeExit();

    AppSettingsData settings_;
    StellariumClient *client_ = nullptr;
    IscInfoServer *infoServer_ = nullptr;
    bool persistSettings_ = true;

    SelectionTab currentTab_ = SelectionTab::General;
    QString lastStatusSummary_;
    QString lastSentAppLanguage_;
    QString lastDateArg_;
    int docUrlIndex_ = 0;
    QMap<QString, QString> starLabelIds_;

    double viewFov_ = 190.0;
    double viewAltitude_ = 90.0;
    double viewAzimuth_ = 180.0;

    int remoteId_ = 0;
    bool allowDirectClose_ = false;
    bool noFullscreenFlag_ = false;

    QPushButton *exitButton_ = nullptr;
    QVector<QPushButton *> tabButtons_;

    // パネル群（タブ間で同じインスタンスを再利用する）
    GeneralPanel *generalPanel_ = nullptr;
    ConstellationPanel *constellationPanel_ = nullptr;
    SeasonConstellationPanel *springConstelPanel_ = nullptr;
    SeasonAsterismStarPanel *springAsterismPanel_ = nullptr;
    SeasonConstellationPanel *summerConstelPanel_ = nullptr;
    SeasonAsterismStarPanel *summerAsterismPanel_ = nullptr;
    SeasonConstellationPanel *autumnConstelPanel_ = nullptr;
    SeasonAsterismStarPanel *autumnAsterismPanel_ = nullptr;
    SeasonConstellationPanel *winterConstelPanel_ = nullptr;
    SeasonAsterismStarPanel *winterAsterismPanel_ = nullptr;
    SolarSystemPanel *solarSystemPanel_ = nullptr;
    ObjectsPanel *objectsPanel_ = nullptr;
    ObjectsPagePanel *objectsPage1Panel_ = nullptr;
    ObjectsPagePanel *objectsPage2Panel_ = nullptr;
    GridLinesPanel *gridLinesPanel_ = nullptr;
    ObjectInfoPanel *objectInfoPanel_ = nullptr;
    ConfigPanel *configPanel_ = nullptr;
    DatePanel *datePanel_ = nullptr;
    MediaPanel *mediaPanel_ = nullptr;

    // フェーズ4サービス群
    IscScheduler *scheduler_ = nullptr;
    ClockWindowController *clockController_ = nullptr;
    BlackMaskWindow *blackMaskWindow_ = nullptr;

    QLineEdit *codeEdit_ = nullptr;
    QPlainTextEdit *logView_ = nullptr;
    QComboBox *langCombo_ = nullptr;
    QComboBox *uiLangCombo_ = nullptr;
    QCheckBox *externalEditorCheck_ = nullptr;
};

} // namespace isc::ui
