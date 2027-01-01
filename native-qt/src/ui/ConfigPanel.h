#pragma once

#include "core/AppSettings.h"
#include "core/Phase4Commands.h"
#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <functional>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class ConfigPanel : public QGroupBox {
    Q_OBJECT

public:
    explicit ConfigPanel(const LogCallback &onLog, QWidget *parent = nullptr);

    void setStellariumClient(StellariumClient *client);
    void setViewStateCallbacks(const std::function<void(double, double, double)> &onViewChanged);
    void setViewState(double fov, double alt, double az);

    // フェーズ4: ファイル編集・フォルダ・明示操作コールバック
    void setEditFileCallback(const std::function<void(const QString &fileName)> &cb);
    void setOpenFolderCallback(const std::function<void()> &cb);
    void setPrepareConfigCallback(const std::function<void()> &cb);
    void setLaunchStellariumCallback(const std::function<void()> &cb);
    void setKillStellariumCallback(const std::function<void()> &cb);
    void setWindowControlCallback(const std::function<void(phase4::WindowAction)> &cb);
    void setToggleBlackMaskCallback(const std::function<void()> &cb);
    void setSyncHostModeCallback(const std::function<void()> &cb);

    void setUiLanguageSelection(const QString &uiLang);

    void loadSettings(const AppSettingsData &data);
    void applyFormTo(AppSettingsData &data) const;

signals:
    void settingsApplyRequested();

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;
    void notifyViewChanged();

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    std::function<void(double, double, double)> viewChangedCb_;
    std::function<void(const QString &)> editFileCb_;
    std::function<void()> openFolderCb_;
    std::function<void()> prepareConfigCb_;
    std::function<void()> launchStellariumCb_;
    std::function<void()> killStellariumCb_;
    std::function<void(phase4::WindowAction)> windowControlCb_;
    std::function<void()> toggleBlackMaskCb_;
    std::function<void()> syncHostModeCb_;

    QLineEdit *gammaEdit_ = nullptr;
    QComboBox *projectionCombo_ = nullptr;
    QLineEdit *viewFovEdit_ = nullptr;
    QLineEdit *viewportXEdit_ = nullptr;
    QLineEdit *viewportYEdit_ = nullptr;
    QLineEdit *viewAltEdit_ = nullptr;
    QLineEdit *viewAzEdit_ = nullptr;

    QLineEdit *hostEdit_ = nullptr;
    QSpinBox *portSpin_ = nullptr;
    QLineEdit *scriptDirEdit_ = nullptr;
    QSpinBox *infoPortSpin_ = nullptr;
    QLineEdit *ioDirEdit_ = nullptr;
    QComboBox *modeCombo_ = nullptr;
    QCheckBox *largeGuiCheck_ = nullptr;

    // フェーズ4設定UI
    QComboBox *uiLangCombo_ = nullptr;
    QCheckBox *schedulerEnabledCheck_ = nullptr;
    QCheckBox *prepareOnStartupCheck_ = nullptr;
    QCheckBox *manageStellariumCheck_ = nullptr;
    QLineEdit *stellariumExeEdit_ = nullptr;
    QLineEdit *blackMaskSpecEdit_ = nullptr;
};

} // namespace isc::ui
