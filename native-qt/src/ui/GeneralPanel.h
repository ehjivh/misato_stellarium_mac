#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>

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

private:
    QWidget *naviViewGroup_ = nullptr;
    QWidget *domeViewGroup_ = nullptr;
};

} // namespace isc::ui
