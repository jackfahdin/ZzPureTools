# QWindowKit 2.0 同步与适配实现计划

> **面向 AI 代理的工作者：** 必需子技能：使用 superpowers:subagent-driven-development（推荐）或 superpowers:executing-plans 逐任务实现此计划。步骤使用复选框（`- [ ]`）语法跟踪进度。当前会话选择 superpowers:executing-plans 内联执行；未经用户明确授权，不执行 commit 或 push。

**目标：** 将 QWindowKit 固定到 2.0 `1f7bba04f24b85a10efa26683f92a1f5067795e1`，迁移 `ZzWindowKit` 私有后端并完成 Qt、SDK、来源和平台验收。

**架构：** Vendor 树保存固定上游源码、经契约证明仍必要的 Windows 长路径补丁，以及 GCC 15 对安全栈生命周期的局部误报抑制；项目适配位于 `ZzWindowKit`。宿主拥有 `QWK::WidgetChrome`，后端以弱引用跟踪；公开 `ZzWindowAgent` 接口保持稳定，角色动作、效果和配色使用 2.0 强类型 API。

**技术栈：** CMake 3.23+、C++20、Qt 6.12.0／6.11.1、QWindowKit 2.0、QtTest、Ninja、GCC 15、CTest、X11/Xvfb。

**设计规格：** `docs/superpowers/specs/2026-12-25-qwindowkit-2-0-upgrade-design.md`

**状态：** 全部任务已完成。Qt 6.12 定向 278 项、静态安装消费者与包迁移、上游 17 项、两版 Qt 窗口 24/24 和 X11 烟测均通过；Qt 6.11 为 278/282，四个失败已用干净 HEAD 复现为既有截图基线问题。最终变更已转回主工作区，主工作区窗口回归 22/22 通过；隔离 worktree、临时分支和临时构建树已删除。

---

## 文件结构

- `ZzThirdParty/qwindowkit/`：固定 2.0 上游树及必要的 SyncHeaders 补丁。
- `ZzWindowKit/src/private/ZzQWindowKitBackend.{h,cpp}`：窗口外框所有权、角色、效果、配色、置顶和系统菜单适配。
- `ZzWindowKit/CMakeLists.txt`：2.0 构建选项和静态目标边界。
- `ZzWindowKit/include/ZzWindowKit/ZzWindow{Agent,ChromeConfiguration}.h`：默认角色动作及应用级配色契约。
- `ZzWindowKit/tests/ZzWindowKitChromeIntegrationTest.cpp`：通过公开 API 验证角色、重配和默认动作。
- `ZzWindowKit/tests/{CMakeLists.txt,ZzWindowKitLifecycleTest.cpp}`：测试注册、句柄重建和既有生命周期回归。
- `ZzPureTools/widgets/src/private/ZzApplicationWindowPrivate.cpp`、`ZzPureTools/widgets/src/ZzAuxiliaryWindowChrome.cpp`、`examples/ZzWindowKitDemo/ZzWindowKitDemoWindowPrivate.cpp`：移除重复系统按钮动作。
- `CMakeLists.txt`、`cmake/ZzPureToolsFrameConfig.cmake.in`、`examples/*/CMakeLists.txt`、`ZzPureTools/tests/CMakeLists.txt`、`ZzFluentUI/tests/CMakeLists.txt`：生产环境最低 Qt 6.9。
- `.github/workflows/ci.yml`、`tests/Platform/ZzGitHubActionsContract.cmake`：固定 Qt 6.12.0 的 CI 及契约。
- `docs/third-party/{qwindowkit-vendor.json,release-evidence.json,reviews/qwindowkit-source-verification.json,PROVENANCE_AUDIT_ZH.md,THIRD_PARTY_NOTICES.md,RELEASE_BLOCKERS_ZH.md}`：来源、许可证、工具链和实测证据。
- `build/qwindowkit-2-0-sync/`：忽略的上游 checkout、归档、日志和验收产物。

### 任务 1：固定并核验 2.0 上游树

**文件：**
- 修改：`ZzThirdParty/qwindowkit/`
- 测试：`tests/Platform/ZzQWindowKitBuildContract.cmake`
- 证据：`build/qwindowkit-2-0-sync/`

- [ ] **步骤 1：下载固定提交和 codeload 归档**

```bash
mkdir -p build/qwindowkit-2-0-sync
git clone https://github.com/stdware/qwindowkit.git build/qwindowkit-2-0-sync/upstream
git -C build/qwindowkit-2-0-sync/upstream checkout --detach 1f7bba04f24b85a10efa26683f92a1f5067795e1
curl -fL --retry 3 https://codeload.github.com/stdware/qwindowkit/tar.gz/1f7bba04f24b85a10efa26683f92a1f5067795e1 -o build/qwindowkit-2-0-sync/qwindowkit-1f7bba04f24b85a10efa26683f92a1f5067795e1.tar.gz
sha256sum build/qwindowkit-2-0-sync/qwindowkit-1f7bba04f24b85a10efa26683f92a1f5067795e1.tar.gz | tee build/qwindowkit-2-0-sync/archive.sha256
```

预期：checkout 为分离 HEAD，提交精确等于 `1f7bba04f24b85a10efa26683f92a1f5067795e1`，归档 SHA-256 为 64 位小写十六进制。

- [ ] **步骤 2：逐文件比较归档与 checkout**

```bash
mkdir -p build/qwindowkit-2-0-sync/archive
 tar -xzf build/qwindowkit-2-0-sync/qwindowkit-1f7bba04f24b85a10efa26683f92a1f5067795e1.tar.gz -C build/qwindowkit-2-0-sync/archive --strip-components=1
git -C build/qwindowkit-2-0-sync/upstream ls-files -z | while IFS= read -r -d '' path; do cmp "build/qwindowkit-2-0-sync/upstream/$path" "build/qwindowkit-2-0-sync/archive/$path" || exit 1; done
```

预期：所有上游受版本控制文件字节一致，无 `cmp` 输出。

- [ ] **步骤 3：替换 vendor 树并运行原始 SyncHeaders 契约**

```bash
rsync -a --delete --exclude=.git build/qwindowkit-2-0-sync/upstream/ ZzThirdParty/qwindowkit/
cmake -DZZ_SOURCE_DIR="$PWD" -DZZ_TEST_ROOT="$PWD/build/qwindowkit-2-0-sync/headers-upstream" -P tests/Platform/ZzQWindowKitBuildContract.cmake 2>&1 | tee build/qwindowkit-2-0-sync/headers-upstream.log
```

预期：同步后无 `.git` 元数据。若契约输出 `QWindowKit forwarding headers and Windows long paths verified`，不添加本地补丁；若 Windows 用例因非绝对长路径失败，执行步骤 4。

- [ ] **步骤 4：仅在契约失败时迁移最小长路径保护**

检查 `ZzThirdParty/qwindowkit/cmake/SyncHeaders.cmake` 的换行后，在生成转发头的分支保留以下既有保护：

```cmake
file(RELATIVE_PATH _relative_path "${_header_dir}" "${_source_path}")
string(LENGTH "${_header_dir}/${_relative_path}" _unresolved_length)
if(WIN32 AND _unresolved_length GREATER_EQUAL 240)
    get_filename_component(_relative_path "${_source_path}" ABSOLUTE)
    file(TO_CMAKE_PATH "${_relative_path}" _relative_path)
endif()
```

变量名必须与 2.0 当前实现一致，不照搬已不存在的变量。再次运行步骤 3 的契约，预期输出 `QWindowKit forwarding headers and Windows long paths verified`。保存上游失败日志和补丁后通过日志。

- [ ] **步骤 5：审计 vendor 差异**

```bash
git diff --no-index --stat build/qwindowkit-2-0-sync/upstream ZzThirdParty/qwindowkit || true
git diff --check -- ZzThirdParty/qwindowkit
```

预期：只有 `cmake/SyncHeaders.cmake` 的已证明长路径补丁和 `src/core/windowchromewatcher.cpp` 的 GCC 15 局部误报抑制；无空白错误。第二个补丁在首次 `-Werror=dangling-pointer` 构建失败后加入，手动赋值仍触发同一诊断；`qScopeGuard` 在局部 `Hit` 生命周期结束前恢复指针，因此仅在赋值处局部抑制。上游 Core/Widgets 单元测试验证该行为。

### 任务 2：迁移构建边界和最低 Qt 版本

**文件：**
- 修改：`ZzWindowKit/CMakeLists.txt`
- 修改：`CMakeLists.txt:145,154`
- 修改：`cmake/ZzPureToolsFrameConfig.cmake.in:4`
- 修改：`examples/ZzPureToolsExample/CMakeLists.txt`
- 修改：`ZzPureTools/tests/CMakeLists.txt:448`
- 修改：`ZzFluentUI/tests/CMakeLists.txt:711`

- [ ] **步骤 1：替换 QWindowKit 2.0 选项**

`ZzWindowKit/CMakeLists.txt` 使用：

```cmake
set(QWINDOWKIT_BUILD_STATIC ON)
set(QWINDOWKIT_BUILD_WIDGETS ON)
set(QWINDOWKIT_BUILD_QUICK OFF)
set(QWINDOWKIT_BUILD_EXAMPLES OFF)
set(QWINDOWKIT_BUILD_DOCUMENTATIONS OFF)
set(QWINDOWKIT_INSTALL OFF)
set(QWINDOWKIT_FORCE_QT_BACKEND ${ZZ_WINDOWKIT_FORCE_QT_CONTEXT})
```

删除 `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT` 和 `QWINDOWKIT_ENABLE_STYLE_AGENT`。若上游定义 Designer 开关，在 `add_subdirectory()` 前显式关闭；保留目标存在性、静态类型和选项冲突检查。

- [ ] **步骤 2：提升生产包最低 Qt 版本**

将上述生产 CMake 文件中的 `find_package(Qt6 6.8 ...)` 和 `find_dependency(Qt6 6.8 ...)` 改为 6.9。历史设计、性能证据和测试 fixture 中的 6.8.3 记录保持原样。

- [ ] **步骤 3：配置全新构建树**

```bash
cmake -S . -B build/qwindowkit-2-0-sync/qt612 -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DCMAKE_C_COMPILER=/usr/bin/gcc-15 -DCMAKE_CXX_COMPILER=/usr/bin/g++-15 -DCMAKE_PREFIX_PATH=/home/zz/Qt/6.12.0/gcc_64 -DZZ_QT_PREFIX=/home/zz/Qt/6.12.0/gcc_64 -DZZ_BUILD_TESTS=ON -DZZ_BUILD_EXAMPLES=ON -DZZ_BUILD_BENCHMARKS=OFF -DZZ_WARNINGS_AS_ERRORS=ON 2>&1 | tee build/qwindowkit-2-0-sync/qt612-configure.log
```

预期：配置和生成退出码为 0，QWKCore 与 QWKWidgets 为静态库，Quick、Examples 和安装均关闭。此阶段尚未编译旧后端。

### 任务 3：先建立角色和单触发回归

**文件：**
- 创建：`ZzWindowKit/tests/ZzWindowKitChromeIntegrationTest.cpp`
- 修改：`ZzWindowKit/tests/CMakeLists.txt`

- [ ] **步骤 1：编写角色重配和默认最大化测试**

新测试只使用公开 `ZzWindowAgent` 和 Qt，不链接 QWindowKit：

```cpp
#include <QtTest/QTest>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QWidget>
#include <ZzWindowKit/ZzWindowAgent.h>

class ZzWindowKitChromeIntegrationTest final : public QObject
{
    Q_OBJECT
private Q_SLOTS:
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
        QTest::mouseClick(maximize, Qt::LeftButton);
        QTRY_VERIFY(window.isMaximized());
        QTest::mouseClick(maximize, Qt::LeftButton);
        QTRY_VERIFY(!window.isMaximized());
    }
};

QTEST_MAIN(ZzWindowKitChromeIntegrationTest)
#include "ZzWindowKitChromeIntegrationTest.moc"
```

`qwkChromeRole` 的 `NoRole` 为 0；测试通过动态属性观察公开后端效果，不引入私有依赖。

- [ ] **步骤 2：按既有五段式注册测试**

在 `ZzWindowKit/tests/CMakeLists.txt` 添加可执行目标，链接 `Qt6::Test Qt6::Widgets Zz::WindowKit`，启用 `AUTOMOC`、项目警告和 sanitizer，并注册：

```cmake
add_test(NAME windowkit.chrome-integration COMMAND ZzWindowKitChromeIntegrationTest)
set_tests_properties(windowkit.chrome-integration PROPERTIES
    LABELS "platform;windowkit"
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
```

- [ ] **步骤 3：构建并确认测试在 1.x 后端失败**

```bash
cmake --build build/qwindowkit-2-0-sync/qt612 --target ZzWindowKitChromeIntegrationTest --parallel 2
```

预期：此步骤首先因 `widgetwindowagent.h` 已删除而编译失败，证明测试环境使用 2.0。为区分旧行为失败，可在 vendor 替换前的基线构建树单独加入并运行同一测试：`replacesAllRoles` 因属性缺失失败，`maximizesOnceWithoutApplicationConnection` 因无默认动作失败。保留对应日志，不修改断言以迁就旧行为。

### 任务 4：迁移窗口外框所有权和角色配置

**文件：**
- 修改：`ZzWindowKit/src/private/ZzQWindowKitBackend.h`
- 修改：`ZzWindowKit/src/private/ZzQWindowKitBackend.cpp`
- 修改：`ZzWindowKit/include/ZzWindowKit/ZzWindowChromeConfiguration.h`

- [ ] **步骤 1：替换成员和所有权**

头文件前置声明 `QWK::WidgetChrome`，成员改为：

```cpp
QPointer<QWK::WidgetChrome> chrome_;
QList<QPointer<QWidget>> configuredWidgets_;
std::unique_ptr<ZzSoftwareBackdrop> softwareBackdrop_;
QPointer<QWidget> host_;
```

`QWK::WidgetChrome` 由宿主拥有。析构函数在宿主仍存在时执行 `delete chrome_.data()`，随后清空弱引用；宿主先销毁时 `chrome_` 自动为空。诊断 attach/detach 计数改看 `chrome_`。

- [ ] **步骤 2：迁移 attach 和失败清理**

包含 `<QWKWidgets/widgetchrome.h>`，使用：

```cpp
QPointer<QWK::WidgetChrome> chrome = QWK::WidgetChrome::of(window);
if (chrome.isNull()) {
    return zzBackendFailure<void>(
        ZzCore::ZzErrorCode::Backend,
        QStringLiteral("QWindowKit failed to attach the host window"));
}
host_ = window;
chrome_ = chrome;
softwareBackdrop_ = std::make_unique<ZzSoftwareBackdrop>();
if (!softwareBackdrop_->attach(window)) {
    delete chrome_.data();
    chrome_.clear();
    host_.clear();
    softwareBackdrop_.reset();
    return zzBackendFailure<void>(
        ZzCore::ZzErrorCode::Backend,
        QStringLiteral("ZzWindowKit failed to attach the software backdrop layer"));
}
```

macOS 非 Cocoa 的提前拒绝保持不变。所有 `agent_ == nullptr` 状态检查改为 `chrome_.isNull()`。

- [ ] **步骤 3：实现完整角色替换**

`configureChrome()` 先清理旧角色，再设置新角色：

```cpp
for (const auto &widget : std::as_const(configuredWidgets_)) {
    if (!widget.isNull()) QWK::WidgetChrome::resetRole(widget.data());
}
configuredWidgets_.clear();

const auto setRole = [this](QWidget *widget, QWK::WindowChrome::Role role) {
    if (widget == nullptr) return;
    QWK::WidgetChrome::setRole(widget, role);
    configuredWidgets_.append(QPointer<QWidget>(widget));
};
setRole(configuration.titleBar, QWK::WindowChrome::Caption);
setRole(configuration.windowIcon, QWK::WindowChrome::WindowIcon);
setRole(configuration.minimizeButton, QWK::WindowChrome::Minimize);
setRole(configuration.maximizeButton, QWK::WindowChrome::Maximize);
setRole(configuration.closeButton, QWK::WindowChrome::Close);
for (auto *widget : configuration.interactiveWidgets)
    setRole(widget, QWK::WindowChrome::Interactive);
```

公开配置注释说明系统按钮由 QWindowKit 执行默认动作，调用方不得对同一输入重复连接相同窗口操作。

- [ ] **步骤 4：构建并运行角色回归**

```bash
cmake --build build/qwindowkit-2-0-sync/qt612 --target ZzWindowKitChromeIntegrationTest --parallel 2
QT_QPA_PLATFORM=offscreen build/qwindowkit-2-0-sync/qt612/ZzWindowKit/tests/ZzWindowKitChromeIntegrationTest
```

预期：构建退出码为 0，两个测试通过；重配后旧角色均为 `NoRole`，每次点击只切换一次最大化状态。

### 任务 5：消除项目内重复系统动作

**文件：**
- 修改：`ZzPureTools/widgets/src/private/ZzApplicationWindowPrivate.cpp:234-254`
- 修改：`ZzPureTools/widgets/src/ZzAuxiliaryWindowChrome.cpp:94-95`
- 修改：`examples/ZzWindowKitDemo/ZzWindowKitDemoWindowPrivate.cpp:88-106`

- [ ] **步骤 1：删除与 QWindowKit 角色重复的连接**

删除 `minimizeRequested -> showMinimized`、`maximizeRestoreRequested -> showNormal/showMaximized` 和 `closeRequested -> close` 连接。保留标题栏信号本身、置顶连接、窗口状态同步和非 QWindowKit 示例中的连接。

- [ ] **步骤 2：运行应用与示例窗口回归**

```bash
cmake --build build/qwindowkit-2-0-sync/qt612 --target ZzApplicationBuilderTest ZzAuxiliaryWindowChromeTest ZzMultiWindowIsolationTest ZzExampleWorkspaceSmokeTest ZzWindowKitDemo --parallel 2
ctest --test-dir build/qwindowkit-2-0-sync/qt612 --output-on-failure -R 'puretools\.(application-builder|auxiliary-window-chrome|multi-window-isolation)|example\.workspace-smoke'
```

预期：目标构建成功，相关测试全部通过且无 Not Run；应用按钮单击不会最大化后立即还原。

### 任务 6：迁移效果、能力、配色和菜单

**文件：**
- 修改：`ZzWindowKit/src/private/ZzQWindowKitBackend.cpp`
- 修改：`ZzWindowKit/include/ZzWindowKit/ZzWindowAgent.h`
- 修改：`ZzWindowKit/tests/ZzWindowKitLifecycleTest.cpp`
- 修改：`ZzWindowKit/tests/ZzWindowKitChromeIntegrationTest.cpp`

- [ ] **步骤 1：增加效果映射和实际状态测试**

测试覆盖 None、Automatic、句柄创建前 Deferred、唯一软件回退和配色作用域。对句柄重建使用：

```cpp
QWindow *handle = window.windowHandle();
QVERIFY(handle != nullptr);
handle->destroy();
window.show();
QVERIFY(QTest::qWaitForWindowExposed(&window));
QVERIFY(agent.setBackdrop(ZzWindowKit::ZzWindowBackdrop::Automatic));
QCOMPARE(window.findChildren<QWidget *>(
              QStringLiteral("zzSoftwareBackdropLayer")).size(), qsizetype{1});
```

先在不保存 2.0 效果状态的实现上确认重建用例失败，再实现。

- [ ] **步骤 2：用强类型效果替换字符串属性**

建立 `ZzWindowBackdrop` 到 `QWK::WindowChrome::Effect` 的映射。Windows 和 macOS 请求流程统一为：解析 Automatic、检查 `isEffectSupported()`、调用 `chrome_->setEffect()`、在已有原生句柄时比较 `activeEffect()`，成功后关闭软件层，失败时按 Automatic 规则回退或返回 Backend。None 使用 `NoEffect` 并同时关闭软件层。

```cpp
const auto effect = zzToQwkEffect(resolvedBackdrop);
if (!QWK::WindowChrome::isEffectSupported(effect)) {
    if (automatic) {
        backdrop_ = ZzWindowBackdrop::Automatic;
        return setSoftwareBackdrop(true);
    }
    return zzUnsupportedApplyState();
}
chrome_->setEffect(effect);
if (hasNativeHandle() && chrome_->activeEffect() != effect) {
    if (automatic) {
        backdrop_ = ZzWindowBackdrop::Automatic;
        return setSoftwareBackdrop(true);
    }
    return zzBackendFailure<ZzWindowApplyState>(
        ZzCore::ZzErrorCode::Backend,
        QStringLiteral("QWindowKit failed to update the window backdrop"));
}
```

非 Automatic 的 `backdrop_` 保存解析后的值，Automatic 保存 Automatic。原生句柄不存在时返回 Deferred。

- [ ] **步骤 3：使用 2.0 能力查询**

`SystemMenu` 使用 `isFeatureSupported(SystemMenu)`，`NativeSystemButtons` 使用 `isFeatureSupported(NativeButtons)`，Blur、Acrylic、Mica、MicaAlt 使用 `isEffectSupported()`。SnapLayout 继续要求 Windows 11 原生后端。`showSystemMenu()` 在能力缺失时返回 Unsupported，否则调用 `chrome_->showSystemMenu(globalPosition)`。

- [ ] **步骤 4：迁移应用级配色**

Windows 和 macOS 的 Light/Dark 调用 `QGuiApplication::styleHints()->setColorScheme()`，System 调用 `unsetColorScheme()`；根据 `hasNativeHandle()` 返回 Applied 或 Deferred。公开注释明确配色作用于整个应用，多窗口保持一致。强制 Qt 后端和其他平台保持 Unsupported。

- [ ] **步骤 5：保留置顶保护并运行窗口回归**

将剩余 `agent_` 引用改为 `chrome_`，保留 `ZzWindowsTopmostStyleGuard`、原生 `SetWindowPos`、X11 `_NET_WM_STATE_ABOVE` 和 Qt 标志缓存同步。

```bash
cmake --build build/qwindowkit-2-0-sync/qt612 --target ZzWindowKitLifecycleTest ZzWindowKitChromeIntegrationTest ZzWindowAgentTest --parallel 2
ctest --test-dir build/qwindowkit-2-0-sync/qt612 --output-on-failure -R '^windowkit\.'
```

预期：WindowKit 全部测试通过，Automatic、None、生命周期、置顶和角色用例无失败。

### 任务 7：更新 CI、Qt 证据和第三方记录

**文件：**
- 修改：`.github/workflows/ci.yml:14`
- 修改：`tests/Platform/ZzGitHubActionsContract.cmake:40`
- 修改：`docs/third-party/qwindowkit-vendor.json`
- 修改：`docs/third-party/reviews/qwindowkit-source-verification.json`
- 修改：`docs/third-party/release-evidence.json`
- 修改：`docs/third-party/PROVENANCE_AUDIT_ZH.md`
- 修改：`docs/third-party/THIRD_PARTY_NOTICES.md`
- 修改：`docs/third-party/RELEASE_BLOCKERS_ZH.md`

- [ ] **步骤 1：固定 CI 到 Qt 6.12.0**

将 workflow 的 `QT_VERSION` 及 `ZzGitHubActionsContract` 的必需字符串改为固定值 `6.12.0`，不得保留 6.8.3。运行：

```bash
cmake -DZZ_SOURCE_DIR="$PWD" -DZZ_TEST_ROOT="$PWD/build/qwindowkit-2-0-sync/contracts/github-actions" -P tests/Platform/ZzGitHubActionsContract.cmake
```

预期：契约通过；CI 的四个平台任务都引用同一个 `env.QT_VERSION`。

- [ ] **步骤 2：更新 QWindowKit 和 Qt 来源清单**

`qwindowkit-vendor.json` 写入 declaredVersion 2.0.0、固定提交、2026-12-25 导入日期、步骤 1 的归档摘要、实际本地补丁和新增许可证。`release-evidence.json` 同步 QWindowKit 提交、归档路径与摘要、审核文件摘要，以及 Qt 6.12.0 路径；`windeployqtDerivedWork.removedByUpstreamCommit` 与新固定提交保持一致。

Qt 五个许可证从 `https://raw.githubusercontent.com/qt/qt5/v6.12.0/LICENSES/<name>` 下载到 `build/qwindowkit-2-0-sync/qt-licenses/`，用 `sha256sum` 计算并写入清单，不沿用 6.8.3 路径。

- [ ] **步骤 3：准备并校验发布证据**

```bash
mkdir -p build/qwindowkit-2-0-sync/evidence
cmake -DZZ_OUTPUT_DIR="$PWD/build/qwindowkit-2-0-sync/evidence" -P scripts/package/PrepareReleaseEvidence.cmake
sha256sum docs/third-party/reviews/qwindowkit-source-verification.json
```

预期：所有 manifest 锁定文件下载和摘要验证成功；审核文件摘要与 `release-evidence.json` 一致，历史人工审核 SHA-256 不变。

- [ ] **步骤 4：更新说明和验证矩阵**

在来源说明和第三方通知中记录 2.0 架构、Qt 6.9 最低版本、Qt 6.12.0 发布工具链、静态 SDK 边界及 AC-10／AC-11 状态。验证矩阵只写入实际执行结果，Windows 标记待用户原生验收，真实 Wayland 和 macOS 按实际环境标记。

### 任务 8：执行完整构建、测试和 SDK 验收

**文件：**
- 证据：`build/qwindowkit-2-0-sync/*.log`
- 修改：`docs/third-party/qwindowkit-vendor.json`
- 修改：`docs/third-party/PROVENANCE_AUDIT_ZH.md`
- 修改：`docs/superpowers/plans/2026-12-25-qwindowkit-2-0-upgrade.md`

- [ ] **步骤 1：Qt 6.12 构建和定向 CTest**

```bash
cmake --build build/qwindowkit-2-0-sync/qt612 --parallel 2 2>&1 | tee build/qwindowkit-2-0-sync/qt612-build.log
ctest --test-dir build/qwindowkit-2-0-sync/qt612 --output-on-failure -j2 -E '^fluent\.screenshot-(100|125|150|200)$' 2>&1 | tee build/qwindowkit-2-0-sync/qt612-tests.log
```

预期：两个命令退出码均为 0，全部必需定向测试执行并通过；任何缺失目标先补建，Not Run 不计为通过。升级前主工作区与隔离区的 Qt 6.12 基线均有 4 项 Fluent 截图失败，Qt 6.11 四档均通过；该既有问题单列，不修改基线或阈值。

- [ ] **步骤 2：Qt 6.11 全量回归**

使用 `/home/zz/Qt/6.11.1/gcc_64` 配置独立的 `build/qwindowkit-2-0-sync/qt611`，完成全部目标构建并运行：

```bash
ctest --test-dir build/qwindowkit-2-0-sync/qt611 --output-on-failure -j2
```

预期：配置、构建和测试退出码均为 0，全套测试实际执行并通过。

- [ ] **步骤 3：X11 生命周期和示例烟测**

在可用 Xvfb 下以 `QT_QPA_PLATFORM=xcb` 分别运行 Qt 6.12 和 6.11 的 `ZzWindowKitLifecycleTest`、`ZzWindowKitChromeIntegrationTest` 与窗口示例。记录显示服务器、Qt 版本和退出码；真实 Wayland 不可用则明确记录未验证。

- [ ] **步骤 4：共享和静态 SDK 验收**

共享构建执行 `install.consumer` 和 `platform.package-relocation`。另以 `BUILD_SHARED_LIBS=OFF` 配置 `build/qwindowkit-2-0-sync/static`，构建、安装到两个不同前缀，运行全部 InstallConsumer 公共头目标和 Core/GUI 消费者。比较安装前后文件清单，检查消费者不引用 QWindowKit 源码、头文件、源码树或构建树。

- [ ] **步骤 5：最终静态检查与证据回写**

```bash
git diff --check
git status --short
```

预期：无空白错误，无构建产物进入版本控制。将测试数量、日志路径、安装树差异、平台限制和 Windows 待验收状态写回来源记录及本计划。Windows 原生通过前不将 AC-10 标记完成。

### 任务 9：转回最终变更并清理隔离区

**文件：**
- 修改：主工作区中的全部最终源码与文档
- 删除：`.worktrees/qwindowkit-2-0/` 和 `feature/qwindowkit-2-0` 临时分支
- 删除：主工作区 `build/qwindowkit-upstream-sync/` 及本次最终验证构建目录

- [ ] **步骤 1：导出并核对全部变更**

在隔离区生成 `git diff --binary` 补丁，并用 `git ls-files --others --exclude-standard` 保存全部新源码和文档。主工作区先执行 `git apply --check`，再应用补丁并复制新文件。逐文件比较主工作区与隔离区的受控变更及新文件摘要，确认没有只存在于隔离区的交付内容。

- [ ] **步骤 2：删除隔离区和临时上游副本**

用户已明确要求完成后清理。确认变更已转回后执行：

```bash
git worktree remove --force .worktrees/qwindowkit-2-0
git worktree prune
git branch -D feature/qwindowkit-2-0
cmake -E rm -rf build/qwindowkit-upstream-sync
```

预期：`git worktree list` 不再包含 `qwindowkit-2-0`，临时分支不存在，主工作区保留全部最终源码和文档。

- [ ] **步骤 3：在主工作区验证交付物并清理构建目录**

使用主工作区源码执行最终配置、构建和定向验收。必要的小型日志保存在 `build/qwindowkit-2-0-evidence/`，删除对象文件、库、可执行文件、临时 SDK 和最终验证构建目录。最后执行 `git status --short` 和磁盘目录检查，确认无本次隔离区或大型临时构建树残留。

## 计划自检

- 规格覆盖：任务 1 对应 AC-01；任务 2、7 对应 AC-02；任务 3 至 5 对应 AC-03；任务 4、6 对应 AC-04；任务 6 对应 AC-05、AC-06；任务 8 对应 AC-07 至 AC-09；AC-10、AC-11 在任务 7、8 保留真实验证边界。
- 类型一致性：`chrome_` 始终为 `QPointer<QWK::WidgetChrome>`；`configuredWidgets_` 始终为 `QList<QPointer<QWidget>>`；效果类型为 `QWK::WindowChrome::Effect`；公开返回类型保持 `ZzCore::ZzResult`。
- 占位符：实现路径、固定提交、测试断言和命令均已给出；未决内容仅限实测产生的哈希、测试数量和平台结果，由对应命令生成并核对。
