#pragma once

#include <QString>

class QWidget;

namespace isc::theme {

// Tcl 版配色（ダークテーマ）のスタイルシートを生成する
QString buildDarkStyleSheet(bool largeGui);

// 動的プロパティを変更した後にスタイルを再評価させる
void refreshWidgetStyle(QWidget *widget);

} // namespace isc::theme
