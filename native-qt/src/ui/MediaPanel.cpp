#include "ui/MediaPanel.h"

#include "ui/Theme.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>

namespace isc::ui {
namespace {

constexpr const char *kSkyImageListFile = "list_sky-image.txt";

} // namespace

MediaPanel::MediaPanel(const AppSettingsData &settings,
                       StellariumClient *client,
                       const LogCallback &onLog,
                       QWidget *parent)
    : QDialog(parent)
    , settings_(settings)
    , client_(client)
    , onLog_(onLog)
{
    setModal(false);
    setAttribute(Qt::WA_DeleteOnClose, false);
    resize(600, 420);

    buildUi();
    applyTheme();
    updateWindowTitle();
    updateModeDependentUi();
}

void MediaPanel::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 6);
    root->setSpacing(6);

    auto *skyGroup = new QGroupBox(QStringLiteral("Sky Image"), this);
    auto *skyLayout = new QVBoxLayout(skyGroup);
    skyLayout->setContentsMargins(6, 10, 6, 6);
    skyLayout->setSpacing(6);

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(6);
    headerRow->addWidget(new QLabel(QStringLiteral("画像選択"), skyGroup), 1);

    soloCheck_ = new QCheckBox(QStringLiteral("1つだけ表示"), skyGroup);
    soloCheck_->setChecked(soloMode_);
    connect(soloCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        soloMode_ = checked;
    });
    headerRow->addWidget(soloCheck_);

    headerRow->addWidget(makeWiredButton(QStringLiteral("全Off"), [this]() {
        removeAllSkyImages(true);
    }, skyGroup));

    headerRow->addWidget(makeWiredButton(QStringLiteral("再読込"), [this]() {
        refreshList();
    }, skyGroup));

    editButton_ = makeWiredButton(QStringLiteral("編集"), [this]() {
        if (editFileCb_) {
            editFileCb_(QString::fromLatin1(kSkyImageListFile));
        } else if (onLog_) {
            onLog_(QStringLiteral("編集コールバック未設定: %1").arg(QString::fromLatin1(kSkyImageListFile)));
        }
    }, skyGroup);
    headerRow->addWidget(editButton_);

    skyLayout->addLayout(headerRow);

    auto *scroll = new QScrollArea(skyGroup);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    listHost_ = new QWidget(scroll);
    listLayout_ = new QVBoxLayout(listHost_);
    listLayout_->setContentsMargins(2, 2, 2, 2);
    listLayout_->setSpacing(4);
    listLayout_->addStretch(1);
    scroll->setWidget(listHost_);

    skyLayout->addWidget(scroll, 1);
    root->addWidget(skyGroup, 1);

    auto *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(4);
    bottomRow->addWidget(new QLabel(QStringLiteral("Log"), this));
    logEdit_ = new QLineEdit(QStringLiteral("-"), this);
    logEdit_->setReadOnly(true);
    bottomRow->addWidget(logEdit_, 1);

    openFolderButton_ = makeWiredButton(QStringLiteral("フォルダを開く"), [this]() {
        openMediaFolder();
    }, this);
    bottomRow->addWidget(openFolderButton_);

    bottomRow->addWidget(makeWiredButton(QStringLiteral("閉じる"), [this]() {
        close();
    }, this));

    root->addLayout(bottomRow);
}

void MediaPanel::updateSettings(const AppSettingsData &settings)
{
    settings_ = settings;
    updateWindowTitle();
    updateModeDependentUi();
}

void MediaPanel::applyTheme()
{
    setStyleSheet(theme::buildDarkStyleSheet(settings_.largeGui));
}

void MediaPanel::openAndRefresh()
{
    cleanupDone_ = false;
    updateWindowTitle();
    updateModeDependentUi();
    show();
    raise();
    activateWindow();
    refreshList();
}

void MediaPanel::removeAllSkyImagesOnExit()
{
    removeAllSkyImages(false);
}

void MediaPanel::setEditFileCallback(const std::function<void(const QString &)> &cb)
{
    editFileCb_ = cb;
}

void MediaPanel::closeEvent(QCloseEvent *event)
{
    cleanupOnClose();
    QDialog::closeEvent(event);
}

void MediaPanel::reject()
{
    cleanupOnClose();
    QDialog::reject();
}

void MediaPanel::updateWindowTitle()
{
    QString title = QStringLiteral("Interstellar Console Qt :: media");
    if (isHostMode(settings_.launchMode)) {
        title += QStringLiteral(" (Host)");
    } else {
        title += QStringLiteral(" (%1)").arg(stellarium::buildBaseUrl(
                                                  settings_.stellariumHost, settings_.stellariumPort)
                                                  .toString());
    }
    setWindowTitle(title);
}

void MediaPanel::updateModeDependentUi()
{
    const bool hostMode = isHostMode(settings_.launchMode);
    if (editButton_) {
        editButton_->setVisible(hostMode);
    }
    if (openFolderButton_) {
        openFolderButton_->setVisible(hostMode);
    }
}

void MediaPanel::setLogText(const QString &text, bool forwardToMainLog)
{
    if (logEdit_) {
        logEdit_->setText(text);
    }
    if (forwardToMainLog && onLog_) {
        onLog_(QStringLiteral("[Media] %1").arg(text));
    }
}

void MediaPanel::refreshList()
{
    if (!entries_.isEmpty()) {
        removeAllSkyImages(false);
    }

    if (isHostMode(settings_.launchMode)) {
        copyHostSkyImageListIfPresent();
    }

    if (!client_) {
        setLogText(QStringLiteral("StellariumClient が未初期化のため取得できません。"), true);
        return;
    }

    setLogText(QStringLiteral("%1 を取得中...").arg(QString::fromLatin1(kSkyImageListFile)), false);
    client_->fetchInfoServerFile(
        settings_.infoServerPort,
        QString::fromLatin1(kSkyImageListFile),
        this,
        [this](bool ok, const QString &body, const QString &error) {
            if (!ok) {
                setLogText(error, true);
                rebuildChecklist({});
                return;
            }
            const QVector<datemedia::SkyImageEntry> parsed =
                datemedia::parseSkyImageList(body, settings_.scriptDir);
            rebuildChecklist(parsed);
            setLogText(QStringLiteral("%1 を読み込みました（%2 件）。")
                           .arg(QString::fromLatin1(kSkyImageListFile))
                           .arg(parsed.size()),
                       true);
        });
}

void MediaPanel::copyHostSkyImageListIfPresent()
{
    const QString ioDirPath = settings_.ioDirectory.trimmed();
    if (ioDirPath.isEmpty()) {
        setLogText(QStringLiteral("IO ディレクトリが未設定のためコピーをスキップしました。"), true);
        return;
    }

    QDir ioDir(ioDirPath);
    const QString srcPath = ioDir.filePath(QStringLiteral("media/%1").arg(QString::fromLatin1(kSkyImageListFile)));
    const QString dstPath = ioDir.filePath(QString::fromLatin1(kSkyImageListFile));
    if (!QFileInfo::exists(srcPath)) {
        setLogText(QStringLiteral("コピー元が見つからないためそのまま 8091 GET を試みます: %1").arg(srcPath), true);
        return;
    }

    if (QFile::exists(dstPath) && !QFile::remove(dstPath)) {
        setLogText(QStringLiteral("コピー先の既存ファイルを削除できません: %1").arg(dstPath), true);
        return;
    }
    if (!QFile::copy(srcPath, dstPath)) {
        setLogText(QStringLiteral("コピー失敗: %1 -> %2").arg(srcPath, dstPath), true);
        return;
    }
    setLogText(QStringLiteral("copy: %1 -> %2").arg(srcPath, dstPath), true);
}

void MediaPanel::rebuildChecklist(const QVector<datemedia::SkyImageEntry> &entries)
{
    entries_ = entries;
    checkedStates_.fill(false, entries.size());
    checkBoxes_.clear();

    while (QLayoutItem *item = listLayout_->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    if (entries_.isEmpty()) {
        auto *emptyLabel = new QLabel(
            QStringLiteral("表示可能な Sky Image 定義がありません（%1 を確認してください）。")
                .arg(QString::fromLatin1(kSkyImageListFile)),
            listHost_);
        emptyLabel->setWordWrap(true);
        listLayout_->addWidget(emptyLabel);
        listLayout_->addStretch(1);
        return;
    }

    checkBoxes_.reserve(entries_.size());
    for (int i = 0; i < entries_.size(); ++i) {
        const datemedia::SkyImageEntry &entry = entries_.at(i);
        auto *rowWidget = new QWidget(listHost_);
        auto *rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(6);

        auto *check = new QCheckBox(entry.id, rowWidget);
        connect(check, &QCheckBox::toggled, this, [this, i](bool checked) {
            onImageToggled(i, checked);
        });
        rowLayout->addWidget(check);

        const QString meta = QStringLiteral("(%1, %2, %3, %4, %5)")
                                 .arg(entry.rawFilename, entry.frame, entry.lon, entry.lat, entry.angSize);
        auto *metaLabel = new QLabel(meta, rowWidget);
        rowLayout->addWidget(metaLabel, 1);

        checkBoxes_.append(check);
        listLayout_->addWidget(rowWidget);
    }
    listLayout_->addStretch(1);
}

void MediaPanel::onImageToggled(int index, bool checked)
{
    if (index < 0 || index >= entries_.size() || index >= checkedStates_.size()) {
        return;
    }

    const QStringList commands = datemedia::buildSkyImageToggleCommands(
        entries_, checkedStates_, index, checked, soloMode_);

    // Solo モードで外れた他のチェックボックス表示をシグナル再入なしで同期する
    for (int i = 0; i < checkBoxes_.size() && i < checkedStates_.size(); ++i) {
        if (checkBoxes_.at(i)->isChecked() != checkedStates_.at(i)) {
            const QSignalBlocker blocker(checkBoxes_.at(i));
            checkBoxes_.at(i)->setChecked(checkedStates_.at(i));
        }
    }

    if (!commands.isEmpty()) {
        setLogText(commands.last(), false);
        if (client_) {
            client_->sendDirectLines(commands);
        }
    }
}

void MediaPanel::removeAllSkyImages(bool logWhenEmpty)
{
    const QStringList commands = datemedia::buildRemoveAllSkyImagesCommands(entries_, checkedStates_);
    for (int i = 0; i < checkBoxes_.size(); ++i) {
        if (checkBoxes_.at(i)->isChecked()) {
            const QSignalBlocker blocker(checkBoxes_.at(i));
            checkBoxes_.at(i)->setChecked(false);
        }
    }
    if (!commands.isEmpty()) {
        setLogText(QStringLiteral("表示中の Sky Image %1 件を解除します。").arg(commands.size()), true);
        if (client_) {
            client_->sendDirectLines(commands);
        }
    } else if (logWhenEmpty) {
        setLogText(QStringLiteral("表示中の Sky Image はありません。"), false);
    }
}

void MediaPanel::cleanupOnClose()
{
    if (cleanupDone_) {
        return;
    }
    cleanupDone_ = true;

    bool hasActive = false;
    for (bool state : checkedStates_) {
        if (state) {
            hasActive = true;
            break;
        }
    }
    if (hasActive) {
        setLogText(QStringLiteral("Media GUI を閉じるため表示中の Sky Image を全て解除します（destroy_media_gui 準拠）。"), true);
        removeAllSkyImages(false);
    }
}

void MediaPanel::openMediaFolder()
{
    const QString ioDirPath = settings_.ioDirectory.trimmed();
    if (ioDirPath.isEmpty()) {
        setLogText(QStringLiteral("IO ディレクトリが未設定です。"), true);
        return;
    }
    const QString mediaDir = QDir(ioDirPath).filePath(QStringLiteral("media"));
    const QString target = QFileInfo(mediaDir).isDir() ? mediaDir : ioDirPath;
    if (!QFileInfo::exists(target)) {
        setLogText(QStringLiteral("フォルダが存在しません: %1").arg(target), true);
        return;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(target))) {
        setLogText(QStringLiteral("フォルダを開けませんでした: %1").arg(target), true);
        return;
    }
    setLogText(QStringLiteral("フォルダを開きました: %1").arg(target), true);
}

} // namespace isc::ui
