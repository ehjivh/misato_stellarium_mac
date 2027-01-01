#pragma once

#include "core/AppSettings.h"
#include "core/DateMediaCommands.h"
#include "network/StellariumClient.h"
#include "ui/PanelHelpers.h"

#include <QDialog>
#include <QVector>

class QCheckBox;
class QCloseEvent;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

namespace isc::ui {

// media-gui.tcl 同等の Sky Image 表示・解除ダイアログ
class MediaPanel : public QDialog {
    Q_OBJECT

public:
    MediaPanel(const AppSettingsData &settings,
               StellariumClient *client,
               const LogCallback &onLog,
               QWidget *parent = nullptr);

    void updateSettings(const AppSettingsData &settings);
    void applyTheme();
    void openAndRefresh();
    void removeAllSkyImagesOnExit();
    void setEditFileCallback(const std::function<void(const QString &)> &cb);

protected:
    void closeEvent(QCloseEvent *event) override;
    void reject() override;

private:
    void buildUi();
    void updateWindowTitle();
    void updateModeDependentUi();
    void setLogText(const QString &text, bool forwardToMainLog = true);

    void refreshList();
    void copyHostSkyImageListIfPresent();
    void rebuildChecklist(const QVector<datemedia::SkyImageEntry> &entries);
    void onImageToggled(int index, bool checked);
    void removeAllSkyImages(bool logWhenEmpty = false);
    void cleanupOnClose();
    void openMediaFolder();

    AppSettingsData settings_;
    StellariumClient *client_ = nullptr;
    LogCallback onLog_;
    std::function<void(const QString &)> editFileCb_;

    bool soloMode_ = false;
    bool cleanupDone_ = false;

    QVector<datemedia::SkyImageEntry> entries_;
    QVector<bool> checkedStates_;
    QVector<QCheckBox *> checkBoxes_;

    QCheckBox *soloCheck_ = nullptr;
    QPushButton *editButton_ = nullptr;
    QPushButton *openFolderButton_ = nullptr;
    QWidget *listHost_ = nullptr;
    QVBoxLayout *listLayout_ = nullptr;
    QLineEdit *logEdit_ = nullptr;
};

} // namespace isc::ui
