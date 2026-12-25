# QWindowKit 与 Qt 派生代码来源核对

## 当前快照：2026-12-25

本次从 `28d474f225fda46e5455e9bc1a4090db3cac0b8a` 更新到上游 2.0 分支提交 `1f7bba04f24b85a10efa26683f92a1f5067795e1`，声明版本为 2.0.0.0（未发布开发版本）。固定归档 SHA-256 为 `241ad95e0f3723e95b042f14c8609ec364ed5609e69fc23ea84cedfabb397652`。归档与独立 Git checkout 的全部 362 个文件逐字节一致；vendor 文件集合相同，只包含下述两个已登记补丁。

`cmake/SyncHeaders.cmake` 继续保留 Windows 长路径保护，上游原版先通过现有契约复现失败，迁移后通过。`src/core/windowchromewatcher.cpp` 将 `std::exchange` 展开为等价赋值，并只在栈命中记录指针赋值处抑制 GCC 15 的 `dangling-pointer` 误报；`qScopeGuard` 在栈帧结束前恢复成员指针，原有嵌套事件生命周期不变。两个补丁的上游和本地摘要均记录在来源 JSON。

QWindowKit 2.0 以 `WidgetChrome` 和 `WindowChrome` 取代窗口代理。项目私有后端使用角色默认动作、强类型效果、实际效果状态和应用级配色，保留软件 Backdrop 回退与 Windows 最大化置顶保护。QWindowKit 仍为私有静态后端，不向 SDK 暴露上游头或 CMake package。最低 Qt 版本为 6.9，持续集成与发布工具链固定为 Qt 6.12.0。

来源和发布证据已固定到本次提交。qmsetup/stdcorelib 及其派生构建工具在当前快照中仍不存在；manifest 的 `removedByUpstreamCommit` 标识当前核对的无依赖快照。历史具名审核按原字节保留，不声明新的人工签署。

本次验证范围见 `qwindowkit-vendor.json` 的 `validatedMatrix`，日志保存在 `build/qwindowkit-2-0-evidence/`。Qt 6.12.0 shared Release 的 278 项定向 CTest、Qt 6.12.0 static 的安装消费者与包迁移，以及上游 QWindowKit 的 17 项单元测试全部通过。两版 Qt 的最终窗口回归均为 24/24，X11 生命周期、角色交互和 WindowKitDemo 烟测通过。共享和静态安装文件集合分别保持 221 和 210 个，比较结果无新增或缺失。

Qt 6.11.1 全量 CTest 为 278/282，通过项包括安装消费者、包迁移和全部窗口测试。四个 Fluent 截图 DPR 测试在干净 `HEAD` 的全新构建中以相同比例失败，证明其为升级前已存在的构建／基线问题；旧参考构建通过相同测试，因此未修改截图基线或门限。正式发布证据、Qt 6.12.0 许可证摘要和安装许可证审计通过。Windows 原生验收由用户后续执行；macOS 原生运行和真实 Wayland 会话没有对应环境结果时保持未验证。

## 历史快照：2026-12-04

本次从 `2072958b04820e9e7629f6c40068dee0ce0e9915` 更新到上游 main 提交 `28d474f225fda46e5455e9bc1a4090db3cac0b8a`，声明版本为 1.6.0.0（未发布开发版本）。固定归档 SHA-256 为 `86ae7af093ae1217901b402b40b93a36acb36f4b304fef3aaa049cc22e6206fd`。归档与独立 Git checkout 的全部 239 个文件逐字节一致；vendor 文件集合相同，唯一差异仍是已登记的 `cmake/SyncHeaders.cmake` Windows 长路径补丁，补丁及其前后摘要未变。

上游包含 Windows 原生消息重入和标题栏命中测试修复、macOS 窗口布局修复，以及 X11／Wayland 上下文调整。项目按先设置标题栏、后注册系统按钮和可点击控件的顺序接入，符合新版要求。框架自身的 Windows 最大化置顶保护保留；QWindowKit 仍为私有静态后端，不向 SDK 暴露上游头或 CMake package。

来源和发布证据已固定到本次提交。qmsetup/stdcorelib 及其派生构建工具在当前快照中仍不存在；manifest 的 `removedByUpstreamCommit` 标识当前核对的无依赖快照，实际移除历史见 2026-11-09 记录。历史具名审核按原字节保留，不声明新的人工签署。

本次验证范围见 `qwindowkit-vendor.json` 的 `validatedMatrix`，日志保存在 `build/qwindowkit-sync-20261204/`。下列历史矩阵不代表当前版本的验证结果。Windows、macOS 原生运行和真实 Wayland 会话仍需对应环境验收。

Linux / GCC 15.2 / Qt 6.8.3 shared Release 的全部 280 项 CTest 通过；Qt 6.12.0 shared Release 的 125 项针对性检查与 X11 生命周期测试通过。Qt 6.8.3 static Release 完成构建、安装迁移、公共头文件编译及两个消费者程序验证，未声明完整静态测试矩阵。共享和静态安装文件集合分别保持 221 和 210 个；源码归档、发布证据和实际安装许可证审计通过。首次 Qt 6.8 测试中，源码树内的 Qt SDK 路径触发二进制路径门禁；将同一 SDK 复制到源码树外后重新构建，完整测试通过，门禁规则未放宽。

## 历史快照：2026-11-09

本次将 QWindowKit 从 `5626b3ae5f22508d77361495f589abedb39c2ee4` 同步到查询时的 main
HEAD `2072958b04820e9e7629f6c40068dee0ce0e9915`，声明版本仍为 1.5.1.0。
固定 codeload 归档 SHA-256 为
`82cf5292b7f39729f2d40f63cee340dd77aea3c402d04df735c23b76f98c822c`。
归档与 Git checkout 的全部 157 个文件逐字节一致；展开后的 vendor 文件集合一致，
仅下面登记的兼容补丁有内容差异，未将上游移动分支作为构建期下载来源。

上游移除 qmsetup 及其 stdcorelib 子模块，改用仓库内 CMake 工具处理头同步、目标、
配置、安装和平台资源。Widgets/Core 运行时代码未变，Quick 仅整理版本分支括号；
项目继续关闭 Quick 和 style agent，静态后端仍私有链接，不向 SDK 暴露 QWK 头或目标。

### Windows 长路径补丁迁移

原 `b80a5d2` 对 qmsetup incsync 的修复随旧工具移除，等价保护迁移到
`ZzThirdParty/qwindowkit/cmake/SyncHeaders.cmake`：Windows 的未规范化引用拼接长度
达到 240 字符时，改用规范化绝对源路径，避免 `..` 导致 MSVC 打不开实际较短的头文件。
其他平台继续生成相对引用。同步及补丁代码提交为 `e6bff10`。

- 上游文件 SHA-256：`8670e232231090f48864e9daa55f5bd81cfddaf71dbd18cba5277137d3748571`。
- 本地文件 SHA-256：`4e94e9698a921ca75598a5a8e0cb86a6ee427330d79e5ecda61ae6ce3407d543`。
- 回归执行真实 CMake 头生成函数，覆盖公有／私有头、style 排除、陈旧头清理、
  无关生成文件保留及 Windows 分支长路径；先复现失败再验证通过。
  Linux 上的 Windows 分支模拟不替代 Windows 原生编译或窗口验收。

### 来源与分发记录

`qwindowkit-vendor.json` 和 `reviews/qwindowkit-source-verification.json` 固定新提交、
归档、唯一补丁和空子模块列表。qmsetup/stdcorelib 及其 Qt 5.15.2 派生构建工具已从
源码移除，安装和运行包不再引用它们的许可证路径。
`release-evidence.json` 使用显式 removed 状态，检查移除提交、源码缺席、子模块声明及
历史审核摘要；原 present 校验仍保留，负例防止用状态字段掩盖残留源码。
历史人工审核和 `windeployqt-source-verification.json` 原字节保留，继续作为历史证据安装，
不声明原审核人为本次同步重新签署。正式安装仍拒绝 `qmcorecmd`。

重新准备当前归档与 Qt 运行库许可证（使用新的空目录）：

```bash
mkdir -p build/provenance-audit/current-evidence
cmake -DZZ_OUTPUT_DIR="$PWD/build/provenance-audit/current-evidence" \
  -P scripts/package/PrepareReleaseEvidence.cmake
```

脚本从 manifest 读取固定提交并校验下载摘要；removed 状态不再下载 Qt 5.15.2
派生工具源码。本次日志位于 `build/qwindowkit-sync-20261109/`，完成步骤与真实平台
范围见[同步计划及验收](../superpowers/plans/2026-11-09-qwindowkit-upstream-sync.md)。
Linux 的 Qt 6.11 Debug、Qt 6.8 Release、X11 和 sanitizer 自动化结果不能推导
Windows／macOS 原生验收；后两者仅有构建脚本与打包契约检查。

## 历史快照：2026-10-21

以下为旧依赖仍存在时的记录；其中路径、安装范围和验证矩阵不代表当前快照。

2026-10-16 的技术核对确认以下三个固定归档与当时仓库受版本控制的源码逐字节一致。子模块在 vendor 目录中展开，`.gitmodules` 文件保留；比较时排除展开的子模块目录和本机 `.git` 元数据。

当前快照额外保留提交 `b80a5d2` 的一处本地补丁：`qmsetup/src/corecmd/commands/incsync.cpp` 在 Windows 上为接近 MAX_PATH 的转发头引用生成规范化绝对路径，避免 MSVC 打不开头文件。2026-10-21 已将该文件与摘要验证通过的 qmsetup 归档比较，唯一差异为上述补丁。原文件 SHA-256 为 `31befddc251e2028f0949e6c65e4a58f561baa990b4d734433984f30989fad9b`，补丁后为 `b4dffe5543e92b5337a64dedad69628454a0f2ade0d1962c6c85abe1b8c94345`；两份来源 JSON 已登记，不再将当前源码描述为全部未经修改。

| 项目 | 固定 commit | codeload 归档 SHA-256 |
|---|---|---|
| QWindowKit 1.5.1.0 | `5626b3ae5f22508d77361495f589abedb39c2ee4` | `c649e6bfa1e450e79f08372cc24f40d49ce0137ab3e7ed8f76781fc6a9f2c496` |
| qmsetup 1.1.2.0 | `f9cb0153a9dc913b7b8226451cd6760ed83b6ce8` | `75e8790303479edce30337a8ededc75c8e3be47c4e9d528b5d3001aa546eb2a3` |
| stdcorelib 0.2.1.0 | `2fbefa9b152451d9621bf71bb1dfc8f98f8d2120` | `96fe7b6a3f41ad7c4e0d9dc8233a165a37932f3ebbd25d81037ee29317a026f9` |

stdcorelib 替代旧 syscmdline。运行包和 SDK 安装均复制 `qmsetup/src/stdcorelib/LICENSE`，目标名称为 `stdcorelib-LICENSE`。qmsetup 与 stdcorelib 只参与构建，不作为框架运行库安装。

Qt 派生文件现为 `ZzThirdParty/qwindowkit/qmsetup/src/corecmd/utils/utils_win.cpp`，SHA-256 为 `729c2b7cfdf337aa7026081cd8d9dd454f54298575e45bcf8521d74e003fc0fc`。将迁移前后文件中的 `WindowsDeployQt` namespace 单独比较，只有三个错误文本调用从 `winErrorMessage` 改为 `stdc::windows::systemError`。完整文件有其他构建工具调整，manifest 必须锁定新摘要。原 Qt 来源、许可证表达式和不安装构建工具的限制继续保留。

来源记录见 `qwindowkit-vendor.json`、`release-evidence.json`、`reviews/qwindowkit-source-verification.json` 和 `reviews/windeployqt-source-verification.json`。技术核对记录的 reviewer 明确为 Codex，不改写下文历史人工审核，不表示 Jackfahdin 为新快照重新签署了审核。原审核 JSON 保持原字节不变，随安装包一并保留。

最新验证矩阵只记录已实跑的 Linux / GCC / Qt 6.11.1 shared Debug，不沿用旧快照的 Clang、static、LTO 或 Sanitizer 结论。

旧归档身份保留在上表及 Git 历史中；当前下载脚本只准备最新 manifest 所列证据。

## 历史审计边界：2026-08-05

本文记录 2026-08-05 完成的技术核对，只证明可由 Git 历史、逐文件比较和 SHA-256 复现的事实。本文不是法律意见，也不代替发布 manifest 要求的具名来源审核、再分发审核或项目所有者批准记录。

未跟踪的证据根目录约定为 `build/provenance-audit/evidence`。正式发布配置必须通过绝对路径 `ZZ_RELEASE_EVIDENCE_ROOT` 指向该目录或包含相同字节的受控目录。

## 历史 QWindowKit 快照

当时的 `ZzThirdParty/qwindowkit` 与以下上游身份匹配；以下命令仅用于复核旧快照：

| 项目 | 固定值 |
|---|---|
| 上游 | `https://github.com/stdware/qwindowkit.git` |
| QWindowKit commit | `2813c1f810cb3fb1999a14ad524124562081f2c2` |
| qmsetup commit | `bd2ce397ee1400e4a72d3ed8ce6b6baed24baeb4` |
| syscmdline commit | `0c9f3de8b11bd2f33b03bea5521bf446af4ead69` |
| GitHub 归档 SHA-256 | `cd0d3ad3c94ce5c0965337f2e59262613d684f46d6ce0c45613726e751d3d90c` |

逐目录比较只有两个布局差异：vendor 目录展开了 submodule 内容，并省略 QWindowKit 根目录和 qmsetup 目录中的 `.gitmodules`。除此之外，QWindowKit、qmsetup 和 syscmdline 的受版本控制文件与上述三个 commit 逐字节一致。该布局转换记录在 `qwindowkit-vendor.json` 的 `localPatches`，不能把它误写为完全未变更的 Git checkout。

复核命令：

```bash
git clone --recurse-submodules https://github.com/stdware/qwindowkit.git \
  build/provenance-audit/upstream-qwindowkit
git -C build/provenance-audit/upstream-qwindowkit checkout --detach \
  2813c1f810cb3fb1999a14ad524124562081f2c2
git -C build/provenance-audit/upstream-qwindowkit submodule update \
  --init --recursive
git -C build/provenance-audit/upstream-qwindowkit submodule status \
  --recursive
diff -qr --exclude=.git ZzThirdParty/qwindowkit \
  build/provenance-audit/upstream-qwindowkit
```

预期 `diff` 只报告两个 `.gitmodules` 文件仅存在于上游 checkout。归档必须从固定 commit 下载，不能使用会移动的分支名称：

```bash
curl --fail --location \
  --output build/provenance-audit/evidence/qwindowkit/qwindowkit-2813c1f810cb3fb1999a14ad524124562081f2c2.tar.gz \
  https://github.com/stdware/qwindowkit/archive/2813c1f810cb3fb1999a14ad524124562081f2c2.tar.gz
sha256sum build/provenance-audit/evidence/qwindowkit/qwindowkit-2813c1f810cb3fb1999a14ad524124562081f2c2.tar.gz
```

## 历史 Qt 5.15.2 派生代码

qmsetup 文件 `ZzThirdParty/qwindowkit/qmsetup/src/corecmd/utils_win.cpp` 第 245 行起明确注明修改自 `windeployqt 5.15.2`。对应 Qt 标签为 `v5.15.2`，解引用后的 qttools commit 是 `cc52debd905e0ed061290d6fd00a5f1ab67478a5`，实际源文件路径是 `qttools/src/shared/winutils/utils.cpp`。

Qt 原文件头声明 GPLv3 加 `LICENSE.GPL3-EXCEPT` 中的 Qt GPL Exception。派生代码把 Qt 类型改写为标准库类型并裁剪为 PE 依赖解析逻辑，但这些修改不构成将该代码自动改为 MIT 的依据。发布前必须由具名审核人确认适用义务并签署 manifest 要求的 `approved` 再分发记录。

| 文件 | SHA-256 |
|---|---|
| Qt 5.15.2 `src/shared/winutils/utils.cpp` | `6620d8eccfa7c3be50ad6040633beecbd536f91d4358e4c891c6015a7162a1dd` |
| Qt 5.15.2 `LICENSE.GPL3-EXCEPT` | `0dbe024961f6ab5c52689cbd036c977975d0d0f6a67ff97762d96cb819dd5652` |
| 本地 qmsetup `utils_win.cpp` | `7009e6061c21dcfcf838960249fbc165d05adcca2b944a85d6fd2d65eb2f5957` |

复核命令：

```bash
git clone --branch v5.15.2 --depth 1 \
  https://github.com/qt/qttools.git \
  build/provenance-audit/upstream-qttools-5.15.2
git -C build/provenance-audit/upstream-qttools-5.15.2 rev-parse HEAD
sha256sum \
  build/provenance-audit/upstream-qttools-5.15.2/src/shared/winutils/utils.cpp \
  build/provenance-audit/upstream-qttools-5.15.2/LICENSE.GPL3-EXCEPT \
  ZzThirdParty/qwindowkit/qmsetup/src/corecmd/utils_win.cpp
```

## 历史结论

技术身份、上游字节和摘要已经固定，Jackfahdin 于 `2026-08-05T06:05:49Z` 签署以下记录：

- `docs/third-party/reviews/qwindowkit-provenance-review.json`：QWindowKit 来源审核结论为 `approved`。
- `docs/third-party/reviews/windeployqt-redistribution-review.json`：Qt 派生构建工具按 `GPL-3.0-only WITH Qt-GPL-exception-1.0` 审核，结论为 `approved`。

第二项批准仅适用于 vendored qmsetup 构建工具：必须保留来源和许可证通知，不得将派生片段描述为 MIT，不得把 `qmcorecmd` 或派生源码安装到 ZzPureToolsFrame 二进制包。摘要或分发范围变化后必须重新审核。
