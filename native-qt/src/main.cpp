#include "core/AppSettings.h"
#include "core/LaunchMode.h"
#include "network/StellariumClient.h"
#include "server/IscInfoServer.h"
#include "ui/MainWindow.h"
#include "ui/Phase4Services.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QString::fromLatin1(isc::kOrganizationName));
    QCoreApplication::setApplicationName(QString::fromLatin1(isc::kApplicationName));
    // 既存の Interstellar Console（Tcl/Tk 版）と区別できる表示名
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Interstellar Console Qt"));

    const isc::LaunchOptions launchOpts = isc::parseLaunchArguments(app.arguments());
    if (launchOpts.showHelp) {
        QTextStream out(stdout);
        out << isc::launchUsageText(app.arguments().value(0, QStringLiteral("interstellar-console-qt")));
        return 0;
    }
    if (!launchOpts.errorMessage.isEmpty()) {
        QTextStream err(stderr);
        err << QStringLiteral("エラー: ") << launchOpts.errorMessage << '\n';
        return 1;
    }

    // --kill は明示指定時のみ Stellarium プロセスのみ終了して即終了する（wish/tclsh は対象外）
    if (launchOpts.killOnly) {
        const auto killRes = isc::ui::ProcessControl::killStellarium();
        QTextStream out(killRes.success ? stdout : stderr);
        out << killRes.message << '\n';
        return killRes.success ? 0 : 1;
    }

    const QString defaultIoDir = isc::AppSettingsStore::defaultIoDirectory();
    isc::AppSettingsData settings = isc::AppSettingsStore::load(defaultIoDir);

    // 起動引数による上書き（既存 --mode と同じ扱い：実行時設定へ反映し、永続化は画面操作時のみ行う）
    if (launchOpts.modeSpecified) {
        settings.launchMode = launchOpts.mode;
    }
    if (launchOpts.uiLanguageSpecified) {
        settings.uiLanguage = launchOpts.uiLanguage;
    }
    if (launchOpts.blackMaskSpecified) {
        settings.blackMaskSpec = launchOpts.blackMaskSpec;
    }
    if (launchOpts.enableScheduler) {
        settings.schedulerEnabled = true;
    }
    if (launchOpts.prepareOnStartup) {
        settings.prepareOnStartup = true;
    }
    if (launchOpts.manageStellarium) {
        settings.manageStellariumProcess = true;
    }

    // --prepare または prepareOnStartup=true 時は MainWindow 表示前に config.ini 準備を実行する
    QStringList startupLogs;
    if (settings.prepareOnStartup) {
        const auto prepRes = isc::ui::StellariumPreparer::prepare(settings);
        startupLogs.append(prepRes.logs);
    }

    isc::StellariumClient client;
    client.setConnection(settings.stellariumHost, settings.stellariumPort, settings.scriptDir);

    isc::IscInfoServer infoServer;
    QString serverStartupMessage;
    if (isc::isHostMode(settings.launchMode)) {
        QString errMsg;
        if (infoServer.start(settings.infoServerPort, settings.ioDirectory, &errMsg)) {
            serverStartupMessage = QStringLiteral("ISC Info Server をポート %1 で開始しました。")
                                       .arg(infoServer.serverPort());
        } else {
            serverStartupMessage = QStringLiteral("警告: %1（アプリは継続起動します）").arg(errMsg);
        }
    } else {
        serverStartupMessage = QStringLiteral("remote モードのため ISC Info Server は起動しません。");
    }

    isc::ui::MainWindow window(settings, &client, &infoServer, true);
    for (const QString &line : startupLogs) {
        window.appendLog(line);
    }
    window.appendLog(serverStartupMessage);
    window.show();
    window.performStartupActions(launchOpts.noFullscreen);

    return app.exec();
}
