#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <QStringList>
#include <functional>

namespace isc {
class StellariumClient;
}

namespace isc::ui {

enum class Season {
    Spring,
    Summer,
    Autumn,
    Winter
};

// 季節別星座パネル（春・夏・秋・冬）
class SeasonConstellationPanel : public QGroupBox {
    Q_OBJECT

public:
    SeasonConstellationPanel(Season season,
                             StellariumClient *client,
                             const LogCallback &onLog,
                             QWidget *parent = nullptr);
};

// 季節別アステリズム・恒星個別ラベルパネル
class SeasonAsterismStarPanel : public QGroupBox {
    Q_OBJECT

public:
    SeasonAsterismStarPanel(Season season,
                            StellariumClient *client,
                            const LogCallback &onLog,
                            QWidget *parent = nullptr);

    void setStarLabelCallback(const std::function<void(bool, const QStringList &)> &cb);

private:
    std::function<void(bool, const QStringList &)> starLabelCb_;
};

} // namespace isc::ui
