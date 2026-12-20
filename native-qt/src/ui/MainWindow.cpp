#include "ui/MainWindow.h"

#include "server/IscInfoServer.h"
#include "ui/ConfigPanel.h"
#include "ui/ConstellationPanel.h"
#include "ui/GeneralPanel.h"
#include "ui/GridLinesPanel.h"
#include "ui/ObjectInfoPanel.h"
#include "ui/ObjectsPanels.h"
#include "ui/PanelHelpers.h"
#include "ui/SeasonalPanels.h"
#include "ui/SolarSystemPanel.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QVBoxLayout>

namespace isc::ui {

MainWindow::MainWindow(const AppSettingsData &initialSettings,
                       StellariumClient *client,
                       IscInfoServer *infoServer,
                       bool persistSettings,
                       QWidget *parent)
    : QMainWindow(parent)
    , settings_(initialSettings)
    , client_(client)
    , infoServer_(infoServer)
    , persistSettings_(persistSettings)
{
    buildUi();
    applyTheme();
    setMode(settings_.launchMode);
    configPanel_->loadSettings(settings_);
    selectTab(SelectionTab::General);

    if (settings_.windowSize.isValid()) {
        resize(settings_.windowSize);
    } else {
        resize(1280, 860);
    }

    if (client_) {
        connect(client_, &StellariumClient::logMessage, this, &MainWindow::appendLog);
        connect(client_, &StellariumClient::statusReceived, this, &MainWindow::onStatusReceived);
    }
    if (infoServer_) {
        connect(infoServer_, &IscInfoServer::logMessage, this, &MainWindow::appendLog);
    }

    updateStatusBar();
    appendLog(QStringLiteral("Interstellar Console (Qt 版 フェーズ1) を起動しました。モード: %1")
                  .arg(launchModeDisplayName(settings_.launchMode)));
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(6, 4, 6, 4);
    rootLayout->setSpacing(4);

    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };

    // === 上部バー（GUI フレーム + Selection タブボタン列） ===
    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(6);

    auto *guiGroup = new QGroupBox(QStringLiteral("GUI"), central);
    auto *guiLayout = new QHBoxLayout(guiGroup);
    guiLayout->setContentsMargins(6, 10, 6, 4);
    guiLayout->setSpacing(4);

    exitButton_ = makeWiredButton(QStringLiteral("終"), [this]() {
        appendLog(QStringLiteral("未結線（フェーズ4）: 終（待機・終了メニュー）"));
    }, guiGroup);
    exitButton_->setObjectName(QStringLiteral("exitButton"));
    guiLayout->addWidget(exitButton_);

    guiLayout->addWidget(makeStubButton(QStringLiteral("日時"), logCb, guiGroup, QStringLiteral("日時GUI / フェーズ3")));
    guiLayout->addWidget(makeStubButton(QStringLiteral("Media"), logCb, guiGroup, QStringLiteral("Media GUI / フェーズ3")));

    auto *reloadButton = makeWiredButton(QStringLiteral("Reload"), [this]() {
        if (client_) {
            client_->fetchMainStatus();
        } else {
            appendLog(QStringLiteral("StellariumClient が初期化されていません。"));
        }
    }, guiGroup);
    reloadButton->setProperty("role", QStringLiteral("reload"));
    guiLayout->addWidget(reloadButton);

    topRow->addWidget(guiGroup);

    auto *selectionGroup = new QGroupBox(QStringLiteral("Selection"), central);
    auto *selectionLayout = new QHBoxLayout(selectionGroup);
    selectionLayout->setContentsMargins(6, 10, 6, 4);
    selectionLayout->setSpacing(3);

    const QStringList tabLabels = {
        QStringLiteral("一般"),
        QStringLiteral("星座 春"),
        QStringLiteral("星座 夏"),
        QStringLiteral("星座 秋"),
        QStringLiteral("星座 冬"),
        QStringLiteral("天体"),
        QStringLiteral("情報"),
        QStringLiteral("設定")
    };
    tabButtons_.reserve(tabLabels.size());
    for (int i = 0; i < tabLabels.size(); ++i) {
        auto *btn = new QPushButton(tabLabels.at(i), selectionGroup);
        btn->setProperty("tabSelected", false);
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            selectTab(static_cast<SelectionTab>(i));
        });
        selectionLayout->addWidget(btn);
        tabButtons_.append(btn);
    }

    topRow->addWidget(selectionGroup, 1);
    rootLayout->addLayout(topRow);

    // === 中央パネル領域（横並び labelframe 相当） ===
    auto *scrollArea = new QScrollArea(central);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *panelsHost = new QWidget(scrollArea);
    auto *panelsLayout = new QHBoxLayout(panelsHost);
    panelsLayout->setContentsMargins(0, 0, 0, 0);
    panelsLayout->setSpacing(6);

    generalPanel_ = new GeneralPanel(client_, logCb, panelsHost);
    constellationPanel_ = new ConstellationPanel(client_, logCb, panelsHost);
    springConstelPanel_ = new SeasonConstellationPanel(Season::Spring, logCb, panelsHost);
    springAsterismPanel_ = new SeasonAsterismStarPanel(Season::Spring, logCb, panelsHost);
    summerConstelPanel_ = new SeasonConstellationPanel(Season::Summer, logCb, panelsHost);
    summerAsterismPanel_ = new SeasonAsterismStarPanel(Season::Summer, logCb, panelsHost);
    autumnConstelPanel_ = new SeasonConstellationPanel(Season::Autumn, logCb, panelsHost);
    autumnAsterismPanel_ = new SeasonAsterismStarPanel(Season::Autumn, logCb, panelsHost);
    winterConstelPanel_ = new SeasonConstellationPanel(Season::Winter, logCb, panelsHost);
    winterAsterismPanel_ = new SeasonAsterismStarPanel(Season::Winter, logCb, panelsHost);
    solarSystemPanel_ = new SolarSystemPanel(logCb, panelsHost);
    objectsPanel_ = new ObjectsPanel(logCb, panelsHost);
    objectsPage1Panel_ = new ObjectsPagePanel(1, logCb, panelsHost);
    objectsPage2Panel_ = new ObjectsPagePanel(2, logCb, panelsHost);
    gridLinesPanel_ = new GridLinesPanel(client_, logCb, panelsHost);
    objectInfoPanel_ = new ObjectInfoPanel(client_, logCb, panelsHost);
    configPanel_ = new ConfigPanel(logCb, panelsHost);

    connect(configPanel_, &ConfigPanel::settingsApplyRequested,
            this, &MainWindow::onApplySettingsRequested);

    const QVector<QWidget *> allPanels = {
        generalPanel_,
        constellationPanel_,
        springConstelPanel_,
        springAsterismPanel_,
        summerConstelPanel_,
        summerAsterismPanel_,
        autumnConstelPanel_,
        autumnAsterismPanel_,
        winterConstelPanel_,
        winterAsterismPanel_,
        solarSystemPanel_,
        objectsPanel_,
        objectsPage1Panel_,
        objectsPage2Panel_,
        gridLinesPanel_,
        objectInfoPanel_,
        configPanel_
    };
    for (QWidget *panel : allPanels) {
        panel->setMinimumWidth(230);
        panelsLayout->addWidget(panel);
    }
    objectInfoPanel_->setMinimumWidth(460);
    panelsLayout->addStretch(1);

    scrollArea->setWidget(panelsHost);
    rootLayout->addWidget(scrollArea, 1);

    // === 下部バー（Log / Code 送信欄 + Options） ===
    auto *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(6);

    auto *codeGroup = new QGroupBox(QStringLiteral("Log / Send or Exec an SSC"), central);
    auto *codeGroupLayout = new QVBoxLayout(codeGroup);
    codeGroupLayout->setContentsMargins(6, 10, 6, 4);
    codeGroupLayout->setSpacing(4);

    auto *inputRow = new QHBoxLayout();
    inputRow->setSpacing(4);

    auto *clrButton = makeWiredButton(QStringLiteral("Clr"), [this]() {
        codeEdit_->clear();
    }, codeGroup);
    inputRow->addWidget(clrButton);
    inputRow->addWidget(makeStubButton(QStringLiteral("Date"), logCb, codeGroup, QStringLiteral("Date 挿入")));
    inputRow->addWidget(makeStubButton(QStringLiteral("Doc"), logCb, codeGroup, QStringLiteral("Doc 挿入")));

    codeEdit_ = new QLineEdit(codeGroup);
    codeEdit_->setPlaceholderText(QStringLiteral("例: setCardinal.ssc または ConstellationMgr.setFlagLines(true)"));
    connect(codeEdit_, &QLineEdit::returnPressed, this, &MainWindow::onExecuteCodeField);
    inputRow->addWidget(codeEdit_, 1);

    auto *execButton = makeWiredButton(QStringLiteral("EXEC"), [this]() {
        onExecuteCodeField();
    }, codeGroup);
    inputRow->addWidget(execButton);

    codeGroupLayout->addLayout(inputRow);

    logView_ = new QPlainTextEdit(codeGroup);
    logView_->setReadOnly(true);
    logView_->setMaximumBlockCount(1000);
    logView_->setMinimumHeight(90);
    logView_->setMaximumHeight(150);
    codeGroupLayout->addWidget(logView_);

    bottomRow->addWidget(codeGroup, 1);

    auto *optionsGroup = new QGroupBox(QStringLiteral("Options"), central);
    auto *optionsLayout = new QVBoxLayout(optionsGroup);
    optionsLayout->setContentsMargins(6, 10, 6, 4);
    optionsLayout->setSpacing(4);

    auto *langRow = new QHBoxLayout();
    langRow->addWidget(new QLabel(QStringLiteral("Lang"), optionsGroup));
    langCombo_ = new QComboBox(optionsGroup);
    langCombo_->addItems({
        QStringLiteral("ja_JP"),
        QStringLiteral("KANA"),
        QStringLiteral("en_US"),
        QStringLiteral("fr_FR"),
        QStringLiteral("es_ES"),
        QStringLiteral("it_IT"),
        QStringLiteral("pt_PT"),
        QStringLiteral("de_DE"),
        QStringLiteral("ru_RU"),
        QStringLiteral("zh_TW")
    });
    langCombo_->setCurrentText(settings_.appLanguage);
    connect(langCombo_, &QComboBox::currentTextChanged, this, [this](const QString &lang) {
        settings_.appLanguage = lang;
        if (persistSettings_) {
            AppSettingsStore::save(settings_);
        }
        appendLog(QStringLiteral("未結線（フェーズ2）: Lang 切替 (%1)").arg(lang));
    });
    langRow->addWidget(langCombo_);
    optionsLayout->addLayout(langRow);

    externalEditorCheck_ = new QCheckBox(QStringLiteral("外部Editor"), optionsGroup);
    externalEditorCheck_->setChecked(settings_.externalEditor);
    connect(externalEditorCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        settings_.externalEditor = checked;
        if (persistSettings_) {
            AppSettingsStore::save(settings_);
        }
        appendLog(QStringLiteral("外部Editor 設定を %1 にしました（起動連携はフェーズ4）。")
                      .arg(checked ? QStringLiteral("ON") : QStringLiteral("Off")));
    });
    optionsLayout->addWidget(externalEditorCheck_);
    optionsLayout->addStretch(1);

    bottomRow->addWidget(optionsGroup);
    rootLayout->addLayout(bottomRow);

    setCentralWidget(central);
    statusBar()->show();
}

void MainWindow::setPanelVisible(QWidget *panel, bool visible)
{
    if (panel) {
        panel->setVisible(visible);
    }
}

void MainWindow::selectTab(SelectionTab tab)
{
    currentTab_ = tab;
    const int targetIdx = static_cast<int>(tab);

    for (int i = 0; i < tabButtons_.size(); ++i) {
        QPushButton *btn = tabButtons_.at(i);
        btn->setProperty("tabSelected", i == targetIdx);
        theme::refreshWidgetStyle(btn);
    }

    // まず全パネルを隠してから、選択タブに応じたパネルだけを表示する
    setPanelVisible(generalPanel_, false);
    setPanelVisible(constellationPanel_, false);
    setPanelVisible(springConstelPanel_, false);
    setPanelVisible(springAsterismPanel_, false);
    setPanelVisible(summerConstelPanel_, false);
    setPanelVisible(summerAsterismPanel_, false);
    setPanelVisible(autumnConstelPanel_, false);
    setPanelVisible(autumnAsterismPanel_, false);
    setPanelVisible(winterConstelPanel_, false);
    setPanelVisible(winterAsterismPanel_, false);
    setPanelVisible(solarSystemPanel_, false);
    setPanelVisible(objectsPanel_, false);
    setPanelVisible(objectsPage1Panel_, false);
    setPanelVisible(objectsPage2Panel_, false);
    setPanelVisible(gridLinesPanel_, false);
    setPanelVisible(objectInfoPanel_, false);
    setPanelVisible(configPanel_, false);

    switch (tab) {
    case SelectionTab::General:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(constellationPanel_, true);
        setPanelVisible(solarSystemPanel_, true);
        setPanelVisible(gridLinesPanel_, true);
        break;
    case SelectionTab::Spring:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(constellationPanel_, true);
        setPanelVisible(springConstelPanel_, true);
        setPanelVisible(springAsterismPanel_, true);
        break;
    case SelectionTab::Summer:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(constellationPanel_, true);
        setPanelVisible(summerConstelPanel_, true);
        setPanelVisible(summerAsterismPanel_, true);
        break;
    case SelectionTab::Autumn:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(constellationPanel_, true);
        setPanelVisible(autumnConstelPanel_, true);
        setPanelVisible(autumnAsterismPanel_, true);
        break;
    case SelectionTab::Winter:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(constellationPanel_, true);
        setPanelVisible(winterConstelPanel_, true);
        setPanelVisible(winterAsterismPanel_, true);
        break;
    case SelectionTab::Objects:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(objectsPanel_, true);
        setPanelVisible(objectsPage1Panel_, true);
        setPanelVisible(objectsPage2Panel_, true);
        break;
    case SelectionTab::Info:
        setPanelVisible(objectsPanel_, true);
        setPanelVisible(objectInfoPanel_, true);
        break;
    case SelectionTab::Config:
        setPanelVisible(generalPanel_, true);
        setPanelVisible(solarSystemPanel_, true);
        setPanelVisible(gridLinesPanel_, true);
        setPanelVisible(configPanel_, true);
        break;
    }
}

void MainWindow::appendLog(const QString &message)
{
    if (!logView_) {
        return;
    }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    logView_->appendPlainText(QStringLiteral("[%1] %2").arg(stamp, message));
}

void MainWindow::setMode(LaunchMode mode)
{
    settings_.launchMode = mode;
    setWindowTitle(QStringLiteral("Interstellar Console (Qt) - %1").arg(launchModeDisplayName(mode)));

    if (exitButton_) {
        exitButton_->setVisible(isHostMode(mode));
    }
    if (generalPanel_) {
        generalPanel_->setDomeMode(mode == LaunchMode::Dome);
    }
    updateStatusBar();
}

void MainWindow::applyTheme()
{
    setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));
    for (QPushButton *btn : tabButtons_) {
        theme::refreshWidgetStyle(btn);
    }
}

void MainWindow::updateStatusBar()
{
    const QString connUrl = client_
        ? client_->baseUrl().toString()
        : stellarium::buildBaseUrl(settings_.stellariumHost, settings_.stellariumPort).toString();

    QString serverText;
    if (!isHostMode(settings_.launchMode)) {
        serverText = QStringLiteral("InfoServer: 無効 (remote)");
    } else if (infoServer_ && infoServer_->isListening()) {
        serverText = QStringLiteral("InfoServer: 稼動中 (:%1)").arg(infoServer_->serverPort());
    } else {
        serverText = QStringLiteral("InfoServer: 停止中");
    }

    QString bar = QStringLiteral("モード: %1 | 接続先: %2 | %3")
                      .arg(launchModeDisplayName(settings_.launchMode), connUrl, serverText);
    if (!lastStatusSummary_.isEmpty()) {
        bar += QStringLiteral(" | %1").arg(lastStatusSummary_);
    }
    statusBar()->showMessage(bar);
}

void MainWindow::onExecuteCodeField()
{
    const QString rawInput = codeEdit_->text();
    QString errorReason;
    if (!stellarium::validateDirectCodeLine(rawInput, &errorReason)) {
        appendLog(QStringLiteral("送信拒否: %1").arg(errorReason));
        return;
    }

    const QString trimmed = rawInput.trimmed();
    if (!client_) {
        appendLog(QStringLiteral("StellariumClient が初期化されていません。"));
        return;
    }

    if (stellarium::isScriptFileName(trimmed)) {
        client_->runScript(trimmed);
    } else {
        client_->sendDirectCode(trimmed);
    }
}

void MainWindow::onStatusReceived(const MainStatusSummary &summary)
{
    if (objectInfoPanel_) {
        objectInfoPanel_->setStatusSummary(summary);
    }

    QStringList parts;
    if (!summary.localTime.isEmpty()) {
        parts.append(summary.localTime);
    }
    if (!summary.selectedObjectTitle.isEmpty()) {
        parts.append(summary.selectedObjectTitle);
    }
    lastStatusSummary_ = parts.join(QStringLiteral(" / "));
    updateStatusBar();
}

void MainWindow::onApplySettingsRequested()
{
    const LaunchMode previousMode = settings_.launchMode;
    configPanel_->applyFormTo(settings_);

    if (client_) {
        client_->setConnection(settings_.stellariumHost, settings_.stellariumPort, settings_.scriptDir);
    }
    applyTheme();
    setMode(settings_.launchMode);

    if (persistSettings_) {
        settings_.windowSize = size();
        AppSettingsStore::save(settings_);
    }

    appendLog(QStringLiteral("設定を保存・適用しました（接続先: %1:%2 / Large GUI: %3）。")
                  .arg(settings_.stellariumHost)
                  .arg(settings_.stellariumPort)
                  .arg(settings_.largeGui ? QStringLiteral("ON") : QStringLiteral("Off")));

    if (previousMode != settings_.launchMode) {
        appendLog(QStringLiteral("起動モードを変更しました。ISC Info Server の再起動が必要な場合はアプリを再起動してください。"));
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (persistSettings_) {
        settings_.windowSize = size();
        AppSettingsStore::save(settings_);
    }
    QMainWindow::closeEvent(event);
}

} // namespace isc::ui
