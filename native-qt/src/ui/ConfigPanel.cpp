#include "ui/ConfigPanel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace isc::ui {

ConfigPanel::ConfigPanel(const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Configuration"), parent)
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
            row->addWidget(makeStubButton(label, onLog, this, QStringLiteral("GUI & Info %1").arg(label)));
        }
        layout->addLayout(row);
    }

    const auto addFineAdjustRow = [this, layout, onLog](const QString &title, const QString &defaultValue) {
        layout->addWidget(new QLabel(title, this));
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初"), onLog, this, QStringLiteral("%1 初").arg(title)));
        row->addWidget(makeEntry(defaultValue, 58, this));
        row->addWidget(makeStubButton(QStringLiteral("≪"), onLog, this, QStringLiteral("%1 ≪").arg(title)));
        row->addWidget(makeStubButton(QStringLiteral("<"), onLog, this, QStringLiteral("%1 <").arg(title)));
        row->addWidget(makeStubButton(QStringLiteral(">"), onLog, this, QStringLiteral("%1 >").arg(title)));
        row->addWidget(makeStubButton(QStringLiteral("≫"), onLog, this, QStringLiteral("%1 ≫").arg(title)));
        layout->addLayout(row);
    };

    // Display Gamma
    addFineAdjustRow(QStringLiteral("Display Gamma"), QStringLiteral("1.00"));

    // Projection Mode
    layout->addWidget(new QLabel(QStringLiteral("Projection Mode"), this));
    {
        auto *combo = new QComboBox(this);
        combo->addItems({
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
        combo->setCurrentText(QStringLiteral("ProjectionStereographic"));
        layout->addWidget(combo);
    }

    // Disk Viewport
    layout->addWidget(new QLabel(QStringLiteral("Disk Viewport"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("初期値"), onLog, this, QStringLiteral("Disk Viewport 初期値")));
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("Disk Viewport Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("Disk Viewport ON")));
        layout->addLayout(row);
    }

    // View FOV / Viewport X / Y / Altitude / Azimuth
    addFineAdjustRow(QStringLiteral("View FOV"), QStringLiteral("60.0"));
    addFineAdjustRow(QStringLiteral("Viewport X"), QStringLiteral("0.00"));
    addFineAdjustRow(QStringLiteral("Viewport Y"), QStringLiteral("0.00"));
    addFineAdjustRow(QStringLiteral("View Altitude"), QStringLiteral("20.0"));
    addFineAdjustRow(QStringLiteral("View Azimuth"), QStringLiteral("180.0"));

    // 設定ファイル編集
    layout->addWidget(makeSectionHeader(QStringLiteral("設定ファイル編集"), this));
    {
        const QStringList files = {
            QStringLiteral("localConfig.ssc"),
            QStringLiteral("localInitView.ssc"),
            QStringLiteral("localInitLocation.ssc"),
            QStringLiteral("localInitSettings.ssc"),
            QStringLiteral("date-monitor_conf.txt"),
            QStringLiteral("フォルダを開く")
        };
        for (const QString &file : files) {
            layout->addWidget(makeStubButton(file, onLog, this));
        }
    }

    // ネイティブ接続・表示設定（フェーズ1で実結線）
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

    largeGuiCheck_ = new QCheckBox(QStringLiteral("Large GUI（フォント拡大）"), this);

    form->addRow(QStringLiteral("Stellarium Host"), hostEdit_);
    form->addRow(QStringLiteral("Stellarium Port"), portSpin_);
    form->addRow(QStringLiteral("Script Dir"), scriptDirEdit_);
    form->addRow(QStringLiteral("Info Server Port"), infoPortSpin_);
    form->addRow(QStringLiteral("IO Directory"), ioDirEdit_);
    form->addRow(QStringLiteral("起動モード"), modeCombo_);
    layout->addLayout(form);
    layout->addWidget(largeGuiCheck_);

    auto *saveButton = makeWiredButton(QStringLiteral("設定を保存・適用"), [this]() {
        emit settingsApplyRequested();
    }, this);
    saveButton->setProperty("role", QStringLiteral("reload"));
    layout->addWidget(saveButton);

    layout->addStretch(1);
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
    largeGuiCheck_->setChecked(data.largeGui);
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
    data.largeGui = largeGuiCheck_->isChecked();
}

} // namespace isc::ui
