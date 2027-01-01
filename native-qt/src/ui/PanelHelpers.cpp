#include "ui/PanelHelpers.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

namespace isc::ui {

QPushButton *makeStubButton(const QString &label,
                            const LogCallback &onLog,
                            QWidget *parent,
                            const QString &logContext,
                            int phase)
{
    auto *button = new QPushButton(label, parent);
    const QString display = logContext.isEmpty() ? label : QStringLiteral("%1 (%2)").arg(label, logContext);
    QObject::connect(button, &QPushButton::clicked, button, [onLog, display, phase]() {
        if (onLog) {
            onLog(QStringLiteral("未結線（フェーズ%1）: %2").arg(phase).arg(display));
        }
    });
    return button;
}

QPushButton *makeWiredButton(const QString &label,
                             const std::function<void()> &onClick,
                             QWidget *parent)
{
    auto *button = new QPushButton(label, parent);
    QObject::connect(button, &QPushButton::clicked, button, [onClick]() {
        if (onClick) {
            onClick();
        }
    });
    return button;
}

QLabel *makeSectionHeader(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setProperty("role", QStringLiteral("sectionHeader"));
    return label;
}

QLineEdit *makeEntry(const QString &initialText, int maxWidth, QWidget *parent)
{
    auto *edit = new QLineEdit(initialText, parent);
    if (maxWidth > 0) {
        edit->setMaximumWidth(maxWidth);
    }
    return edit;
}

} // namespace isc::ui
