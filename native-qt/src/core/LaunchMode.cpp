#include "core/LaunchMode.h"
#include "core/Phase4Commands.h"

namespace isc {
namespace {

bool parseUiLangValue(const QString &raw, QString *outLang)
{
    const QString normalized = raw.trimmed().toLower();
    if (normalized == QLatin1String("ja") || normalized == QLatin1String("en")) {
        if (outLang) {
            *outLang = normalized;
        }
        return true;
    }
    return false;
}

} // namespace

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

        if (arg == QLatin1String("--mode") || arg.startsWith(QLatin1String("--mode="))) {
            QString value;
            if (arg == QLatin1String("--mode")) {
                if (i + 1 >= arguments.size()) {
                    options.errorMessage = QStringLiteral("--mode の値が指定されていません。navi|dome|gui|remote のいずれかを指定してください。");
                    return options;
                }
                value = arguments.at(++i);
            } else {
                value = arg.mid(7);
            }
            LaunchMode parsed = LaunchMode::Gui;
            if (!launchModeFromString(value, &parsed)) {
                options.errorMessage = QStringLiteral("不正な --mode 値です: %1（navi|dome|gui|remote を指定してください）").arg(value);
                return options;
            }
            options.mode = parsed;
            options.modeSpecified = true;
            continue;
        }

        if (arg == QLatin1String("--lang") || arg.startsWith(QLatin1String("--lang="))) {
            QString value;
            if (arg == QLatin1String("--lang")) {
                if (i + 1 >= arguments.size()) {
                    options.errorMessage = QStringLiteral("--lang の値が指定されていません。ja または en を指定してください。");
                    return options;
                }
                value = arguments.at(++i);
            } else {
                value = arg.mid(7);
            }
            QString parsedLang;
            if (!parseUiLangValue(value, &parsedLang)) {
                options.errorMessage = QStringLiteral("不正な --lang 値です: %1（ja または en を指定してください）").arg(value);
                return options;
            }
            options.uiLanguage = parsedLang;
            options.uiLanguageSpecified = true;
            continue;
        }

        if (arg == QLatin1String("--no-fullscreen")) {
            options.noFullscreen = true;
            continue;
        }

        if (arg == QLatin1String("--black-mask") || arg.startsWith(QLatin1String("--black-mask="))) {
            QString value;
            if (arg == QLatin1String("--black-mask")) {
                if (i + 1 >= arguments.size()) {
                    options.errorMessage = QStringLiteral("--black-mask の値が指定されていません。w,h,x,y を指定してください。");
                    return options;
                }
                value = arguments.at(++i);
            } else {
                value = arg.mid(13);
            }
            const phase4::BlackMaskSpec spec = phase4::parseBlackMaskSpec(value);
            if (!spec.valid) {
                options.errorMessage = QStringLiteral("不正な --black-mask 値です: %1").arg(spec.errorMessage);
                return options;
            }
            options.blackMaskSpec = value.trimmed();
            options.blackMaskSpecified = true;
            continue;
        }

        if (arg == QLatin1String("--enable-scheduler")) {
            options.enableScheduler = true;
            continue;
        }

        if (arg == QLatin1String("--prepare")) {
            options.prepareOnStartup = true;
            continue;
        }

        if (arg == QLatin1String("--manage-stellarium")) {
            options.manageStellarium = true;
            continue;
        }

        if (arg == QLatin1String("--kill")) {
            options.killOnly = true;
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
               "  --mode <mode>            起動モードを指定する（既定: gui）\n"
               "                           navi   Navigator モード（host）\n"
               "                           dome   Dome モード（host）\n"
               "                           gui    GUI (Rescue) モード（host）\n"
               "                           remote Remote モード（Info Server を起動しない）\n"
               "  --lang <ja|en>           UI 表示言語を指定する（Stellarium 表示言語とは別）\n"
               "  --no-fullscreen          Dome モードでフルスクリーンを無効化し最大化を試行する\n"
               "  --black-mask <w,h,x,y>   起動時に黒マスク最前面ウィンドウを表示する\n"
               "  --enable-scheduler       内蔵常駐スケジューラ（0.25秒周期）を有効化する\n"
               "  --prepare                起動時に Stellarium の config.ini を確認・追記する\n"
               "  --manage-stellarium      Stellarium プロセスの起動・終了管理を有効化する\n"
               "  --kill                   Stellarium プロセスのみ終了して自身も終了する\n"
               "  -h, --help               このヘルプを表示して終了する\n")
        .arg(programName);
}

} // namespace isc
