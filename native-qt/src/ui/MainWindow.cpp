#include "ui/MainWindow.h"

#include "core/StellariumCommands.h"
#include "server/IscInfoServer.h"
#include "ui/ConfigPanel.h"
#include "ui/ConstellationPanel.h"
#include "ui/DatePanel.h"
#include "ui/GeneralPanel.h"
#include "ui/GridLinesPanel.h"
#include "ui/MediaPanel.h"
#include "ui/ObjectInfoPanel.h"
#include "ui/ObjectsPanels.h"
#include "ui/PanelHelpers.h"
#include "ui/Phase4Services.h"
#include "ui/SeasonalPanels.h"
#include "ui/SolarSystemPanel.h"
#include "ui/Theme.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>

namespace isc::ui {
namespace {

const QStringList &documentUrls()
{
    static const QStringList kUrls = {
        QStringLiteral("https://stellarium.org/doc/head/scripting.html"),
        QStringLiteral("http://www.nct9.ne.jp/m_hiroi/tcl_tk_doc/")
    };
    return kUrls;
}

constexpr const char *kPropOrigText = "iscOrigText";

} // namespace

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
    , lastSentAppLanguage_(initialSettings.appLanguage == QLatin1String("KANA")
                               ? QStringLiteral("ja_JP")
                               : initialSettings.appLanguage)
    , lastDateArg_(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd'T'HH:mm:ss")))
{
    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
    scheduler_ = new IscScheduler(client_, logCb, this);
    clockController_ = new ClockWindowController(client_, logCb, this);
    blackMaskWindow_ = new BlackMaskWindow(client_, logCb, this);

    buildUi();
    applyTheme();
    setMode(settings_.launchMode);
    configPanel_->loadSettings(settings_);
    reloadObjectListPanels();
    selectTab(SelectionTab::General);
    applyUiLanguage();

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
    appendLog(QStringLiteral("Interstellar Console Qt を起動しました。モード: %1")
                  .arg(launchModeDisplayName(settings_.launchMode)));
}

void MainWindow::performStartupActions(bool noFullscreen)
{
    noFullscreenFlag_ = noFullscreen;

    // 1. スケジューラ（設定/引数で有効かつ Host のみ）
    syncSchedulerState();

    // 2. Stellarium 起動（設定/引数でプロセス管理有効かつ Host のみ）
    if (settings_.manageStellariumProcess && isHostMode(settings_.launchMode)) {
        if (settings_.launchMode == LaunchMode::Dome) {
            const bool fullscreen = !noFullscreen;
            runLaunchStellarium(fullscreen, noFullscreen);
        } else if (settings_.launchMode == LaunchMode::Navi) {
            runLaunchStellarium(false, false);
        }
    }

    // 3. 黒マスク（指定がある場合のみ）
    if (!settings_.blackMaskSpec.trimmed().isEmpty()) {
        const phase4::BlackMaskSpec spec = phase4::parseBlackMaskSpec(settings_.blackMaskSpec);
        if (spec.valid) {
            blackMaskWindow_->showWithSpec(spec);
        } else {
            appendLog(QStringLiteral("[BlackMask] 起動時指定エラー: %1").arg(spec.errorMessage));
        }
    }

    // 4. Remote モード時は接続先選択ダイアログを表示
    if (settings_.launchMode == LaunchMode::Remote) {
        promptAndConnectRemoteHost();
    }
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(6, 4, 6, 4);
    rootLayout->setSpacing(4);

    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
    const auto starLabelCb = [this](bool show, const QStringList &keys) {
        updateStarLabels(show, keys);
    };
    const auto selectObjectCb = [this](const QString &target) {
        selectObjectAndRefresh(target);
    };
    const auto editFileCb = [this](const QString &fileName) {
        openEditFile(fileName, this);
    };

    // === 上部バー（GUI フレーム + Selection タブボタン列） ===
    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(6);

    auto *guiGroup = new QGroupBox(QStringLiteral("GUI"), central);
    auto *guiLayout = new QHBoxLayout(guiGroup);
    guiLayout->setContentsMargins(6, 10, 6, 4);
    guiLayout->setSpacing(4);

    exitButton_ = makeWiredButton(QStringLiteral("終"), [this]() {
        openStandbyExitMenu();
    }, guiGroup);
    exitButton_->setObjectName(QStringLiteral("exitButton"));
    guiLayout->addWidget(exitButton_);

    guiLayout->addWidget(makeWiredButton(QStringLiteral("日時"), [this]() {
        openDateDialog();
    }, guiGroup));
    guiLayout->addWidget(makeWiredButton(QStringLiteral("Media"), [this]() {
        openMediaDialog();
    }, guiGroup));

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
    generalPanel_->setAppLanguage(settings_.appLanguage);
    generalPanel_->setStarLabelCallback(starLabelCb);
    generalPanel_->setLastDateUpdatedCallback([this](const QString &iso) {
        lastDateArg_ = iso;
    });
    generalPanel_->setViewStateCallbacks(
        [this](double fov, double alt, double az) {
            syncViewState(fov, alt, az, false);
        },
        [this](double *fov, double *alt, double *az) {
            if (fov) *fov = viewFov_;
            if (alt) *alt = viewAltitude_;
            if (az) *az = viewAzimuth_;
        });
    generalPanel_->setDomeAzimuthCallback([this](double targetAz, int durationSec) {
        handleDomeAzimuth(targetAz, durationSec);
    });
    generalPanel_->setClockModeCallback([this](const QString &modeText) {
        handleClockMode(modeText);
    });

    constellationPanel_ = new ConstellationPanel(client_, logCb, panelsHost);
    constellationPanel_->setStarLabelCallback(starLabelCb);

    springConstelPanel_ = new SeasonConstellationPanel(Season::Spring, client_, logCb, panelsHost);
    springAsterismPanel_ = new SeasonAsterismStarPanel(Season::Spring, client_, logCb, panelsHost);
    springAsterismPanel_->setStarLabelCallback(starLabelCb);

    summerConstelPanel_ = new SeasonConstellationPanel(Season::Summer, client_, logCb, panelsHost);
    summerAsterismPanel_ = new SeasonAsterismStarPanel(Season::Summer, client_, logCb, panelsHost);
    summerAsterismPanel_->setStarLabelCallback(starLabelCb);

    autumnConstelPanel_ = new SeasonConstellationPanel(Season::Autumn, client_, logCb, panelsHost);
    autumnAsterismPanel_ = new SeasonAsterismStarPanel(Season::Autumn, client_, logCb, panelsHost);
    autumnAsterismPanel_->setStarLabelCallback(starLabelCb);

    winterConstelPanel_ = new SeasonConstellationPanel(Season::Winter, client_, logCb, panelsHost);
    winterAsterismPanel_ = new SeasonAsterismStarPanel(Season::Winter, client_, logCb, panelsHost);
    winterAsterismPanel_->setStarLabelCallback(starLabelCb);

    solarSystemPanel_ = new SolarSystemPanel(client_, logCb, panelsHost);
    solarSystemPanel_->setStarLabelCallback(starLabelCb);

    objectsPanel_ = new ObjectsPanel(client_, logCb, panelsHost);
    objectsPanel_->setSelectObjectCallback(selectObjectCb);
    objectsPanel_->setEditFileCallback(editFileCb);

    objectsPage1Panel_ = new ObjectsPagePanel(1, logCb, panelsHost);
    objectsPage1Panel_->setSelectObjectCallback(selectObjectCb);
    objectsPage1Panel_->setEditFileCallback(editFileCb);

    objectsPage2Panel_ = new ObjectsPagePanel(2, logCb, panelsHost);
    objectsPage2Panel_->setSelectObjectCallback(selectObjectCb);
    objectsPage2Panel_->setEditFileCallback(editFileCb);

    gridLinesPanel_ = new GridLinesPanel(client_, logCb, panelsHost);
    objectInfoPanel_ = new ObjectInfoPanel(client_, logCb, panelsHost);

    configPanel_ = new ConfigPanel(logCb, panelsHost);
    configPanel_->setStellariumClient(client_);
    configPanel_->setViewStateCallbacks([this](double fov, double alt, double az) {
        syncViewState(fov, alt, az, true);
    });
    configPanel_->setEditFileCallback(editFileCb);
    configPanel_->setOpenFolderCallback([this]() { openConfigFolder(); });
    configPanel_->setPrepareConfigCallback([this]() { runPrepareConfig(); });
    configPanel_->setLaunchStellariumCallback([this]() {
        const bool fullscreen = (settings_.launchMode == LaunchMode::Dome && !noFullscreenFlag_);
        runLaunchStellarium(fullscreen, settings_.launchMode == LaunchMode::Dome && noFullscreenFlag_);
    });
    configPanel_->setKillStellariumCallback([this]() { runKillStellarium(); });
    configPanel_->setWindowControlCallback([this](phase4::WindowAction action) {
        runWindowControl(action);
    });
    configPanel_->setToggleBlackMaskCallback([this]() { toggleBlackMask(); });
    configPanel_->setSyncHostModeCallback([this]() { syncHostDomeMode(); });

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

    inputRow->addWidget(makeWiredButton(QStringLiteral("Date"), [this]() {
        codeEdit_->setText(commands::buildSetDateCommand(lastDateArg_));
    }, codeGroup));

    inputRow->addWidget(makeWiredButton(QStringLiteral("Doc"), [this]() {
        const QStringList &urls = documentUrls();
        if (urls.isEmpty()) {
            return;
        }
        if (docUrlIndex_ >= urls.size()) {
            docUrlIndex_ = 0;
        }
        codeEdit_->setText(urls.at(docUrlIndex_));
        ++docUrlIndex_;
    }, codeGroup));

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
    connect(langCombo_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        const QString lang = langCombo_->currentText();
        settings_.appLanguage = lang;
        if (generalPanel_) {
            generalPanel_->setAppLanguage(lang);
        }
        if (persistSettings_) {
            AppSettingsStore::save(settings_);
        }
        QString effectiveLang;
        const QStringList cmds = commands::buildAppLanguageCommands(
            lang,
            settings_.launchMode == LaunchMode::Dome,
            lastSentAppLanguage_,
            &effectiveLang);
        lastSentAppLanguage_ = effectiveLang;
        if (client_) {
            client_->sendCommands(cmds);
        }
    });
    langRow->addWidget(langCombo_);
    optionsLayout->addLayout(langRow);

    auto *uiLangRow = new QHBoxLayout();
    uiLangRow->addWidget(new QLabel(QStringLiteral("UI言語"), optionsGroup));
    uiLangCombo_ = new QComboBox(optionsGroup);
    uiLangCombo_->addItem(QStringLiteral("ja"), QStringLiteral("ja"));
    uiLangCombo_->addItem(QStringLiteral("en"), QStringLiteral("en"));
    const int uiLangIdx = uiLangCombo_->findData(settings_.uiLanguage);
    if (uiLangIdx >= 0) {
        uiLangCombo_->setCurrentIndex(uiLangIdx);
    }
    connect(uiLangCombo_, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
        settings_.uiLanguage = uiLangCombo_->currentData().toString();
        if (configPanel_) {
            configPanel_->setUiLanguageSelection(settings_.uiLanguage);
        }
        if (persistSettings_) {
            AppSettingsStore::save(settings_);
        }
        applyUiLanguage();
        appendLog(QStringLiteral("UI 表示言語を %1 に切り替えました（辞書未登録ラベルは日本語のまま維持）。")
                      .arg(settings_.uiLanguage));
    });
    uiLangRow->addWidget(uiLangCombo_);
    optionsLayout->addLayout(uiLangRow);

    externalEditorCheck_ = new QCheckBox(QStringLiteral("外部Editor"), optionsGroup);
    externalEditorCheck_->setChecked(settings_.externalEditor);
    connect(externalEditorCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        settings_.externalEditor = checked;
        if (persistSettings_) {
            AppSettingsStore::save(settings_);
        }
        appendLog(QStringLiteral("外部Editor 設定を %1 にしました（ON=OSエディタ起動 / Off=内蔵エディタ）。")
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
    setWindowTitle(QStringLiteral("Interstellar Console Qt - %1").arg(launchModeDisplayName(mode)));

    const bool isDome = (mode == LaunchMode::Dome);
    if (exitButton_) {
        exitButton_->setVisible(isHostMode(mode));
    }
    if (generalPanel_) {
        generalPanel_->setDomeMode(isDome);
    }
    if (objectsPanel_) {
        objectsPanel_->setDomeMode(isDome);
    }
    if (datePanel_) {
        datePanel_->updateSettings(settings_);
    }
    if (mediaPanel_) {
        mediaPanel_->updateSettings(settings_);
    }
    updateStatusBar();
}

void MainWindow::applyTheme()
{
    setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));
    for (QPushButton *btn : tabButtons_) {
        theme::refreshWidgetStyle(btn);
    }
    if (datePanel_) {
        datePanel_->applyTheme();
    }
    if (mediaPanel_) {
        mediaPanel_->applyTheme();
    }
}

void MainWindow::applyUiLanguage()
{
    if (uiLangCombo_) {
        const QSignalBlocker blocker(uiLangCombo_);
        const int idx = uiLangCombo_->findData(settings_.uiLanguage);
        if (idx >= 0) {
            uiLangCombo_->setCurrentIndex(idx);
        }
    }
    if (configPanel_) {
        configPanel_->setUiLanguageSelection(settings_.uiLanguage);
    }
    translateWidgetTree(this);
    if (datePanel_) {
        translateWidgetTree(datePanel_);
    }
    if (mediaPanel_) {
        translateWidgetTree(mediaPanel_);
    }
}

void MainWindow::translateWidgetTree(QWidget *root)
{
    if (!root) {
        return;
    }
    const auto applyText = [this](QWidget *w, const QString &current, const std::function<void(const QString &)> &setter) {
        QVariant origVar = w->property(kPropOrigText);
        if (!origVar.isValid()) {
            if (!phase4::hasUiTranslation(current)) {
                return;
            }
            origVar = current;
            w->setProperty(kPropOrigText, origVar);
        }
        const QString translated = phase4::translateUiText(origVar.toString(), settings_.uiLanguage);
        if (translated != current) {
            setter(translated);
        }
    };

    const auto buttons = root->findChildren<QAbstractButton *>();
    for (QAbstractButton *btn : buttons) {
        applyText(btn, btn->text(), [btn](const QString &t) { btn->setText(t); });
    }
    const auto labels = root->findChildren<QLabel *>();
    for (QLabel *lbl : labels) {
        applyText(lbl, lbl->text(), [lbl](const QString &t) { lbl->setText(t); });
    }
    const auto groups = root->findChildren<QGroupBox *>();
    for (QGroupBox *grp : groups) {
        applyText(grp, grp->title(), [grp](const QString &t) { grp->setTitle(t); });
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
    if (commands::isHttpUrl(trimmed)) {
        appendLog(QStringLiteral("URL は送信できません（Doc URL 表示中）: %1").arg(trimmed));
        return;
    }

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
    applyUiLanguage();
    reloadObjectListPanels();
    starLabelIds_.clear();
    if (datePanel_) {
        datePanel_->updateSettings(settings_);
    }
    if (mediaPanel_) {
        mediaPanel_->updateSettings(settings_);
    }
    syncSchedulerState();

    if (persistSettings_) {
        settings_.windowSize = size();
        AppSettingsStore::save(settings_);
    }

    appendLog(QStringLiteral("設定を保存・適用しました（接続先: %1:%2 / Large GUI: %3 / UI言語: %4 / スケジューラ: %5）。")
                  .arg(settings_.stellariumHost)
                  .arg(settings_.stellariumPort)
                  .arg(settings_.largeGui ? QStringLiteral("ON") : QStringLiteral("Off"))
                  .arg(settings_.uiLanguage)
                  .arg(settings_.schedulerEnabled ? QStringLiteral("ON") : QStringLiteral("Off")));

    if (previousMode != settings_.launchMode) {
        if (isHostMode(settings_.launchMode) && client_) {
            if (settings_.launchMode == LaunchMode::Dome) {
                client_->runScript(QStringLiteral("setFlagDomeMode.ssc"));
            } else if (previousMode == LaunchMode::Dome) {
                client_->runScript(QStringLiteral("unsetFlagDomeMode.ssc"));
            }
        }
        if (settings_.launchMode == LaunchMode::Remote) {
            promptAndConnectRemoteHost();
        }
        appendLog(QStringLiteral("起動モードを変更しました。ISC Info Server の再起動が必要な場合はアプリを再起動してください。"));
    }
}

bool MainWindow::loadStarLabelIdsFromDisk()
{
    const QStringList searchDirs = commands::buildDataFileSearchPaths(settings_.ioDirectory, settings_.scriptDir);
    const QString path = commands::resolveDataFile(QStringLiteral("_tmp_starLabels.isc.txt"), searchDirs);
    if (path.isEmpty()) {
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QMap<QString, QString> parsed = commands::parseKeyValueCsv(QString::fromUtf8(file.readAll()));
    if (parsed.isEmpty()) {
        return false;
    }
    starLabelIds_ = parsed;
    return true;
}

void MainWindow::updateStarLabels(bool show, const QStringList &starKeys, bool allowCreateRetry)
{
    if (!client_ || starKeys.isEmpty()) {
        return;
    }

    if (starLabelIds_.isEmpty() && !loadStarLabelIdsFromDisk()) {
        if (allowCreateRetry && isHostMode(settings_.launchMode)) {
            appendLog(QStringLiteral("_tmp_starLabels.isc.txt が未生成のため createStarLabels.ssc を実行して再読込します。"));
            client_->sendCommands({
                QStringLiteral("LabelMgr.deleteAllLabels()"),
                QStringLiteral("createStarLabels.ssc")
            });
            QTimer::singleShot(600, this, [this, show, starKeys]() {
                updateStarLabels(show, starKeys, false);
            });
        } else {
            appendLog(QStringLiteral("_tmp_starLabels.isc.txt を読み込めませんでした（星個別ラベル操作をスキップ）。"));
        }
        return;
    }

    const QStringList cmds = commands::buildStarLabelCommands(
        starLabelIds_, starKeys, show, settings_.appLanguage);
    if (cmds.isEmpty()) {
        appendLog(QStringLiteral("対象ラベル ID が見つかりませんでした。"));
        return;
    }
    client_->sendDirectLines(cmds);
}

void MainWindow::selectObjectAndRefresh(const QString &target)
{
    const QString trimmed = target.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    if (objectsPanel_) {
        objectsPanel_->setSelectedObjectName(trimmed);
    }
    if (!client_) {
        return;
    }
    client_->sendDirectCode(commands::buildSelectObjectCommand(trimmed));
    QTimer::singleShot(500, this, [this]() {
        if (client_) {
            client_->fetchMainStatus();
        }
    });
}

void MainWindow::reloadObjectListPanels()
{
    if (objectsPanel_) {
        objectsPanel_->reloadFovPresets(settings_.ioDirectory, settings_.scriptDir);
    }
    if (objectsPage1Panel_) {
        objectsPage1Panel_->reloadObjectFiles(settings_.ioDirectory, settings_.scriptDir);
    }
    if (objectsPage2Panel_) {
        objectsPage2Panel_->reloadObjectFiles(settings_.ioDirectory, settings_.scriptDir);
    }
}

void MainWindow::syncViewState(double fov, double alt, double az, bool fromConfigPanel)
{
    viewFov_ = fov;
    viewAltitude_ = alt;
    viewAzimuth_ = az;
    if (fromConfigPanel) {
        if (generalPanel_) {
            generalPanel_->setViewState(fov, alt, az);
        }
    } else {
        if (configPanel_) {
            configPanel_->setViewState(fov, alt, az);
        }
    }
}

void MainWindow::openDateDialog()
{
    if (!datePanel_) {
        const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
        datePanel_ = new DatePanel(settings_, client_, logCb, this);
        datePanel_->setEditFileCallback([this](const QString &fileName) {
            openEditFile(fileName, datePanel_);
        });
        connect(datePanel_, &DatePanel::lastDateSent, this, [this](const QString &iso) {
            lastDateArg_ = iso;
        });
    }
    datePanel_->updateSettings(settings_);
    datePanel_->applyTheme();
    translateWidgetTree(datePanel_);
    datePanel_->show();
    datePanel_->raise();
    datePanel_->activateWindow();
}

void MainWindow::openMediaDialog()
{
    if (!mediaPanel_) {
        const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
        mediaPanel_ = new MediaPanel(settings_, client_, logCb, this);
        mediaPanel_->setEditFileCallback([this](const QString &fileName) {
            openEditFile(fileName, mediaPanel_);
        });
    }
    mediaPanel_->updateSettings(settings_);
    mediaPanel_->applyTheme();
    translateWidgetTree(mediaPanel_);
    mediaPanel_->openAndRefresh();
}

void MainWindow::openEditFile(const QString &fileName, QWidget *parentForDialog)
{
    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
    EditorService::openTextFile(fileName, settings_, logCb, parentForDialog ? parentForDialog : this);
}

void MainWindow::openConfigFolder()
{
    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
    EditorService::openDirectory(settings_.ioDirectory, logCb);
}

void MainWindow::runPrepareConfig()
{
    const StellariumPreparer::PrepareResult res = StellariumPreparer::prepare(settings_);
    for (const QString &line : res.logs) {
        appendLog(line);
    }
}

void MainWindow::runLaunchStellarium(bool fullscreen, bool maximizeAfterDelay)
{
    const ProcessControl::ActionResult res = ProcessControl::launchStellarium(settings_, fullscreen);
    appendLog(res.message);
    if (res.success && maximizeAfterDelay) {
        QTimer::singleShot(2000, this, [this]() {
            appendLog(QStringLiteral("Dome (--no-fullscreen) のため Stellarium ウィンドウ最大化を試行します。"));
            runWindowControl(phase4::WindowAction::Maximize);
        });
    }
}

void MainWindow::runKillStellarium()
{
    const ProcessControl::ActionResult res = ProcessControl::killStellarium();
    appendLog(res.message);
}

void MainWindow::runWindowControl(phase4::WindowAction action)
{
    const ProcessControl::ActionResult res = ProcessControl::controlStellariumWindow(action);
    appendLog(res.message);
}

void MainWindow::toggleBlackMask()
{
    if (!blackMaskWindow_) {
        return;
    }
    if (blackMaskWindow_->isVisible()) {
        blackMaskWindow_->hideMask(QStringLiteral("手動操作により黒マスクを非表示にしました。"));
        return;
    }
    const phase4::BlackMaskSpec spec = phase4::parseBlackMaskSpec(settings_.blackMaskSpec);
    if (!spec.valid) {
        appendLog(QStringLiteral("[BlackMask] 設定値エラー: %1").arg(spec.errorMessage));
        return;
    }
    blackMaskWindow_->showWithSpec(spec);
}

void MainWindow::handleDomeAzimuth(double targetAzimuth, int durationSec)
{
    const phase4::DomeAzimuthCommandResult res =
        phase4::buildDomeAzimuthCommand(viewAltitude_, targetAzimuth, durationSec);
    if (!res.valid) {
        appendLog(QStringLiteral("方角切替エラー: %1").arg(res.errorMessage));
        return;
    }
    syncViewState(viewFov_, viewAltitude_, res.normalizedAzimuth, false);
    if (client_) {
        client_->sendDirectCode(res.command);
    }
}

void MainWindow::handleClockMode(const QString &modeText)
{
    phase4::ClockMode mode = phase4::ClockMode::Off;
    if (!phase4::parseClockMode(modeText, &mode)) {
        appendLog(QStringLiteral("[Clock] 不明な時計モード指定: %1").arg(modeText));
        return;
    }
    if (clockController_) {
        clockController_->setMode(mode, settings_);
    }
}

void MainWindow::syncSchedulerState()
{
    if (!scheduler_) {
        return;
    }
    if (settings_.schedulerEnabled && isHostMode(settings_.launchMode)) {
        if (!scheduler_->isRunning()) {
            scheduler_->start(settings_.ioDirectory);
        }
    } else if (scheduler_->isRunning()) {
        scheduler_->stop();
    }
}

void MainWindow::restoreMinFpsAttempt(double backupMinFps)
{
    const QString formatted = QString::number(backupMinFps, 'f', 1);
    appendLog(QStringLiteral("MinFps を元の値 (%1) へ戻す試行を送信します。").arg(formatted));
    if (client_) {
        client_->sendDirectCode(QStringLiteral("core.setMinFps(%1)").arg(formatted));
    }
}

void MainWindow::restartSelfWithMode(LaunchMode nextMode)
{
    if (mediaPanel_) {
        mediaPanel_->removeAllSkyImagesOnExit();
    }
    QStringList args = {
        QStringLiteral("--mode"), launchModeToString(nextMode),
        QStringLiteral("--lang"), settings_.uiLanguage
    };
    if (settings_.schedulerEnabled) {
        args.append(QStringLiteral("--enable-scheduler"));
    }
    if (settings_.manageStellariumProcess) {
        args.append(QStringLiteral("--manage-stellarium"));
    }
    if (noFullscreenFlag_) {
        args.append(QStringLiteral("--no-fullscreen"));
    }
    if (!settings_.blackMaskSpec.trimmed().isEmpty()
        && phase4::parseBlackMaskSpec(settings_.blackMaskSpec).valid) {
        args.append(QStringLiteral("--black-mask"));
        args.append(settings_.blackMaskSpec.trimmed());
    }

    const QString exePath = QCoreApplication::applicationFilePath();
    if (!QProcess::startDetached(exePath, args)) {
        appendLog(QStringLiteral("自プロセス再起動に失敗しました: %1 %2").arg(exePath, args.join(QLatin1Char(' '))));
        return;
    }
    appendLog(QStringLiteral("自プロセスを再起動します: %1 %2").arg(exePath, args.join(QLatin1Char(' '))));
    allowDirectClose_ = true;
    close();
}

void MainWindow::openStandbyExitMenu()
{
    const double backupMinFps = generalPanel_ ? generalPanel_->minFpsValue() : 18.0;
    if (client_) {
        client_->sendDirectLines({
            QStringLiteral("core.setTimeRate(0.0)"),
            QStringLiteral("core.setMinFps(0.2)")
        });
    }
    if (datePanel_) {
        datePanel_->setStandbyMode(true);
    }
    appendLog(QStringLiteral("待機メニューを開きました（timerate=0, MinFps=0.2）。"));

    bool screenHidden = false;
    bool guiHidden = false;

    const auto trLabel = [this](const QString &ja) {
        return phase4::translateUiText(ja, settings_.uiLanguage);
    };

    while (true) {
        QMessageBox box(this);
        box.setWindowTitle(QStringLiteral("Standby mode: Exit?"));
        box.setText(settings_.uiLanguage == QLatin1String("en")
                        ? QStringLiteral("Stellarium & ISC are in standby mode. Select an action:")
                        : QStringLiteral("Stellarium & ISC は現在、省電力待機中です。\n以下より選択してください:"));
        box.setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));

        QPushButton *btnExitAll = box.addButton(trLabel(QStringLiteral("全終了")), QMessageBox::DestructiveRole);
        QPushButton *btnSwitch = box.addButton(trLabel(QStringLiteral("Navi/Dome切替")), QMessageBox::ActionRole);
        QPushButton *btnReboot = box.addButton(trLabel(QStringLiteral("GUI再起動")), QMessageBox::ActionRole);
        QPushButton *btnMinScreen = box.addButton(trLabel(QStringLiteral("Screen最小化")), QMessageBox::ActionRole);
        QPushButton *btnMinGui = box.addButton(trLabel(QStringLiteral("GUI最小化")), QMessageBox::ActionRole);
        QPushButton *btnCancel = box.addButton(trLabel(QStringLiteral("操作へ戻る")), QMessageBox::RejectRole);
        box.setDefaultButton(btnCancel);

        box.exec();
        QAbstractButton *clicked = box.clickedButton();

        if (clicked == btnExitAll) {
            restoreMinFpsAttempt(backupMinFps);
            if (settings_.manageStellariumProcess) {
                runKillStellarium();
            } else {
                appendLog(QStringLiteral("Stellarium プロセス管理が OFF のため自アプリのみ終了します。"));
            }
            allowDirectClose_ = true;
            close();
            return;
        }
        if (clicked == btnSwitch) {
            restoreMinFpsAttempt(backupMinFps);
            const LaunchMode nextMode = (settings_.launchMode == LaunchMode::Dome)
                ? LaunchMode::Navi
                : LaunchMode::Dome;
            restartSelfWithMode(nextMode);
            if (allowDirectClose_) {
                return;
            }
            continue;
        }
        if (clicked == btnReboot) {
            restoreMinFpsAttempt(backupMinFps);
            restartSelfWithMode(settings_.launchMode);
            if (allowDirectClose_) {
                return;
            }
            continue;
        }
        if (clicked == btnMinScreen) {
            runWindowControl(phase4::WindowAction::Minimize);
            if (clockController_) {
                clockController_->pauseForScreenHide();
            }
            screenHidden = true;
            continue;
        }
        if (clicked == btnMinGui) {
            showMinimized();
            if (datePanel_ && datePanel_->isVisible()) {
                datePanel_->showMinimized();
            }
            if (mediaPanel_ && mediaPanel_->isVisible()) {
                mediaPanel_->showMinimized();
            }
            guiHidden = true;
            continue;
        }

        // 操作へ戻る（またはウィンドウ×閉じ）
        if (screenHidden) {
            runWindowControl(phase4::WindowAction::Restore);
            if (clockController_) {
                clockController_->resumeAfterScreenHide(settings_);
            }
        }
        if (datePanel_) {
            datePanel_->setStandbyMode(false);
        }
        restoreMinFpsAttempt(backupMinFps);
        if (guiHidden) {
            if (mediaPanel_ && mediaPanel_->isMinimized()) {
                mediaPanel_->showNormal();
                mediaPanel_->raise();
            }
            if (datePanel_ && datePanel_->isMinimized()) {
                datePanel_->showNormal();
                datePanel_->raise();
            }
            showNormal();
            raise();
            activateWindow();
        }
        return;
    }
}

bool MainWindow::showUrgentExitMenu()
{
    const auto trLabel = [this](const QString &ja) {
        return phase4::translateUiText(ja, settings_.uiLanguage);
    };

    QMessageBox box(this);
    box.setWindowTitle(QStringLiteral("Urgent Exit"));
    box.setText(settings_.uiLanguage == QLatin1String("en")
                    ? QStringLiteral("Stellarium & ISC: Emergency Exit Menu. Select an action:")
                    : QStringLiteral("Stellarium & ISC: 非常用 終了メニュー\n以下より選択してください:"));
    box.setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));

    QPushButton *btnExitAll = box.addButton(trLabel(QStringLiteral("全終了")), QMessageBox::DestructiveRole);
    QPushButton *btnSwitch = box.addButton(trLabel(QStringLiteral("Navi/Dome切替")), QMessageBox::ActionRole);
    QPushButton *btnReboot = box.addButton(trLabel(QStringLiteral("GUI再起動")), QMessageBox::ActionRole);
    QPushButton *btnCancel = box.addButton(trLabel(QStringLiteral("キャンセル")), QMessageBox::RejectRole);
    box.setDefaultButton(btnCancel);

    box.exec();
    QAbstractButton *clicked = box.clickedButton();

    if (clicked == btnExitAll) {
        if (settings_.manageStellariumProcess) {
            runKillStellarium();
        } else {
            appendLog(QStringLiteral("Stellarium プロセス管理が OFF のため自アプリのみ終了します。"));
        }
        return true;
    }
    if (clicked == btnSwitch) {
        const LaunchMode nextMode = (settings_.launchMode == LaunchMode::Dome)
            ? LaunchMode::Navi
            : LaunchMode::Dome;
        restartSelfWithMode(nextMode);
        return allowDirectClose_;
    }
    if (clicked == btnReboot) {
        restartSelfWithMode(settings_.launchMode);
        return allowDirectClose_;
    }
    return false;
}

void MainWindow::promptAndConnectRemoteHost()
{
    const LogCallback logCb = [this](const QString &msg) { appendLog(msg); };
    RemoteHostDialog dialog(settings_, logCb, this);
    if (dialog.exec() != QDialog::Accepted) {
        appendLog(QStringLiteral("[Remote] 接続先選択がキャンセルされたため現在の設定で継続します (%1:%2 / Info:%3)。")
                      .arg(settings_.stellariumHost)
                      .arg(settings_.stellariumPort)
                      .arg(settings_.infoServerPort));
        return;
    }

    const RemoteHostDialog::SelectionResult sel = dialog.selection();
    settings_.stellariumHost = sel.hostname;
    settings_.stellariumPort = sel.port0;
    settings_.infoServerPort = sel.port1;
    settings_.largeGui = sel.largeGui;

    if (client_) {
        client_->setConnection(settings_.stellariumHost, settings_.stellariumPort, settings_.scriptDir);
    }
    if (configPanel_) {
        configPanel_->loadSettings(settings_);
    }
    applyTheme();
    updateStatusBar();
    if (persistSettings_) {
        AppSettingsStore::save(settings_);
    }
    appendLog(QStringLiteral("[Remote] 接続先を更新しました: http://%1:%2 (InfoServer:%3)")
                  .arg(settings_.stellariumHost)
                  .arg(settings_.stellariumPort)
                  .arg(settings_.infoServerPort));
    requestRemoteIdAndSync();
}

void MainWindow::requestRemoteIdAndSync()
{
    if (!client_) {
        return;
    }
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QStringLiteral("new_remote_id"),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                remoteId_ = 0;
                appendLog(QStringLiteral("[Remote] /new_remote_id 取得失敗のため ID なしで継続します: %1").arg(error));
                syncHostDomeMode();
                return;
            }
            const int parsedId = phase4::parseRemoteIdResponse(body);
            if (parsedId <= 0) {
                remoteId_ = 0;
                appendLog(QStringLiteral("[Remote] /new_remote_id が上限超過または無効応答 ('%1') のため ID なしで継続します。")
                              .arg(body.trimmed()));
                syncHostDomeMode();
                return;
            }
            remoteId_ = parsedId;
            appendLog(QStringLiteral("[Remote] Remote ID=%1 を取得しました（現在設定取得は getCurrentSettings_%1.ssc を使用）。")
                          .arg(remoteId_));
            syncHostDomeMode();
        });
}

void MainWindow::syncHostDomeMode()
{
    if (!client_) {
        return;
    }
    const int id = (settings_.launchMode == LaunchMode::Remote) ? remoteId_ : 0;
    const QString sscName = QStringLiteral("getCurrentSettings_%1.ssc").arg(id);
    const QString txtName = QStringLiteral("_tmp_currentSettings_%1.isc.txt").arg(id);

    appendLog(QStringLiteral("[Remote] ホスト追従を実行します (%1 -> %2)。").arg(sscName, txtName));
    client_->runScript(sscName);

    QTimer::singleShot(500, this, [this, txtName]() {
        if (!client_) {
            return;
        }
        client_->fetchInfoServerFile(
            settings_.infoServerPort,
            txtName,
            this,
            [this, txtName](bool ok, const QString &body, const QString &error) {
                if (!ok) {
                    appendLog(QStringLiteral("[Remote] %1 の取得に失敗しました: %2").arg(txtName, error));
                    return;
                }
                const QMap<QString, QString> kv = commands::parseKeyValueCsv(body);
                if (!kv.contains(QStringLiteral("FlagDomeMode"))) {
                    appendLog(QStringLiteral("[Remote] %1 に FlagDomeMode が含まれていません。").arg(txtName));
                    return;
                }
                const bool hostDome =
                    (kv.value(QStringLiteral("FlagDomeMode")).trimmed().compare(QLatin1String("true"), Qt::CaseInsensitive) == 0);
                if (generalPanel_) {
                    generalPanel_->setDomeMode(hostDome);
                }
                if (objectsPanel_) {
                    objectsPanel_->setDomeMode(hostDome);
                }
                appendLog(QStringLiteral("[Remote] ホスト FlagDomeMode=%1 に追従しました。")
                              .arg(hostDome ? QStringLiteral("true (Dome)") : QStringLiteral("false (Navi)")));
            });
    });
}

void MainWindow::cleanupBeforeExit()
{
    if (scheduler_) {
        scheduler_->stop();
    }
    if (clockController_) {
        clockController_->stop();
    }
    if (blackMaskWindow_) {
        blackMaskWindow_->hideMask();
    }
    if (datePanel_) {
        datePanel_->stopPollingAndClearFlags();
    }
    if (mediaPanel_) {
        mediaPanel_->removeAllSkyImagesOnExit();
    }
    if (persistSettings_) {
        settings_.windowSize = size();
        AppSettingsStore::save(settings_);
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (isHostMode(settings_.launchMode) && !allowDirectClose_) {
        if (!showUrgentExitMenu()) {
            event->ignore();
            return;
        }
        allowDirectClose_ = true;
    }

    cleanupBeforeExit();
    QMainWindow::closeEvent(event);
}

} // namespace isc::ui
