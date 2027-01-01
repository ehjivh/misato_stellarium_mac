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

class ConstellationPanel : public QGroupBox {
    Q_OBJECT

public:
    ConstellationPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);

    void setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb);

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;

    StellariumClient *client_ = nullptr;
    QLineEdit *stellarLabelsEdit_ = nullptr;
    std::function<void(bool, const QStringList &)> starLabelCb_;
};

} // namespace isc::ui
