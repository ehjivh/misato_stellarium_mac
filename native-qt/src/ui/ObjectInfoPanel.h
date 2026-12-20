#pragma once

#include "network/StellariumClient.h"
#include "ui/PanelHelpers.h"

#include <QGroupBox>

class QPlainTextEdit;

namespace isc::ui {

class ObjectInfoPanel : public QGroupBox {
    Q_OBJECT

public:
    ObjectInfoPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);

    void setStatusSummary(const MainStatusSummary &summary);
    QString infoText() const;

private:
    QPlainTextEdit *infoEdit_ = nullptr;
};

} // namespace isc::ui
