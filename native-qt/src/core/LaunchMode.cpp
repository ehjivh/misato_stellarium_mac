#include "core/LaunchMode.h"

namespace isc {

QString launchModeToString(LaunchMode mode)
{
    switch (mode) {
    case LaunchMode::Navi:
        return QStringLiteral("navi");
    case LaunchMode::Dome:
        return QStringLiteral("dome");
    case LaunchMode::Gui:
        return QStringLiteral("gui");
    case LaunchMode::Remote:
        return QStringLiteral("remote");
    }
    return QStringLiteral("gui");
}

bool launchModeFromString(const QString &text, LaunchMode *outMode)
{
    const QString normalized = text.trimmed().toLower();
    if (normalized == QLatin1String("navi")) {
        if (outMode) *outMode = LaunchMode::Navi;
        return true;
    }
    if (normalized == QLatin1String("dome")) {
        if (outMode) *outMode = LaunchMode::Dome;
        return true;
    }
    if (normalized == QLatin1String("gui")) {
        if (outMode) *outMode = LaunchMode::Gui;
        return true;
    }
    if (normalized == QLatin1String("remote")) {
        if (outMode) *outMode = LaunchMode::Remote;
        return true;
    }
    return false;
}

QString launchModeDisplayName(LaunchMode mode)
{
    switch (mode) {
    case LaunchMode::Navi:
        return QStringLiteral("Navigator");
    case LaunchMode::Dome:
        return QStringLiteral("Dome");
    case LaunchMode::Gui:
        return QStringLiteral("GUI (Rescue)");
    case LaunchMode::Remote:
        return QStringLiteral("Remote");
    }
    return QStringLiteral("GUI (Rescue)");
}

bool isHostMode(LaunchMode mode)
{
    return mode != LaunchMode::Remote;
}

LaunchOptions parseLaunchArguments(const QStringList &arguments)
{
    LaunchOptions options;

    for (int i = 1; i < arguments.size(); ++i) {
        const QString arg = arguments.at(i);

        if (arg == QLatin1String("-h") || arg == QLatin1String("--help")) {
            options.showHelp = true;
            return options;
        }

        if (arg == QLatin1String("--mode")) {
            if (i + 1 >= arguments.size()) {
                options.errorMessage = QStringLiteral("--mode の値が指定されていません。navi|dome|gui|remote のいずれかを指定してください。");
                return options;
            }
            const QString value = arguments.at(++i);
            LaunchMode parsed = LaunchMode::Gui;
            if (!launchModeFromString(value, &parsed)) {
                options.errorMessage = QStringLiteral("不正な --mode 値です: %1（navi|dome|gui|remote を指定してください）").arg(value);
                return options;
            }
            options.mode = parsed;
            options.modeSpecified = true;
            continue;
        }

        if (arg.startsWith(QLatin1String("--mode="))) {
            const QString value = arg.mid(7);
            LaunchMode parsed = LaunchMode::Gui;
            if (!launchModeFromString(value, &parsed)) {
                options.errorMessage = QStringLiteral("不正な --mode 値です: %1（navi|dome|gui|remote を指定してください）").arg(value);
                return options;
            }
            options.mode = parsed;
            options.modeSpecified = true;
            continue;
        }

        options.errorMessage = QStringLiteral("不明な引数です: %1（--help で使い方を確認できます）").arg(arg);
        return options;
    }

    return options;
}

QString launchUsageText(const QString &programName)
{
    return QStringLiteral(
               "使い方: %1 [オプション]\n"
               "\n"
               "オプション:\n"
               "  --mode <mode>  起動モードを指定する（既定: gui）\n"
               "                 navi   Navigator モード（host）\n"
               "                 dome   Dome モード（host）\n"
               "                 gui    GUI (Rescue) モード（host）\n"
               "                 remote Remote モード（Info Server を起動しない）\n"
               "  -h, --help     このヘルプを表示して終了する\n")
        .arg(programName);
}

} // namespace isc
