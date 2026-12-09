# 142 项验收：核心初始化 `XInitXCGUI` / `XExitXCGUI` / `XC_IsInit` / `XC_RegisterWindowClassName`（4 项）

本批实现四个**核心初始化导出**，累计由 **138 → 142 / 2006**，未实现 **1864**。全库 2006 项目标仍未完成；本报告只证明这 4 项在当前主机可观测的行为，并明确列出**无法对照**的部分。

## 一、4 项逐项证据

| 导出 | 原序号 | 独立实现 | 测试 |
|---|---:|---|---|
| `XInitXCGUI` | 1013 | `src/init_core.cpp` | `tests/init_core_test.cpp` |
| `XExitXCGUI` | 896 | 同上 | 同上 |
| `XC_IsInit` | 351 | 同上 | 同上 |
| `XC_RegisterWindowClassName` | 387 | 同上 | 同上 |

四项在 SDK 头文件 中均有参考声明（`XInitXCGUI` 参数为 `BOOL bD2D`，`XC_RegisterWindowClassName` 参数为 `const wchar_t*`），`tools/check_abi.py` 逐项比对返回类型、参数与 `WINAPI`，输出 `142 = 130 SDK + 12 documented-by-static-evidence`。

## 二、实现内容（真实行为，非空壳）

`XInitXCGUI(bD2D)` 的初始化顺序（本次验收口径）：

1. 先置"正在初始化"标志再做事，因此重入/二次调用返回 `0`（与参考实现顺序一致）；
2. `CoInitialize(nullptr)`、`HeapSetInformation(HeapEnableTerminationOnCorruption)`；
3. 记录模块实例，注册窗口类 `XCGUI`；失败按 `XCGUI:%d` 重试（上限 100 次）；
4. `RegisterClipboardFormatW("HTML Format")` 与 `RegisterClipboardFormatW("XCGUI_RichEdit_Format")`；
5. 加载 `Shcore`；
6. `bD2D` 为真时探测硬件 `D3D11CreateDevice`，再 `LoadLibraryW(d2d1)`/`LoadLibraryW(DWrite)`、解析 `D2D1CreateFactory`/`D2D1MakeRotateMatrix`/`DWriteCreateFactory`，创建 `ID2D1Factory`、`IWICImagingFactory`、`IDWriteFactory`；任一步失败即释放全部并回落 GDI+；
7. `GdiplusStartup`；
8. 置完成标志、清"正在初始化"标志。

`XExitXCGUI()`：释放 D2D/WIC/DWrite 工厂与模块、`GdiplusShutdown`、`CoUninitialize`、对每个登记的类名 `UnregisterClassW`、清空登记表与标志；未初始化时为空操作，可安全重复调用。

`XC_IsInit()` 返回完成标志。

`XC_RegisterWindowClassName(name)`：`name == nullptr` 返回 `0`；目标类已存在（`GetClassInfoExW` 命中）返回 `1`；否则以 `CS_DBLCLKS`、`cbSize = sizeof(WNDCLASSEXW)` 与内部 WndProc 调 `RegisterClassExW`，成功则登记类名并返回 `1`，失败返回 `0`。

实现备注（不影响行为口径，但记录在案）：

- `src/init_core.cpp` 不包含 `include/XCGUI`：该参考头自带的 `struct POINTF` 与 `ocidl.h` 的中 `POINTF` 冲突（头内注释本身建议使用时注释掉该定义），而本文件四个导出只用 `BOOL`/`wchar_t`，故直接绕开而不是改公共头；
- `XC_RegisterWindowClassName` 与初始化路径共用无锁内部函数 `RegisterClassLocked`，因为 `XInitXCGUI` 全程持有非递归互斥量，参考实现也没有重入保护；
- WIC 用 `__uuidof(IWICImagingFactory)` 同时作 CLSID/IID（两者同 GUID），不引入额外 `uuid.lib` 符号。

## 三、实现 侧状态机断言（16 项检查）

`xcgui_init_test.exe`（`RESULT=PASS checks=16 failures=0`）覆盖：

- 进程启动时 `XC_IsInit()` 为 `0`；
- 新窗口类注册返回 `1`，同类再注册仍返回 `1`，且可用 `GetClassInfoExW` 查到；
- `nullptr` 类名返回 `0`；
- 首次 `XInitXCGUI(FALSE)` 返回 `1`，`XC_IsInit()` 变为 `1`，`XCGUI` 类被真实注册；
- 二次 `XInitXCGUI(FALSE)` 返回 `0`；
- `XExitXCGUI()` 后 `XC_IsInit()` 为 `0` 且 `XCGUI` 类被注销；
- 重复 `XExitXCGUI()` 安全；
- `XInitXCGUI(TRUE)`（D2D 路径）在无 D3D11 设备的主机上仍成功并置位（回落 GDI+），退出后清态；
- 退出后第三次 `XInitXCGUI(FALSE)` 仍成功，证明 `CoInitialize`/GDI+ 可再次初始化。

## 四、隔离参考实现对照

两个独立进程运行同一测试源码；本库一侧通过导入库调用。**3 条非 RESULT 观测逐字节一致**：

| 观测 | 双方结果 |
|---|---|
| `INIT\|is-init-before` | `0` |
| `INIT\|register-class` | `1,1` |
| `INIT\|register-null` | `0` |

`PASS XInitXCGUI core 4 exports (state/class only): 3 identical observations`。

**明确未对照**：参考实现 `XInitXCGUI` 在本无头主机**实测挂起超过 120 秒**（首次调用即阻塞），无法在隔离进程中执行，因此初始化链本身（COM/D2D/WIC/DWrite/GDI+/剪贴板格式）只由 实现 侧断言验收，不计入"与参考实现一致"。`tools/api_catalog.py` 因此只把 `XC_IsInit`、`XC_RegisterWindowClassName` 计入 `ORACLE_COMPARED_APIS`（118 项），`XInitXCGUI`/`XExitXCGUI` 不冒充已对照。

## 八、本批未满足的合同条目

1. 仍是 142 个临时压缩序号，`missing=1864`、`export-ordinal mismatches=142`，全库门禁退出 1；
2. `implemented=142`、`not_implemented=1864`，未达到 2006/0；
3. 参考实现 `XInitXCGUI` 在本机无头环境挂起（>120 s），初始化链未能做隔离对照，只做 实现 侧断言；
4. 参考实现退出路径中依赖真实窗口/控件与后端体系的部分（关闭内部窗口、停止动画、自定义退出回调、剪贴板格式注销）在本批无对应模型，未实现也未声明完成；
5. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现。
