# XDraw_GDI_*：20 项静态语义与所有权约定

2026-12-03 生命周期测试修正：已因果复现进程GDI总数从9降到7的竞态。GDI+默认通知线程在Startup返回后仍临时持有调色板和窗口DC；两对象跨越旧测试基线后释放。测试现以独立GDI+ token和同步NotificationHook完成通知初始化，再执行库自身Init/Exit及原有32轮精确资源等值检查。最后按库Exit、fixture Unhook、fixture Shutdown的顺序清理。详见根因、实际句柄与RED/GREEN证据。

当前资源断言的范围是通知初始化完成后的画布／像素操作。库第一次启动默认后台线程的冷启动路径由既有draw_core和GDI+测试另行覆盖；本测试不再单独承担该场景。+1泄漏、-1变化和对象幸存三个负例仍失败；参考实现／实现包937条观测一致，分别6800／6734检查零失败。整合后的公共Release 44/44步骤、CTest 40/40通过，实际dist严格GDI检查及九轮卸载通过，详见[216项正式验收](VERIFICATION-216.md)。

2026-12-01 的 Release 新增 20 个 `XDraw_GDI_*`，覆盖达 193/2,006，尚余 1,813 项。37 个步骤、32 项 CTest 通过；20 项均实际调用，937 条隔离观测相同；当时累计 171 项对照、2,659 条观测。既有 8 项画布核不变；`XDraw_Create`、`XDraw_FillRect` 和其他 GDI+/Direct2D 绘图不计入这 20 项。见[验收报告](VERIFICATION-193.md)。

接口签名遵循公共头文件中的 `WINAPI` 声明。

`XDraw_GDI_Ellipse` 原样传回 Win32 的 BOOL；两个边界检查都按有符号数比较。普通 DIB 能否产生非 1 的成功 BOOL 仍未实测。

| 导出 | 有效画布的行为 |
|---|---|
| `XDraw_GDI_RestoreGDIOBJ` | 恢复已保存的 GDI 对象，再删除画布登记的库建对象并清空登记。返回 `void`。本批没有写入旧对象保存槽的接口。 |
| `XDraw_GDI_SetBkMode` | BOOL 非零映射 TRANSPARENT，零映射 OPAQUE；原样返回 Win32 的原模式或 0。 |
| `XDraw_GDI_SelectClipRgn` | 直接 `SelectClipRgn(hdc, hRgn)`，不额外偏移，不取得传入 region 的所有权；NULL 清除应用裁剪。 |
| `XDraw_GDI_CreateSolidBrush` | 创建 COLORREF 画刷，成功后加入画布释放列表；**不调用 SelectObject**。 |
| `XDraw_GDI_CreatePen` | style、width、COLORREF 原样传给 CreatePen，成功后登记；**不调用 SelectObject**。 |
| `XDraw_GDI_CreateRectRgn` | left/right 减 offset_x，top/bottom 减 offset_y；成功返回的 region 由画布登记释放。 |
| `XDraw_GDI_CreateRoundRectRgn` | 四边同上减偏移；圆角椭圆宽高不变；成功后登记释放。 |
| `XDraw_GDI_CreatePolygonRgn` | 负 count 返回 NULL；复制点数组并逐点减偏移，不修改输入；零 count 仍调用 Win32；成功后登记释放。 |
| `XDraw_GDI_Rectangle` | 四边分别减偏移；使用 DC 当前 brush/pen；不额外拒绝反向矩形。 |
| `XDraw_GDI_FillRgn` | region 与 brush 直接传给 FillRgn，不重复应用画布偏移，不登记外部对象。 |
| `XDraw_GDI_Ellipse` | `left > right` 或 `top > bottom` 时返回 FALSE。否则四边减去偏移，调用 Ellipse 并原样返回其 BOOL，不修改输入 RECT。 |
| `XDraw_GDI_FrameRgn` | region、brush、width、height 直接传给 FrameRgn，不重复偏移。 |
| `XDraw_GDI_MoveToEx` | 新 x/y 减偏移；pPoint 直接作为 Win32 输出指针，返回的旧位置不加回偏移。参考类型虽为 `const POINT*`，非 NULL 实参必须指向可写 POINT。 |
| `XDraw_GDI_LineTo` | 终点 x/y 减偏移；其余行为由 DC 当前画笔和位置决定。 |
| `XDraw_GDI_Polyline` | count<1 返回 FALSE；临时复制点数组，逐点减偏移，再 Polyline；输入点不修改，返回类型采用参考 BOOL。 |
| `XDraw_GDI_DrawIconEx` | 左上 x/y 减偏移；尺寸、动画步、背景刷、flags 原样传入；不取得 icon/brush 所有权。 |
| `XDraw_GDI_BitBlt` | 仅目标 x/y 减目标偏移；源 HDC 坐标、宽高、ROP 原样传入。 |
| `XDraw_GDI_BitBlt2` | 两端均解析为画布；目标 x/y 减目标偏移；源 x **减**源 offset_x，而源 y **加**源 offset_y。这个非对称行为保留，不能一律写成四次减法。 |
| `XDraw_GDI_AlphaBlend` | 仅目标 x/y 减偏移；`BLENDFUNCTION={AC_SRC_OVER,0,BYTE(alpha),0}`。alpha 截断而不钳制，**AlphaFormat 为 0，不设置 AC_SRC_ALPHA**；源像素 alpha 不参与透明度计算。 |
| `XDraw_GDI_SetPixel` | x/y 减偏移，COLORREF 原样传入，返回真实 SetPixel 结果或 CLR_INVALID。 |

`XDraw_CreateGDI` 只绑定调用方 HDC，不保存当前选中的画笔、画刷、字体或位图。五个 `Create` 接口也不选入对象。画布负责释放自己创建并登记的对象。

调用方从五个 Create 接口获得的是**借用对象句柄**。可通过原生 SelectObject 显式使用 pen/brush，但必须自行保存并恢复原选择，然后才调用 Restore/Destroy。Restore 清理后，原借用对象不得继续使用；后续 Create 可再次登记，重复 Restore 为空操作。外部创建的对象、stock objects、原生 HDC 和 icon 从不加入释放列表，因此不由本库删除。region 的创建已转换坐标，FillRgn/FrameRgn/SelectClipRgn 再传入时不二次偏移。

若调用方在 Restore/Destroy 时仍把借用对象选入某个 DC，参考实现直接调用 DeleteObject、忽略其结果并清空列表；本实现保持这一原生 GDI 行为，不主动改写外部 DC 选择。系统可能拒绝或延后释放仍在使用的对象。调用方提前 DeleteObject、销毁 HDC 或并发修改原生 DC 同样不属于受管理的借用生命周期；不得据此宣称任意外部资源误用都可无泄漏恢复。

本机释放验证还发现一个测试陷阱：原生 `CreatePen` → `DeleteObject` 返回 1 → `GdiFlush` 后，`GetObjectType` 仍可能返回 OBJ_PEN；部分 brush/region 也会保留类型观测。因此不能把即时 `GetObjectType==0` 当作所有 GDI 类型的通用释放证明。backend smoke 改用独立线程创建五类共 1000 个对象，分别 Restore（保留 HDRAW 至计数完成）和 Destroy，待线程退出清除线程缓存后，核对进程 `GetGuiResources` 回到基线；诊断参考记录为 `backend/gdi-deletion-diagnostic.log`，成功结果为 `backend/gdi-smoke.log`。

失败与安全边界：无效、已销毁或错误类型的 HDRAW 返回 NULL、FALSE、0、ERROR 或 CLR_INVALID（按接口），void 为安全空操作；参考实现相关分支通过 `XC_DebugPrintf(2,...)` 走致命路径。这是沿用旧画布核的明确差异。NULL RECT、正 count 配 NULL 点数组以及临时分配失败采用安全失败，非 NULL 悬空指针不提供通用内存保护。列表登记分配失败会删除刚创建对象再返回 NULL，避免异常穿越 ABI 或遗失对象。参考实现中有符号坐标加减的 32 位回绕通过无符号运算和目标 MSVC 转换保留。

画布锁覆盖解析、坐标状态、GDI 调用和销毁。BitBlt2 在同一锁内解析两个画布，包括同一画布，不调用会重复加锁的公共 API；这保护本批画布接口之间的并发，不承诺旧的跨对象类型查询 API 与任意对象销毁可并发，也不能代替调用方对原生 DC/借用对象的同步。

正式验收证据：

- Windows x64 Release 完成 37 个步骤，32 项 CTest 通过。实际包 GDI 测试通过 6,732 项检查，独立对照通过 6,798 项检查，937 条观测一致；模板和 XML 回归分别通过 265 和 2,786 项检查。
- ABI 为 193=181 SDK+12 静态证据，PE32+ x64、193 非转发导出／槽位；正常测试确实导入 20 个新接口，动态库 通过系统 MSIMG32 使用 AlphaBlend。所有接口有实际调用，不按声明或固定成功计数。
- QA scoped buffer 审计与对账：79 份独立完整 BGRA=1,294,336 字节，参考实现／实现／两端 native 四组逐字节一致；每侧四轮316次全缓冲=5,177,344字节。正式 full 路径另外确认937条观测；四组或重复轮数不扩大唯一 API／记录口径。

最终 QA 所有权检查在同一线程撤选并实现替代 brush/pen，GdiFlush 后用 GetObjectW/GetRgnBox 判定；32 轮生命周期及固定两轮完整预热后的重复套件要求 GDI／句柄精确零增量。2026-12-03修正先同步完成GDI+通知初始化；上述预热仅填充native GDI对象缓存，不能用来同步后台线程。同 HDRAW Restore 后实现五类对象再清理、外部 HRGN 经三个消费接口后仍可用／由调用方删除均有实测。前述 backend 独立线程诊断仅保留为历史探索，不以其替代正式套件。

reviewer 定向复核确认三项 P2 闭合，并保留一项非阻断 P3：Polygon 失败后资源检查在 Restore 之后，未来错误的“返回 NULL 但登记对象”可能被清理掩盖，宜在清理前检查。当前实现未发现该错误，不将此盲点写成已验证。OOM 注入、其他 OS／驱动／缓存状态、任意 caller-HDC 并发和非法内存仍未全面验证，非1成功Ellipse的动态触发仍为 unknown。

真实环境验收清单（以正式参考日志和明确范围为准）：

- [x] 正式 MSVC x64 编译、参考 WINAPI／参数、193 项精确导出／槽位／无转发及新测试20项实际导入。
- [x] 完整 DIB 对比：图元、裁剪、region、icon、BitBlt／BitBlt2／AlphaBlend、偏移及输入保持。
- [x] 937 条隔离对照记录，覆盖像素、状态和所有权。
- [x] Restore／Destroy、同HDRAW重新登记、外部HRGN、调用方DC／stock objects与精确资源计数。
- [x] 反向／退化Ellipse、Polygon零／负count、Polyline零／负／单点、MoveToEx NULL输出及原生失败；无效HDRAW／NULL守卫另列安全扩展。
- [x] 37 个步骤、32 项 CTest 与实际包冒烟通过。
- [x] 193/1813台账仅由现有工具生成；全库门禁仍exit1，193原序号仍不匹配。
- [ ] Polygon失败后Restore之前的瞬时资源检查增强；OOM、其他OS与任意caller-HDC并发保证。
- [ ] 不透明GDI+绘制矩阵、17项GDI+导出、D2D目标及其余1813项全库目标。
