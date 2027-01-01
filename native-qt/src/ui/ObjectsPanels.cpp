#include "ui/ObjectsPanels.h"

#include "core/StellariumCommands.h"
#include "network/StellariumClient.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>
#include <cmath>

namespace isc::ui {
namespace {

QString formatZeroSafe(double value, int decimals)
{
    const double normalized = (std::fabs(value) < std::pow(10.0, -(decimals + 2))) ? 0.0 : value;
    return QString::number(normalized, 'f', decimals);
}

void clearWidgetLayout(QWidget *container)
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

ObjectsPanel::ObjectsPanel(StellariumClient *client, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Objects"), parent)
    , client_(client)
    , onLog_(onLog)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    // 星雲/星団 一覧
    layout->addWidget(makeSectionHeader(QStringLiteral("星雲/星団 一覧"), this));
    layout->addWidget(new QLabel(QStringLiteral("位置表示"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("NebulaMgr.setFlagHints(false)"),
                QStringLiteral("NebulaMgr.setFlagShow(false)")
            });
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (!client_) return;
            client_->sendDirectLines({
                QStringLiteral("NebulaMgr.setFlagHints(true)"),
                QStringLiteral("NebulaMgr.setFlagShow(true)")
            });
        }, this));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("カタログ選択"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(4);
        ngcCheck_ = new QCheckBox(QStringLiteral("NGC"), this);
        icCheck_ = new QCheckBox(QStringLiteral("IC"), this);
        mCheck_ = new QCheckBox(QStringLiteral("M"), this);
        mCheck_->setChecked(true);

        const auto sendCatalogFilters = [this]() {
            if (!client_) return;
            client_->sendDirectCode(commands::buildCatalogFilterCommand(
                ngcCheck_->isChecked(), icCheck_->isChecked(), mCheck_->isChecked()));
        };
        connect(ngcCheck_, &QCheckBox::toggled, this, [sendCatalogFilters](bool) { sendCatalogFilters(); });
        connect(icCheck_, &QCheckBox::toggled, this, [sendCatalogFilters](bool) { sendCatalogFilters(); });
        connect(mCheck_, &QCheckBox::toggled, this, [sendCatalogFilters](bool) { sendCatalogFilters(); });

        row->addWidget(ngcCheck_);
        row->addWidget(icCheck_);
        row->addWidget(mCheck_);
        row->addStretch(1);
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("ヒント"), this));
    {
        const auto applyHints = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 1);
            hintsEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("NebulaMgr.setHintsAmount(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("0"), [applyHints]() {
            applyHints(0.0);
        }, this));
        hintsEdit_ = makeEntry(QStringLiteral("0.0"), 52, this);
        connect(hintsEdit_, &QLineEdit::returnPressed, this, [this, applyHints]() {
            applyHints(readEntryDouble(hintsEdit_, 0.0));
        });
        row->addWidget(hintsEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyHints]() {
            applyHints(readEntryDouble(hintsEdit_, 0.0) - 0.5);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyHints]() {
            applyHints(readEntryDouble(hintsEdit_, 0.0) + 0.5);
        }, this));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("ラベル"), this));
    {
        const auto applyLabels = [this](double value) {
            const double clamped = commands::adjustClamped(value, 0.0, 0.0, 100.0);
            const QString formatted = formatZeroSafe(clamped, 1);
            labelsEdit_->setText(formatted);
            if (client_) {
                client_->sendDirectCode(QStringLiteral("NebulaMgr.setLabelsAmount(%1)").arg(formatted));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("0"), [applyLabels]() {
            applyLabels(0.0);
        }, this));
        labelsEdit_ = makeEntry(QStringLiteral("0.0"), 52, this);
        connect(labelsEdit_, &QLineEdit::returnPressed, this, [this, applyLabels]() {
            applyLabels(readEntryDouble(labelsEdit_, 0.0));
        });
        row->addWidget(labelsEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("＜"), [this, applyLabels]() {
            applyLabels(readEntryDouble(labelsEdit_, 0.0) - 0.5);
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("＞"), [this, applyLabels]() {
            applyLabels(readEntryDouble(labelsEdit_, 0.0) + 0.5);
        }, this));
        layout->addLayout(row);
    }

    // 天体 個別
    layout->addWidget(makeSectionHeader(QStringLiteral("天体 個別"), this));
    layout->addWidget(new QLabel(QStringLiteral("星雲/星団写真表示"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->runScript(QStringLiteral("unsetDSOImages.ssc"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            if (client_) client_->runScript(QStringLiteral("setDSOImages.ssc"));
        }, this));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("リセット"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("マーカー"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("core.setSelectedObjectMarkerVisible(false)"));
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("VIEW"), [this]() {
            if (client_) client_->runScript(QStringLiteral("localInitView.ssc"));
        }, this));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("天体選択"), this));
    {
        const auto sendSelect = [this]() {
            const QString name = selectedObjectEdit_->text().trimmed();
            if (name.isEmpty()) {
                return;
            }
            if (selectObjectCb_) {
                selectObjectCb_(name);
            } else if (client_) {
                client_->sendDirectCode(commands::buildSelectObjectCommand(name));
            }
        };
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        selectedObjectEdit_ = makeEntry(QStringLiteral("M42"), 110, this);
        connect(selectedObjectEdit_, &QLineEdit::returnPressed, this, sendSelect);
        row->addWidget(selectedObjectEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("SET"), sendSelect, this));
        layout->addLayout(row);
    }

    // 移動&ズーム(度)
    layout->addWidget(makeSectionHeader(QStringLiteral("移動&ズーム(度)"), this));
    {
        const QStringList fovs = {
            QStringLiteral("32"), QStringLiteral("16"), QStringLiteral("8"),
            QStringLiteral("4"), QStringLiteral("2"), QStringLiteral("1"),
            QStringLiteral("0.3"), QStringLiteral("0.1"), QStringLiteral("0.03"),
            QStringLiteral("0.01")
        };
        auto *grid = new QGridLayout();
        grid->setSpacing(2);
        for (int i = 0; i < fovs.size(); ++i) {
            const QString fov = fovs.at(i);
            grid->addWidget(makeWiredButton(fov, [this, fov]() {
                if (!client_) return;
                client_->sendCommands(commands::buildDsoZoomCommands(fov, domeMode_));
            }, this), i / 2, i % 2);
        }
        layout->addLayout(grid);
    }

    // 視野円(度)
    layout->addWidget(makeSectionHeader(QStringLiteral("視野円(度)"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeWiredButton(QStringLiteral("編集"), [this]() {
            if (editFileCb_) {
                editFileCb_(QStringLiteral("list_fov-circular.txt"));
            } else if (onLog_) {
                onLog_(QStringLiteral("編集コールバック未設定: list_fov-circular.txt"));
            }
        }, this));
        row->addWidget(makeWiredButton(QStringLiteral("Off"), [this]() {
            if (client_) client_->sendDirectCode(QStringLiteral("SpecialMarkersMgr.setFlagFOVCircularMarker(false)"));
        }, this));
        fovCircularEdit_ = makeEntry(QStringLiteral("1.0000"), 64, this);
        connect(fovCircularEdit_, &QLineEdit::returnPressed, this, [this]() {
            applyFovCircular(readEntryDouble(fovCircularEdit_, 1.0));
        });
        row->addWidget(fovCircularEdit_);
        row->addWidget(makeWiredButton(QStringLiteral("ON"), [this]() {
            applyFovCircular(readEntryDouble(fovCircularEdit_, 1.0));
        }, this));
        layout->addLayout(row);
    }

    fovPresetsContainer_ = new QWidget(this);
    auto *presetLayout = new QGridLayout(fovPresetsContainer_);
    presetLayout->setContentsMargins(0, 0, 0, 0);
    presetLayout->setSpacing(2);
    layout->addWidget(fovPresetsContainer_);

    layout->addStretch(1);
}

void ObjectsPanel::setDomeMode(bool domeMode)
{
    domeMode_ = domeMode;
}

void ObjectsPanel::setSelectedObjectName(const QString &name)
{
    if (selectedObjectEdit_) {
        selectedObjectEdit_->setText(name.trimmed());
    }
}

void ObjectsPanel::setSelectObjectCallback(const std::function<void(const QString &)> &cb)
{
    selectObjectCb_ = cb;
}

void ObjectsPanel::setEditFileCallback(const std::function<void(const QString &)> &cb)
{
    editFileCb_ = cb;
}

void ObjectsPanel::clearFovPresetsContainer()
{
    clearWidgetLayout(fovPresetsContainer_);
}

void ObjectsPanel::reloadFovPresets(const QString &ioDirectory, const QString &scriptDir)
{
    clearFovPresetsContainer();
    auto *grid = qobject_cast<QGridLayout *>(fovPresetsContainer_->layout());
    if (!grid) {
        return;
    }

    const QStringList searchDirs = commands::buildDataFileSearchPaths(ioDirectory, scriptDir);
    const QString path = commands::resolveDataFile(QStringLiteral("list_fov-circular.txt"), searchDirs);
    if (path.isEmpty()) {
        return;
    }

    QVector<commands::ObjectListEntry> entries;
    if (!commands::loadObjectListFile(path, &entries) || entries.isEmpty()) {
        return;
    }

    constexpr int kCols = 4;
    for (int i = 0; i < entries.size(); ++i) {
        const auto &entry = entries.at(i);
        if (entry.isSpacer) {
            continue;
        }
        const QString target = entry.target;
        grid->addWidget(makeWiredButton(entry.label, [this, target]() {
            bool ok = false;
            const double val = target.trimmed().toDouble(&ok);
            applyFovCircular(ok ? val : 1.0);
        }, fovPresetsContainer_), i / kCols, i % kCols);
    }
}

double ObjectsPanel::readEntryDouble(QLineEdit *edit, double fallback) const
{
    if (!edit) {
        return fallback;
    }
    bool ok = false;
    const double value = edit->text().trimmed().toDouble(&ok);
    return ok ? value : fallback;
}

void ObjectsPanel::applyFovCircular(double size)
{
    const double adjusted = (size < 0.0) ? 0.0001 : size;
    const QString formatted = formatZeroSafe(adjusted, 4);
    if (fovCircularEdit_) {
        fovCircularEdit_->setText(formatted);
    }
    if (client_) {
        client_->sendDirectLines({
            QStringLiteral("SpecialMarkersMgr.setFOVCircularMarkerSize(%1)").arg(formatted),
            QStringLiteral("SpecialMarkersMgr.setFlagFOVCircularMarker(true)")
        });
    }
}

ObjectsPagePanel::ObjectsPagePanel(int pageNumber, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Objects %1").arg(pageNumber), parent)
    , onLog_(onLog)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    const QStringList sectionTitles = (pageNumber == 1)
        ? QStringList{QStringLiteral("春"), QStringLiteral("夏"), QStringLiteral("etc.1")}
        : QStringList{QStringLiteral("秋"), QStringLiteral("冬"), QStringLiteral("etc.2")};

    const QStringList files = (pageNumber == 1)
        ? QStringList{QStringLiteral("objects_spring.txt"), QStringLiteral("objects_summer.txt"), QStringLiteral("objects_etc1.txt")}
        : QStringList{QStringLiteral("objects_autumn.txt"), QStringLiteral("objects_winter.txt"), QStringLiteral("objects_etc2.txt")};

    for (int i = 0; i < sectionTitles.size(); ++i) {
        auto *headerRow = new QHBoxLayout();
        headerRow->setSpacing(4);
        headerRow->addWidget(makeSectionHeader(sectionTitles.at(i), this), 1);
        const QString fileName = files.at(i);
        headerRow->addWidget(makeWiredButton(QStringLiteral("編集"), [this, fileName]() {
            if (editFileCb_) {
                editFileCb_(fileName);
            } else if (onLog_) {
                onLog_(QStringLiteral("編集コールバック未設定: %1").arg(fileName));
            }
        }, this));
        layout->addLayout(headerRow);

        auto *container = new QWidget(this);
        auto *grid = new QGridLayout(container);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setSpacing(2);
        layout->addWidget(container);

        sections_.append({files.at(i), container});
    }
    layout->addStretch(1);
}

void ObjectsPagePanel::setSelectObjectCallback(const std::function<void(const QString &)> &cb)
{
    selectObjectCb_ = cb;
}

void ObjectsPagePanel::setEditFileCallback(const std::function<void(const QString &)> &cb)
{
    editFileCb_ = cb;
}

void ObjectsPagePanel::reloadObjectFiles(const QString &ioDirectory, const QString &scriptDir)
{
    const QStringList searchDirs = commands::buildDataFileSearchPaths(ioDirectory, scriptDir);
    constexpr int kCols = 3;

    for (const SectionWidgets &section : sections_) {
        clearWidgetLayout(section.container);
        auto *grid = qobject_cast<QGridLayout *>(section.container->layout());
        if (!grid) {
            continue;
        }

        const QString path = commands::resolveDataFile(section.fileName, searchDirs);
        if (path.isEmpty()) {
            auto *note = new QLabel(
                QStringLiteral("%1 が見つかりません（IO/スクリプトディレクトリへ配置してください）")
                    .arg(section.fileName),
                section.container);
            note->setWordWrap(true);
            grid->addWidget(note, 0, 0, 1, kCols);
            continue;
        }

        QVector<commands::ObjectListEntry> entries;
        if (!commands::loadObjectListFile(path, &entries)) {
            auto *note = new QLabel(QStringLiteral("%1 の読み込みに失敗しました").arg(section.fileName),
                                    section.container);
            note->setWordWrap(true);
            grid->addWidget(note, 0, 0, 1, kCols);
            continue;
        }

        if (entries.isEmpty()) {
            auto *note = new QLabel(QStringLiteral("%1 に登録天体がありません").arg(section.fileName),
                                    section.container);
            note->setWordWrap(true);
            grid->addWidget(note, 0, 0, 1, kCols);
            continue;
        }

        for (int i = 0; i < entries.size(); ++i) {
            const auto &entry = entries.at(i);
            if (entry.isSpacer) {
                continue;
            }
            const QString target = entry.target;
            grid->addWidget(makeWiredButton(entry.label, [this, target]() {
                if (selectObjectCb_) {
                    selectObjectCb_(target);
                } else if (onLog_) {
                    onLog_(QStringLiteral("天体選択: %1").arg(target));
                }
            }, section.container), i / kCols, i % kCols);
        }
    }
}

} // namespace isc::ui
