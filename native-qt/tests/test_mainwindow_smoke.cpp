#include "core/AppSettings.h"
#include "network/StellariumClient.h"
#include "server/IscInfoServer.h"
#include "ui/MainWindow.h"

#include <QPushButton>
#include <QtTest>

class TestMainWindowSmoke : public QObject {
    Q_OBJECT

private slots:
    void guiModeConstructionAndTabs();
    void remoteModeHidesExitButton();
};

void TestMainWindowSmoke::guiModeConstructionAndTabs()
{
    isc::AppSettingsData settings;
    settings.launchMode = isc::LaunchMode::Gui;

    isc::StellariumClient client;
    isc::IscInfoServer server;
    isc::ui::MainWindow window(settings, &client, &server, false);

    QCOMPARE(window.tabCount(), 8);
    QVERIFY(window.exitButton() != nullptr);
    QVERIFY(!window.exitButton()->isHidden());

    for (int i = 0; i < 8; ++i) {
        const auto tab = static_cast<isc::ui::SelectionTab>(i);
        window.selectTab(tab);
        QCOMPARE(window.currentTab(), tab);
    }
}

void TestMainWindowSmoke::remoteModeHidesExitButton()
{
    isc::AppSettingsData settings;
    settings.launchMode = isc::LaunchMode::Remote;

    isc::StellariumClient client;
    isc::IscInfoServer server;
    isc::ui::MainWindow window(settings, &client, &server, false);

    QVERIFY(window.exitButton() != nullptr);
    QVERIFY(window.exitButton()->isHidden());
}

QTEST_MAIN(TestMainWindowSmoke)
#include "test_mainwindow_smoke.moc"
