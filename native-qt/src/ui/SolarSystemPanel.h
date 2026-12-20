#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>

namespace isc::ui {

class SolarSystemPanel : public QGroupBox {
    Q_OBJECT

public:
    explicit SolarSystemPanel(const LogCallback &onLog, QWidget *parent = nullptr);
};

} // namespace isc::ui
