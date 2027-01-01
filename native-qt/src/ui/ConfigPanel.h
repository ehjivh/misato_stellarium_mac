#pragma once

#include "core/AppSettings.h"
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

    void loadSettings(const AppSettingsData &data);
    void applyFormTo(AppSettingsData &data) const;

signals:
    void settingsApplyRequested();

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;
    void notifyViewChanged();

    StellariumClient *client_ = nullptr;
    std::function<void(double, double, double)> viewChangedCb_;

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
};

} // namespace isc::ui
