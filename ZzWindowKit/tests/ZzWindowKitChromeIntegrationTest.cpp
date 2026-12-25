#include <QtTest/QTest>

#include <QtWidgets/QToolButton>
#include <QtWidgets/QWidget>

#include <ZzCore/ZzErrorCode.h>
#include <ZzWindowKit/ZzWindowAgent.h>

class ZzWindowKitChromeIntegrationTest final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void rejectsSecondChromeForSameHost()
    {
        QWidget window;
        ZzWindowKit::ZzWindowAgent first;
        ZzWindowKit::ZzWindowAgent second;
        QVERIFY(first.attach(&window));

        const auto result = second.attach(&window);

        QVERIFY(!result);
        QCOMPARE(result.error().code(), ZzCore::ZzErrorCode::InvalidState);
    }

    void replacesAllRoles()
    {
        QWidget window;
        auto *oldBar = new QWidget(&window);
        auto *oldClose = new QToolButton(oldBar);
        auto *menu = new QToolButton(oldBar);
        ZzWindowKit::ZzWindowAgent agent;
        QVERIFY(agent.attach(&window));

        ZzWindowKit::ZzWindowChromeConfiguration configuration;
        configuration.titleBar = oldBar;
        configuration.closeButton = oldClose;
        configuration.interactiveWidgets = {menu};
        QVERIFY(agent.configureChrome(configuration));
        QVERIFY(oldBar->property("qwkChromeRole").isValid());
        QVERIFY(oldClose->property("qwkChromeRole").isValid());
        QVERIFY(menu->property("qwkChromeRole").isValid());

        auto *newBar = new QWidget(&window);
        auto *newClose = new QToolButton(newBar);
        configuration = {};
        configuration.titleBar = newBar;
        configuration.closeButton = newClose;
        QVERIFY(agent.configureChrome(configuration));

        QCOMPARE(oldBar->property("qwkChromeRole").toInt(), 0);
        QCOMPARE(oldClose->property("qwkChromeRole").toInt(), 0);
        QCOMPARE(menu->property("qwkChromeRole").toInt(), 0);
        QVERIFY(newBar->property("qwkChromeRole").isValid());
        QVERIFY(newClose->property("qwkChromeRole").isValid());
    }

    void maximizesOnceWithoutApplicationConnection()
    {
        QWidget window;
        auto *bar = new QWidget(&window);
        auto *maximize = new QToolButton(bar);
        maximize->setGeometry(0, 0, 40, 32);
        window.resize(640, 480);
        ZzWindowKit::ZzWindowAgent agent;
        QVERIFY(agent.attach(&window));

        ZzWindowKit::ZzWindowChromeConfiguration configuration;
        configuration.titleBar = bar;
        configuration.maximizeButton = maximize;
        QVERIFY(agent.configureChrome(configuration));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(!maximize->isHidden());

        const auto center = maximize->mapTo(
            &window, maximize->rect().center());
        QTest::mouseClick(window.windowHandle(), Qt::LeftButton, {}, center);
        QTRY_VERIFY(window.isMaximized());
        QTest::mouseClick(window.windowHandle(), Qt::LeftButton, {}, center);
        QTRY_VERIFY(!window.isMaximized());
    }

    void restoresChromeAfterNativeHandleRecreation()
    {
        QWidget window;
        auto *bar = new QWidget(&window);
        auto *maximize = new QToolButton(bar);
        maximize->setGeometry(0, 0, 40, 32);
        window.resize(640, 480);
        ZzWindowKit::ZzWindowAgent agent;
        QVERIFY(agent.attach(&window));

        ZzWindowKit::ZzWindowChromeConfiguration configuration;
        configuration.titleBar = bar;
        configuration.maximizeButton = maximize;
        QVERIFY(agent.configureChrome(configuration));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        window.windowHandle()->destroy();
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(!maximize->isHidden());

        const auto center = maximize->mapTo(
            &window, maximize->rect().center());
        QTest::mouseClick(window.windowHandle(), Qt::LeftButton, {}, center);
        QTRY_VERIFY(window.isMaximized());
    }
};

QTEST_MAIN(ZzWindowKitChromeIntegrationTest)

#include "ZzWindowKitChromeIntegrationTest.moc"
