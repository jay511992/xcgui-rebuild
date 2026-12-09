# 窗口对象核（`XWnd_*`）实测规范

本文件记录用隔离探针在本机原件 `XCGUI.dll` 上实测到的窗口核心语义，作为下一步实现 `XWnd_*` 与 `XDraw_Create` 的依据。探针只读加载原件、在独立进程中运行、不进入本工程交付链；原件哈希仍为 `fd3e5d32…880d`。

## 一、前置条件

- 必须先 `XInitXCGUI(FALSE)`（返回 1）。窗口类 `XCGUI` 由初始化注册，其实例句柄是**调用方 exe** 的 `GetModuleHandleW(nullptr)`（反编译 `XC_RegisterWindowClassName` 确认）。
- 未初始化或句柄无效时，`XWnd_GetDPI`、`XWnd_Create` 等会走 `XC_DebugPrintf(2, …)` → `exit(0)`，**调用者不返回**（实测 `XWnd_GetDPI(nullptr)` 直接结束进程）。

## 二、`XWnd_Create(x, y, cx, cy, title, hParent, XCStyle)` 实测

输入 `XWnd_Create(10, 20, 300, 200, L"probe-title", nullptr, 0)`：

| 观测 | 结果 |
|---|---|
| 返回值 | 非空的 `HWINDOW`（本次为 7；1..6 已被初始化时的内部对象占用） |
| `XWnd_GetHWND` | 真 `HWND`，`IsWindow` = 1 |
| Win32 类名 | `XCGUI` |
| Win32 窗口矩形 | `10,20,310,220` |
| Win32 客户区 | `0,0,300,200`（**无边框、无标题栏**：客户区等于请求尺寸） |
| `XWnd_GetRect` | `10,20,310,220`（与 Win32 窗口矩形一致） |
| `XWnd_GetClientRect` | 返回 1，`0,0,300,200` |
| `XObj_GetType` | `1`（窗口类型） |
| `XC_IsHWINDOW` | 1 |
| `XWnd_GetID` | `0` |
| `XWnd_GetName` | 空字符串（不是 `NULL`） |
| `XWnd_GetTitle` | `probe-title` |
| `IsWindowVisible` | 0 —— **创建后默认隐藏** |

## 三、属性与几何

| 调用 | 实测结果 |
|---|---|
| `XWnd_SetTitle(h, L"changed-title")` | `XWnd_GetTitle` 变为 `changed-title`；但 Win32 窗口文本**仍是** `probe-title`（`GetWindowTextW` 验证）——标题是库内自有字段，只在创建时传给窗口 |
| `XWnd_SetName(h, L"changed-name")` | `XWnd_GetName` = `changed-name` |
| `XWnd_SetID(h, 4242)` | `XWnd_GetID` = 4242 |
| `XWnd_SetPosition(h, 40, 50)` | 矩形变为 `40,50,340,250`（保持尺寸） |
| `XWnd_SetRect(h, {100,110,460,330})` | `XWnd_GetRect` 与 Win32 窗口矩形都为 `100,110,460,330` |
| `XWnd_ClientToScreen(h, {5,6})` | 返回 1，点变为 `105,116`（窗口原点 100,110 + 客户区偏移） |
| `XWnd_ScreenToClient` 同点 | 返回 1，点变回 `5,6` |

## 四、显示与销毁

| 调用 | 实测结果 |
|---|---|
| `XWnd_Show(h, TRUE)` | `IsWindowVisible` 变 1（内部转发 `ShowWindow(hwnd, SW_SHOW=5)`） |
| `XWnd_ShowWindow(h, SW_HIDE)` | 返回 **24**（转发 `ShowWindow` 的原始返回值；值来自 Win32，不是 BOOL 归一化） |
| 之后 `IsWindowVisible` | 0 |
| `XWnd_DestroyWindow(h)` | `XC_IsHWINDOW(h)` 变 0，`XObj_GetType(h)` 变 `-1`（句柄槽已释放） |

反编译确认：`XWnd_Show` 与 `XWnd_ShowWindow` 都转调同一个内部函数 `sub_180203250(obj, cmd)`，其中 `XWnd_Show(h, show)` 等价于 `cmd = show ? 5 : 0`；该函数返回 `ShowWindow(hwnd, cmd)` 的原始返回值，并按需要执行 `SetForegroundWindow`、重绘与布局刷新。

## 五、实现的直接结论

1. 用 `CreateWindowExW(0, L"XCGUI", title, WS_POPUP, x, y, cx, cy, hParent, nullptr, exe_instance, this)` 创建，**不加** `WS_VISIBLE`；窗口文本只在创建时设置。
2. `XWnd_GetRect` 直接取 `GetWindowRect`；`XWnd_SetPosition`/`SetRect` 走 `SetWindowPos`；`GetClientRect` 走 Win32。
3. 对象注册为 `XObj_GetType == 1`，`XC_IsHWINDOW` 即成立；销毁时释放句柄槽。
4. 标题/名称/ID 是库内字段，默认空标题、空名称、ID 0；`SetTitle` **不**调用 `SetWindowTextW`。
5. 句柄数值会与原件不同（原件在初始化时另建 6 个内置模板对象），因此对照时只比较"是否非空/类型/几何/文本"，不比较句柄序号，并在报告中注明该差异。

## 六、193 发布补正：普通窗口的第二个对象

既有运行观测保持：创建一个普通窗口，原件句柄计数增量为 **2**，重建库为 **1**；旧窗口测试对原件仅断言增量大于零。这不构成句柄计数等价证明。先前把第二个对象解释成“body 元素”属于静态误读，现予撤回；旧测试源码与历史批次报告原文保持不变。

[advisor 的“两个对象”复核](../.scratch/xcgui-510b546b/evidence/advisor-window-contract-REPORT.md)与只读函数体表明：原窗口构造器 [RVA 0x1F7100:123](<I:/xcide/data/XC-Module/核心[官方]/炫彩界面库/x64/xcgui_recovered/decompiled/001f/00000001801f7100.cpp:123>) 调用 `XBkM_Create()`，将句柄存入窗口 `+608` 并 `XBkM_AddRef`；[XBkM_Create RVA 0x2EEF0:48](<I:/xcide/data/XC-Module/核心[官方]/炫彩界面库/x64/xcgui_recovered/decompiled/0002/000000018002eef0.cpp:48>) 通过统一句柄表登记对象。因此注册的 **XBkM 背景管理对象**解释了普通窗口的第二个句柄。

这是**静态所有权与登记链解释**；本次未在运行中额外查询 XBkM 状态，也没有重跑窗口或原件探针。重建库尚未建立对应 XBkM，**句柄计数和背景绘制仍不等价**。此补正不增加已实现导出，不注册假 body，也不意味着 W1 的数值／重绘／布局路径已动态验收。

## 226 发布补正：最大化工作区与普通窗口客户区

普通Create窗口的实际过程已接入WM_GETMINMAXINFO：使用真实显示器工作区，默认最小跟踪尺寸100按手工DPI计算，遵循原件32位乘法回绕和除96顺序。WM_NCCALCSIZE保留普通无边框窗口客户区，因此最小化WM_SIZE也与原件一致。CreateEx继续采用既有原生非客户区，已与实际STATIC窗口比较其outer/client/NCCALCSIZE边界。

原件初始style/exstyle为0x860b0000/0x200，重建为0x84000000/0；上文WS_POPUP是当前重建创建方式，不能视为完整原件style等价。本批实际比较了最大化、还原、置顶引起的位变化、完整几何与消息；非0 XCStyle、背景对象及shadow/layout仍需所属后续批次验收。

[状态接口与共享修复证据](EVIDENCE-XWND-STATE.md) · [正式226实机报告](VERIFICATION-226.md)。
