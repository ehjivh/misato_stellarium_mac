#include "ui/ConfigPanel.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>

namespace isc::ui {
namespace {

constexpr double kInitGamma = 2.20;
constexpr double kInitViewFov = 190.0;
constexpr double kInitViewportX = 0.0;
constexpr double kInitViewportY = 0.0;
constexpr double kInitViewAlt = 90.0;
constexpr double kInitViewAz = 180.0;

QString formatZeroSafe(double value, int decimals)
{
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

} // namespace

ConfigPanel::ConfigPanel(const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Configuration"), parent)
    , onLog_(onLog)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // GUI & Info of Screen
    layout->addWidget(makeSectionHeader(QStringLiteral("GUI & Info of Screen"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        for (const QString &label : {QStringLiteral("Off"), QStringLiteral("GUI"), QStringLiteral("INFO1"),
                                     QStringLiteral("2"), QStringLiteral("3")}) {
            row->addWidget(makeWiredButton(label, [this, label]() {
                if (client_) client_->sendDirectLines(commands::buildGuiInfoCommands(label));
            }, this));
        }
        layout->addLayout(row);
    }

    const auto addAdjustRow = [this, layout](const QString &title,
                                             const QString &defaultText,
                                             const std::function<void()> &onReset,
                                             const std::function<void()> &onEnter,
                                             const std::function<void(double)> &onStep,
                                             double bigStep,
                                             double smallStep) -> QLineEdit * {
        layout->addWidget(new QLabel(title, this));
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初"), onReset, this));
        auto *edit = makeEntry(defaultText, 64, this);
        connect(edit, &QLineEdit::returnPressed, this, onEnter);
        row->addWidget(edit);
        row->addWidget(makeWiredButton(QStringLiteral("≪"), [onStep, bigStep]() { onStep(-bigStep); }, this));
        row->addWidget(makeWiredButton(QStringLiteral("<"), [onStep, smallStep]() { onStep(-smallStep); }, this));
        row->addWidget(makeWiredButton(QStringLiteral(">"), [onStep, smallStep]() { onStep(smallStep); }, this));
        row->addWidget(makeWiredButton(QStringLiteral("≫"), [onStep, bigStep]() { onStep(bigStep); }, this));
        layout->addLayout(row);
        return edit;
    };

    // Display Gamma
    {
        const auto applyGamma = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 2);
            gammaEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("core.setDisplayGamma(%1)").arg(formatted));
            }
        };
        gammaEdit_ = addAdjustRow(
            QStringLiteral("Display Gamma"),
            QStringLiteral("2.20"),
            [applyGamma]() { applyGamma(kInitGamma); },
            [this, applyGamma]() { applyGamma(readEntryDouble(gammaEdit_, kInitGamma)); },
            [this, applyGamma](double delta) { applyGamma(readEntryDouble(gammaEdit_, kInitGamma) + delta); },
            0.1,
            0.01);
    }

    // Projection Mode
    layout->addWidget(new QLabel(QStringLiteral("Projection Mode"), this));
    {
        projectionCombo_ = new QComboBox(this);
        projectionCombo_->addItems({
            QStringLiteral("ProjectionPerspective"),
            QStringLiteral("ProjectionEqualArea"),
            QStringLiteral("ProjectionStereographic"),
            QStringLiteral("ProjectionFisheye"),
            QStringLiteral("ProjectionHammer"),
            QStringLiteral("ProjectionMollweide"),
            QStringLiteral("ProjectionCylinder"),
            QStringLiteral("ProjectionMercator"),
            QStringLiteral("ProjectionOrthographic"),
            QStringLiteral("ProjectionSinusoidal"),
            QStringLiteral("ProjectionMiller")
        });
        projectionCombo_->setCurrentText(QStringLiteral("ProjectionStereographic"));
        connect(projectionCombo_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
            if (!client_) return;
            client_->sendDirectCode(
                QStringLiteral("core.setProjectionMode(\"%1\")").arg(projectionCombo_->currentText()));
        });
        layout->addWidget(projectionCombo_);
    }

    // Disk Viewport
    layout->addWidget(new QLabel(QStringLiteral("Disk Viewport"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("初期値"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("core.setDiskViewport(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("core.setDiskViewport(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("core.setDiskViewport(true)"));
        }, this));
        layout->addLayout(row);
    }

    // View FOV
    {
        const auto applyFov = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 5.0, 360.0);
            viewFovEdit_->setText(formatZeroSafe(clamped, 2));
            notifyViewChanged();
            if (client_) {
                client_->sendDirectCode(
                    QStringLiteral("StelMovementMgr.zoomTo(%1,0.0)").arg(formatZeroSafe(clamped, 2)));
            }
        };
        viewFovEdit_ = addAdjustRow(
            QStringLiteral("View FOV"),
            QStringLiteral("190.00"),
            [applyFov]() { applyFov(kInitViewFov); },
            [this, applyFov]() { applyFov(readEntryDouble(viewFovEdit_, kInitViewFov)); },
            [this, applyFov](double delta) { applyFov(readEntryDouble(viewFovEdit_, kInitViewFov) + delta); },
            5.0,
            0.5);
    }

    // Viewport X / Y
    {
        const auto sendViewport = [this]() {
            if (!client_) return;
            const QString xStr = formatZeroSafe(readEntryDouble(viewportXEdit_, kInitViewportX), 3);
            const QString yStr = formatZeroSafe(readEntryDouble(viewportYEdit_, kInitViewportY), 3);
            client_->sendDirectCode(QStringLiteral("StelMovementMgr.moveViewport(%1,%2,0.0)").arg(xStr, yStr));
        };
        const auto applyVpX = [this, sendViewport](double value) {
            viewportXEdit_->setText(formatZeroSafe(value, 3));
            sendViewport();
        };
        viewportXEdit_ = addAdjustRow(
            QStringLiteral("Viewport X"),
            QStringLiteral("0.000"),
            [applyVpX]() { applyVpX(kInitViewportX); },
            [this, applyVpX]() { applyVpX(readEntryDouble(viewportXEdit_, kInitViewportX)); },
            [this, applyVpX](double delta) { applyVpX(readEntryDouble(viewportXEdit_, kInitViewportX) + delta); },
            0.1,
            0.01);

        const auto applyVpY = [this, sendViewport](double value) {
            viewportYEdit_->setText(formatZeroSafe(value, 3));
            sendViewport();
        };
        viewportYEdit_ = addAdjustRow(
            QStringLiteral("Viewport Y"),
            QStringLiteral("0.000"),
            [applyVpY]() { applyVpY(kInitViewportY); },
            [this, applyVpY]() { applyVpY(readEntryDouble(viewportYEdit_, kInitViewportY)); },
            [this, applyVpY](double delta) { applyVpY(readEntryDouble(viewportYEdit_, kInitViewportY) + delta); },
            0.1,
            0.01);
    }

    // View Altitude / Azimuth
    {
        const auto sendAltAz = [this](double alt, double az) {
            const double clampedAlt = commands::adjustClamped(alt, 0.0, 0.0, 90.0);
            const double wrappedAz = commands::wrapAzimuth(az);
            viewAltEdit_->setText(formatZeroSafe(clampedAlt, 3));
            viewAzEdit_->setText(formatZeroSafe(wrappedAz, 2));
            notifyViewChanged();
            if (client_) {
                client_->sendDirectCode(commands::buildMoveToAltAziCommand(clampedAlt, wrappedAz, 0.0));
            }
        };

        viewAltEdit_ = addAdjustRow(
            QStringLiteral("View Altitude"),
            QStringLiteral("90.000"),
            [this, sendAltAz]() { sendAltAz(kInitViewAlt, readEntryDouble(viewAzEdit_, kInitViewAz)); },
            [this, sendAltAz]() {
                sendAltAz(readEntryDouble(viewAltEdit_, kInitViewAlt),
                          readEntryDouble(viewAzEdit_, kInitViewAz));
            },
            [this, sendAltAz](double delta) {
                sendAltAz(readEntryDouble(viewAltEdit_, kInitViewAlt) + delta,
                          readEntryDouble(viewAzEdit_, kInitViewAz));
            },
            5.0,
            0.5);

        viewAzEdit_ = addAdjustRow(
            QStringLiteral("View Azimuth"),
            QStringLiteral("180.00"),
            [this, sendAltAz]() { sendAltAz(readEntryDouble(viewAltEdit_, kInitViewAlt), kInitViewAz); },
            [this, sendAltAz]() {
                sendAltAz(readEntryDouble(viewAltEdit_, kInitViewAlt),
                          readEntryDouble(viewAzEdit_, kInitViewAz));
            },
            [this, sendAltAz](double delta) {
                sendAltAz(readEntryDouble(viewAltEdit_, kInitViewAlt),
                          readEntryDouble(viewAzEdit_, kInitViewAz) + delta);
            },
            10.0,
            1.0);
    }

    // 設定ファイル編集
    layout->addWidget(makeSectionHeader(QStringLiteral("設定ファイル編集"), this));
    {
        const QStringList files = {
            QStringLiteral("localConfig.ssc"),
            QStringLiteral("localInitView.ssc"),
            QStringLiteral("localInitLocation.ssc"),
            QStringLiteral("localInitSettings.ssc"),
            QStringLiteral("date-monitor_conf.txt")
        };
        for (const QString &file : files) {
            layout->addWidget(makeWiredButton(file, [this, file]() {
                if (editFileCb_) {
                    editFileCb_(file);
                } else if (onLog_) {
                    onLog_(QStringLiteral("編集コールバック未設定: %1").arg(file));
                }
            }, this));
        }
        layout->addWidget(makeWiredButton(QStringLiteral("フォルダを開く"), [this]() {
            if (openFolderCb_) {
                openFolderCb_();
            } else if (onLog_) {
                onLog_(QStringLiteral("フォルダを開くコールバック未設定"));
            }
        }, this));
    }

    // ネイティブ接続・表示設定
    layout->addWidget(makeSectionHeader(QStringLiteral("接続・表示設定 (Qt 版)"), this));
    auto *form = new QFormLayout();
    form->setHorizontalSpacing(6);
    form->setVerticalSpacing(4);

    hostEdit_ = new QLineEdit(this);
    portSpin_ = new QSpinBox(this);
    portSpin_->setRange(1, 65535);
    scriptDirEdit_ = new QLineEdit(this);
    infoPortSpin_ = new QSpinBox(this);
    infoPortSpin_->setRange(1, 65535);
    ioDirEdit_ = new QLineEdit(this);

    modeCombo_ = new QComboBox(this);
    modeCombo_->addItem(QStringLiteral("navi (Navigator)"), QStringLiteral("navi"));
    modeCombo_->addItem(QStringLiteral("dome (Dome)"), QStringLiteral("dome"));
    modeCombo_->addItem(QStringLiteral("gui (Rescue)"), QStringLiteral("gui"));
    modeCombo_->addItem(QStringLiteral("remote (Remote)"), QStringLiteral("remote"));

    uiLangCombo_ = new QComboBox(this);
    uiLangCombo_->addItem(QStringLiteral("日本語 (ja)"), QStringLiteral("ja"));
    uiLangCombo_->addItem(QStringLiteral("English (en)"), QStringLiteral("en"));

    largeGuiCheck_ = new QCheckBox(QStringLiteral("Large GUI（フォント拡大）"), this);

    // フェーズ4追加設定（安全側既定 OFF）
    schedulerEnabledCheck_ = new QCheckBox(QStringLiteral("常駐スケジューラを有効化"), this);
    prepareOnStartupCheck_ = new QCheckBox(QStringLiteral("起動時にconfig.iniを準備"), this);
    manageStellariumCheck_ = new QCheckBox(QStringLiteral("Stellariumプロセスを管理"), this);
    stellariumExeEdit_ = new QLineEdit(this);
    stellariumExeEdit_->setPlaceholderText(QStringLiteral("空=OS既定パス"));
    blackMaskSpecEdit_ = new QLineEdit(this);
    blackMaskSpecEdit_->setPlaceholderText(QStringLiteral("w,h,x,y"));

    form->addRow(QStringLiteral("Stellarium Host"), hostEdit_);
    form->addRow(QStringLiteral("Stellarium Port"), portSpin_);
    form->addRow(QStringLiteral("Script Dir"), scriptDirEdit_);
    form->addRow(QStringLiteral("Info Server Port"), infoPortSpin_);
    form->addRow(QStringLiteral("IO Directory"), ioDirEdit_);
    form->addRow(QStringLiteral("起動モード"), modeCombo_);
    form->addRow(QStringLiteral("UI言語"), uiLangCombo_);
    form->addRow(QStringLiteral("Stellarium実行ファイル"), stellariumExeEdit_);
    form->addRow(QStringLiteral("黒マスク (w,h,x,y)"), blackMaskSpecEdit_);
    layout->addLayout(form);
    layout->addWidget(largeGuiCheck_);
    layout->addWidget(schedulerEnabledCheck_);
    layout->addWidget(prepareOnStartupCheck_);
    layout->addWidget(manageStellariumCheck_);

    auto *saveButton = makeWiredButton(QStringLiteral("設定を保存・適用"), [this]() {
        emit settingsApplyRequested();
    }, this);
    saveButton->setProperty("role", QStringLiteral("reload"));
    layout->addWidget(saveButton);

    // フェーズ4明示操作（設定 OFF でも押下で実行可）
    layout->addWidget(makeSectionHeader(QStringLiteral("システム操作 (明示実行)"), this));
    layout->addWidget(makeWiredButton(QStringLiteral("config.ini準備を実行"), [this]() {
        if (prepareConfigCb_) prepareConfigCb_();
    }, this));
    {
        auto *procRow = new QHBoxLayout();
        procRow->setSpacing(2);
        procRow->addWidget(makeWiredButton(QStringLiteral("Stellarium起動"), [this]() {
            if (launchStellariumCb_) launchStellariumCb_();
        }, this));
        procRow->addWidget(makeWiredButton(QStringLiteral("Stellarium終了"), [this]() {
            if (killStellariumCb_) killStellariumCb_();
        }, this));
        layout->addLayout(procRow);
    }
    {
        auto *winRow = new QHBoxLayout();
        winRow->setSpacing(2);
        winRow->addWidget(makeWiredButton(QStringLiteral("ウィンドウ最大化"), [this]() {
            if (windowControlCb_) windowControlCb_(phase4::WindowAction::Maximize);
        }, this));
        winRow->addWidget(makeWiredButton(QStringLiteral("ウィンドウ最小化"), [this]() {
            if (windowControlCb_) windowControlCb_(phase4::WindowAction::Minimize);
        }, this));
        winRow->addWidget(makeWiredButton(QStringLiteral("ウィンドウ復帰"), [this]() {
            if (windowControlCb_) windowControlCb_(phase4::WindowAction::Restore);
        }, this));
        layout->addLayout(winRow);
    }
    {
        auto *miscRow = new QHBoxLayout();
        miscRow->setSpacing(2);
        miscRow->addWidget(makeWiredButton(QStringLiteral("黒マスク表示/非表示"), [this]() {
            if (toggleBlackMaskCb_) toggleBlackMaskCb_();
        }, this));
        miscRow->addWidget(makeWiredButton(QStringLiteral("ホスト追従"), [this]() {
            if (syncHostModeCb_) syncHostModeCb_();
        }, this));
        layout->addLayout(miscRow);
    }

    layout->addStretch(1);
}

void ConfigPanel::setStellariumClient(StellariumClient *client)
{
    client_ = client;
}

void ConfigPanel::setViewStateCallbacks(const std::function<void(double, double, double)> &onViewChanged)
{
    viewChangedCb_ = onViewChanged;
}

void ConfigPanel::setViewState(double fov, double alt, double az)
{
    if (viewFovEdit_) {
        viewFovEdit_->setText(formatZeroSafe(fov, 2));
    }
    if (viewAltEdit_) {
        viewAltEdit_->setText(formatZeroSafe(alt, 3));
    }
    if (viewAzEdit_) {
        viewAzEdit_->setText(formatZeroSafe(az, 2));
    }
}

void ConfigPanel::setEditFileCallback(const std::function<void(const QString &)> &cb)
{
    editFileCb_ = cb;
}

void ConfigPanel::setOpenFolderCallback(const std::function<void()> &cb)
{
    openFolderCb_ = cb;
}

void ConfigPanel::setPrepareConfigCallback(const std::function<void()> &cb)
{
    prepareConfigCb_ = cb;
}

void ConfigPanel::setLaunchStellariumCallback(const std::function<void()> &cb)
{
    launchStellariumCb_ = cb;
}

void ConfigPanel::setKillStellariumCallback(const std::function<void()> &cb)
{
    killStellariumCb_ = cb;
}

void ConfigPanel::setWindowControlCallback(const std::function<void(phase4::WindowAction)> &cb)
{
    windowControlCb_ = cb;
}

void ConfigPanel::setToggleBlackMaskCallback(const std::function<void()> &cb)
{
    toggleBlackMaskCb_ = cb;
}

void ConfigPanel::setSyncHostModeCallback(const std::function<void()> &cb)
{
    syncHostModeCb_ = cb;
}

void ConfigPanel::setUiLanguageSelection(const QString &uiLang)
{
    if (!uiLangCombo_) {
        return;
    }
    const QString normalized = (uiLang.trimmed().toLower() == QLatin1String("en"))
        ? QStringLiteral("en")
        : QStringLiteral("ja");
    const int idx = uiLangCombo_->findData(normalized);
    if (idx >= 0) {
        uiLangCombo_->setCurrentIndex(idx);
    }
}

void ConfigPanel::loadSettings(const AppSettingsData &data)
{
    hostEdit_->setText(data.stellariumHost);
    portSpin_->setValue(static_cast<int>(data.stellariumPort));
    scriptDirEdit_->setText(data.scriptDir);
    infoPortSpin_->setValue(static_cast<int>(data.infoServerPort));
    ioDirEdit_->setText(data.ioDirectory);

    const QString modeStr = launchModeToString(data.launchMode);
    const int idx = modeCombo_->findData(modeStr);
    if (idx >= 0) {
        modeCombo_->setCurrentIndex(idx);
    }
    setUiLanguageSelection(data.uiLanguage);
    largeGuiCheck_->setChecked(data.largeGui);
    schedulerEnabledCheck_->setChecked(data.schedulerEnabled);
    prepareOnStartupCheck_->setChecked(data.prepareOnStartup);
    manageStellariumCheck_->setChecked(data.manageStellariumProcess);
    stellariumExeEdit_->setText(data.stellariumExecutablePath);
    blackMaskSpecEdit_->setText(data.blackMaskSpec);
}

void ConfigPanel::applyFormTo(AppSettingsData &data) const
{
    const QString host = hostEdit_->text().trimmed();
    data.stellariumHost = host.isEmpty() ? QStringLiteral("localhost") : host;
    data.stellariumPort = static_cast<quint16>(portSpin_->value());
    const QString dir = scriptDirEdit_->text().trimmed();
    data.scriptDir = dir.isEmpty() ? QStringLiteral("interstellar-console") : dir;
    data.infoServerPort = static_cast<quint16>(infoPortSpin_->value());
    data.ioDirectory = ioDirEdit_->text().trimmed();

    LaunchMode mode = data.launchMode;
    if (launchModeFromString(modeCombo_->currentData().toString(), &mode)) {
        data.launchMode = mode;
    }
    data.uiLanguage = uiLangCombo_->currentData().toString();
    data.largeGui = largeGuiCheck_->isChecked();
    data.schedulerEnabled = schedulerEnabledCheck_->isChecked();
    data.prepareOnStartup = prepareOnStartupCheck_->isChecked();
    data.manageStellariumProcess = manageStellariumCheck_->isChecked();
    data.stellariumExecutablePath = stellariumExeEdit_->text().trimmed();
    data.blackMaskSpec = blackMaskSpecEdit_->text().trimmed();
}

double ConfigPanel::readEntryDouble(QLineEdit *edit, double fallback) const
{
    if (!edit) {
        return fallback;
    }
    bool ok = false;
    const double value = edit->text().trimmed().toDouble(&ok);
    return ok ? value : fallback;
}

void ConfigPanel::notifyViewChanged()
{
    if (viewChangedCb_) {
        viewChangedCb_(
            readEntryDouble(viewFovEdit_, kInitViewFov),
            readEntryDouble(viewAltEdit_, kInitViewAlt),
            readEntryDouble(viewAzEdit_, kInitViewAz));
    }
}

} // namespace isc::ui
