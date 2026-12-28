#include "core/AppSettings.h"
#include "core/LaunchMode.h"
#include "network/StellariumClient.h"
#include "server/IscInfoServer.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QString::fromLatin1(isc::kOrganizationName));
    QCoreApplication::setApplicationName(QString::fromLatin1(isc::kApplicationName));
    // 既存の Interstellar Console（Tcl/Tk 版）と区別できる表示名
    QCoreApplication::setApplicationDisplayName(QStringLiteral("Interstellar Console Qt"));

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

    const QString defaultIoDir = isc::AppSettingsStore::defaultIoDirectory();
    isc::AppSettingsData settings = isc::AppSettingsStore::load(defaultIoDir);

    // 起動引数 --mode の指定があればそれを優先し、未指定時は既定（gui）または保存値を使う
    if (launchOpts.modeSpecified) {
        settings.launchMode = launchOpts.mode;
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
    window.appendLog(serverStartupMessage);
    window.show();

    return app.exec();
}
