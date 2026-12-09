# XWnd 手动 DPI 四项与既有几何分支证据

2026-12-01，backend W1。本文件记录实现、后端 scratch 自测，以及随后取得的 reviewer 独立原件/重建双端对照；**四项已加入 ORACLE_COMPARED_APIS，总数175，正式 Release 验收与发布仍待指挥执行**。新增导出仅 `XWnd_GetDPI`、`XWnd_SetDPI`、`XWnd_PointToDPI`、`XWnd_RectToDPI`。SetDPI 首次使五个已发布几何导出的非 96 分支可由当前公共 ABI 到达，指挥随后授权在同一 `window_core.cpp` 内补齐这些分支。

原始证据只读：原 `XCGUI.dll` SHA-256 为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。以下 RVA 相对其 image base `0x180000000`。依据包括官方头、[advisor 报告](../.scratch/xcgui-510b546b/evidence/advisor-window-contract-REPORT.md)、恢复伪代码及本轮直接对原件执行 dumpbin 得到的指令；涉及数值与 BOOL 的结论以指令为准。

## 四项新增接口

官方声明分别位于 `module_xcgui.h:3968/3973/4111/4116`，重建公共头声明一致，无需修改头文件。WindowObject 复用既有创建、解析、登记、注销和 HWND 所有权；新增每对象独立的有符号 `int dpi`，两条创建入口共用初始化值 96。原构造器 `0x1F7100` 在恢复文件第142行写 `+776=96`。

| 接口 / RVA | 有效窗口的精确行为 | 本轮核对点 |
|---|---|---|
| `int WINAPI XWnd_GetDPI(HWINDOW)` / `0x20DC30` | 读窗口 `+776` 的32位值；按官方返回类型解释为有符号 int | `0x20DCEB` 读取 EAX，无缩放或范围限制 |
| `void WINAPI XWnd_SetDPI(HWINDOW,int)` / `0x20DB30` | 原样写32位 DPI；允许0、负数及两端极值 | `0x20DBF5` 直接写字段；不调用 SetWindowPos、不登记脏区、不更新其他窗口 |
| `void WINAPI XWnd_PointToDPI(HWINDOW,POINT*)` / `0x20FA90` | 非空指针、DPI不为96时就地换算 x/y | `0x20FB68/6C/74` 为 CVTSI2SD、DIVSD、CVTPD2PS；其后 MULSS、ADDSS、CVTTSS2SI |
| `void WINAPI XWnd_RectToDPI(HWINDOW,RECT*)` / `0x20F930` | 四边分别换算，不重排或纠正反向矩形 | `0x20FA0D/18/20` 同样先 double 除法，再窄化；写回顺序 left/right/top/bottom |

定义 `f(x)` 为依当前 MXCSR 舍入的 binary32 转换，`T(x)` 为 x64 向零截断成 int32：

```text
standalone_scale = f(double(dpi) / 96.0)
component        = T(f(f(f(coordinate) * standalone_scale) + 0.5f))
```

乘法和加法分步执行，不能用 round、double 乘加、FMA、钳制或先把 DPI 转成 float 的公式替换。DPI=96 必须直接保留原坐标，避免 `2^24+1` 和 `INT_MAX` 等经过 float 损失位数。DPI=0 的正向换算全0；负 DPI 照算，负坐标舍入并不对称。在默认浮点异常屏蔽条件下，超范围或 NaN 的 CVTTSS2SI/CVTTPS2DQ 结果为 `INT32_MIN`。本实现直接使用 SSE2 intrinsic，不依赖越界 C++ 浮点到整数转换。

原件常量 RVA `0x2E6C30` 被 scalar ADDSS 使用；`0x2E7040` 的四个 float 已从原 PE 文件偏移 `0x2E5A40` 核对为 `{0.5,0.5,0.5,0.5}`。DPI 正向比例的除数为 double 96（`0x2E6D88`），既有几何分支为 float 96（`0x2E6DF8`）。原件与本轮 Release 目标文件的反汇编均存于专属 scratch。

有效窗口加空 POINT/RECT 指针时，新增两个转换入口均无操作，与原件一致。无效、错误类型、过期 HWINDOW 的重建行为延续窗口核安全策略：GetDPI 返回0，其余无操作。原件先经致命日志/非法对象路径，不能把这种安全扩展称为原件等价；先前 GetDPI(NULL) 终止进程的观测仍有效。

## 五个既有接口的 DPI 路径

这些接口的比例与两个独立转换入口**不同**：`geometry_scale = f(f(dpi) / 96.0f)`。原件指令均先 CVTSI2SS 或 CVTDQ2PS，再 DIVSS。大 DPI 输入可区分两种比例。共享 helper 只在指令语义相同的路径之间复用。

| 接口 / RVA | 指令与行为 |
|---|---|
| `XWnd_GetRect` / `0x20FBB0` | 先调用 GetWindowRect；即使 native 返回0，DPI不为96仍逆变换输出缓冲中的四边。`0x20FC97` DIVSS 形成比例，之后 DIVPS、ADDPS、CVTTPS2DQ。窗口屏幕位置和四边都被逆变换，不仅宽高。无 BOOL 返回。 |
| `XWnd_SetRect` / `0x20FCC0` | 先复制调用方 RECT，保留输入；非96时各边按 geometry_scale 正向转换，再用32位 SUB 算 `right-left`、`bottom-top`。`0x20FE1E/2D` 是回绕减法，不是饱和；SetWindowPos 的 flags 为 `0x14`（NOZORDER\|NOACTIVATE）。位置、尺寸都是转换后的物理值。 |
| `XWnd_GetClientRect` / `0x20EF00` | 非空输出且 HWND 非空时调用 native；**只有成功时**做四边逆变换。`0x20EFE5` 保存原始 BOOL，`0x20F05F` 原样返回，不归一化。重建现可达窗口透明类型为默认0；原件透明阴影分支另见限制。 |
| `XWnd_ClientToScreen` / `0x20F680` | 96时直接返回 native BOOL。非96时先对局部 `{0,0}` 调 ClientToScreen 取物理原点；分别算 `T(f(f(f(f(input)*scale)+f(origin))+0.5f))`，随后输出。乘积、原点相加、0.5相加是三个独立步骤，不能先把缩放结果取整再加原点。`0x20F76E` 清零 EAX，整个非96分支**恒返回 FALSE，仍写坐标**；native原点查询失败也继续算。 |
| `XWnd_ScreenToClient` / `0x20F800` | 先 native ScreenToClient 修改坐标并保存原始 BOOL；非96时无论 native 成败都逆变换两分量。`0x20F8E9` DIVSS 形成比例，`0x20F8F1/90B` 除坐标，ADDSS 后 CVTTSS2SI；最终原样返回 native BOOL。 |

逆变换分量为 `T(f(f(f(coordinate)/geometry_scale)+0.5f))`。DPI=0 的逆变换产生 Inf/NaN，再按 x64 CVTT 语义输出 `INT32_MIN`；没有除零保护、钳制或清零。GetRect/GetClientRect 使用与原件相同的四通道 SSE2 转换，且支持非16字节对齐的 RECT。SetRect 使用无符号减法加 memcpy 复原 int32 位模式，避免 C++ 有符号溢出 UB。`XWnd_SetPosition` 保持物理 x/y，不按 DPI 缩放，也不改变尺寸。

既有窗口核的无效对象、空输出防护仍是安全扩展。特别是原 GetRect/SetRect/ClientToScreen/ScreenToClient 的部分空指针路径不能宣称与重建端无操作等价。仍有效的对象对应一个已被外部 DestroyWindow 销毁的 native HWND 时，上表 native 失败后的变换规则已经进入实现，专门的双端失败夹具由 QA 验收。

## 自动 DPI 与消息可达性

原全局 `dword_18033A6C8` 位于 `.data` 的零填充虚拟尾部，PE 中初值为0；恢复代码中明确引用它的是以下路径。本轮读取与写入静态证据均已核对：

| 路径 | 原件行为和对手动 DPI 的影响 |
|---|---|
| `XC_EnableAutoDPI` / `0x19610` | 直接写入自动 DPI 全局开关。当前重建未导出。 |
| `XC_EnableDPI` / `0x19570` | 修改进程感知设置，成功的启用路径也写自动开关1；禁用路径并不普遍清除此开关。当前重建未导出，不能假设启停完全对称。 |
| 创建 helper `0x1F8050:398` | 自动 DPI 开启且类型符合条件时，优先继承已登记 XCGUI 父窗 DPI；否则 GetDpiForMonitor，缺失该API时读屏幕 LOGPIXELSX。非96会进一步调整初始物理尺寸。当前创建路径固定初始化96，故未实现父窗继承和 monitor 自动初始化。 |
| 创建 helper `0x1F8050:1146` | 注册 `OnDPIChanged`，事件号736即 `WM_DPICHANGED`，回调 `0x2097B0`。 |
| 消息 helper `0x2097B0` | 自动开关非0且新 X-DPI 与字段不同时，写 `+776`，按建议 RECT 调 SetWindowPos(flags0x14)。它能覆盖之前由 SetDPI 写入的值；开关关闭或 DPI相同时不改字段、不应用建议矩形。 |

自动分支在原件上可由公开启用接口加正常系统 `WM_DPICHANGED` 到达，不能因本轮只测手动窗口而视为不可达。当前重建 `src/init_core.cpp:63` 的窗口过程仅调用 DefWindowProc，未关联 HWND 与 WindowObject，也未实现两个自动 DPI 开关。因此当前已导出子集中的手动 SetDPI 不会启用自动行为，默认消息路径不修改 dpi；后端 live smoke 的合成 WM_DPICHANGED 已确认保留手动120。这只证明默认子集路径，**不证明真实跨显示器自动 DPI 等价**。

修复自动模式所需边界：`window_core.cpp` 的创建、父窗/monitor取值及窗口对象消息关联；`init_core.cpp` 的注册窗口过程和进程/自动DPI状态；两文件之间的内部接口（可协调放入既有内部头）；两个 enable 导出的注册、对应测试和构建接入。开启自动模式后若仍使用当前 DefWindowProc，正常 WM_DPICHANGED 会留下过期的手动 DPI，这会直接影响本轮四项及五个几何接口。此次未越界扩展该链，须作为依赖单独闭合。

## 本批仍保留的限制

- SetRect 原件在 auto-redraw 开关开启且窗口可见时把完整客户区合并到私有脏区，后续布局/绘制消费。本轮按指挥授权复现物理移动/尺寸及数值路径，未扩展脏区事件系统，不能以 Win32 自身重绘代替该契约。
- 原 GetClientRect 在透明类型2且非最大化时还按阴影尺寸内缩；创建 style、透明类型、shadow、layout等先前缺口仍存在，本轮没有引入这些未导出的控制入口。
- 第二对象 XBkM 及背景管理仍未闭合。复用既有对象注册和释放，不注册假的 body 句柄；本轮每个窗口仍只增加1个重建对象。
- 当前窗口模型的并发销毁、悬空调用方指针、非默认 MXCSR 舍入/异常屏蔽、真实跨显示器消息、不同OS/显示配置仍未由本轮自测验证。代码使用 SSE2 原生运算，没有擅自改动调用方浮点控制状态。
- 没有修改正式 dist、CMakeLists/build、tests、README、PROGRESS、HANDOFF 或恢复树。并行指挥/QA会话修改了 PROGRESS、CMakeLists，并新增测试，已由快照差异区分，不作为 backend 写入。后续按指挥要求补齐 `tools/generate_coverage.py` 的 WINDOW_DPI_APIS → PHASE_3 已实现说明和 Markdown 中4项手动DPI汇总；说明明确区分手动路径与未实现的自动DPI。正式 coverage.csv/COVERAGE.md 未生成或改写。

## 已执行验证与真实环境验收清单

环境：Windows x64 本地桌面；已安装 VS CMake `3.31.6-msvc6`、MSVC `19.44.35227.0`、Windows SDK `10.0.26100.0`。无联网、下载或安装。所有新构建、临时环境变量及原始日志在 `.scratch/xcgui-510b546b/w1-backend/`。后台未启动任何下级智能体。

执行入口（均从 x64 工作区；PowerShell 以脚本保存多步操作）：

```powershell
& python -B 'xcgui_rebuild\.scratch\xcgui-510b546b\w1-backend\inspect_original.py'
exit $LASTEXITCODE

& 'xcgui_rebuild\.scratch\xcgui-510b546b\w1-backend\build.ps1'
exit $LASTEXITCODE

& python -B 'xcgui_rebuild\.scratch\xcgui-510b546b\w1-backend\live_smoke.py'
exit $LASTEXITCODE

& python -B 'xcgui_rebuild\.scratch\xcgui-510b546b\w1-backend\verify_backend.py'
exit $LASTEXITCODE
```

- [x] 四项官方/公共声明、原件字段、单精度步骤、CVTT与上述五分支 BOOL 指令逐项核对；原件 SHA 与原始恢复证据一致。
- [x] 专属 scratch Release DLL 和既有窗口测试构建通过。保留既有 LNK4217 警告，不声称零警告构建。
- [x] 从复制到 scratch `live/` 的实际 DLL 路径运行旧窗口回归，**28 checks / 0 failures**。
- [x] 同一 live DLL 的定向冒烟 **89 checks / 0 failures**：两个创建入口、默认96、独立窗口、9种DPI、负坐标/零/2^24精度/INT32极值、空POINT/RECT、SetDPI无物理位移、SetRect和逆变换、ClientToScreen的FALSE写回、SetPosition物理语义、默认合成DPI消息、销毁计数回到基线、卸载。
- [x] ABI checker exit0，当前 DLL 与 `.def`/ALL_APIS 的197个命名导出一致；根据下述 reviewer 双端证据，四项现已加入 ORACLE，总数175。对照集合提升不代表197项已完成正式 Release 验收。
- [x] 对6515文件任务前快照核对，原DLL/LIB/官方头、恢复树和正式dist无差异；完整差异及哈希留在 `verification.json`。coverage.csv 未生成或改写。
- [x] reviewer独立进程原件/重建组合对照：1128组Point/Rect输入、9组几何场景全部一致，原指令与当前源码/实测DLL指纹对应。
- [ ] QA正式测试/公共构建接入、native失败夹具、强制非1成功BOOL及未覆盖的系统边界；原件无效句柄用返回哨兵，不能只看退出码0。
- [ ] 自动DPI启停、父窗继承、真实显示器切换、建议矩形及手动值覆盖；需要上述新增文件边界闭合后才能宣称等价。
- [ ] 完整回归、公共构建、正式dist打包冒烟、正式覆盖台账生成，由指挥在QA和审查通过后执行。

89项属于后端重建端自测；此次 ORACLE 提升依据是随后取得的 reviewer 独立双端记录，不是把后端自测冒充原件对照。初始静态脚本曾对BSS使用文件偏移查询而退出1，修正后显式记录零填充；dumpbin范围加 `0x` 后成功；PowerShell重定向对含方括号路径失败后改为 Out-File -LiteralPath。失败未被当作成功，本轮有效记录是后续 exit0 的输出。

## ORACLE 提升依据与冻结边界

指挥提供并授权采用 [reviewer 双端报告](../.scratch/xcgui-510b546b/evidence/w1-review.json)。本轮已读取该报告并核对其文件 SHA-256：`6a5f701f26dd76283c3ac76e1e40a3ba41e6255ce38f8c33a0635105e87cb09b`。

reviewer在独立进程分别加载原件与后端 live DLL，报告 **1128组Point/Rect输入、9组几何场景全部一致**。这些是家族观测组总数，不能解释为每个导出各有1128条。报告记录的对照数据 SHA-256 是 `61320e5d07b4ecf64864ea6f668100a2afb054fde6260ad418a69bd1b08d82dc`；该数据哈希由reviewer生成，本轮核验的是报告及其引用的当前源码/DLL，没有把报告文件的哈希冒充数据哈希。

报告引用的源码前缀 `c5695b9a03195beb` 与当前 window_core.cpp 完整哈希 `c5695b9a03195beb62eb6c6dc9e66c429e0e80be73523a2b4b9c620a2e76c6e1` 一致；live DLL前缀 `e8679dc1fffb7ae6` 与本文件记录的实际DLL哈希一致。报告还确认四新五旧的分步浮点、96恒等、CVTT越界、32位尺寸减法、非96 ClientToScreen返回0等语义。由此将 `WINDOW_DPI_APIS` 明确纳入 `ORACLE_COMPARED_APIS`，171→175；`ALL_APIS` 仍197。

报告同时记录了当时QA测试/构建快照的问题；此次提升只接受已有的独立双端实现证据，不声称这些正式验收问题已由本次元数据修改修复。自动DPI、透明阴影、脏区系统及其他上述限制继续保留。正式 coverage.csv/COVERAGE.md 与dist由指挥的公共入口生成，此次未写入。

## 证据与指纹

- [后端进度检查点](../.scratch/xcgui-510b546b/w1-backend/STATUS.md)：压缩后唯一恢复入口。
- [原PE常量](../.scratch/xcgui-510b546b/w1-backend/pe-constants.json)；同目录 `original-get-set.asm`、`original-rect-point.asm`、`original-get-set-rect.asm`、`original-get-client.asm`、`original-screen-coordinates.asm`、`original-dpi-message.asm` 为直接原件汇编证据。
- [构建日志](../.scratch/xcgui-510b546b/w1-backend/build.log)、[旧窗口live回归](../.scratch/xcgui-510b546b/w1-backend/live-window-regression.log)、[89项live结果](../.scratch/xcgui-510b546b/w1-backend/live-smoke.json)。
- [最终源码/产物指纹与保护核对](../.scratch/xcgui-510b546b/w1-backend/verification.json)；包括本文件、三个改动源码/目录文件、补齐映射后的 generate_coverage.py 以及 live/build DLL 的完整 SHA-256。`rebuilt-window-core.asm` 已核对 Release 仍保留 DIVSD/DIVSS、逐步 MULSS/ADDSS 以及CVTT转换。
- [ORACLE 175 冻结记录](../.scratch/xcgui-510b546b/w1-backend/oracle-promotion-freeze.json)：记录 reviewer 报告哈希、其报告中的数据哈希、被测源码/DLL、元数据校验与live冒烟，并保留正式发布待办。生成器只向专属scratch写出校验产物。
- 本轮 scratch DLL SHA-256：`e8679dc1fffb7ae6afa42d8672c8f1df8f4555250f31c2b4259369b9afcf9c3a`。正式dist DLL未替换，仍为交接中的193项产物。
