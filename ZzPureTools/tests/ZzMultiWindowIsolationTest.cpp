#include <memory>
#include <utility>

#include <QtCore/QCoreApplication>
#include <QtCore/QEvent>
#include <QtCore/QMetaObject>
#include <QtCore/QPointer>
#include <QtTest/QTest>
#include <QtTest/QSignalSpy>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QWidget>

#include <ZzFluentUI/ZzFluentTitleBar.h>
#include <ZzFluentUI/ZzThemeController.h>
#include <ZzFluentUI/ZzNavigationPane.h>
#include <ZzFluentUI/ZzNavigationPlacement.h>
#include <ZzFluentUI/ZzNavigationView.h>

#include <ZzWindowKit/ZzWindowAgent.h>
#include <ZzWindowKit/ZzWindowAgentState.h>
#include <ZzWindowKit/ZzWindowCapability.h>
#include <ZzWindowKit/ZzWindowKitBootstrap.h>

#include <ZzPureTools/ZzApplicationBuilder.h>
#include <ZzPureTools/ZzApplicationWindow.h>
#include <ZzPureTools/ZzNavigationController.h>
#include <ZzPureTools/ZzNavigationModel.h>
#include <ZzPureTools/ZzNavigationNode.h>
#include <ZzPureTools/ZzPageHost.h>
#include <ZzPureTools/ZzPageInstance.h>
#include <ZzPureTools/ZzPageLifetimePolicy.h>
#include <ZzPureTools/ZzPageRegistration.h>
#include <ZzPureTools/ZzPureApplication.h>
#include <ZzPureTools/ZzRouteId.h>

namespace {

/** @brief 保存同一应用独占的两个窗口观察指针。 */
struct ZzWindowPair final
{
    ZzPureTools::ZzApplicationWindow *first = nullptr;
    ZzPureTools::ZzApplicationWindow *second = nullptr;
};

/** @brief 返回当前进程唯一的 PureTools 应用。 */
[[nodiscard]] ZzPureTools::ZzPureApplication &zzApplication()
{
    auto *application = qobject_cast<ZzPureTools::ZzPureApplication *>(qApp);
    Q_ASSERT(application != nullptr);
    return *application;
}

/** @brief 创建不访问业务对象的测试页面注册。 */
[[nodiscard]] ZzPureTools::ZzPageRegistration zzPage(QString route)
{
    ZzPureTools::ZzPageRegistration registration;
    registration.routeId = ZzPureTools::ZzRouteId(std::move(route));
    registration.lifetime =
        ZzPureTools::ZzPageLifetimePolicy::WhileActive;
    registration.factory =
        [](QWidget *pageParent)
        -> ZzCore::ZzResult<std::unique_ptr<
            ZzPureTools::ZzPageInstance>> {
            auto *view = new QWidget(pageParent);
            return ZzPureTools::ZzPageInstance::create(
                pageParent,
                view,
                std::make_unique<QObject>(),
                std::make_unique<QObject>());
        };
    return registration;
}

/** @brief 创建用于验证模型行到强类型路由映射的节点。 */
[[nodiscard]] ZzPureTools::ZzNavigationNode zzNode(
    QString route,
    QString title)
{
    return {
        ZzPureTools::ZzRouteId(std::move(route)),
        QStringLiteral("ZzMultiWindowIsolationTest"),
        std::move(title),
        {}};
}

/** @brief 为 Builder 注册两个页面、两个导航节点和初始路由。 */
[[nodiscard]] bool zzConfigure(
    ZzPureTools::ZzApplicationBuilder &builder)
{
    if (!builder.addPage(zzPage(QStringLiteral("home")))) {
        return false;
    }
    if (!builder.addPage(zzPage(QStringLiteral("details")))) {
        return false;
    }
    if (!builder.addNavigationNode(zzNode(
            QStringLiteral("home"), QStringLiteral("Home")))) {
        return false;
    }
    if (!builder.addNavigationNode(zzNode(
            QStringLiteral("details"), QStringLiteral("Details")))) {
        return false;
    }
    const auto initialRouteResult = builder.setInitialRoute(
        ZzPureTools::ZzRouteId(QStringLiteral("home")));
    return static_cast<bool>(initialRouteResult);
}

/** @brief 构建首窗并使用已提交配置创建第二个窗口。 */
[[nodiscard]] bool zzCreateWindowPair(
    ZzPureTools::ZzPureApplication &application,
    ZzWindowPair &pair)
{
    ZzPureTools::ZzApplicationBuilder builder;
    if (!zzConfigure(builder) || !builder.build(application)) {
        return false;
    }

    const auto topLevelWidgets = application.topLevelWidgets();
    for (QWidget *widget : topLevelWidgets) {
        if (auto *window = qobject_cast<
                ZzPureTools::ZzApplicationWindow *>(widget)) {
            pair.first = window;
            break;
        }
    }
    if (pair.first == nullptr) {
        return false;
    }

    auto secondResult = application.createWindow();
    if (!secondResult) {
        return false;
    }
    pair.second = std::move(secondResult).value();
    return pair.second != nullptr && pair.first != pair.second;
}

/** @brief 查找窗口内唯一 Fluent 标题栏。 */
[[nodiscard]] ZzFluentUI::ZzFluentTitleBar *zzTitleBar(
    ZzPureTools::ZzApplicationWindow *window)
{
    return window == nullptr
        ? nullptr
        : window->titleBar();
}

/** @brief 查找窗口内唯一导航面板。 */
[[nodiscard]] ZzFluentUI::ZzNavigationPane *zzNavigationPane(
    ZzPureTools::ZzApplicationWindow *window)
{
    return window == nullptr
        ? nullptr
        : window->navigationPane();
}

} // namespace

/** @brief 验证每个顶层窗口的代理、导航和关闭所有权彼此隔离。 */
class ZzMultiWindowIsolationTest final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void customWindowTitleSurvivesSetupAndLanguageChange()
    {
        auto &application = zzApplication();
        ZzPureTools::ZzApplicationBuilder builder;
        QVERIFY(zzConfigure(builder));
        QVERIFY(builder.setWindowSetupCallback(
            [](ZzPureTools::ZzApplicationWindow &window) {
                window.setWindowTitle(QStringLiteral("My Application"));
                return ZzCore::ZzResult<void>::success();
            }));
        QVERIFY(builder.build(application));
        const auto result = application.createWindow();
        QVERIFY(result);
        auto *window = result.value();
        QCOMPARE(window->windowTitle(), QStringLiteral("My Application"));
        QCOMPARE(window->titleBar()->title(), QStringLiteral("My Application"));
        QEvent languageChange(QEvent::LanguageChange);
        QCoreApplication::sendEvent(window, &languageChange);
        QCOMPARE(window->windowTitle(), QStringLiteral("My Application"));
        QCOMPARE(window->titleBar()->title(), QStringLiteral("My Application"));
    }

    void runtimeWindowTitleSynchronizesWithoutAffectingOtherWindows()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        windows.first->setWindowTitle(QStringLiteral("Document A"));
        QCOMPARE(windows.first->titleBar()->title(), QStringLiteral("Document A"));
        QCOMPARE(windows.second->titleBar()->title(), QStringLiteral("ZzPureTools"));
        QEvent languageChange(QEvent::LanguageChange);
        QCoreApplication::sendEvent(windows.first, &languageChange);
        QCOMPARE(windows.first->windowTitle(), QStringLiteral("Document A"));
        windows.first->setWindowTitle(QString());
        QCoreApplication::sendEvent(windows.first, &languageChange);
        QVERIFY(windows.first->windowTitle().isEmpty());
        QVERIFY(windows.first->titleBar()->title().isEmpty());
        QCOMPARE(windows.second->windowTitle(), QStringLiteral("ZzPureTools"));
    }

    void everyWindowOwnsDifferentWindowAgent()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));

        QVERIFY(windows.first->windowAgent() != nullptr);
        QVERIFY(windows.second->windowAgent() != nullptr);
        QVERIFY(windows.first->windowAgent()
                != windows.second->windowAgent());
        QCOMPARE(windows.first->windowAgent()->parent(), nullptr);
        QCOMPARE(windows.second->windowAgent()->parent(), nullptr);
        application.beginShutdown();
    }

    void everyWindowOwnsDifferentNavigationState()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));

        QVERIFY(windows.first->navigationModel()
                != windows.second->navigationModel());
        QVERIFY(windows.first->navigationController()
                != windows.second->navigationController());
        QVERIFY(windows.first->pageHost() != windows.second->pageHost());
        QCOMPARE(windows.first->navigationModel()->parent(), nullptr);
        QCOMPARE(windows.second->navigationModel()->parent(), nullptr);
        QCOMPARE(windows.first->navigationController()->parent(), nullptr);
        QCOMPARE(windows.second->navigationController()->parent(), nullptr);
        auto *firstPane = zzNavigationPane(windows.first);
        auto *secondPane = zzNavigationPane(windows.second);
        QVERIFY(firstPane != nullptr);
        QVERIFY(secondPane != nullptr);
        QVERIFY(firstPane != secondPane);
        const auto firstViews =
            firstPane->findChildren<ZzFluentUI::ZzNavigationView *>();
        const auto secondViews =
            secondPane->findChildren<ZzFluentUI::ZzNavigationView *>();
        QCOMPARE(firstViews.size(), 2);
        QCOMPARE(secondViews.size(), 2);
        for (auto *firstView : firstViews) {
            for (auto *secondView : secondViews) {
                QVERIFY(firstView->selectionModel()
                        != secondView->selectionModel());
            }
        }
        application.beginShutdown();
    }

    void titleBarIntentInvokesOnlyOwningWindow()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *firstTitleBar = zzTitleBar(windows.first);
        auto *secondTitleBar = zzTitleBar(windows.second);
        QVERIFY(firstTitleBar != nullptr);
        QVERIFY(secondTitleBar != nullptr);
        auto *secondClose = qobject_cast<QAbstractButton *>(
            secondTitleBar->closeButton());
        QVERIFY(secondClose != nullptr);
        QPointer<ZzPureTools::ZzApplicationWindow> first(windows.first);
        QPointer<ZzPureTools::ZzApplicationWindow> second(windows.second);

        const bool nativeButtons = windows.second->windowAgent()
            ->capabilities()
            .testFlag(ZzWindowKit::ZzWindowCapability::NativeSystemButtons);
        if (nativeButtons) {
            windows.second->close();
        } else {
            QVERIFY(!secondClose->isHidden());
            const auto center = secondClose->mapTo(
                windows.second, secondClose->rect().center());
            QTest::mouseClick(windows.second->windowHandle(), Qt::LeftButton, {}, center);
        }

        QCOMPARE(application.windowCount(), 2);
        QVERIFY(QTest::qWaitFor(
            [&application] { return application.windowCount() == 1; }));
        QCOMPARE(application.windowCount(), 1);
        QVERIFY(!first.isNull());
        QVERIFY(second.isNull());
        application.beginShutdown();
    }

    void chromeConfigurationUsesTitleBarChildren()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));

        for (auto *window : {windows.first, windows.second}) {
            auto *titleBar = zzTitleBar(window);
            auto *navigationPane = zzNavigationPane(window);
            QVERIFY(titleBar != nullptr);
            QVERIFY(navigationPane != nullptr);
            QCOMPARE(window->menuWidget(), titleBar);
            QVERIFY(window->isAncestorOf(titleBar));
            QVERIFY(window->isAncestorOf(navigationPane));
            QCOMPARE(navigationPane->model(), window->navigationModel());
            QCOMPARE(
                window->windowAgent()->state(),
                ZzWindowKit::ZzWindowAgentState::Configured);

            const QList<QWidget *> chromeWidgets{
                titleBar->windowIconWidget(),
                titleBar->minimizeButton(),
                titleBar->maximizeButton(),
                titleBar->closeButton()};
            for (QWidget *widget : chromeWidgets) {
                QVERIFY(widget != nullptr);
                QVERIFY(titleBar->isAncestorOf(widget));
                QVERIFY(window->isAncestorOf(widget));
            }
            for (QWidget *widget : titleBar->interactiveWidgets()) {
                QVERIFY(widget != nullptr);
                QVERIFY(titleBar->isAncestorOf(widget));
                QVERIFY(window->isAncestorOf(widget));
            }
        }
        application.beginShutdown();
    }

    void titleBarTogglesSharedThemeWithoutWorkspace()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *theme = application.themeController();
        QSignalSpy firstSpy(
            windows.first, &ZzPureTools::ZzApplicationWindow::themeToggled);
        QSignalSpy secondSpy(
            windows.second, &ZzPureTools::ZzApplicationWindow::themeToggled);
        auto *button = windows.first->titleBar()->findChild<QToolButton *>(
            QStringLiteral("zzTitleBarThemeButton"));
        QVERIFY(button != nullptr);
        QVERIFY(button->menu() == nullptr);
        theme->setMode(ZzFluentUI::ZzThemeMode::Light);
        QCOMPARE(firstSpy.count(), 0);
        QCOMPARE(secondSpy.count(), 0);
        QTest::mouseClick(button, Qt::LeftButton);
        QCOMPARE(theme->mode(), ZzFluentUI::ZzThemeMode::Dark);
        QCOMPARE(
            windows.first->titleBar()->themeMode(), ZzFluentUI::ZzThemeMode::Dark);
        QCOMPARE(
            windows.second->titleBar()->themeMode(), ZzFluentUI::ZzThemeMode::Dark);
        QCOMPARE(firstSpy.count(), 1);
        QCOMPARE(secondSpy.count(), 0);
        QCOMPARE(firstSpy.first().first().value<ZzFluentUI::ZzThemeMode>(),
            ZzFluentUI::ZzThemeMode::Dark);
        // 菜单可以复用同一个入口，通知仅在发起窗口上发送。
        windows.second->toggleTheme();
        QCOMPARE(theme->mode(), ZzFluentUI::ZzThemeMode::Light);
        QCOMPARE(
            windows.first->titleBar()->themeMode(), ZzFluentUI::ZzThemeMode::Light);
        QCOMPARE(firstSpy.count(), 1);
        QCOMPARE(secondSpy.count(), 1);
        QCOMPARE(secondSpy.first().first().value<ZzFluentUI::ZzThemeMode>(),
            ZzFluentUI::ZzThemeMode::Light);

        theme->setMode(ZzFluentUI::ZzThemeMode::System);
        const auto expectedMode = theme->resolvedMode() == ZzFluentUI::ZzThemeMode::Dark
            ? ZzFluentUI::ZzThemeMode::Light : ZzFluentUI::ZzThemeMode::Dark;
        QTest::mouseClick(button, Qt::LeftButton);
        QCOMPARE(theme->mode(), expectedMode);
        QCOMPARE(windows.second->titleBar()->themeMode(), expectedMode);
        QCOMPARE(firstSpy.count(), 2);
        QCOMPARE(secondSpy.count(), 1);

        theme->setMode(ZzFluentUI::ZzThemeMode::HighContrast);
        QTest::mouseClick(button, Qt::LeftButton);
        QCOMPARE(theme->mode(), ZzFluentUI::ZzThemeMode::Dark);
        QCOMPARE(firstSpy.count(), 3);
        QCOMPARE(secondSpy.count(), 1);
        application.beginShutdown();
    }

    void titleBarPinsOnlyOwningWindowWithoutWorkspace()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *button = windows.first->titleBar()->findChild<QToolButton *>(
            QStringLiteral("zzTitleBarAlwaysOnTopButton"));
        QVERIFY(button != nullptr);
        QTest::mouseClick(button, Qt::LeftButton);
        QVERIFY(windows.first->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
        QVERIFY(windows.first->titleBar()->isAlwaysOnTop());
        QVERIFY(!windows.second->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
        QVERIFY(!windows.second->titleBar()->isAlwaysOnTop());
        QVERIFY(button->isChecked());
        QTest::mouseClick(button, Qt::LeftButton);
        QVERIFY(!windows.first->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
        QVERIFY(!windows.first->titleBar()->isAlwaysOnTop());
        QVERIFY(!button->isChecked());
        application.beginShutdown();
    }

    void nativeSystemButtonCapabilityControlsCustomButtons()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));

        for (auto *window : {windows.first, windows.second}) {
            auto *titleBar = zzTitleBar(window);
            QVERIFY(titleBar != nullptr);
            const bool nativeButtons = window->windowAgent()
                ->capabilities()
                .testFlag(
                    ZzWindowKit::ZzWindowCapability::NativeSystemButtons);
            QCOMPARE(
                !titleBar->minimizeButton()->isHidden(), !nativeButtons);
            QCOMPARE(
                !titleBar->maximizeButton()->isHidden(), !nativeButtons);
            QCOMPARE(
                !titleBar->closeButton()->isHidden(), !nativeButtons);
        }
        application.beginShutdown();
    }

    void navigationIntentUsesTheOwningModelRoute()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *firstPane = zzNavigationPane(windows.first);
        QVERIFY(firstPane != nullptr);

        const QList<ZzPureTools::ZzNavigationNode> reordered{
            zzNode(QStringLiteral("details"), QStringLiteral("Details")),
            zzNode(QStringLiteral("home"), QStringLiteral("Home"))};
        QVERIFY(windows.first->navigationModel()->setNodes(reordered));
        Q_EMIT firstPane->navigationRequested(
            windows.first->navigationModel()->index(0, 0));

        QCOMPARE(
            windows.first->navigationController()->currentRoute(),
            ZzPureTools::ZzRouteId(QStringLiteral("details")));
        QCOMPARE(
            windows.second->navigationController()->currentRoute(),
            ZzPureTools::ZzRouteId(QStringLiteral("home")));
        application.beginShutdown();
    }

    void navigationSelectionTracksRoutesAndModelResets()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *firstPane = zzNavigationPane(windows.first);
        auto *secondPane = zzNavigationPane(windows.second);
        QVERIFY(firstPane != nullptr);
        QVERIFY(secondPane != nullptr);

        QCOMPARE(firstPane->currentSourceIndex().row(), 0);
        QCOMPARE(secondPane->currentSourceIndex().row(), 0);
        QVERIFY(windows.first->navigationController()->navigate(
            ZzPureTools::ZzRouteId(QStringLiteral("details"))));
        QCOMPARE(firstPane->currentSourceIndex().row(), 1);
        QCOMPARE(secondPane->currentSourceIndex().row(), 0);

        QVERIFY(windows.first->navigationController()->goBack());
        QCOMPARE(firstPane->currentSourceIndex().row(), 0);
        const QList<ZzPureTools::ZzNavigationNode> reordered{
            zzNode(QStringLiteral("details"), QStringLiteral("Details")),
            zzNode(QStringLiteral("home"), QStringLiteral("Home"))};
        QVERIFY(windows.first->navigationModel()->setNodes(reordered));
        QCOMPARE(firstPane->currentSourceIndex().row(), 1);
        QCOMPARE(
            firstPane->currentSourceIndex()
                .data(static_cast<int>(
                    ZzPureTools::ZzNavigationRole::Route))
                .value<ZzPureTools::ZzRouteId>(),
            ZzPureTools::ZzRouteId(QStringLiteral("home")));
        QCOMPARE(secondPane->currentSourceIndex().row(), 0);
        application.beginShutdown();
    }

    void footerNavigationAffectsOnlyOwningWindow()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        auto *firstPane = zzNavigationPane(windows.first);
        auto *secondPane = zzNavigationPane(windows.second);
        QVERIFY(firstPane != nullptr);
        QVERIFY(secondPane != nullptr);

        auto home = zzNode(
            QStringLiteral("home"), QStringLiteral("Home"));
        auto details = zzNode(
            QStringLiteral("details"), QStringLiteral("Details"));
        details.placement = ZzFluentUI::ZzNavigationPlacement::Footer;
        QVERIFY(windows.first->navigationModel()->setNodes(
            {home, details}));
        Q_EMIT firstPane->navigationRequested(
            windows.first->navigationModel()->index(1, 0));

        QCOMPARE(
            windows.first->navigationController()->currentRoute(),
            ZzPureTools::ZzRouteId(QStringLiteral("details")));
        QCOMPARE(firstPane->currentSourceIndex().row(), 1);
        QCOMPARE(
            windows.second->navigationController()->currentRoute(),
            ZzPureTools::ZzRouteId(QStringLiteral("home")));
        QCOMPARE(secondPane->currentSourceIndex().row(), 0);
        application.beginShutdown();
    }

    void topLevelWindowDisablesDeleteOnClose()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));

        for (auto *window : {windows.first, windows.second}) {
            QCOMPARE(window->parentWidget(), nullptr);
            QVERIFY(!window->testAttribute(Qt::WA_DeleteOnClose));
        }
        application.beginShutdown();
    }

    void acceptedCloseQueuesExactlyOneApplicationErase()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        QPointer<ZzPureTools::ZzApplicationWindow> closing(windows.second);

        QVERIFY(windows.second->close());
        QCOMPARE(application.windowCount(), 2);
        QVERIFY(!closing.isNull());
        QVERIFY(QTest::qWaitFor(
            [&application] { return application.windowCount() == 1; }));
        QCOMPARE(application.windowCount(), 1);
        QVERIFY(closing.isNull());

        for (int iteration = 0; iteration < 4; ++iteration) {
            QCoreApplication::processEvents();
        }
        QCOMPARE(application.windowCount(), 1);
        application.beginShutdown();
    }

    void metaObjectSignalWithoutAcceptedCloseCannotEraseWindow()
    {
        auto &application = zzApplication();
        ZzWindowPair windows;
        QVERIFY(zzCreateWindowPair(application, windows));
        QPointer<ZzPureTools::ZzApplicationWindow> observed(windows.second);

        QVERIFY(QMetaObject::invokeMethod(
            windows.second,
            "closeAccepted",
            Qt::DirectConnection));
        for (int iteration = 0; iteration < 4; ++iteration) {
            QCoreApplication::processEvents();
        }
        QCOMPARE(application.windowCount(), 2);
        QVERIFY(!observed.isNull());

        QVERIFY(windows.second->close());
        QVERIFY(QTest::qWaitFor(
            [&application] { return application.windowCount() == 1; }));
        QCOMPARE(application.windowCount(), 1);
        QVERIFY(observed.isNull());
        application.beginShutdown();
    }
};

int main(int argc, char *argv[])
{
    const auto bootstrap = ZzWindowKit::ZzWindowKitBootstrap::prepare();
    if (!bootstrap) {
        return 1;
    }
    ZzPureTools::ZzPureApplication application(argc, argv);
    ZzMultiWindowIsolationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "ZzMultiWindowIsolationTest.moc"
