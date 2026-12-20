#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class ConstellationPanel : public QGroupBox {
    Q_OBJECT

public:
    ConstellationPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);
};

} // namespace isc::ui
