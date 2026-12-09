# 165 项验收：窗口对象核（18 项）

本批实现 **窗口对象核 18 项**，累计由 **147 → 165 / 2006**，未实现 **1841**。这是控件、布局与 `XDraw_Create` 的前置：原件 `XDraw_CreateGDI`/`XDraw_Create` 都要求**合法 HWINDOW**（传无效句柄会直接 `exit(0)`，已实测）。

## 一、18 项逐项证据

| 导出 | 原序号 | 语义（实测，见 [窗口核规范](<.\docs\EVIDENCE-XWND-CORE.md>)） |
|---|---:|---|
| `XWnd_Create` | 1865 | 建真 Win32 窗口，类名 `XCGUI`、`WS_POPUP`、创建即隐藏 |
| `XWnd_CreateEx` | 1867 | 同上，可指定 ex/style/类名 |
| `XWnd_DestroyWindow` | 1869 | 销毁窗口并释放句柄槽 |
| `XWnd_GetHWND` | 1903 | 返回真实 `HWND` |
| `XWnd_GetID` / `XWnd_SetID` | 1904 / 1948 | 库内 id，默认 0 |
| `XWnd_GetName` / `XWnd_SetName` | 1907 / 1952 | 库内名称，默认空串（非 NULL） |
| `XWnd_GetTitle` / `XWnd_SetTitle` | 1914 / 1959 | 库内标题；`SetTitle` **不**改 Win32 窗口文本 |
| `XWnd_GetRect` | 1909 | `GetWindowRect` 的原样结果 |
| `XWnd_SetRect` | 1955 | `SetWindowPos` 应用目标矩形 |
| `XWnd_SetPosition` | 1954 | 移动并保持尺寸 |
| `XWnd_GetClientRect` | 1894 | Win32 客户区；无边框窗口等于请求尺寸 |
| `XWnd_Show` | 1967 | 转发 `ShowWindow(hwnd, show ? SW_SHOW : SW_HIDE)` |
| `XWnd_ShowWindow` | 1970 | 原样转发命令并返回 `ShowWindow` 的**原始**返回值 |
| `XWnd_ClientToScreen` | 1863 | Win32 映射 |
| `XWnd_ScreenToClient` | 1934 | Win32 映射 |

18 项均在 `module_xcgui.h` 有官方声明，`tools/check_abi.py` 输出 `165 = 153 SDK + 12 documented-by-static-evidence`。

## 二、实现

`src/window_core.cpp` 在既有句柄表（`src/object_model.h`）上新增 `Kind::window` 对象：`type = base_type = 1`（所以 `XObj_GetType` 报 1、`XC_IsHWINDOW` 为真），持有 `HWND` + id/名称/标题。创建流程为 `CreateWindowExW(0, L"XCGUI", title, WS_POPUP, …)`（不置 `WS_VISIBLE`，窗口文本只在创建时设置），句柄注册成功后才返回；销毁时先 `DestroyWindow` 再释放槽。

## 三、双端对照（17 条观测完全一致）

`tests/window_core_test.cpp` 双编译，两侧都先 `XInitXCGUI(FALSE)`，再跑同一序列。`PASS XWnd_* window core 18 exports: 17 identical observations`：

| 观测 | 两侧结果 |
|---|---|
| `WND\|init` | `1` |
| `WND\|create` | `1` |
| `WND\|create-handles` | `increased=1` |
| `WND\|hwnd` | `is-window=1\|class=XCGUI` |
| `WND\|rect` | `10,20,310,220` |
| `WND\|client-rect` | `ok=1\|0,0,300,200` |
| `WND\|win32-rect` | `equal=1` |
| `WND\|identity` | `type=1\|is-hwindow=1\|id=0\|name=<>\|title=<probe-title>` |
| `WND\|after-set` | `id=4242\|name=<changed-name>\|title=<changed-title>\|win32-text=<probe-title>` |
| `WND\|after-set-position` | `40,50,340,250` |
| `WND\|after-set-rect` | `100,110,460,330` |
| `WND\|visible-before` / `after-show` | `0` / `1` |
| `WND\|show-window-hide` | `24\|visible-after=0` |
| `WND\|client-to-screen` / `screen-to-client` | `105,116` / `5,6` |
| `WND\|after-destroy` | `is-hwindow=0\|type=-1\|handle-count-delta=0` |

其中最容易被"写死"骗过的是 `show-window-hide=24`：原库把 `ShowWindow` 的原始返回值直接返回，本工程同样转发，因此数值逐位相同。

## 四、已知差异（不掩盖）

- **每窗口句柄增量**：原件创建窗口会注册 **2** 个对象（窗口本体 + 其 body 元素），本工程目前 **1** 个。因此对照只比较"增量 > 0"，并在 rebuilt 侧静默断言 `== 1`；等元素模型落地后再对齐。
- **无效句柄**：原件对无效 HWND 走 `XC_DebugPrintf(2, …)` → `exit(0)`（实测 `XWnd_GetDPI(NULL)` 直接结束进程）。本工程按 134 批动画的既有约定改为**安全空操作**，并在此显式记录为偏离。
- 未实现的窗口行为：绘制/背景（`XWnd_DrawWindow`、`AddBk*`）、事件注册（`RegEventC`）、定时器、拖拽/命中/布局相关的 100 项，均仍为 `not_implemented`。

## 五、命令与退出码

`powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；**33 个子命令全部退出 0**：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `165 = 153 SDK + 12 documented-by-static-evidence` |
| 离线 PE | `exports 165, slots=165, no forwarders`；15 个 EXE 导入新 DLL |
| CTest | **28/28 passed** |
| 窗口核对照（本批新增） | `17 identical observations` |
| 台账 | `implemented=165; not_implemented=1841` |

全库门禁仍如实退出 **1**：`names=165/2006; slots=165/2006; missing=1841; original-ordinal mismatches=165`。

## 六、交付变化

`dist/x64/` 现为 **22 个文件 + 4 个 fixtures**（新增 `xcgui_window_test.exe`）：

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 164864 | `d1d3efc3ad649f499affbf9d05a8ec51e1a4879b8fc9a29764f8daed22b8dfb1` |
| `xcgui_window_test.exe` | 19968 | `452689d2278cd41c5a6294dc631922c2ae37f2ab155934bfa7d37dc1818980f6` |

PE 每次重新链接都会带新时间戳，重跑构建后哈希会变；上表是最后一次全链构建的实测值。

## 七、本批未满足的合同条目

1. 窗口族还有 101 项未实现（绘制、背景、事件、定时器、拖拽、命中、布局、透明、DPI 等）；
2. 每窗口少一个 body 元素对象，`XC_GetHandleCount` 的绝对增量与原件不同；
3. 无效句柄的安全空操作与原件的终止行为不同（有意偏离，已记录）；
4. 初始化时的 6 个内置模板与 5 个内置字体对象仍未复现；
5. 序号仍是临时压缩序号；全库仍有 1841 项未实现。
