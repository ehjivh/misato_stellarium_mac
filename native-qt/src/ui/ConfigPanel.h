#pragma once

#include "core/AppSettings.h"
#include "ui/PanelHelpers.h"

#include <QGroupBox>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;

namespace isc::ui {

class ConfigPanel : public QGroupBox {
    Q_OBJECT

public:
    explicit ConfigPanel(const LogCallback &onLog, QWidget *parent = nullptr);

    void loadSettings(const AppSettingsData &data);
    void applyFormTo(AppSettingsData &data) const;

signals:
    void settingsApplyRequested();

private:
    QLineEdit *hostEdit_ = nullptr;
    QSpinBox *portSpin_ = nullptr;
    QLineEdit *scriptDirEdit_ = nullptr;
    QSpinBox *infoPortSpin_ = nullptr;
    QLineEdit *ioDirEdit_ = nullptr;
    QComboBox *modeCombo_ = nullptr;
    QCheckBox *largeGuiCheck_ = nullptr;
};

} // namespace isc::ui
