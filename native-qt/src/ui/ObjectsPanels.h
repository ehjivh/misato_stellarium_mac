#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>

namespace isc::ui {

class ObjectsPanel : public QGroupBox {
    Q_OBJECT

public:
    explicit ObjectsPanel(const LogCallback &onLog, QWidget *parent = nullptr);
};

class ObjectsPagePanel : public QGroupBox {
    Q_OBJECT

public:
    ObjectsPagePanel(int pageNumber, const LogCallback &onLog, QWidget *parent = nullptr);
};

} // namespace isc::ui
