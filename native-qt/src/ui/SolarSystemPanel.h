#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <QStringList>
#include <functional>

class QLineEdit;

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class SolarSystemPanel : public QGroupBox {
    Q_OBJECT

public:
    SolarSystemPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);

    void setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb);

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;

    StellariumClient *client_ = nullptr;
    std::function<void(bool, const QStringList &)> starLabelCb_;

    QLineEdit *labelsAmountEdit_ = nullptr;
    QLineEdit *planetScaleEdit_ = nullptr;
    QLineEdit *moonScaleEdit_ = nullptr;
    QLineEdit *sunScaleEdit_ = nullptr;
};

} // namespace isc::ui
