#include "ui/ObjectsPanels.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

namespace isc::ui {

ObjectsPanel::ObjectsPanel(const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Objects"), parent)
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
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("星雲/星団 位置表示 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("星雲/星団 位置表示 ON")));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("カタログ選択"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(4);
        row->addWidget(new QCheckBox(QStringLiteral("NGC"), this));
        row->addWidget(new QCheckBox(QStringLiteral("IC"), this));
        auto *mCheck = new QCheckBox(QStringLiteral("M"), this);
        mCheck->setChecked(true);
        row->addWidget(mCheck);
        row->addStretch(1);
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("ヒント"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("0"), onLog, this, QStringLiteral("ヒント 0")));
        row->addWidget(makeEntry(QStringLiteral("0.0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("ヒント ＜")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("ヒント ＞")));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("ラベル"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("0"), onLog, this, QStringLiteral("ラベル 0")));
        row->addWidget(makeEntry(QStringLiteral("0.0"), 52, this));
        row->addWidget(makeStubButton(QStringLiteral("＜"), onLog, this, QStringLiteral("ラベル ＜")));
        row->addWidget(makeStubButton(QStringLiteral("＞"), onLog, this, QStringLiteral("ラベル ＞")));
        layout->addLayout(row);
    }

    // 天体 個別
    layout->addWidget(makeSectionHeader(QStringLiteral("天体 個別"), this));
    layout->addWidget(new QLabel(QStringLiteral("星雲/星団写真表示"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("星雲/星団写真表示 Off")));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("星雲/星団写真表示 ON")));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("リセット"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("マーカー"), onLog, this, QStringLiteral("リセット マーカー")));
        row->addWidget(makeStubButton(QStringLiteral("VIEW"), onLog, this, QStringLiteral("リセット VIEW")));
        layout->addLayout(row);
    }

    layout->addWidget(new QLabel(QStringLiteral("天体選択"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeEntry(QString(), 110, this));
        row->addWidget(makeStubButton(QStringLiteral("SET"), onLog, this, QStringLiteral("天体選択 SET")));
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
            grid->addWidget(makeStubButton(fovs.at(i), onLog, this, QStringLiteral("移動&ズーム %1度").arg(fovs.at(i))),
                            i / 2, i % 2);
        }
        layout->addLayout(grid);
    }

    // 視野円(度)
    layout->addWidget(makeSectionHeader(QStringLiteral("視野円(度)"), this));
    {
        auto *row = new QHBoxLayout();
        row->setSpacing(2);
        row->addWidget(makeStubButton(QStringLiteral("編集"), onLog, this, QStringLiteral("視野円 編集")));
        row->addWidget(makeStubButton(QStringLiteral("Off"), onLog, this, QStringLiteral("視野円 Off")));
        row->addWidget(makeEntry(QStringLiteral("1.0"), 50, this));
        row->addWidget(makeStubButton(QStringLiteral("ON"), onLog, this, QStringLiteral("視野円 ON")));
        layout->addLayout(row);
    }

    layout->addStretch(1);
}

ObjectsPagePanel::ObjectsPagePanel(int pageNumber, const LogCallback &onLog, QWidget *parent)
    : QGroupBox(QStringLiteral("Objects %1").arg(pageNumber), parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(4);
    layout->setContentsMargins(6, 10, 6, 6);

    const QStringList sections = (pageNumber == 1)
        ? QStringList{QStringLiteral("春"), QStringLiteral("夏"), QStringLiteral("etc.1")}
        : QStringList{QStringLiteral("秋"), QStringLiteral("冬"), QStringLiteral("etc.2")};

    const QStringList files = (pageNumber == 1)
        ? QStringList{QStringLiteral("objects_spring.txt"), QStringLiteral("objects_summer.txt"), QStringLiteral("objects_etc1.txt")}
        : QStringList{QStringLiteral("objects_autumn.txt"), QStringLiteral("objects_winter.txt"), QStringLiteral("objects_etc2.txt")};

    for (int i = 0; i < sections.size(); ++i) {
        auto *headerRow = new QHBoxLayout();
        headerRow->setSpacing(4);
        headerRow->addWidget(makeSectionHeader(sections.at(i), this), 1);
        headerRow->addWidget(makeStubButton(QStringLiteral("編集"), onLog, this, QStringLiteral("%1 編集").arg(sections.at(i))));
        layout->addLayout(headerRow);

        auto *note = new QLabel(QStringLiteral("（フェーズ2で %1 を読込表示）").arg(files.at(i)), this);
        note->setWordWrap(true);
        layout->addWidget(note);
        layout->addStretch(1);
    }
}

} // namespace isc::ui
