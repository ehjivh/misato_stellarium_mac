#pragma once

#include "ui/PanelHelpers.h"

#include <QGroupBox>
#include <QString>
#include <QVector>
#include <functional>

class QCheckBox;
class QLineEdit;
class QWidget;

namespace isc {
class StellariumClient;
}

namespace isc::ui {

class ObjectsPanel : public QGroupBox {
    Q_OBJECT

public:
    ObjectsPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent = nullptr);

    void setDomeMode(bool domeMode);
    void setSelectedObjectName(const QString &name);
    void setSelectObjectCallback(const std::function<void(const QString &)> &cb);
    void setEditFileCallback(const std::function<void(const QString &)> &cb);

    // list_fov-circular.txt を探索・読込して視野円プリセットボタン群を再構築する
    void reloadFovPresets(const QString &ioDirectory, const QString &scriptDir);

private:
    double readEntryDouble(QLineEdit *edit, double fallback) const;
    void applyFovCircular(double size);
    void clearFovPresetsContainer();

    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    bool domeMode_ = false;
    std::function<void(const QString &)> selectObjectCb_;
    std::function<void(const QString &)> editFileCb_;

    QCheckBox *ngcCheck_ = nullptr;
    QCheckBox *icCheck_ = nullptr;
    QCheckBox *mCheck_ = nullptr;
    QLineEdit *hintsEdit_ = nullptr;
    QLineEdit *labelsEdit_ = nullptr;
    QLineEdit *selectedObjectEdit_ = nullptr;
    QLineEdit *fovCircularEdit_ = nullptr;
    QWidget *fovPresetsContainer_ = nullptr;
};

class ObjectsPagePanel : public QGroupBox {
    Q_OBJECT

public:
    ObjectsPagePanel(int pageNumber, const LogCallback &onLog, QWidget *parent = nullptr);

    void setSelectObjectCallback(const std::function<void(const QString &)> &cb);
    void setEditFileCallback(const std::function<void(const QString &)> &cb);

    // objects_*.txt を探索・読込して各セクションのボタン群を再構築する
    void reloadObjectFiles(const QString &ioDirectory, const QString &scriptDir);

private:
    struct SectionWidgets {
        QString fileName;
        QWidget *container = nullptr;
    };

    LogCallback onLog_;
    std::function<void(const QString &)> selectObjectCb_;
    std::function<void(const QString &)> editFileCb_;
    QVector<SectionWidgets> sections_;
};

} // namespace isc::ui
