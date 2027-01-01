#pragma once

#include "core/AppSettings.h"
#include "core/Phase4Commands.h"
#include "network/StellariumClient.h"
#include "ui/PanelHelpers.h"

#include <QDialog>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QWidget>

class QCheckBox;
class QCloseEvent;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QMouseEvent;
class QPaintEvent;
class QPlainTextEdit;
class QTimer;

namespace isc::ui {

// isc-scheduler.tcl 相当の内蔵スケジューラ（0.25秒周期、既定 OFF）
class IscScheduler : public QObject {
    Q_OBJECT

public:
    static constexpr int kTickIntervalMs = 250;

    explicit IscScheduler(StellariumClient *client,
                          const LogCallback &onLog,
                          QObject *parent = nullptr);

    bool start(const QString &ioDirectory);
    void stop();
    bool isRunning() const { return running_; }
    int lightMoonRunCount() const { return lightMoonRunCount_; }
    int astroDawnRunCount() const { return astroDawnRunCount_; }

private:
    void onTick();
    void log(const QString &message) const;

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    QTimer *timer_ = nullptr;
    QString ioDirectory_;
    bool running_ = false;
    int tickPhase_ = 0;
    int lightMoonRunCount_ = 0;
    int astroDawnRunCount_ = 0;
};

// isc-prepare.tcl 相当の config.ini 準備処理
class StellariumPreparer {
public:
    struct PrepareResult {
        bool success = false;
        bool configChanged = false;
        QString stellariumVersion = QStringLiteral("unknown");
        QStringList logs;
    };

    static QString resolveStellariumIoDirectory(const AppSettingsData &settings,
                                                bool *outUsedFallback = nullptr);
    static PrepareResult prepare(const AppSettingsData &settings);
};

// Stellarium / 外部エディタの起動・終了・ウィンドウ制御
class ProcessControl {
public:
    struct ActionResult {
        bool success = false;
        QString message;
    };

    static ActionResult launchStellarium(const AppSettingsData &settings, bool fullscreen);
    static ActionResult killStellarium();
    static ActionResult controlStellariumWindow(phase4::WindowAction action);
    static ActionResult launchExternalEditor(const QString &filePath);
};

// isc-proc.tcl の内蔵テキストエディタ相当ダイアログ
class BuiltinTextEditorDialog : public QDialog {
    Q_OBJECT

public:
    BuiltinTextEditorDialog(const QString &filePath,
                            const QString &initialContent,
                            const LogCallback &onLog,
                            QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    bool saveFile();
    void updateTitleAndHeader();

    QString filePath_;
    LogCallback onLog_;
    QLabel *fileLabel_ = nullptr;
    QPlainTextEdit *editor_ = nullptr;
    bool modified_ = false;
};

// ファイル解決・内蔵/外部エディタ起動・フォルダを開くサービス
class EditorService {
public:
    static bool openTextFile(const QString &fileName,
                             const AppSettingsData &settings,
                             const LogCallback &onLog,
                             QWidget *parent = nullptr);

    static bool openDirectory(const QString &dirPath, const LogCallback &onLog);
};

// date-monitor.tcl 相当の 1 枚分の時計オーバーレイウィンドウ
class ClockOverlayWidget : public QWidget {
    Q_OBJECT

public:
    ClockOverlayWidget(const phase4::DateMonitorConfig &config,
                       int orientation,
                       int posX,
                       int posY,
                       bool drawGrid,
                       QWidget *parent = nullptr);

    void setDateTimeStrings(const QString &dateStr, const QString &timeStr);

signals:
    void closeRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    phase4::DateMonitorConfig config_;
    int orientation_ = 0;
    bool drawGrid_ = false;
    double horizontalCenter_ = 0.0;
    double verticalOffset_ = 0.0;
    QString dateString_ = QStringLiteral("+0000-00-00");
    QString timeString_ = QStringLiteral("12:00:00");
};

// ClockOverlayWidget（A/B）のライフサイクル・500ms 更新コントローラ
class ClockWindowController : public QObject {
    Q_OBJECT

public:
    static constexpr int kPollIntervalMs = 500;

    ClockWindowController(StellariumClient *client,
                          const LogCallback &onLog,
                          QObject *parent = nullptr);
    ~ClockWindowController() override;

    void setMode(phase4::ClockMode mode, const AppSettingsData &settings);
    void stop();
    void pauseForScreenHide();
    void resumeAfterScreenHide(const AppSettingsData &settings);
    phase4::ClockMode currentMode() const { return currentMode_; }

private:
    void clearOverlays();
    void createOverlaysForMode(phase4::ClockMode mode, const AppSettingsData &settings);
    void applyDateTimeToOverlays(const QString &dateStr, const QString &timeStr);
    void onPollTick();
    void onStatusPolled(const MainStatusSummary &summary);
    void onStatusPollFailed(const QString &errorMessage);
    void log(const QString &message) const;

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    QTimer *pollTimer_ = nullptr;
    phase4::ClockMode currentMode_ = phase4::ClockMode::Off;
    phase4::ClockMode pausedMode_ = phase4::ClockMode::Off;
    ClockOverlayWidget *overlayA_ = nullptr;
    ClockOverlayWidget *overlayB_ = nullptr;
    bool awaitingPoll_ = false;
    bool fallbackLogged_ = false;
};

// black-mask.tcl 相当の最前面黒マスクウィンドウ
class BlackMaskWindow : public QWidget {
    Q_OBJECT

public:
    static constexpr int kWatchIntervalMs = 5000;
    static constexpr int kMaxConsecutiveFailures = 3;

    BlackMaskWindow(StellariumClient *client,
                    const LogCallback &onLog,
                    QWidget *parent = nullptr);
    ~BlackMaskWindow() override;

    void showWithSpec(const phase4::BlackMaskSpec &spec);
    void hideMask(const QString &reason = QString());

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void onWatchTick();
    void onStatusPolled(const MainStatusSummary &summary);
    void onStatusPollFailed(const QString &errorMessage);
    void log(const QString &message) const;

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    QTimer *watchTimer_ = nullptr;
    bool awaitingWatchResult_ = false;
    int consecutiveFailures_ = 0;
};

// Remote モード接続先選択ダイアログ（list_host.txt + 直接入力 + Large GUI + 編集）
class RemoteHostDialog : public QDialog {
    Q_OBJECT

public:
    struct SelectionResult {
        bool accepted = false;
        QString hostname;
        quint16 port0 = 8090;
        quint16 port1 = 8091;
        bool largeGui = true;
    };

    RemoteHostDialog(const AppSettingsData &settings,
                     const LogCallback &onLog,
                     QWidget *parent = nullptr);

    SelectionResult selection() const { return result_; }

private:
    void reloadHostButtons();
    void acceptEntry(const phase4::RemoteHostEntry &entry);
    void acceptDirectInput();

    AppSettingsData settings_;
    LogCallback onLog_;
    SelectionResult result_;

    QWidget *hostListContainer_ = nullptr;
    QLineEdit *directHostEdit_ = nullptr;
    QCheckBox *largeGuiCheck_ = nullptr;
};

} // namespace isc::ui
