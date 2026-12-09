# XDraw_GDI_*：20 项静态语义与所有权约定

2026-12-03 生命周期测试修正：已因果复现进程GDI总数从9降到7的竞态。GDI+默认通知线程在Startup返回后仍临时持有调色板和窗口DC；两对象跨越旧测试基线后释放。测试现以独立GDI+ token和同步NotificationHook完成通知初始化，再执行库自身Init/Exit及原有32轮精确资源等值检查。最后按库Exit、fixture Unhook、fixture Shutdown的顺序清理。详见[根因、实际句柄与RED/GREEN证据](../.scratch/repair-20261203/gdi-fix/report.md)。

当前资源断言的范围是通知初始化完成后的画布／像素操作。库第一次启动默认后台线程的冷启动路径由既有draw_core和GDI+测试另行覆盖；本测试不再单独承担该场景。+1泄漏、-1变化和对象幸存三个负例仍失败；原件／重建包937条观测一致，分别6800／6734检查零失败。整合后的公共Release 44/44步骤、CTest 40/40通过，实际dist严格GDI检查及九轮卸载通过，详见[216项正式验收](VERIFICATION-216.md)。

本文记录独立实现依据及 **2026-12-01 正式 Release 验收结果**：新增 20 个 `XDraw_GDI_*` 后，当前 193/2006 项已实现，1813 项未实现；正式 37/37 子命令、32/32 CTest 通过。20 项全部实际调用并隔离对照，937 条记录一致；全工程对照唯一导出为 171，累计 2659 条记录。旧 8 项画布核保留，`XDraw_Create`、`XDraw_FillRect`、GDI+／Direct2D 绘制不计入本批。完整证据和 28 件正式产物哈希见 [VERIFICATION-193.md](VERIFICATION-193.md)。

ABI 以 `include/xcgui_rebuild.h` 的官方 `WINAPI` 声明为准。只读语义来源为 `xcgui_recovered/FUNCTION_INDEX.tsv` 所指的真实函数体，下面的 RVA 加映像基址 `0x180000000` 即为文件名中的 VA。所有原函数体头部记录的原件 SHA-256 均为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。本实现不加载、链接或转发原件，也不使用其对象布局。

Ellipse 返回值的机码补证来自独立 reviewer `af9c1151-71b7-464d-ba9d-0efc4406255d`，完整报告位于 `.scratch/xcgui-510b546b/evidence/reviewer-start-activity.json` 的 `structuredContent.content`。报告确认原件 RVA `0x781E8` 调用后原样返回 EAX，两个矩形边界检查为有符号 `jg`；候选实现已撤销此前多余的 TRUE/FALSE 归一化。普通 DIB 是否能触发非 1 成功 BOOL **仍为 unknown**，当前测试观测不能替代已确认的机码返回契约。

| 导出 | RVA / `decompiled/0007/` 文件 | 有效画布的行为 |
|---|---|---|
| `XDraw_GDI_RestoreGDIOBJ` | `0x77640` / `0000000180077640.cpp` | 调用 `sub_18006FD40`：恢复已保存的 GDI 对象，再删除登记的库建对象并清空登记；官方返回 `void`。本批没有写入旧对象保存槽的接口，详见下文。 |
| `XDraw_GDI_SetBkMode` | `0x77700` / `0000000180077700.cpp` | BOOL 非零映射 TRANSPARENT，零映射 OPAQUE；原样返回 Win32 的原模式或 0。 |
| `XDraw_GDI_SelectClipRgn` | `0x777e0` / `00000001800777e0.cpp` | 直接 `SelectClipRgn(hdc, hRgn)`，不额外偏移，不取得传入 region 的所有权；NULL 清除应用裁剪。 |
| `XDraw_GDI_CreateSolidBrush` | `0x778b0` / `00000001800778b0.cpp` | 创建 COLORREF 画刷，成功后加入画布释放列表；**不调用 SelectObject**。 |
| `XDraw_GDI_CreatePen` | `0x779e0` / `00000001800779e0.cpp` | style、width、COLORREF 原样传给 CreatePen，成功后登记；**不调用 SelectObject**。 |
| `XDraw_GDI_CreateRectRgn` | `0x77b00` / `0000000180077b00.cpp` | left/right 减 offset_x，top/bottom 减 offset_y；成功返回的 region 由画布登记释放。 |
| `XDraw_GDI_CreateRoundRectRgn` | `0x77c30` / `0000000180077c30.cpp` | 四边同上减偏移；圆角椭圆宽高不变；成功后登记释放。 |
| `XDraw_GDI_CreatePolygonRgn` | `0x77d70` / `0000000180077d70.cpp` | 负 count 返回 NULL；复制点数组并逐点减偏移，不修改输入；零 count 仍调用 Win32；成功后登记释放。 |
| `XDraw_GDI_Rectangle` | `0x77f00` / `0000000180077f00.cpp` | 四边分别减偏移；使用 DC 当前 brush/pen；不额外拒绝反向矩形。 |
| `XDraw_GDI_FillRgn` | `0x78010` / `0000000180078010.cpp` | region 与 brush 直接传给 FillRgn，不重复应用画布偏移，不登记外部对象。 |
| `XDraw_GDI_Ellipse` | `0x78100` / `0000000180078100.cpp` | left>right 或 top>bottom 的有符号比较成立时返回 FALSE；否则四边减偏移后调用 Ellipse，原样返回其 BOOL，不归一化；不修改 RECT。原件 RVA `0x781E8` 调用后的机码直接返回 EAX，优先于误导性的 Hex-Rays `&&` 表达式。 |
| `XDraw_GDI_FrameRgn` | `0x78210` / `0000000180078210.cpp` | region、brush、width、height 直接传给 FrameRgn，不重复偏移。 |
| `XDraw_GDI_MoveToEx` | `0x78300` / `0000000180078300.cpp` | 新 x/y 减偏移；pPoint 直接作为 Win32 输出指针，返回的旧位置不加回偏移。官方类型虽为 `const POINT*`，非 NULL 实参必须指向可写 POINT。 |
| `XDraw_GDI_LineTo` | `0x78400` / `0000000180078400.cpp` | 终点 x/y 减偏移；其余行为由 DC 当前画笔和位置决定。 |
| `XDraw_GDI_Polyline` | `0x784f0` / `00000001800784f0.cpp` | count<1 返回 FALSE；临时复制点数组，逐点减偏移，再 Polyline；输入点不修改，返回类型采用官方 BOOL。 |
| `XDraw_GDI_DrawIconEx` | `0x78660` / `0000000180078660.cpp` | 左上 x/y 减偏移；尺寸、动画步、背景刷、flags 原样传入；不取得 icon/brush 所有权。 |
| `XDraw_GDI_BitBlt` | `0x78760` / `0000000180078760.cpp` | 仅目标 x/y 减目标偏移；源 HDC 坐标、宽高、ROP 原样传入。 |
| `XDraw_GDI_BitBlt2` | `0x78860` / `0000000180078860.cpp` | 两端均解析为画布；目标 x/y 减目标偏移；源 x **减**源 offset_x，而源 y **加**源 offset_y。这个非对称行为保留，不能一律写成四次减法。 |
| `XDraw_GDI_AlphaBlend` | `0x78a40` / `0000000180078a40.cpp` | 仅目标 x/y 减偏移；`BLENDFUNCTION={AC_SRC_OVER,0,BYTE(alpha),0}`。alpha 截断而不钳制，**AlphaFormat 为 0，不设置 AC_SRC_ALPHA**；源像素 alpha 不参与透明度计算。 |
| `XDraw_GDI_SetPixel` | `0x78b60` / `0000000180078b60.cpp` | x/y 减偏移，COLORREF 原样传入，返回真实 SetPixel 结果或 CLR_INVALID。 |

所有权依据补充：`decompiled/0006/000000018006fa80.cpp` 的构造函数把四个旧 GDI 对象槽置 NULL，并初始化对象释放列表；`000000018006fd40.cpp` 恢复非 NULL 槽、逐一 DeleteObject 后清空列表；`000000018006fb70.cpp` 析构先调用该辅助函数，再注销画布句柄。`XDraw_CreateGDI` (`0007/0000000180076750.cpp`) 只绑定调用方 HDC，没有为这些槽保存 DC 当前 brush/pen/font/bitmap。本批五个 Create 接口也没有选入对象或保存旧对象的调用。因此重建 `DrawObject` 使用独立的 `vector<HGDIOBJ>` 管理真实库建对象，不伪造自动选入、DC 快照或 SaveDC/RestoreDC 语义。

调用方从五个 Create 接口获得的是**借用对象句柄**。可通过原生 SelectObject 显式使用 pen/brush，但必须自行保存并恢复原选择，然后才调用 Restore/Destroy。Restore 清理后，原借用对象不得继续使用；后续 Create 可再次登记，重复 Restore 为空操作。外部创建的对象、stock objects、原生 HDC 和 icon 从不加入释放列表，因此不由本库删除。region 的创建已转换坐标，FillRgn/FrameRgn/SelectClipRgn 再传入时不二次偏移。

若调用方在 Restore/Destroy 时仍把借用对象选入某个 DC，原件直接调用 DeleteObject、忽略其结果并清空列表；本实现保持这一原生 GDI 行为，不主动改写外部 DC 选择。系统可能拒绝或延后释放仍在使用的对象。调用方提前 DeleteObject、销毁 HDC 或并发修改原生 DC 同样不属于受管理的借用生命周期；不得据此宣称任意外部资源误用都可无泄漏恢复。

本机释放验证还发现一个测试陷阱：原生 `CreatePen` → `DeleteObject` 返回 1 → `GdiFlush` 后，`GetObjectType` 仍可能返回 OBJ_PEN；部分 brush/region 也会保留类型观测。因此不能把即时 `GetObjectType==0` 当作所有 GDI 类型的通用释放证明。backend smoke 改用独立线程创建五类共 1000 个对象，分别 Restore（保留 HDRAW 至计数完成）和 Destroy，待线程退出清除线程缓存后，核对进程 `GetGuiResources` 回到基线；诊断原始记录为 `backend/gdi-deletion-diagnostic.log`，成功结果为 `backend/gdi-smoke.log`。

失败与安全边界：无效、已销毁或错误类型的 HDRAW 返回 NULL、FALSE、0、ERROR 或 CLR_INVALID（按接口），void 为安全空操作；原件相关分支通过 `XC_DebugPrintf(2,...)` 走致命路径。这是沿用旧画布核的明确差异。NULL RECT、正 count 配 NULL 点数组以及临时分配失败采用安全失败，非 NULL 悬空指针不提供通用内存保护。列表登记分配失败会删除刚创建对象再返回 NULL，避免异常穿越 ABI 或遗失对象。原件中有符号坐标加减的 32 位回绕通过无符号运算和目标 MSVC 转换保留。

画布锁覆盖解析、坐标状态、GDI 调用和销毁。BitBlt2 在同一锁内解析两个画布，包括同一画布，不调用会重复加锁的公共 API；这保护本批画布接口之间的并发，不承诺旧的跨对象类型查询 API 与任意对象销毁可并发，也不能代替调用方对原生 DC/借用对象的同步。

正式验收证据：

- [完整正式日志](../.scratch/xcgui-510b546b/evidence/acceptance-release-20261201-191238.log)及[37 步退出码](../.scratch/xcgui-510b546b/evidence/acceptance-steps-verified.json)：正式 dist GDI 测试 6732 检查、隔离原件 6798 检查、937 条观测一致；32 个 CTest 全通过，旧 265／2786 回归与原件／恢复树／旧测试保护门禁通过。
- [正式产物核对](../.scratch/xcgui-510b546b/evidence/release-193-reconciliation.json)：28 件哈希；正式 DLL SHA-256 `c2b10aa9f62ceb08565de64ad540f87031b38196c1657ebcff608d382085b468`。原件 SHA-256 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`，只由专用隔离进程经路径／哈希验证后加载，正常新库测试始终排除原件映像。
- [构建期 66 文件快照](../.scratch/xcgui-510b546b/evidence/acceptance-source-freeze-20261201-191238.json)：业务源码／测试／tools 在正式构建期间未变。已测 draw_core.cpp 为 `c5465beef559d7a73a0b9eeeebfb4e537c0322e1043f1223ba0b6be39730aaf7`，draw_gdi_test.cpp 为 `aaeb6782329278b2cca31d4f88d6be77ca4665a8aa49156bd3bef68ae07756b3`。本次验收后元数据发布不修改这些源码或产物。
- ABI 为 193=181 SDK+12 静态证据，PE32+ x64、193 非转发导出／槽位；正常测试确实导入 20 个新接口，DLL 通过系统 MSIMG32 使用 AlphaBlend。所有接口有实际调用，不按声明或固定成功计数。
- [QA scoped buffer 审计](../.scratch/xcgui-510b546b/qa/audit.json)与[对账](../.scratch/xcgui-510b546b/evidence/gdi-scoped-reconciliation.json)：79 份独立完整 BGRA=1,294,336 字节，原件／重建／两端 native 四组逐字节一致；每侧四轮316次全缓冲=5,177,344字节。正式 full 路径另外确认937条观测；四组或重复轮数不扩大唯一 API／记录口径。

最终 QA 所有权检查在同一线程撤选并实现替代 brush/pen，GdiFlush 后用 GetObjectW/GetRgnBox 判定；32 轮生命周期及固定两轮完整预热后的重复套件要求 GDI／句柄精确零增量。2026-12-03修正先同步完成GDI+通知初始化；上述预热仅填充native GDI对象缓存，不能用来同步后台线程。同 HDRAW Restore 后重建五类对象再清理、外部 HRGN 经三个消费接口后仍可用／由调用方删除均有实测。前述 backend 独立线程诊断仅保留为历史探索，不以其替代正式套件。

[reviewer 定向复核](../.scratch/xcgui-510b546b/evidence/reviewer-followup-final.json)确认三项 P2 闭合，并保留一项非阻断 P3：Polygon 失败后资源检查在 Restore 之后，未来错误的“返回 NULL 但登记对象”可能被清理掩盖，宜在清理前检查。当前实现未发现该错误，不将此盲点写成已验证。OOM 注入、其他 OS／驱动／缓存状态、任意 caller-HDC 并发和非法内存仍未全面验证，非1成功Ellipse的动态触发仍为 unknown。

真实环境验收清单（以正式原始日志和明确范围为准）：

- [x] 正式 MSVC x64 编译、官方 WINAPI／参数、193 项精确导出／槽位／无转发及新测试20项实际导入。
- [x] 完整 DIB 对比：图元、裁剪、region、icon、BitBlt／BitBlt2／AlphaBlend、偏移及输入保持。
- [x] 隔离原件937记录与上述真实像素／状态／所有权契约；原件SHA和两端映像排除。
- [x] Restore／Destroy、同HDRAW重新登记、外部HRGN、调用方DC／stock objects与精确资源计数。
- [x] 反向／退化Ellipse、Polygon零／负count、Polyline零／负／单点、MoveToEx NULL输出及原生失败；无效HDRAW／NULL守卫另列安全扩展。
- [x] 37/37正式命令、32/32CTest、实际dist smoke、28件哈希、原件／恢复树／旧265与2786源码保护。
- [x] 193/1813台账仅由现有工具生成；全库门禁仍exit1，193原序号仍不匹配。
- [ ] Polygon失败后Restore之前的瞬时资源检查增强；OOM、其他OS与任意caller-HDC并发保证。
- [ ] 不透明GDI+绘制矩阵、17项GDI+导出、D2D目标及其余1813项全库目标。
