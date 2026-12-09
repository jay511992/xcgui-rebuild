# XCGUI 独立重建交接文档



## 当前交接 · 374 个行为入口



当前公共包验收 **374/2006 个行为入口，剩余1632项行为未完成**。PE导出429项，其中55项仍待补完整行为，另有1577项尚未导出。公共Release 144/144步骤、454/454 CTest通过；实际dist新编动态及LIB链接消费者通过，原ordinal零差异。



新增XFont_CreateFromFile@905、XFont_CreateFromMem@909、XFont_CreateFromRes@910，支持真实私有字体查询、四种文本测量、默认字体和type62显示。GDI+/DWrite在96/144 DPI的普通字体及私有字形完整RGB对照通过；原生克隆、来源寿命、失败恢复和真实卸载已验证，具体条件见本轮报告。接续SVG及ZIP来源；44个ListView支撑入口及11个Table绑定/销毁入口仍待完整行为。



[正式报告](VERIFICATION-374.md) · [总计划](superpowers/plans/2026-12-02-full-function-repair.md) · [续作检查点](../.scratch/repair-20261204/progress.md) · [剩余函数](../.scratch/repair-20261204/pending-functions.csv)。



## 最新交接 · 197 / 2006



已完成下文 §9A 的四个手动 DPI 入口及五个既有窗口几何入口的非 96 路径。当前公共 Release 为 **197 已实现、1809 待实现**，39/39 步、33/33 CTest、29 件正式交付。DPI 新库 884 项检查、原件 883 项检查，854 条相同观测。严格全库门禁退出 1，缺 1809 项，197 个原序号仍不匹配。[正式验收、复验命令与产物哈希](VERIFICATION-197.md) · [本次进度](PROGRESS.md)



§9B 的首步已完成。五行不透明度、颜色与偏移实验均在独立原件和 native GDI+ 进程中出具完整像素证据，后续可据此实现并对照 7 项状态和 10 项图元。窗口线尚余边框、padding、body/layout、自动 DPI 与消息依赖，详见 §9A。先前按 193 项冻结的发布脚本仅用于其历史版本。[五行矩阵](../.scratch/xcgui-510b546b/gdiplus-matrix/REPORT.md)



## 以下为 193 项交接快照



更新时间：2026-12-01。工作区：`wks_57388098f08df7ee`。本文件交接的是**已验收 193 / 2006 的独立重建子集**，不是全库完成报告。



> 先读本文件与 [PROGRESS.md](PROGRESS.md)，再按下述证据和边界续作。用户最新要求是“写交接文档”；本轮没有启动下一批窗口或 GDI+ 业务实现。全库目标仍未完成。



## 1. 原始目标与执行边界



用户要求按 [README.md](../README.md) 完成未完成任务，以 [xcgui_recovered](../../xcgui_recovered/README.md) 中的伪代码、汇编和导出索引为只读证据，独立重建原始 XCGUI 全部 **2006 个唯一命名 PE 导出**。



最终完成条件：



1. 所有导出有真实实现和实际调用测试；不能用固定成功、空操作、占位绘制或转发原 DLL 充数。

2. `coverage.csv` 的 2006 项身份、顺序、原 ordinal 和 VA 可追溯，`not_implemented=0`。

3. 最终 DLL 的命名导出、槽位和原序号符合原表，严格全库门禁真正退出 0。

4. 正式构建、旧回归、隔离原件对照、交付目录 smoke 和保护门禁通过，差异与未验证行为如实记录。



**写入边界**：业务源码、测试、文档和交付只在 `xcgui_rebuild/`；临时构建、探针、原始日志只在获准的会话 scratch。原 `XCGUI.dll`、`XCGUI.lib`、官方 `module_xcgui.h`、`xcgui_recovered/` 全部只读。不联网、不下载、不安装，不改全局环境变量。



**指挥红线**：指挥只能调研、确定契约、派发、审查、运行验收和编写协调文档；不得直接修改业务源码。业务改动交给子智能体，派发前划清可写文件边界。



## 2. 当前真实状态



| 项目 | 已核验状态 |

|---|---|

| 台账 | **193 implemented / 1813 not_implemented**，总计 2006 个唯一名称 |

| 本轮新增 | 全部 **20 个 `XDraw_GDI_*`**；193 = 原 173 + 20 |

| 正式 Release | 公共 `build.ps1` **37/37 子命令 exit 0** |

| CTest | **32/32 通过**，旧回归未降低断言 |

| 正式交付 | `dist/x64/` **28 件**，字节数及 SHA-256 已记录 |

| 原件对照 | **171 个唯一导出**，共 **2659 条一致观测**；不是全部 193 项均已对照 |

| 本批 GDI 对照 | **937 条**非 RESULT 记录一致；原件 6798 检查、新库 6732 检查，均 0 失败 |

| 像素证据 | 79 份用例 BGRA 缓冲，每份 16384 字节，共 1,294,336 字节；原件、新库、两端 native 参考四方逐字节一致 |

| 重复像素检查 | scoped QA 每侧四轮，共 316 次全缓冲检查、5,177,344 字节；不计成额外 API 或额外唯一观测 |

| 原件与旧成果保护 | 原 DLL/LIB、官方头、6449 个 recovered 文件及旧 265/2786 测试源码保持不变 |

| 发布后复验 | ABI、覆盖台账、保护校验各 exit 0；64 个非元数据冻结输入、28 件正式产物哈希一致 |

| 交接前 live smoke | 再次运行正式 `dist/x64/xcgui_draw_gdi_test.exe`，**6732 检查、0 失败**，没有重建或执行原件 |



### 不能二进制替换原库



严格全库门禁当前仍为 **exit 1**：



```text

names=193/2006

slots=193/2006

missing=1813

extra=0

original-ordinal mismatches=193

```



这是尚未完成的事实，不能改检查器、补空导出或将子集成功当作全库成功。`XDraw_*` 共 134 项，目前实现 **28 = 8 core + 20 GDI**，剩余 106。剩余七个 `XTemp_*` 也没有完成。



## 3. 本轮交付内容和关键语义



- `src/draw_core.cpp`：20 个真实 Win32 GDI 实现，复用 HDRAW 注册/释放、画布锁和偏移模型。

- `src/exports.def`、目录工具：登记本批 20 个名字；验收后才将 `DRAW_GDI_APIS` 加入 `ORACLE_COMPARED_APIS`，151 → 171，`ALL_APIS=193`。

- `tests/draw_gdi_test.cpp`：官方声明派生的类型、20 项真实调用/导入、完整 DIB 比较、边界、状态、所有权和资源循环。

- `CMakeLists.txt`、`build.ps1`：新增正常测试和独立原件 probe，接入 `msimg32`、交付、smoke、隔离对照和 CTest；既有门禁未削弱。

- README、覆盖台账、[VERIFICATION-193.md](VERIFICATION-193.md) 和逐接口证据已发布；历史批次报告保留原文。



后续改动不可破坏的语义：



1. 五类 brush/pen/region 创建器只登记所有权，**不自动 SelectObject**。调用方借用前后自行选择和撤选；Restore/Destroy 清理库建对象，不删除调用方 DC、stock 或外部对象。

2. 普通 GDI 坐标减 HDRAW offset；**BitBlt2 的源 Y 是加 offset**，其余三坐标减。

3. AlphaBlend 用 `BYTE(alpha)` 和 `{AC_SRC_OVER, 0, alpha, 0}`，**AlphaFormat=0**，不启用源逐像素 alpha。

4. MoveToEx 的官方 `const POINT*` 实际写回原物理位置，不能因 const 签名丢掉输出。

5. Ellipse 保留 signed 反向 RECT guard，随后原样返回 Win32 BOOL。原件 RVA `0x781E8` 直接返回 EAX；不能照 Hex-Rays 的 `&&` 再归一化成 0/1。

6. 无效/错误类型/过期句柄及 NULL 防护是重建端安全扩展，不能冒称与原件 fatal 路径等价。



## 4. 已纠正的误读与未验证项



### 两条旧结论已撤回



- **空 paint 矩形裁剪**：`sub_18006FF60` 是 offset/DPI 坐标变换，没有旧报告所称的裁剪拒绝。SDK `RGBA` 为 `0xAABBGGRR`；旧首例 `RGB(255,0,0)` 的 alpha=0。旧零像素观察保留，不能再推断必须先复现 WM_PAINT。**新的不透明 GDI+ 矩阵尚未运行，17 项 GDI+ 状态/图元尚未实现。**见 [画布核证据](EVIDENCE-XDRAW-CORE.md)。

- **窗口第二对象是 body**：构造 `0x1F7100:123` 和登记 `0x2EEF0:48` 静态确认它是窗口持有的 **XBkM 背景管理对象**。既有运行观测仍为原件增量 2、新库增量 1；本轮未额外动态查询 XBkM，句柄计数和背景绘制仍不等价。旧窗口测试源码与历史报告没有被改写。见 [窗口核证据](EVIDENCE-XWND-CORE.md)。



### 明确保留的限制



- reviewer 非阻断 P3：Polygon 零/负 count 失败后，资源检查目前在 Restore 之后；未来“失败却登记新对象”的错误变种可能被清理掩盖。当前业务实现没有此错误，**不能写成该测试盲点已补齐**。

- Windows GDI 可缓存已删除 pen 的 `GetObjectType`。测试使用撤选、替代对象实现、GdiFlush、GetObjectW/GetRgnBox及固定预热后精确资源门禁；不能只看类型缓存，也不能以 fallback 清理撤销已记录失败。

- OOM 注入、悬空指针、任意调用方 HDC 并发修改、其他 OS/驱动/线程缓存配置、强制非 1 成功 Ellipse BOOL 未全面验证。

- D2D `XDraw_Create` 所需 render target、完整绘图、私有字体集合清理、ZIP/RC、控件/布局/资源等剩余家族仍未闭合。

- 已有动画调度、窗口等子集的历史差异仍有效；以各批 EVIDENCE/VERIFICATION 为准，不能把新 GDI 对照外推为全库等价。



## 5. 关键文件与证据索引



以下链接均为本地文件，不要求联网。



| 文件 | 用途 |

|---|---|

| [PROGRESS.md](PROGRESS.md) | 指挥续作入口、当前任务与文件边界；压缩后优先恢复此文件 |

| [README.md](../README.md) | 用户指定入口、193 子集说明和公共构建命令 |

| [PLAN.md](PLAN.md) / [COVERAGE.md](COVERAGE.md) / [coverage.csv](coverage.csv) | 全库路线与 2006 项逐名状态；台账仅由既有工具生成 |

| [VERIFICATION-193.md](VERIFICATION-193.md) | 正式 Release、逐产物哈希、已验证/未验证和验收清单 |

| [EVIDENCE-XDRAW-GDI.md](EVIDENCE-XDRAW-GDI.md) | 本批各接口 RVA、伪代码、所有权、输入和返回语义 |

| [原始恢复说明](../../xcgui_recovered/README.md) / [API_INDEX.md](../../xcgui_recovered/API_INDEX.md) / [FUNCTION_INDEX.tsv](../../xcgui_recovered/FUNCTION_INDEX.tsv) | 按导出名或 VA 定位只读伪代码/汇编；反编译不是原始可编译源码 |

| [正式 full 原始日志](../.scratch/xcgui-510b546b/evidence/acceptance-release-20261201-191238.log) | 37 子命令、32 CTest、正式交付 GDI 对照及保护门禁 |

| [37 步记录](../.scratch/xcgui-510b546b/evidence/acceptance-steps-verified.json) / [运行命令与路由](../.scratch/xcgui-510b546b/evidence/acceptance-latest.json) | executable、参数、exitCode 和实际 CMake 路径 |

| [正式产物及全库门禁](../.scratch/xcgui-510b546b/evidence/release-193-reconciliation.json) / [全库失败原始输出](../.scratch/xcgui-510b546b/evidence/full-gate-193.log) | 28 件 dist 哈希；1813 缺失和 193 序号不匹配 |

| [交接前发布复验](../.scratch/xcgui-510b546b/evidence/handoff-publication-verification.json) / [live dist smoke](../.scratch/xcgui-510b546b/evidence/handoff-gdi-smoke.log) | 当前元数据/保护各 exit 0、64 输入和 28 产物不变、6732 检查通过 |

| [QA STATUS](../.scratch/xcgui-510b546b/qa/STATUS.md) / [buffer 审计](../.scratch/xcgui-510b546b/qa/audit.json) | scoped 四方缓冲、20 调用/导入、边界和所有权证据 |

| [reviewer 第二轮报告](../.scratch/xcgui-510b546b/evidence/reviewer-followup-REPORT.md) | 三项 P2 已闭合，P3 非阻断盲点保留；只读审查不等于重新运行 |

| [backend STATUS](../.scratch/xcgui-510b546b/backend/STATUS.md) | 193 发布、三项元数据命令、XBkM 更正和冻结输入审计；后半历史开发检查点不作新发布依据 |

| [窗口 W1 精确契约](../.scratch/xcgui-510b546b/evidence/advisor-window-contract-REPORT.md) / [低依赖候选](../.scratch/xcgui-510b546b/evidence/explorer-REPORT.md) | 下一批方案，静态已核对但未实施；advisor 的依赖修正优先于 explorer 的简化假设 |

| [GDI+ 根因复核](../.scratch/xcgui-510b546b/evidence/advisor-REPORT.md) | 透明度假设、五行不透明矩阵与下一批 17 项建议；尚无新运行结论 |



## 6. 路径、工具链与哈希



工作目录：



```text

.

```



获准会话 scratch：



```text

.\.scratch\xcgui-510b546b

```



`PI_SCRATCH_DIR` 在原会话初始环境中没有设置，不能依赖继承或系统临时目录兜底。当前 wrapper 已明确设置它及 UTF-8/TEMP/TMP/TMPDIR，只影响任务进程。新会话先确认获准的绝对 scratch 和当前工作区，再执行。



已通过工具链：MSVC 19.44.35227.0、Windows SDK 10.0.26100.0、Windows 10.0.19045；本机 VS 内置 CMake **3.31.6-msvc6**：



```text

I:\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe

```



PATH 中另一份 `C:/Program Files/CMake\bin\cmake.exe` 4.2.1 的版本查询成功，但 configure 曾退出 `-1073740791`。不要反复试同形状失败，不要安装替代品；优先已验证的 VS 绝对路径/当前进程 PATH。MSB8029、LNK4217 及既有测试编译警告已保留，不是零警告构建。



| 文件 | SHA-256 |

|---|---|

| 原件 `XCGUI.dll` | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |

| 原件 `XCGUI.lib` | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |

| 官方 `module_xcgui.h` | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |

| 已测 `src/draw_core.cpp` | `c5465beef559d7a73a0b9eeeebfb4e537c0322e1043f1223ba0b6be39730aaf7` |

| 已测 `tests/draw_gdi_test.cpp` | `aaeb6782329278b2cca31d4f88d6be77ca4665a8aa49156bd3bef68ae07756b3` |

| 正式 `dist/x64/XCGUI_rebuilt.dll` | `c2b10aa9f62ceb08565de64ad540f87031b38196c1657ebcff608d382085b468` |

| 正式 `dist/x64/XCGUI_rebuilt.lib` | `b7e49ca54423ef3308f81ef0a937b346b8573e24b1b2b250c20a5d2244eacbce` |

| 正式 `dist/x64/xcgui_draw_gdi_test.exe` | `a4e12c7c54aa245664795bd4c57a89b249153a2f0056872b9f6266f692b91b24` |



这些哈希标识本次交付，不保证不同构建时间/路径的二进制逐字节相同。恢复树及旧测试完整基线见 [protected-inputs-before.json](../.scratch/xcgui-510b546b/evidence/protected-inputs-before.json)。



## 7. 可执行复验入口



### 只读状态与 live 包验证（已在交接前再次 exit 0）



在工作区根目录，用本轮保存的协调脚本：



```powershell

& python -B '.\xcgui_rebuild\.scratch\xcgui-510b546b\verify_publication.py'

exit $LASTEXITCODE

```



脚本设置任务级 scratch/UTF-8，检查 ABI、覆盖台账、原始保护基线、64 输入/28 产物哈希，再执行正式 dist GDI smoke；不重建、不加载原件。它针对 **193 这次交付的固定基线**，后续新批次不能拿它替代新的验收。



### 修改业务源码/构建后再运行完整 Release



```powershell

& python -B '.\xcgui_rebuild\.scratch\xcgui-510b546b\run_acceptance.py' --configuration Release

exit $LASTEXITCODE

```



该协调 wrapper 调用公共 `build.ps1`，只在本任务 PATH 前置已验证的 VS CMake，并检查构建期间源码冻结。公共脚本仍是验收权威；详细显式环境脚本见 README / VERIFICATION-193。纯交接文档修改无需重复全构建。



严格全库门禁独立执行，**现在应返回 1，不得吞掉**：



```powershell

& python -B '.\xcgui_rebuild\tools\check_full_exports.py' --dll '.\xcgui_rebuild\dist\x64\XCGUI_rebuilt.dll'

exit $LASTEXITCODE

```



Windows 多步逻辑应保存为 `.ps1` 再执行；路径用单引号，PowerShell cmdlet 只在 PowerShell 中运行，每个脚本显式处理退出码。长运行超时先保留已完成命令/失败点和检查点，不盲目重跑整链。



## 8. 团队交接与调度约束



以下为本轮会话快照，所有已派发结果已收齐，无遗漏失败子任务。迟到的完成通知是历史事件，不能把其中的“173/未验收/旧源码 SHA”覆盖到当前193状态。



| 角色 | 原生 agentId | 本轮模型/思考 | 已交接内容 |

|---|---|---|---|

| backend | `7ea277dd-5107-4727-9d80-4f445fc4cf75` | `codex/auto/gpt-6-astra` / xhigh | 20 GDI 实现、Ellipse 修正、193 元数据/文档及 XBkM 更正 |

| qa | `b712346d-74a0-4858-a46c-6597d4bfe77d` | `codex/auto/gpt-6.1-sol` / xhigh | 双端与 native 像素、边界/所有权、测试/CMake/build 接入 |

| reviewer | `af9c1151-71b7-464d-ba9d-0efc4406255d` | `codex/auto/gpt-6-astra` / xhigh | 两轮只读审查；P2 闭合、P3 记录 |

| advisor | `e0a12a84-761c-43ee-9fa7-2f899e265945` | `codex/auto/gpt-6.2-sol` / xhigh | GDI+ 根因复核、W1 精确契约/依赖 |

| explorer | `54107beb-a5dd-43df-aef6-14bee380eaa0` | `codex/auto/deepseek-v4.1-flash` / max | 25 个低依赖候选与证据定位 |



本轮 Codex 权限由用户选择为 **full-access**，仍受项目写入/网络/原件保护边界约束。团队 preset 为 `default-fullstack`，default service tier；frontend 本轮未创建。



后继指挥每次派发/复用前必须调用原生 `team_get_roster`，按实时模型与同步计划执行，不把本表当永久配置、不擅自升级模型。使用原生 `create_agent` / `send_agent_prompt` 和 `notifyOnFinish: true`；保留角色/preset labels。优先复用本指挥已有同角色健康、in-sync 子会话；新指挥不要假设旧 parent 关系仍可复用。



本轮 parent agent 为 `510b546b-de00-4772-ae2d-7e5f31a86c6d`。scratch 中 `paseo_call.py` 是当前会话的协调辅助入口，包含旧 parent fallback；新会话必须使用自己的 `PASEO_AGENT_ID`/原生 MCP 作用域，缺少当前 caller 时不可借旧 caller 派发。裸 `paseo` 曾不在 PATH，已有 CLI 为 `E:\tools\Paseo\resources\bin\paseo.cmd`；不能为此重装工具。



等待原生完成通知或单次长等待，不循环轮询。结果读取 STATUS/证据文件，避免重做子智能体已完成的调查。会话实验模式只在原会话有效；本文不是新会话的自动开启指令。



## 9. 下一阶段建议——尚未开始实现



### A. 优先闭合窗口 W1 的可独立部分



十项候选为 Get/Set DPI、Point/RectToDPI、Get/Set BorderSize、Get/Set Padding、GetBodyRect、GetLayoutRect。**不能按 explorer 的隐藏窗口简化方案就宣称十项全等价**，以 advisor 精确契约为准：



- 可先做四个 DPI 入口。正向换算为单精度分步 `float(double(dpi)/96.0)`、乘法、`+0.5f`、向零截断；96 保持原值，0/负 DPI 不拒绝。超范围/NaN 的 x64 转换与32位运算要避免 C++ UB，不用普通 round/clamp 改语义。

- 两个边距 getter 需覆盖默认值及 Create 的 `XCStyle`：style0 四边0，border位 `{8,8,8,8}`，caption位 `{8,30,8,8}`。现有创建路径忽略这些 style，不能仅测0。

- 两个 setter 会登记自动重绘脏区；后续 OnDrawT 消费涉及布局/绘制。单纯写字段或一次 InvalidateRect 不等价。须先确定窗口过程/初始化模块的文件边界。

- Body/Layout 要覆盖 DPI 逆向换算、阴影与 IsZoomed、padding/border 次序、layout overlay。GetClientRect 失败只跳过 DPI，边距仍作用于原输出缓冲；不得自动清零。

- 透明模式、阴影、自动 DPI/WM_DPICHANGED 与布局覆盖是公开可达分支，缺少入口时明确暂缓，不用隐藏窗口掩盖。



数值实现优先留在 `src/window_core.cpp`；测试新增独立几何对照文件。公共 ABI/共享内部头不必先重构。`exports.def`、目录工具、CMake/build 必须单写者整合；窗口过程和初始化依赖扩展前重新划分文件边界。原件第二对象是 XBkM，不注册假 body 解决计数。



### B. GDI+ 不透明矩阵先证明可观测性



在独立原件进程和 native GDI+ 控制中，用普通有效窗口、64×64 top-down DIB、灰色背景与 RECT `{12,16,28,30}`：alpha0 红、alpha255 红、alpha128 红、alpha255 蓝、红色 offset `(3,4)`。记录 draw/GdiFlush/Destroy 后完整缓冲、变化数、包围盒和通道；不得只断非空 HDRAW。



若矩阵证明原件能真实出像素，再派发 advisor 建议的17项：7状态（BrushColor、LineWidth/F、Clip/ClearClip、Smoothing、WndTransparent）和10图元（Fill/Draw Rect/F、Line/F、Fill/Draw Ellipse/F）。真实 Graphics/Brush 所有权和退出前释放需与核心初始化衔接。D2D render target 独立闭合，不混为已测。



### C. 再推进资源/模板/控件及最终兼容



按 PLAN/COVERAGE 的剩余1813项拆依赖闭合批次，真实测试后才提升完成数。私有字体、ZIP/RC、背景管理、布局和控件不是常量桩任务。最终统一原名字/槽位/ordinal 后，重跑全库门禁和行为合同；绝不能仅凭名字齐全发布。



## 10. 后继接手清单



- [ ] 读本文件、PROGRESS、README、VERIFICATION-193；确认当前是193而非迟到通知中的173。

- [ ] 确认工作区、当前 caller、实验会话状态、用户授权边界、绝对 scratch 和本机路由。

- [ ] 核对原件指纹与28件正式产物；按需执行已保存的只读发布验证，保留结果。

- [ ] 调实时名册再决定复用/同步；不直接修改业务源码。

- [ ] 根据 advisor 契约确定下一批完整依赖、可写文件和真实双端测试；未实施项继续未实现。

- [ ] 每批修审查问题后执行正式构建/旧回归/包 smoke/保护；通过后才生成台账及发布对照元数据。

- [ ] 最终达到2006/2006、原ordinal一致、not_implemented=0且全库门禁真正退出0，再宣告全库完成。



**交接结论：193子集已真实验收并发布，交接前live包复验通过；1813项和193个原序号差异仍在。下一批尚未实施。**

