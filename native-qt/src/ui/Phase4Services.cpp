#include "ui/Phase4Services.h"

#include "core/DateMediaCommands.h"
#include "core/StellariumCommands.h"
#include "ui/Theme.h"

#include <QCloseEvent>
#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRectF>
#include <QShortcut>
#include <QStandardPaths>
#include <QTextDocument>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtGlobal>
#include <QCheckBox>
#include <cmath>

namespace isc::ui {
namespace {

constexpr const char *kFlagLightMoonFile = "flag_light_moon_pollution";
constexpr const char *kFlagAstroDawnFile = "flag_astronomical_dawn";
constexpr const char *kDateMonitorConfFile = "date-monitor_conf.txt";
constexpr const char *kHostListFile = "list_host.txt";
constexpr int kProcessTimeoutMs = 5000;

QString readUtf8TextFile(const QString &filePath, bool *ok)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (ok) *ok = false;
        return QString();
    }
    const QString text = QString::fromUtf8(file.readAll());
    file.close();
    if (ok) *ok = true;
    return text;
}

bool writeUtf8TextFile(const QString &filePath, const QString &content, QString *errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    const QByteArray bytes = content.toUtf8();
    const qint64 written = file.write(bytes);
    file.close();
    if (written != bytes.size()) {
        if (errorMessage) *errorMessage = QStringLiteral("ファイル書込が途中で中断されました。");
        return false;
    }
    return true;
}

QString formatProcessFailure(const QString &actionLabel, const QProcess &process)
{
    const QString stderrText = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    QString msg = QStringLiteral("%1 失敗 (終了コード: %2)").arg(actionLabel).arg(process.exitCode());
    if (!stderrText.isEmpty()) {
        msg += QStringLiteral(" / stderr: %1").arg(stderrText);
    }
    return msg;
}

void clearContainerLayout(QWidget *container)
{
    if (!container || !container->layout()) {
        return;
    }
    QLayout *layout = container->layout();
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
}

} // namespace

// =============================================================================
// IscScheduler
// =============================================================================

IscScheduler::IscScheduler(StellariumClient *client,
                           const LogCallback &onLog,
                           QObject *parent)
    : QObject(parent)
    , client_(client)
    , onLog_(onLog)
    , timer_(new QTimer(this))
{
    timer_->setInterval(kTickIntervalMs);
    connect(timer_, &QTimer::timeout, this, &IscScheduler::onTick);
}

bool IscScheduler::start(const QString &ioDirectory)
{
    if (running_) {
        log(QStringLiteral("スケジューラは既に稼働中のため二重開始をスキップしました。"));
        return false;
    }
    const QString trimmed = ioDirectory.trimmed();
    if (trimmed.isEmpty() || !QFileInfo(trimmed).isDir()) {
        log(QStringLiteral("スケジューラを開始できません（IO ディレクトリが存在しません）: %1").arg(trimmed));
        return false;
    }

    ioDirectory_ = trimmed;
    tickPhase_ = 0;
    running_ = true;
    // 安全側の差異: 開始時に既存のフラグファイルを削除しない
    timer_->start();
    log(QStringLiteral("内蔵スケジューラを開始しました（250ms 周期 / フラグ探索先: %1）。既存フラグは保持します。")
            .arg(ioDirectory_));
    return true;
}

void IscScheduler::stop()
{
    if (!running_) {
        return;
    }
    timer_->stop();
    running_ = false;
    log(QStringLiteral("内蔵スケジューラを停止しました（実行回数: light=%1, dawn=%2）。")
            .arg(lightMoonRunCount_)
            .arg(astroDawnRunCount_));
}

void IscScheduler::onTick()
{
    if (!running_ || !client_) {
        return;
    }
    const QDir dir(ioDirectory_);
    const bool hasLight = QFileInfo(dir.filePath(QString::fromLatin1(kFlagLightMoonFile))).isFile();
    const bool hasDawn = QFileInfo(dir.filePath(QString::fromLatin1(kFlagAstroDawnFile))).isFile();

    const QStringList scripts = phase4::evaluateSchedulerTick(tickPhase_, hasLight, hasDawn);
    tickPhase_ = (tickPhase_ == 0) ? 1 : 0;

    for (const QString &script : scripts) {
        if (script == QLatin1String("updateLightMoonPollution.ssc")) {
            ++lightMoonRunCount_;
        } else if (script == QLatin1String("setSolarSystem.ssc")) {
            ++astroDawnRunCount_;
        }
        client_->runScript(script);
    }
}

void IscScheduler::log(const QString &message) const
{
    if (onLog_) {
        onLog_(QStringLiteral("[Scheduler] %1").arg(message));
    }
}

// =============================================================================
// StellariumPreparer
// =============================================================================

QString StellariumPreparer::resolveStellariumIoDirectory(const AppSettingsData &settings,
                                                         bool *outUsedFallback)
{
    if (outUsedFallback) {
        *outUsedFallback = false;
    }
    const phase4::TargetPlatform platform = phase4::currentPlatform();
    if (platform == phase4::TargetPlatform::Windows) {
        QString profile = qEnvironmentVariable("USERPROFILE").trimmed();
        if (profile.isEmpty()) {
            profile = QDir::homePath();
        }
        return QDir::cleanPath(QDir(profile).filePath(QStringLiteral("AppData/Roaming/Stellarium")));
    }
    if (platform == phase4::TargetPlatform::MacOS) {
        return QDir::cleanPath(QDir::home().filePath(QStringLiteral("Library/Application Support/Stellarium")));
    }
    if (outUsedFallback) {
        *outUsedFallback = true;
    }
    return QDir::cleanPath(settings.ioDirectory);
}

StellariumPreparer::PrepareResult StellariumPreparer::prepare(const AppSettingsData &settings)
{
    PrepareResult result;
    bool usedFallback = false;
    const QString targetDir = resolveStellariumIoDirectory(settings, &usedFallback);
    if (usedFallback) {
        result.logs.append(QStringLiteral("[Preparer] この OS では Stellarium 既定 IO ディレクトリが未定義のため settings.ioDirectory へフォールバックします: %1")
                               .arg(targetDir));
    }
    if (targetDir.isEmpty()) {
        result.logs.append(QStringLiteral("[Preparer] エラー: 対象 IO ディレクトリが空です。"));
        return result;
    }

    QDir dir(targetDir);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        result.logs.append(QStringLiteral("[Preparer] エラー: ディレクトリを作成できません: %1").arg(targetDir));
        return result;
    }

    const QString initPath = dir.filePath(QStringLiteral("initialSettings.isc.txt"));
    phase4::InitialSettingsValues initValues;
    if (QFileInfo::exists(initPath)) {
        bool ok = false;
        const QString initText = readUtf8TextFile(initPath, &ok);
        if (ok) {
            initValues = phase4::parseInitialSettingsText(initText);
            result.logs.append(QStringLiteral("[Preparer] initialSettings.isc.txt を読み込みました: AppLanguage=%1, FlagSaveAppLanguage=%2, SkyCulture=%3")
                                   .arg(initValues.appLanguage)
                                   .arg(initValues.flagSaveAppLanguage ? QStringLiteral("true") : QStringLiteral("false"))
                                   .arg(initValues.skyCulture));
        } else {
            result.logs.append(QStringLiteral("[Preparer] 警告: initialSettings.isc.txt の読込に失敗したため既定値を使用します: %1").arg(initPath));
        }
    } else {
        result.logs.append(QStringLiteral("[Preparer] initialSettings.isc.txt が無いため既定値を使用します。"));
    }

    const QString configPath = dir.filePath(QStringLiteral("config.ini"));
    const QString backupPath = dir.filePath(QStringLiteral("config.ini.isc-backup"));
    QString existingConfig;
    const bool configExists = QFileInfo::exists(configPath);
    if (configExists) {
        bool ok = false;
        existingConfig = readUtf8TextFile(configPath, &ok);
        if (!ok) {
            result.logs.append(QStringLiteral("[Preparer] エラー: config.ini の読込に失敗したため中止します: %1").arg(configPath));
            return result;
        }
    }

    const phase4::ConfigIniPrepareResult converted = phase4::prepareConfigIni(existingConfig, initValues);
    result.stellariumVersion = converted.stellariumVersion;
    result.configChanged = converted.changed;

    if (converted.changed) {
        if (configExists && !QFileInfo::exists(backupPath)) {
            if (!QFile::copy(configPath, backupPath)) {
                result.logs.append(QStringLiteral("[Preparer] エラー: バックアップ作成に失敗したため中止します: %1").arg(backupPath));
                return result;
            }
            result.logs.append(QStringLiteral("[Preparer] バックアップを作成しました: %1").arg(backupPath));
        } else if (configExists) {
            result.logs.append(QStringLiteral("[Preparer] 既存バックアップを保持します（上書きしません）: %1").arg(backupPath));
        }

        QString writeErr;
        if (!writeUtf8TextFile(configPath, converted.outputText, &writeErr)) {
            result.logs.append(QStringLiteral("[Preparer] エラー: config.ini 書込失敗 (%1): %2").arg(configPath, writeErr));
            return result;
        }
        result.logs.append(QStringLiteral("[Preparer] config.ini へ不足 %1 件を追記しました: %2")
                               .arg(converted.appendedItems.size())
                               .arg(configPath));
        for (const QString &item : converted.appendedItems) {
            result.logs.append(QStringLiteral("  + %1").arg(item));
        }
    } else {
        result.logs.append(QStringLiteral("[Preparer] config.ini は変更不要でした: %1").arg(configPath));
    }

    const QString versionPath = dir.filePath(QStringLiteral("stellarium_version.isc.txt"));
    QString verWriteErr;
    if (!writeUtf8TextFile(versionPath, converted.stellariumVersion + QLatin1Char('\n'), &verWriteErr)) {
        result.logs.append(QStringLiteral("[Preparer] エラー: stellarium_version.isc.txt 書込失敗 (%1): %2")
                               .arg(versionPath, verWriteErr));
        return result;
    }
    result.logs.append(QStringLiteral("[Preparer] stellarium_version.isc.txt を更新しました: %1").arg(converted.stellariumVersion));
    result.success = true;
    return result;
}

// =============================================================================
// ProcessControl
// =============================================================================

ProcessControl::ActionResult ProcessControl::launchStellarium(const AppSettingsData &settings, bool fullscreen)
{
    const phase4::CommandSpec spec = phase4::buildLaunchStellariumCommand(
        phase4::currentPlatform(), settings.stellariumExecutablePath, fullscreen);
    if (!spec.valid()) {
        return {false, spec.errorMessage};
    }

    const bool hasPathSep = spec.program.contains(QLatin1Char('/')) || spec.program.contains(QLatin1Char('\\'));
    const bool exists = hasPathSep
        ? QFileInfo(spec.program).isFile()
        : !QStandardPaths::findExecutable(spec.program).isEmpty();
    if (!exists) {
        return {false, QStringLiteral("Stellarium 実行ファイルが見つかりません: %1").arg(spec.program)};
    }

    qint64 pid = 0;
    if (!QProcess::startDetached(spec.program, spec.arguments, QString(), &pid)) {
        return {false, QStringLiteral("Stellarium 起動に失敗しました: %1 %2")
                           .arg(spec.program, spec.arguments.join(QLatin1Char(' ')))};
    }
    return {true, QStringLiteral("Stellarium を起動しました (PID=%1): %2 %3")
                      .arg(pid)
                      .arg(spec.program, spec.arguments.join(QLatin1Char(' ')))};
}

ProcessControl::ActionResult ProcessControl::killStellarium()
{
    const phase4::CommandSpec spec = phase4::buildKillStellariumCommand(phase4::currentPlatform());
    if (!spec.valid()) {
        return {false, spec.errorMessage};
    }

    QProcess process;
    process.start(spec.program, spec.arguments);
    if (!process.waitForStarted(kProcessTimeoutMs)) {
        return {false, QStringLiteral("Stellarium 終了コマンドの起動に失敗しました: %1 (%2)")
                           .arg(spec.program, process.errorString())};
    }
    if (!process.waitForFinished(kProcessTimeoutMs)) {
        process.kill();
        return {false, QStringLiteral("Stellarium 終了コマンドがタイムアウトしました: %1").arg(spec.program)};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return {false, formatProcessFailure(QStringLiteral("Stellarium 終了"), process)};
    }
    return {true, QStringLiteral("Stellarium 終了コマンドを実行しました (終了コード: 0)。")};
}

ProcessControl::ActionResult ProcessControl::controlStellariumWindow(phase4::WindowAction action)
{
    const phase4::TargetPlatform platform = phase4::currentPlatform();
    const phase4::CommandSpec spec = phase4::buildWindowControlCommand(platform, action);
    if (!spec.valid()) {
        return {false, spec.errorMessage};
    }

    QString actionName = QStringLiteral("復帰");
    if (action == phase4::WindowAction::Maximize) {
        actionName = QStringLiteral("最大化");
    } else if (action == phase4::WindowAction::Minimize) {
        actionName = QStringLiteral("最小化");
    }

    QProcess process;
    process.start(spec.program, spec.arguments);
    if (!process.waitForStarted(kProcessTimeoutMs)) {
        QString msg = QStringLiteral("ウィンドウ%1コマンド起動失敗: %2 (%3)")
                          .arg(actionName, spec.program, process.errorString());
        return {false, msg};
    }
    if (!process.waitForFinished(kProcessTimeoutMs)) {
        process.kill();
        return {false, QStringLiteral("ウィンドウ%1コマンドがタイムアウトしました。").arg(actionName)};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        QString msg = formatProcessFailure(QStringLiteral("ウィンドウ%1").arg(actionName), process);
        if (platform == phase4::TargetPlatform::MacOS) {
            msg += QStringLiteral("（macOS ではシステム設定のアクセシビリティ権限が必要です）");
        }
        return {false, msg};
    }
    return {true, QStringLiteral("Stellarium ウィンドウ%1を実行しました (終了コード: 0)。").arg(actionName)};
}

ProcessControl::ActionResult ProcessControl::launchExternalEditor(const QString &filePath)
{
    const phase4::CommandSpec spec = phase4::buildExternalEditorCommand(phase4::currentPlatform(), filePath);
    if (!spec.valid()) {
        return {false, spec.errorMessage};
    }
    if (!QProcess::startDetached(spec.program, spec.arguments)) {
        return {false, QStringLiteral("外部エディタの起動に失敗しました: %1 %2")
                           .arg(spec.program, spec.arguments.join(QLatin1Char(' ')))};
    }
    return {true, QStringLiteral("外部エディタを起動しました: %1 %2")
                      .arg(spec.program, spec.arguments.join(QLatin1Char(' ')))};
}

// =============================================================================
// BuiltinTextEditorDialog
// =============================================================================

BuiltinTextEditorDialog::BuiltinTextEditorDialog(const QString &filePath,
                                                 const QString &initialContent,
                                                 const LogCallback &onLog,
                                                 QWidget *parent)
    : QDialog(parent)
    , filePath_(filePath)
    , onLog_(onLog)
{
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose, true);
    resize(720, 520);
    setStyleSheet(theme::buildDarkStyleSheet(false));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(4);

    auto *header = new QHBoxLayout();
    header->setSpacing(4);
    header->addWidget(makeWiredButton(QStringLiteral("保存"), [this]() {
        saveFile();
    }, this));
    header->addWidget(makeWiredButton(QStringLiteral("閉じる"), [this]() {
        close();
    }, this));
    fileLabel_ = new QLabel(this);
    header->addWidget(fileLabel_, 1);
    root->addLayout(header);

    editor_ = new QPlainTextEdit(this);
    editor_->setPlainText(initialContent);
    editor_->document()->setModified(false);
    connect(editor_->document(), &QTextDocument::modificationChanged, this, [this](bool changed) {
        modified_ = changed;
        updateTitleAndHeader();
    });
    root->addWidget(editor_, 1);

    auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
    connect(saveShortcut, &QShortcut::activated, this, [this]() {
        saveFile();
    });

    updateTitleAndHeader();
}

void BuiltinTextEditorDialog::updateTitleAndHeader()
{
    const QString baseName = QFileInfo(filePath_).fileName();
    const QString prefix = modified_ ? QStringLiteral("(変更) ") : QString();
    if (fileLabel_) {
        fileLabel_->setText(prefix + filePath_);
    }
    setWindowTitle(QStringLiteral("Interstellar Console Qt :: %1%2").arg(prefix, baseName));
}

bool BuiltinTextEditorDialog::saveFile()
{
    QString err;
    if (!writeUtf8TextFile(filePath_, editor_->toPlainText(), &err)) {
        const QString msg = QStringLiteral("ファイル保存に失敗しました: %1 (%2)").arg(filePath_, err);
        if (onLog_) {
            onLog_(msg);
        }
        QMessageBox::warning(this, QStringLiteral("保存エラー"), msg);
        return false;
    }
    editor_->document()->setModified(false);
    modified_ = false;
    updateTitleAndHeader();
    if (onLog_) {
        onLog_(QStringLiteral("ファイルを保存しました: %1").arg(filePath_));
    }
    return true;
}

void BuiltinTextEditorDialog::closeEvent(QCloseEvent *event)
{
    if (!modified_) {
        event->accept();
        return;
    }
    const auto answer = QMessageBox::question(
        this,
        QStringLiteral("未保存の変更"),
        QStringLiteral("終了前に変更内容を上書き保存しますか？\n%1").arg(filePath_),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Cancel);
    if (answer == QMessageBox::Save) {
        if (saveFile()) {
            event->accept();
        } else {
            event->ignore();
        }
    } else if (answer == QMessageBox::Discard) {
        event->accept();
    } else {
        event->ignore();
    }
}

// =============================================================================
// EditorService
// =============================================================================

bool EditorService::openTextFile(const QString &fileName,
                                 const AppSettingsData &settings,
                                 const LogCallback &onLog,
                                 QWidget *parent)
{
    const QStringList searchDirs = commands::buildDataFileSearchPaths(settings.ioDirectory, settings.scriptDir);
    QString resolved = commands::resolveDataFile(fileName, searchDirs);
    if (resolved.isEmpty() && fileName == QLatin1String("list_sky-image.txt")) {
        resolved = commands::resolveDataFile(QStringLiteral("media/list_sky-image.txt"), searchDirs);
    }

    if (resolved.isEmpty()) {
        const QFileInfo ioInfo(settings.ioDirectory);
        const bool canCreate = !settings.ioDirectory.trimmed().isEmpty() && ioInfo.isDir() && ioInfo.isWritable();
        if (onLog) {
            onLog(QStringLiteral("編集対象ファイルが見つからないため中止しました（新規作成は行いません）: %1 / ioDirectory 直下作成可否: %2")
                      .arg(fileName, canCreate ? QStringLiteral("作成可能") : QStringLiteral("不可または未作成")));
        }
        return false;
    }

    if (settings.externalEditor) {
        const ProcessControl::ActionResult res = ProcessControl::launchExternalEditor(resolved);
        if (onLog) {
            onLog(res.message);
        }
        return res.success;
    }

    bool ok = false;
    const QString content = readUtf8TextFile(resolved, &ok);
    if (!ok) {
        if (onLog) {
            onLog(QStringLiteral("ファイル読込に失敗したため内蔵エディタを開けません: %1").arg(resolved));
        }
        return false;
    }

    auto *dialog = new BuiltinTextEditorDialog(resolved, content, onLog, parent);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
    if (onLog) {
        onLog(QStringLiteral("内蔵エディタで開きました: %1").arg(resolved));
    }
    return true;
}

bool EditorService::openDirectory(const QString &dirPath, const LogCallback &onLog)
{
    const QString trimmed = dirPath.trimmed();
    if (trimmed.isEmpty() || !QFileInfo(trimmed).isDir()) {
        if (onLog) {
            onLog(QStringLiteral("フォルダが存在しないため開けません: %1").arg(trimmed));
        }
        return false;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(trimmed))) {
        if (onLog) {
            onLog(QStringLiteral("フォルダを開けませんでした: %1").arg(trimmed));
        }
        return false;
    }
    if (onLog) {
        onLog(QStringLiteral("フォルダを開きました: %1").arg(trimmed));
    }
    return true;
}

// =============================================================================
// ClockOverlayWidget
// =============================================================================

ClockOverlayWidget::ClockOverlayWidget(const phase4::DateMonitorConfig &config,
                                       int orientation,
                                       int posX,
                                       int posY,
                                       bool drawGrid,
                                       QWidget *parent)
    : QWidget(parent)
    , config_(config)
    , orientation_(orientation)
    , drawGrid_(drawGrid)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setWindowTitle(QStringLiteral("Interstellar Console Qt :: Clock"));
    setStyleSheet(QStringLiteral("background-color: #000000;"));

    constexpr double kPi = 3.14159265358979323846;
    const double r = (config_.radiusForPlacingChars > 0.0) ? config_.radiusForPlacingChars : 1630.0;
    const double theta = 20.0 * config_.angleBetweenTwoChars;
    const double radTheta = kPi * theta / 180.0;
    const double rawW = ((r * std::sin(radTheta)) + 2.0 * config_.fontSize) * 2.0;
    const double rawH = (r - (r * std::cos(radTheta))) + 2.0 * config_.fontSize;

    int winW = 0;
    int winH = 0;
    if (orientation_ == 1 || orientation_ == 3) {
        winW = qMax(120, static_cast<int>(std::lround(rawH)));
        winH = qMax(120, static_cast<int>(std::lround(rawW)));
        horizontalCenter_ = winH * 0.5;
        verticalOffset_ = (orientation_ == 3)
            ? static_cast<double>(config_.fontSize)
            : static_cast<double>(winW - config_.fontSize);
    } else {
        winW = qMax(120, static_cast<int>(std::lround(rawW)));
        winH = qMax(60, static_cast<int>(std::lround(rawH)));
        horizontalCenter_ = winW * 0.5;
        verticalOffset_ = (orientation_ == 2)
            ? static_cast<double>(config_.fontSize)
            : static_cast<double>(winH - config_.fontSize);
    }

    setFixedSize(winW, winH);
    move(posX, posY);
}

void ClockOverlayWidget::setDateTimeStrings(const QString &dateStr, const QString &timeStr)
{
    dateString_ = dateStr;
    timeString_ = timeStr;
    update();
}

void ClockOverlayWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.fillRect(rect(), Qt::black);

    const QColor clockColor(QStringLiteral("#ff5010"));
    painter.setPen(clockColor);

    if (drawGrid_) {
        const int cx = width() / 2;
        const int cy = height() / 2;
        painter.drawLine(cx, 0, cx, height());
        painter.drawLine(0, cy, width(), cy);
    }

    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(qMax(8, config_.fontSize));
    painter.setFont(font);

    double flgSw0 = 1.0;
    double flgSw1 = 0.0;
    double chrSign = 1.0;
    double drwSign = 1.0;
    double chrRot = 0.0;

    if (orientation_ == 3) {
        flgSw0 = 0.0;
        flgSw1 = 1.0;
        chrSign = 1.0;
        drwSign = -1.0;
        chrRot = 270.0;
    } else if (orientation_ == 2) {
        flgSw0 = 1.0;
        flgSw1 = 0.0;
        chrSign = -1.0;
        drwSign = -1.0;
        chrRot = 180.0;
    } else if (orientation_ == 1) {
        flgSw0 = 0.0;
        flgSw1 = 1.0;
        chrSign = -1.0;
        drwSign = 1.0;
        chrRot = 90.0;
    }

    constexpr double kPi = 3.14159265358979323846;
    const double r = (config_.radiusForPlacingChars > 0.0) ? config_.radiusForPlacingChars : 1630.0;

    const auto drawArcChar = [&](const QString &ch, double slotIndex) {
        const double theta = slotIndex * config_.angleBetweenTwoChars;
        const double radTheta = kPi * theta / 180.0;
        const double chrTheta = (chrSign * theta) + chrRot;
        const double x0 = horizontalCenter_ + (r * std::sin(radTheta));
        const double y0 = drwSign * ((r * std::cos(radTheta)) - r) + verticalOffset_;
        const double x = (x0 * flgSw0) + (y0 * flgSw1);
        const double y = (y0 * flgSw0) + (x0 * flgSw1);

        painter.save();
        painter.translate(x, y);
        painter.rotate(-chrTheta);
        const int box = qMax(16, config_.fontSize * 2);
        painter.drawText(QRectF(-box * 0.5, -box * 0.5, box, box), Qt::AlignCenter, ch);
        painter.restore();
    };

    const QString paddedDate = dateString_.rightJustified(11, QLatin1Char(' '));
    const int dateLen = paddedDate.size();
    for (int idx = 0; idx < dateLen; ++idx) {
        const double slot = chrSign * static_cast<double>(-4 - dateLen + idx);
        drawArcChar(QString(paddedDate.at(idx)), slot);
    }

    const int timeLen = qMin(8, timeString_.size());
    for (int idx = 0; idx < timeLen; ++idx) {
        const double slot = chrSign * static_cast<double>(5 + idx);
        drawArcChar(QString(timeString_.at(idx)), slot);
    }
}

void ClockOverlayWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit closeRequested();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

// =============================================================================
// ClockWindowController
// =============================================================================

ClockWindowController::ClockWindowController(StellariumClient *client,
                                             const LogCallback &onLog,
                                             QObject *parent)
    : QObject(parent)
    , client_(client)
    , onLog_(onLog)
    , pollTimer_(new QTimer(this))
{
    pollTimer_->setInterval(kPollIntervalMs);
    connect(pollTimer_, &QTimer::timeout, this, &ClockWindowController::onPollTick);

    if (client_) {
        connect(client_, &StellariumClient::statusPolled, this, &ClockWindowController::onStatusPolled);
        connect(client_, &StellariumClient::statusPollFailed, this, &ClockWindowController::onStatusPollFailed);
    }
}

ClockWindowController::~ClockWindowController()
{
    stop();
}

void ClockWindowController::setMode(phase4::ClockMode mode, const AppSettingsData &settings)
{
    clearOverlays();
    currentMode_ = mode;
    pausedMode_ = phase4::ClockMode::Off;
    fallbackLogged_ = false;
    awaitingPoll_ = false;

    if (mode == phase4::ClockMode::Off) {
        pollTimer_->stop();
        log(QStringLiteral("時計表示を Off にしました。"));
        return;
    }

    createOverlaysForMode(mode, settings);
    if (!pollTimer_->isActive()) {
        pollTimer_->start();
    }
    onPollTick();
    log(QStringLiteral("時計表示モードを %1 に切り替えました。").arg(phase4::clockModeToString(mode)));
}

void ClockWindowController::stop()
{
    if (pollTimer_ && pollTimer_->isActive()) {
        pollTimer_->stop();
    }
    clearOverlays();
    currentMode_ = phase4::ClockMode::Off;
    pausedMode_ = phase4::ClockMode::Off;
    awaitingPoll_ = false;
}

void ClockWindowController::pauseForScreenHide()
{
    if (currentMode_ != phase4::ClockMode::Off) {
        pausedMode_ = currentMode_;
        if (pollTimer_) {
            pollTimer_->stop();
        }
        clearOverlays();
        currentMode_ = phase4::ClockMode::Off;
    }
}

void ClockWindowController::resumeAfterScreenHide(const AppSettingsData &settings)
{
    if (pausedMode_ != phase4::ClockMode::Off) {
        const phase4::ClockMode mode = pausedMode_;
        pausedMode_ = phase4::ClockMode::Off;
        setMode(mode, settings);
    }
}

void ClockWindowController::clearOverlays()
{
    if (overlayA_) {
        overlayA_->close();
        overlayA_->deleteLater();
        overlayA_ = nullptr;
    }
    if (overlayB_) {
        overlayB_->close();
        overlayB_->deleteLater();
        overlayB_ = nullptr;
    }
}

void ClockWindowController::createOverlaysForMode(phase4::ClockMode mode, const AppSettingsData &settings)
{
    phase4::DateMonitorConfig cfg;
    const QStringList searchDirs = commands::buildDataFileSearchPaths(settings.ioDirectory, settings.scriptDir);
    const QString confPath = commands::resolveDataFile(QString::fromLatin1(kDateMonitorConfFile), searchDirs);
    if (!confPath.isEmpty()) {
        bool ok = false;
        const QString content = readUtf8TextFile(confPath, &ok);
        if (ok) {
            cfg = phase4::parseDateMonitorConfig(content);
            if (!cfg.ignoredSourceLines.isEmpty()) {
                log(QStringLiteral("%1 内の source 行は無視しました（%2 件）。")
                        .arg(confPath)
                        .arg(cfg.ignoredSourceLines.size()));
            }
        } else {
            log(QStringLiteral("%1 の読込に失敗したため既定値で時計を表示します。").arg(confPath));
        }
    } else {
        log(QStringLiteral("%1 が見つからないため既定値で時計を表示します。").arg(QString::fromLatin1(kDateMonitorConfFile)));
    }

    const bool drawGrid = (mode == phase4::ClockMode::Grid);
    const bool wantA = (mode == phase4::ClockMode::A || mode == phase4::ClockMode::AB || mode == phase4::ClockMode::Grid);
    const bool wantB = (mode == phase4::ClockMode::B || mode == phase4::ClockMode::AB || mode == phase4::ClockMode::Grid);

    const auto attachClose = [this](ClockOverlayWidget *w) {
        connect(w, &ClockOverlayWidget::closeRequested, this, [this]() {
            stop();
            log(QStringLiteral("Esc キーにより時計表示を閉じました。"));
        });
    };

    if (wantA) {
        int orientA = cfg.orientationA;
        if (orientA < 0) {
            orientA = 0;
            log(QStringLiteral("ORIENTATION_A が無効値のため既定 orientation=0 を使用します。"));
        }
        overlayA_ = new ClockOverlayWidget(cfg, orientA, cfg.posXScreenA, cfg.posYScreenA, drawGrid);
        attachClose(overlayA_);
        overlayA_->show();
    }

    if (wantB && (cfg.orientationB >= 0 || mode == phase4::ClockMode::B)) {
        int orientB = cfg.orientationB;
        if (orientB < 0) {
            orientB = 2;
            log(QStringLiteral("ORIENTATION_B が無効値のため既定 orientation=2 を使用します。"));
        }
        overlayB_ = new ClockOverlayWidget(cfg, orientB, cfg.posXScreenB, cfg.posYScreenB, drawGrid);
        attachClose(overlayB_);
        overlayB_->show();
    }

    const QDateTime now = QDateTime::currentDateTime();
    applyDateTimeToOverlays(now.toString(QStringLiteral("yyyy-MM-dd")),
                            now.toString(QStringLiteral("HH:mm:ss")));
}

void ClockWindowController::applyDateTimeToOverlays(const QString &dateStr, const QString &timeStr)
{
    if (overlayA_) {
        overlayA_->setDateTimeStrings(dateStr, timeStr);
    }
    if (overlayB_) {
        overlayB_->setDateTimeStrings(dateStr, timeStr);
    }
}

void ClockWindowController::onPollTick()
{
    if (currentMode_ == phase4::ClockMode::Off) {
        return;
    }
    if (!client_) {
        onStatusPollFailed(QStringLiteral("StellariumClient が未設定"));
        return;
    }
    awaitingPoll_ = true;
    client_->fetchMainStatusSilent();
}

void ClockWindowController::onStatusPolled(const MainStatusSummary &summary)
{
    if (currentMode_ == phase4::ClockMode::Off || !awaitingPoll_) {
        return;
    }
    awaitingPoll_ = false;
    const datemedia::IsoDateTimeParts parts = datemedia::parseIsoDateTime(summary.localTime);
    if (parts.valid) {
        applyDateTimeToOverlays(parts.date, parts.time);
    } else {
        onStatusPollFailed(QStringLiteral("local 日時が取得できませんでした"));
    }
}

void ClockWindowController::onStatusPollFailed(const QString &errorMessage)
{
    if (currentMode_ == phase4::ClockMode::Off || !awaitingPoll_) {
        return;
    }
    awaitingPoll_ = false;
    if (!fallbackLogged_) {
        fallbackLogged_ = true;
        log(QStringLiteral("Stellarium 日時取得に失敗したため PC 時刻へフォールバックします（以降同ログは省略）: %1")
                .arg(errorMessage));
    }
    const QDateTime now = QDateTime::currentDateTime();
    applyDateTimeToOverlays(now.toString(QStringLiteral("yyyy-MM-dd")),
                            now.toString(QStringLiteral("HH:mm:ss")));
}

void ClockWindowController::log(const QString &message) const
{
    if (onLog_) {
        onLog_(QStringLiteral("[Clock] %1").arg(message));
    }
}

// =============================================================================
// BlackMaskWindow
// =============================================================================

BlackMaskWindow::BlackMaskWindow(StellariumClient *client,
                                 const LogCallback &onLog,
                                 QWidget *parent)
    : QWidget(parent)
    , client_(client)
    , onLog_(onLog)
    , watchTimer_(new QTimer(this))
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setWindowTitle(QStringLiteral("Interstellar Console Qt :: Black Mask"));
    setStyleSheet(QStringLiteral("background-color: #000000;"));

    watchTimer_->setInterval(kWatchIntervalMs);
    connect(watchTimer_, &QTimer::timeout, this, &BlackMaskWindow::onWatchTick);

    if (client_) {
        connect(client_, &StellariumClient::statusPolled, this, &BlackMaskWindow::onStatusPolled);
        connect(client_, &StellariumClient::statusPollFailed, this, &BlackMaskWindow::onStatusPollFailed);
    }
}

BlackMaskWindow::~BlackMaskWindow()
{
    if (watchTimer_) {
        watchTimer_->stop();
    }
}

void BlackMaskWindow::showWithSpec(const phase4::BlackMaskSpec &spec)
{
    if (!spec.valid) {
        log(spec.errorMessage);
        return;
    }
    consecutiveFailures_ = 0;
    awaitingWatchResult_ = false;
    setGeometry(spec.x, spec.y, spec.width, spec.height);
    show();
    raise();
    if (!watchTimer_->isActive()) {
        watchTimer_->start();
    }
    log(QStringLiteral("黒マスクを表示しました (w=%1, h=%2, x=%3, y=%4)。")
            .arg(spec.width)
            .arg(spec.height)
            .arg(spec.x)
            .arg(spec.y));
}

void BlackMaskWindow::hideMask(const QString &reason)
{
    if (watchTimer_ && watchTimer_->isActive()) {
        watchTimer_->stop();
    }
    awaitingWatchResult_ = false;
    consecutiveFailures_ = 0;
    if (isVisible()) {
        hide();
        if (!reason.isEmpty()) {
            log(reason);
        }
    }
}

void BlackMaskWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), Qt::black);
}

void BlackMaskWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hideMask(QStringLiteral("Esc キーにより黒マスクを閉じました。"));
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void BlackMaskWindow::mouseDoubleClickEvent(QMouseEvent *event)
{
    hideMask(QStringLiteral("ダブルクリックにより黒マスクを閉じました。"));
    event->accept();
}

void BlackMaskWindow::onWatchTick()
{
    if (!isVisible() || !client_) {
        return;
    }
    awaitingWatchResult_ = true;
    client_->fetchMainStatusSilent();
}

void BlackMaskWindow::onStatusPolled(const MainStatusSummary &summary)
{
    Q_UNUSED(summary);
    if (!isVisible() || !awaitingWatchResult_) {
        return;
    }
    awaitingWatchResult_ = false;
    consecutiveFailures_ = 0;
}

void BlackMaskWindow::onStatusPollFailed(const QString &errorMessage)
{
    if (!isVisible() || !awaitingWatchResult_) {
        return;
    }
    awaitingWatchResult_ = false;
    ++consecutiveFailures_;
    log(QStringLiteral("Stellarium 監視応答失敗 (%1/%2): %3")
            .arg(consecutiveFailures_)
            .arg(kMaxConsecutiveFailures)
            .arg(errorMessage));
    if (consecutiveFailures_ >= kMaxConsecutiveFailures) {
        hideMask(QStringLiteral("Stellarium 応答が %1 回連続で失敗したため黒マスクを自動で閉じました。")
                     .arg(kMaxConsecutiveFailures));
    }
}

void BlackMaskWindow::log(const QString &message) const
{
    if (onLog_) {
        onLog_(QStringLiteral("[BlackMask] %1").arg(message));
    }
}

// =============================================================================
// RemoteHostDialog
// =============================================================================

RemoteHostDialog::RemoteHostDialog(const AppSettingsData &settings,
                                   const LogCallback &onLog,
                                   QWidget *parent)
    : QDialog(parent)
    , settings_(settings)
    , onLog_(onLog)
{
    setWindowTitle(QStringLiteral("Interstellar Console Qt --- Remote Connection"));
    setStyleSheet(theme::buildDarkStyleSheet(settings.largeGui));
    setModal(true);
    setMinimumWidth(400);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto *header = new QHBoxLayout();
    header->addWidget(new QLabel(QStringLiteral("接続先を選んでください"), this), 1);
    header->addWidget(makeWiredButton(QStringLiteral("編集"), [this]() {
        EditorService::openTextFile(QString::fromLatin1(kHostListFile), settings_, onLog_, this);
    }, this));
    root->addLayout(header);

    auto *listGroup = new QGroupBox(QString::fromLatin1(kHostListFile), this);
    auto *listGroupLayout = new QVBoxLayout(listGroup);
    listGroupLayout->setContentsMargins(6, 10, 6, 6);
    hostListContainer_ = new QWidget(listGroup);
    auto *buttonsLayout = new QVBoxLayout(hostListContainer_);
    buttonsLayout->setContentsMargins(0, 0, 0, 0);
    buttonsLayout->setSpacing(3);
    listGroupLayout->addWidget(hostListContainer_);
    root->addWidget(listGroup);

    auto *directRow = new QHBoxLayout();
    directRow->addWidget(new QLabel(QStringLiteral("http://"), this));
    directHostEdit_ = new QLineEdit(settings_.stellariumHost, this);
    connect(directHostEdit_, &QLineEdit::returnPressed, this, &RemoteHostDialog::acceptDirectInput);
    directRow->addWidget(directHostEdit_, 1);
    directRow->addWidget(new QLabel(QStringLiteral(":%1,%2")
                                        .arg(settings_.stellariumPort)
                                        .arg(settings_.infoServerPort),
                                    this));
    directRow->addWidget(makeWiredButton(QStringLiteral("接続"), [this]() {
        acceptDirectInput();
    }, this));
    root->addLayout(directRow);

    largeGuiCheck_ = new QCheckBox(QStringLiteral("Large GUI を使用"), this);
    largeGuiCheck_->setChecked(true);
    root->addWidget(largeGuiCheck_);

    auto *bottomRow = new QHBoxLayout();
    bottomRow->addStretch(1);
    bottomRow->addWidget(makeWiredButton(QStringLiteral("キャンセル"), [this]() {
        reject();
    }, this));
    root->addLayout(bottomRow);

    reloadHostButtons();
}

void RemoteHostDialog::reloadHostButtons()
{
    clearContainerLayout(hostListContainer_);
    auto *layout = qobject_cast<QVBoxLayout *>(hostListContainer_->layout());
    if (!layout) {
        return;
    }

    const QStringList searchDirs = commands::buildDataFileSearchPaths(settings_.ioDirectory, settings_.scriptDir);
    const QString path = commands::resolveDataFile(QString::fromLatin1(kHostListFile), searchDirs);
    if (path.isEmpty()) {
        layout->addWidget(new QLabel(QStringLiteral("%1 が見つかりません（直接入力で接続できます）。")
                                         .arg(QString::fromLatin1(kHostListFile)),
                                     hostListContainer_));
        return;
    }

    bool ok = false;
    const QString content = readUtf8TextFile(path, &ok);
    if (!ok) {
        layout->addWidget(new QLabel(QStringLiteral("%1 の読込に失敗しました。").arg(path), hostListContainer_));
        return;
    }

    const phase4::HostListParseResult parsed = phase4::parseHostListText(content);
    if (parsed.invalidLineCount > 0 && onLog_) {
        onLog_(QStringLiteral("[Remote] %1 内に無効な行が %2 件ありました（不正ポートはスキップ）。")
                   .arg(path)
                   .arg(parsed.invalidLineCount));
    }
    if (parsed.entries.isEmpty()) {
        layout->addWidget(new QLabel(QStringLiteral("有効な接続先エントリがありません。"), hostListContainer_));
        return;
    }

    for (const phase4::RemoteHostEntry &entry : parsed.entries) {
        const QString text = entry.description.isEmpty()
            ? QStringLiteral("%1 (%2/%3)").arg(entry.hostname).arg(entry.port0).arg(entry.port1)
            : QStringLiteral("%1 --- %2").arg(entry.hostname, entry.description);
        layout->addWidget(makeWiredButton(text, [this, entry]() {
            acceptEntry(entry);
        }, hostListContainer_));
    }
}

void RemoteHostDialog::acceptEntry(const phase4::RemoteHostEntry &entry)
{
    result_.accepted = true;
    result_.hostname = entry.hostname;
    result_.port0 = entry.port0;
    result_.port1 = entry.port1;
    result_.largeGui = largeGuiCheck_ ? largeGuiCheck_->isChecked() : true;
    accept();
}

void RemoteHostDialog::acceptDirectInput()
{
    const QString host = directHostEdit_ ? directHostEdit_->text().trimmed() : QString();
    if (host.isEmpty()) {
        return;
    }
    phase4::RemoteHostEntry entry;
    entry.hostname = host;
    entry.port0 = settings_.stellariumPort;
    entry.port1 = settings_.infoServerPort;
    acceptEntry(entry);
}

} // namespace isc::ui
