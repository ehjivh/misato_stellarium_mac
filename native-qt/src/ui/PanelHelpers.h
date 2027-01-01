#pragma once

#include <QString>
#include <functional>

class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

namespace isc::ui {

using LogCallback = std::function<void(const QString &)>;

// 後続フェーズで結線予定のボタンを作る（押下時に未結線ログを出力する）
QPushButton *makeStubButton(const QString &label,
                            const LogCallback &onLog,
                            QWidget *parent = nullptr,
                            const QString &logContext = QString(),
                            int phase = 2);

// 実処理に結線済みのボタンを作る
QPushButton *makeWiredButton(const QString &label,
                             const std::function<void()> &onClick,
                             QWidget *parent = nullptr);

// セクション見出し（背景 #501010 / 文字 #ff7070）
QLabel *makeSectionHeader(const QString &text, QWidget *parent = nullptr);

// ダークテーマ入力欄を作る
QLineEdit *makeEntry(const QString &initialText = QString(),
                     int maxWidth = 72,
                     QWidget *parent = nullptr);

} // namespace isc::ui
