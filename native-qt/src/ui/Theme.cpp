#include "ui/Theme.h"

#include <QStyle>
#include <QWidget>

namespace isc::theme {

QString buildDarkStyleSheet(bool largeGui)
{
    const int basePt = largeGui ? 13 : 9;
    const int smallPt = largeGui ? 12 : 9;
    const int titlePt = largeGui ? 13 : 10;
    const int padV = largeGui ? 5 : 3;
    const int padH = largeGui ? 8 : 6;

    return QStringLiteral(R"(
        QWidget {
            background-color: #000000;
            color: #ff5050;
            font-size: %1pt;
        }
        QMainWindow, QScrollArea, QScrollArea > QWidget > QWidget {
            background-color: #000000;
        }
        QGroupBox {
            background-color: #000000;
            border: 2px solid #602020;
            margin-top: 10px;
            padding: 4px 4px 4px 4px;
            font-weight: bold;
            font-size: %3pt;
            color: #ff5050;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 8px;
            padding: 0 4px;
            color: #ff5050;
            background-color: #000000;
        }
        QLabel {
            color: #ff5050;
            background-color: transparent;
            font-size: %2pt;
        }
        QLabel[role="sectionHeader"] {
            background-color: #501010;
            color: #ff7070;
            font-weight: bold;
            padding: 2px 6px;
        }
        QPushButton {
            background-color: #383838;
            color: #ff6060;
            border: 1px solid #606060;
            padding: %4px %5px;
            min-height: %6px;
            font-size: %2pt;
        }
        QPushButton:hover {
            border: 1px solid #9a3030;
            background-color: #484848;
        }
        QPushButton:pressed {
            background-color: #282828;
        }
        QPushButton:focus {
            border: 1px solid #9a3030;
        }
        QPushButton[tabSelected="true"] {
            background-color: #d08000;
            color: #000000;
            font-weight: bold;
            border: 1px solid #ffa020;
        }
        QPushButton#exitButton {
            background-color: #701010;
            color: #ff9090;
            font-weight: bold;
            border: 1px solid #a03030;
        }
        QPushButton#exitButton:hover {
            background-color: #8a1818;
        }
        QPushButton[role="reload"] {
            background-color: #203060;
            color: #ff9090;
            font-weight: bold;
            border: 1px solid #4060a0;
        }
        QPushButton[role="reload"]:hover {
            background-color: #2d4280;
        }
        QPushButton[role="dateAdjust"] {
            background-color: #383868;
            color: #ff9090;
            border: 1px solid #606090;
            padding: 2px 4px;
            min-width: 22px;
        }
        QPushButton[role="dateAdjust"]:hover {
            background-color: #484880;
            border: 1px solid #9a3030;
        }
        QPushButton[role="timeAdjust"] {
            background-color: #304830;
            color: #ff9090;
            border: 1px solid #507050;
            padding: 2px 4px;
            min-width: 22px;
        }
        QPushButton[role="timeAdjust"]:hover {
            background-color: #406040;
            border: 1px solid #9a3030;
        }
        QGroupBox[role="pcInfo"] {
            color: #50d040;
            border: 2px solid #306030;
        }
        QGroupBox[role="pcInfo"]::title {
            color: #50d040;
        }
        QLabel[role="pcInfo"] {
            color: #50d040;
        }
        QLineEdit, QComboBox, QSpinBox {
            background-color: #303030;
            color: #ffe000;
            border: 1px solid #604040;
            padding: 2px 4px;
            selection-background-color: #d08000;
            selection-color: #000000;
            font-size: %2pt;
        }
        QLineEdit[inputActive="false"] {
            background-color: #1c1c1c;
            color: #d0c040;
            border: 1px solid #403030;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus {
            border: 1px solid #9a3030;
        }
        QComboBox QAbstractItemView {
            background-color: #202020;
            color: #ffe000;
            selection-background-color: #d08000;
            selection-color: #000000;
        }
        QPlainTextEdit {
            background-color: #080808;
            color: #ff7030;
            border: 1px solid #502020;
            font-size: %2pt;
        }
        QCheckBox {
            color: #ff5050;
            spacing: 4px;
            font-size: %2pt;
        }
        QCheckBox::indicator {
            width: 14px;
            height: 14px;
            border: 1px solid #804040;
            background-color: #383838;
        }
        QCheckBox::indicator:checked {
            background-color: #e0a000;
            border: 1px solid #ffe000;
        }
        QStatusBar {
            background-color: #101010;
            color: #ff7070;
            border-top: 1px solid #402020;
            font-size: %2pt;
        }
    )")
        .arg(basePt)
        .arg(smallPt)
        .arg(titlePt)
        .arg(padV)
        .arg(padH)
        .arg(largeGui ? 28 : 20);
}

void refreshWidgetStyle(QWidget *widget)
{
    if (!widget || !widget->style()) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

} // namespace isc::theme
