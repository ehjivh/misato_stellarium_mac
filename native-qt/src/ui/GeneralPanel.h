#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <QString>
#include <QStringList>
#include <functional>

class QComboBox;
class QLineEdit;
class QWidget;

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class GeneralPanel : public QGroupBox {
    Q_OBJECT

public:
    GeneralPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);

    // Dome モードと Navi/GUI モードで視点/方角切替欄を差し替える
    void setDomeMode(bool domeMode);

    // 言語状態（KANA 時は方角表示で setCardinalWithRuby.ssc を使用）
    void setAppLanguage(const QString &appLanguage);

    // 太陽系星個別ラベルを Off にするためのコールバック（太陽系OFF ボタンで使用）
    void setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb);

    // 20時ボタン等で更新したローカル日時文字列（ISO形式）を MainWindow へ通知する
    void setLastDateUpdatedCallback(const std::function<void(const QString &)> &cb);

    // VIEW 操作（FOV / Altitude / Azimuth）を ConfigPanel と同期するためのコールバック
    void setViewStateCallbacks(const std::function<void(double, double, double)> &onViewChanged,
                               const std::function<void(double *, double *, double *)> &getViewState);

    void setViewState(double fov, double alt, double az);

    // フェーズ4: Dome 方角切替・時計モードのコールバック
    void setDomeAzimuthCallback(const std::function<void(double targetAzimuth, int durationSec)> &cb);
    void setClockModeCallback(const std::function<void(const QString &modeText)> &cb);

    // 待機メニュー用の最小FPS読み書き
    double minFpsValue() const;
    void setMinFpsValue(double value);

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;
    int readAzChangeDuration() const;
    void updateAzChangeDuration(int delta);
    void sendObserverLocation(bool includeLandscape);

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    bool domeMode_ = false;
    QString appLanguage_ = QStringLiteral("ja_JP");

    double viewFov_ = 190.0;
    double viewAltitude_ = 90.0;
    double viewAzimuth_ = 180.0;

    std::function<void(bool, const QStringList &)> starLabelCb_;
    std::function<void(const QString &)> lastDateUpdatedCb_;
    std::function<void(double, double, double)> viewChangedCb_;
    std::function<void(double *, double *, double *)> getViewStateCb_;
    std::function<void(double, int)> domeAzimuthCb_;
    std::function<void(const QString &)> clockModeCb_;

    QWidget *naviViewGroup_ = nullptr;
    QWidget *domeViewGroup_ = nullptr;
    QLineEdit *azChangeDurationEdit_ = nullptr;

    QLineEdit *timeRateEdit_ = nullptr;
    QLineEdit *milkyWayEdit_ = nullptr;
    QLineEdit *absStarEdit_ = nullptr;
    QLineEdit *relStarEdit_ = nullptr;
    QLineEdit *meteorZhrEdit_ = nullptr;
    QLineEdit *landscapeTransEdit_ = nullptr;
    QComboBox *planetCombo_ = nullptr;
    QLineEdit *altitudeEdit_ = nullptr;
    QLineEdit *latitudeEdit_ = nullptr;
    QLineEdit *longitudeEdit_ = nullptr;
    QLineEdit *minFpsEdit_ = nullptr;
};

} // namespace isc::ui
