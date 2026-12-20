#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <QStringList>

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
    SeasonConstellationPanel(Season season, const LogCallback &onLog, QWidget *parent = nullptr);
};

// 季節別アステリズム・恒星個別ラベルパネル
class SeasonAsterismStarPanel : public QGroupBox {
    Q_OBJECT

public:
    SeasonAsterismStarPanel(Season season, const LogCallback &onLog, QWidget *parent = nullptr);
};

} // namespace isc::ui
