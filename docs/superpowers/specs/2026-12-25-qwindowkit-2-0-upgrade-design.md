# QWindowKit 2.0 同步与适配设计

## 背景

项目当前将 QWindowKit 1.6.0.0 的 `28d474f225fda46e5455e9bc1a4090db3cac0b8a` 快照直接纳入 `ZzThirdParty/qwindowkit`，仅在 `cmake/SyncHeaders.cmake` 保留 Windows 长路径补丁。`ZzWindowKit` 通过静态 Core 和 Widgets 库封装 `WidgetWindowAgent`，对上层提供窗口角色、原生材质、配色、置顶和系统菜单能力。

上游 `main` 已回到 1.5.1.0，其唯一新增 Win32 修改已包含在当前快照中。`archive/main-3a5e279` 延续 1.x，`2.0` 在该历史之上提供 `WindowChrome` 架构、角色默认动作、效果状态、生命周期修复和新增平台能力。项目选择固定到 2.0 分支的 `1f7bba04f24b85a10efa26683f92a1f5067795e1`，以获得完整功能收益。

## 目标

- 同步固定提交的完整上游树，保留来源、许可证和本地补丁的可审核性。
- 使用 `WidgetChrome` 和 `WindowChrome` 完成私有后端迁移，保持 `ZzWindowAgent` 公开接口稳定。
- 使用上游系统按钮默认动作、键盘行为、命中测试和原生句柄重建能力。
- 保留项目现有的软件 Backdrop 回退、置顶几何保护、静态 SDK 封装和多窗口行为。
- 将最低 Qt 版本提升至 6.9，并将持续集成及发布工具链固定到 Qt 6.12.0。
- 建立可重复的 Linux、构建、分发和 Windows 原生验收标准。

## 上游同步

### 固定来源

上游地址为 `https://github.com/stdware/qwindowkit.git`，固定提交为 `1f7bba04f24b85a10efa26683f92a1f5067795e1`。下载该提交的 codeload 归档，记录 SHA-256，并逐文件比较归档与 Git checkout。Vendor 树不包含 Git 元数据。

同步范围包括新增、修改、重命名和删除的受版本控制文件。重点检查 `WindowAgent` 移除、`WindowChrome` 和后端拆分、公共头安装边界、静态资源初始化、构建选项以及 `LICENSES/FramelessHelper-MIT.txt`。

### 本地补丁

先对未修改的 2.0 `cmake/SyncHeaders.cmake` 执行现有 Windows 长路径契约。契约通过时不迁移旧补丁；契约失败时只迁移仍缺少的规范化绝对路径保护，并分别保存上游失败和迁移后通过的结果。GCC 15 对 `WindowChromeWatcher` 的安全栈生命周期产生 `dangling-pointer` 误报时，只在指针赋值处局部抑制该诊断，保留 `qScopeGuard` 恢复约束，并运行上游 Core/Widgets 单元测试。其他项目适配保留在 vendor 树外。

### 来源记录

更新 `docs/third-party/qwindowkit-vendor.json`、`release-evidence.json`、`reviews/qwindowkit-source-verification.json`、来源说明和第三方通知。记录固定提交、归档摘要、实际本地补丁、子模块状态、Qt 验证矩阵和平台验证边界。历史人工签署记录保持原字节。

## 构建与 Qt 版本

根项目和包配置的最低 Qt 版本调整为 6.9，C++20 保持不变。持续集成和发布环境使用 Qt 6.12.0，Qt 源码证据、许可证摘要、构建信息和产物元数据同步更新。

`ZzWindowKit/CMakeLists.txt` 使用以下边界：

- `QWINDOWKIT_BUILD_STATIC=ON`。
- `QWINDOWKIT_BUILD_WIDGETS=ON`。
- `QWINDOWKIT_BUILD_QUICK=OFF`。
- `QWINDOWKIT_BUILD_EXAMPLES=OFF`。
- `QWINDOWKIT_BUILD_DOCUMENTATIONS=OFF`。
- `QWINDOWKIT_INSTALL=OFF`。
- `QWINDOWKIT_FORCE_QT_BACKEND` 接管原 `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT`。
- 删除 `QWINDOWKIT_ENABLE_STYLE_AGENT`，Designer 插件保持关闭。

配置阶段继续检查目标存在性、静态库类型和选项冲突。Qt Core、Gui、Widgets 私有开发文件必须与所选 Qt 次版本匹配。共享和静态 SDK 均不得向消费者暴露 QWindowKit 公共头文件、源码路径或额外运行时库。

## 后端迁移

### 生命周期与所有权

`ZzQWindowKitBackend` 使用 `QPointer<QWK::WidgetChrome>` 跟踪由宿主窗口拥有的对象。`WidgetChrome::of()` 返回空指针时返回后端错误。代理先于窗口销毁时立即释放窗口外框；窗口先销毁时通过 `QPointer` 失效，不重复释放。软件 Backdrop 的既有所有权和诊断计数保持一致。

原生句柄重建后由 QWindowKit 恢复设置。项目后端不重复创建窗口外框，公开代理状态仍只在宿主 `QWidget` 销毁时转为 `Invalidated`。

### 角色配置

角色映射如下：

| 项目配置 | QWindowKit 2.0 角色 |
|---|---|
| `titleBar` | `Caption` |
| `windowIcon` | `WindowIcon` |
| `minimizeButton` | `Minimize` |
| `maximizeButton` | `Maximize` |
| `closeButton` | `Close` |
| `interactiveWidgets` | `Interactive` |

后端保存上一次配置的弱引用。完整重配时先清除旧控件角色，再设置新角色，避免已替换标题栏继续参与命中测试。销毁控件通过弱引用跳过。

最小化、最大化、关闭和窗口图标使用上游默认动作。`ZzApplicationWindow`、`ZzAuxiliaryWindowChrome` 和 `ZzWindowKitDemo` 删除对应的重复窗口操作连接，标题栏自身信号保留给非 QWindowKit 使用方。置顶按钮仍属于 `Interactive`，由项目现有状态与错误处理路径管理。

### Backdrop

`ZzWindowBackdrop` 与 `WindowChrome::Effect` 建立一一映射。每次请求使用单一强类型效果，不再依次写入多个字符串属性。

原生句柄不存在时保存请求并返回 `Deferred`。原生句柄存在时通过 `activeEffect()` 确认实际效果：匹配请求时返回 `Applied`，明确不支持时返回 `Unsupported`，应用失败时返回后端错误。`Automatic` 沿用 Windows 11 Mica、Windows 10 Blur、macOS Blur 的解析顺序，原生效果不可用或应用失败时启用唯一软件回退层。`None` 同时关闭原生效果和软件回退层。

### 配色

Windows 和 macOS 的显式浅色、深色请求分别调用 `QStyleHints::setColorScheme()`，`System` 调用 `unsetColorScheme()`。原生边框、材质和系统菜单跟随应用配色。该行为是应用级设置，所有窗口保持一致；公开注释明确这一作用域。强制 Qt 后端和不支持原生配色的平台继续返回 `Unsupported`。

### 置顶与系统菜单

保留 `setAlwaysOnTop(bool)` 的现有公开语义。Windows 继续同步 Qt 标志缓存和原生层级，并保留阻止 `WM_STYLECHANGING` 与多余边框重算的保护，确保普通、最大化、隐藏和重入场景中的窗口几何稳定。X11 继续提交 `_NET_WM_STATE_ABOVE`，失败时返回后端错误。

系统菜单通过 `WindowChrome::showSystemMenu()` 提交，并使用 `WindowChrome::isFeatureSupported(WindowChrome::SystemMenu)` 形成能力快照。显式调用不受自动菜单开关影响，窗口管理器拒绝请求的平台语义保持不变。

## 错误处理

参数、线程和公开状态机检查继续由 `ZzWindowAgentPrivate` 完成。后端创建失败、软件层创建失败、原生效果失败和平台调用失败返回 `ZzCore::ZzErrorCode::Backend`；能力缺失返回 `Unsupported`；原生资源尚未创建且请求可保存时返回 `Deferred`。

角色配置和效果请求不得在失败后备份状态与实际状态之间产生双重动作。默认系统按钮动作启用后，项目内不得再对同一输入连接相同的窗口操作。

## 测试设计

在现有测试体系中补充以下回归：

- 角色映射、空可选按钮、交互区域和完整重配后的旧角色清理。
- 最小化、最大化和关闭每次输入只执行一次，最大化不会立即还原。
- 窗口外框先于或后于宿主销毁，以及原生句柄重建后的设置恢复。
- 效果映射、请求效果与实际效果、Deferred、Automatic 软件回退和 None 清理。
- 应用级配色在多个窗口间保持一致。
- Windows 长路径契约在上游源码上的红绿验证。
- 共享和静态安装消费者的编译、运行、迁移与二进制依赖检查。

行为测试先在缺陷实现上确认失败，再在适配实现上确认通过。现有截图基线和性能阈值保持不变。

## 验收标准

### AC-01 来源完整性

固定提交和 codeload 归档摘要已记录，Git checkout 与归档逐文件一致。Vendor 树除已登记本地补丁外与固定提交逐文件一致；新增、删除和重命名均已同步，许可证完整，历史人工审核文件未改变。

### AC-02 配置与构建

Qt 6.12.0 的全新共享 Release 构建成功，构建命令退出码为 0。另一套 Qt 6.9+ 环境完成窗口相关目标构建。最低版本、CI、发布证据和实际工具链一致，旧构建目录中的缓存选项不会造成静默错配。

### AC-03 角色与交互

标题栏拖动、交互控件输入、窗口图标、最小化、最大化、还原和关闭均符合角色契约。每次点击只触发一个窗口动作，标题栏完整重配后旧控件不再生效。应用、辅助窗口和 WindowKitDemo 均通过对应自动化或烟测。

### AC-04 生命周期与多窗口

现有 `ZzWindowKitLifecycleTest`、多窗口隔离、工作区窗口协调和导航测试全部通过。两种销毁顺序无崩溃、双重释放或诊断计数泄漏，原生句柄重建后角色与材质设置保持。

### AC-05 Backdrop 与配色

支持的原生效果返回 `Applied` 且 `activeEffect()` 与请求一致，未创建原生句柄时返回 `Deferred`，不支持时返回 `Unsupported`。Automatic 失败回退只创建一个软件层，None 清理全部效果。显式配色和 System 恢复符合应用级作用域。

### AC-06 置顶与系统菜单

现有置顶回归全部通过，重复置顶和取消置顶不重建原生句柄，不改变最大化状态、窗口几何或普通几何。支持的平台成功提交系统菜单请求，不支持的平台返回明确错误。

### AC-07 自动化回归

Qt 6.11.1 全套 CTest 通过，所有必需测试均实际执行，跳过项按平台或能力逐项核对。Qt 6.12.0 的 WindowKit、PureTools 窗口、多窗口、Example、架构、安装和非截图测试通过。Qt 6.12.0 的 4 项 Fluent 截图测试在升级前的主工作区同样失败，而 Qt 6.11.1 四档截图全部通过；该既有基线兼容问题单独记录，不修改截图基线或阈值。`git diff --check`、架构审计、文档链接检查和发布静态契约通过。

### AC-08 SDK 与分发

共享和静态 SDK 均完成安装、独立消费者编译运行及包迁移。安装文件集合与批准基线逐项比较，所有差异均能归因于 Qt 或 QWindowKit 升级。消费者不需要 QWindowKit 源码或头文件，最终产物不包含名为 QWindowKit 的独立运行时库，不引用源码树或构建树路径。

### AC-09 Linux 实机行为

X11/Xvfb 下的窗口生命周期、示例启动、标题栏输入、置顶和系统菜单烟测通过。真实 Wayland 会话若不可用，记录为未验证，不以 X11 结果替代。

### AC-10 Windows 原生验收

Windows 原生验收由用户后续执行，通过前在验证矩阵中标记为待验收。最低环境为 Windows 10 1809、Qt 6.9+ 和匹配工具链，发布验收使用 Windows 10/11、Qt 6.12.0 与 MSVC 2022。

Windows 验收清单：

| 领域 | 通过条件 |
|---|---|
| 原生构建 | MSVC 2022 共享和静态目标编译、链接成功，CTest 无编译缺失导致的 Not Run |
| 标题栏 | 空白区域拖动、双击最大化或还原、交互控件输入和 Snap Layout 悬停均正常 |
| 单次动作 | 最小化、最大化、还原、关闭和图标菜单每次输入只执行一次，无双触发 |
| 置顶 | 普通与最大化窗口反复置顶、取消置顶、隐藏后恢复及重入最大化均保持客户区、窗口几何和原生边框 |
| 边框与高 DPI | Windows 10 上边框、Windows 11 圆角与细边框完整，100%、150%、200% 缩放及多显示器移动无断线或漂移 |
| Backdrop | Blur、Acrylic、Mica、Mica Alt、None 和 Automatic 的实际状态正确，失败回退与浅色、深色切换正常 |
| 系统菜单 | 图标、标题栏右键和 Alt+Space 均可用，键盘导航仅一个高亮项，菜单内容完整 |
| 生命周期 | 原生句柄重建、两种销毁顺序和多窗口压力测试无崩溃、无效回调或状态丢失 |
| SDK | 共享和静态安装消费者及包迁移通过，二进制依赖和路径审计通过 |

Windows 验收证据包含操作系统版本、Qt 与编译器版本、构建和测试日志、原生交互结果以及未通过项。Linux 自动化结果不作为 Windows 原生通过依据。

### AC-11 macOS 验证边界

macOS 原生构建、Liquid Glass、原生按钮、全屏和窗口菜单独立记录。未执行原生环境时标记为未验证，不以静态检查或 Linux 结果代替。

## 完成定义

代码、构建适配、来源记录和 AC-01 至 AC-09 中当前环境可执行的项目全部完成并留有证据。Windows 按 AC-10 由用户后续验收，macOS 按 AC-11 标记真实状态。构建日志和临时上游副本仅保存在忽略的构建目录，不纳入版本控制。
