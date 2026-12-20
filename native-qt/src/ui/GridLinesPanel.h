#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class GridLinesPanel : public QGroupBox {
    Q_OBJECT

public:
    GridLinesPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);
};

} // namespace isc::ui
