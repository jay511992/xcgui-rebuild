# 142 项验收：核心初始化 `XInitXCGUI` / `XExitXCGUI` / `XC_IsInit` / `XC_RegisterWindowClassName`（4 项）

本批实现四个**核心初始化导出**，累计由 **138 → 142 / 2006**，未实现 **1864**。全库 2006 项目标仍未完成；本报告只证明这 4 项在当前主机可观测的行为，并明确列出**无法对照**的部分。

## 一、4 项逐项证据

| 导出 | 原序号 | VA | 反编译证据 | 独立实现 | 测试 |
|---|---:|---|---|---|---|
| `XInitXCGUI` | 1013 | `0x180022460` | `decompiled/0002/0000000180022460.cpp`（转发 `sub_180021900`） | `src/init_core.cpp` | `tests/init_core_test.cpp` |
| `XExitXCGUI` | 896 | `0x180022560` | `decompiled/0002/0000000180022560.cpp`（转发 `XExitXCGUI_0`） | 同上 | 同上 |
| `XC_IsInit` | 351 | `0x180022570` | `decompiled/0002/0000000180022570.cpp` | 同上 | 同上 |
| `XC_RegisterWindowClassName` | 387 | `0x180018CD0` | `decompiled/0001/0000000180018cd0.cpp` | 同上 | 同上 |

四项在 `module_xcgui.h` 中均有官方声明（`XInitXCGUI` 参数为 `BOOL bD2D`，`XC_RegisterWindowClassName` 参数为 `const wchar_t*`），`tools/check_abi.py` 逐项比对返回类型、参数与 `WINAPI`，输出 `142 = 130 SDK + 12 documented-by-static-evidence`。

## 二、实现内容（真实行为，非空壳）

`XInitXCGUI(bD2D)` 按 `sub_180021900` 的控制流实现：

1. 先置"正在初始化"标志再做事，因此重入/二次调用返回 `0`（与原库顺序一致）；
2. `CoInitialize(nullptr)`、`HeapSetInformation(HeapEnableTerminationOnCorruption)`；
3. 记录模块实例，注册窗口类 `XCGUI`；失败按 `XCGUI:%d` 重试（上限 100 次）；
4. `RegisterClipboardFormatW("HTML Format")` 与 `RegisterClipboardFormatW("XCGUI_RichEdit_Format")`；
5. 加载 `Shcore.dll`；
6. `bD2D` 为真时探测硬件 `D3D11CreateDevice`，再 `LoadLibraryW(d2d1.dll)`/`LoadLibraryW(DWrite.dll)`、解析 `D2D1CreateFactory`/`D2D1MakeRotateMatrix`/`DWriteCreateFactory`，创建 `ID2D1Factory`、`IWICImagingFactory`、`IDWriteFactory`；任一步失败即释放全部并回落 GDI+；
7. `GdiplusStartup`；
8. 置完成标志、清"正在初始化"标志。

`XExitXCGUI()`：释放 D2D/WIC/DWrite 工厂与模块、`GdiplusShutdown`、`CoUninitialize`、对每个登记的类名 `UnregisterClassW`、清空登记表与标志；未初始化时为空操作，可安全重复调用。

`XC_IsInit()` 返回完成标志。

`XC_RegisterWindowClassName(name)`：`name == nullptr` 返回 `0`；目标类已存在（`GetClassInfoExW` 命中）返回 `1`；否则以 `CS_DBLCLKS`、`cbSize = sizeof(WNDCLASSEXW)` 与内部 WndProc 调 `RegisterClassExW`，成功则登记类名并返回 `1`，失败返回 `0`。

实现备注（不影响行为口径，但记录在案）：

- `src/init_core.cpp` 不包含 `include/xcgui_rebuild.h`：该官方头自带的 `struct POINTF` 与 `ocidl.h` 的中 `POINTF` 冲突（头内注释本身建议使用时注释掉该定义），而本文件四个导出只用 `BOOL`/`wchar_t`，故直接绕开而不是改公共头；
- `XC_RegisterWindowClassName` 与初始化路径共用无锁内部函数 `RegisterClassLocked`，因为 `XInitXCGUI` 全程持有非递归互斥量，原库也没有重入保护；
- WIC 用 `__uuidof(IWICImagingFactory)` 同时作 CLSID/IID（两者同 GUID），不引入额外 `uuid.lib` 符号。

## 三、rebuilt 侧状态机断言（16 项检查）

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

## 四、隔离原库对照

`tests/init_core_test.cpp` 双编译：一侧链接新导入库，一侧仅 `LoadLibraryW` 经 SHA-256 门禁的原件；两侧都先自证对方镜像不存在。共 **3 条非 RESULT 观测逐字节一致**：

| 观测 | 双方结果 |
|---|---|
| `INIT\|is-init-before` | `0` |
| `INIT\|register-class` | `1,1` |
| `INIT\|register-null` | `0` |

`PASS XInitXCGUI core 4 exports (state/class only): 3 identical observations`。

**明确未对照**：原件 `XInitXCGUI` 在本无头主机**实测挂起超过 120 秒**（首次调用即阻塞），无法在隔离进程中执行，因此初始化链本身（COM/D2D/WIC/DWrite/GDI+/剪贴板格式）只由 rebuilt 侧断言验收，不计入"与原库一致"。`tools/api_catalog.py` 因此只把 `XC_IsInit`、`XC_RegisterWindowClassName` 计入 `ORACLE_COMPARED_APIS`（118 项），`XInitXCGUI`/`XExitXCGUI` 不冒充已对照。

## 五、命令与退出码

在工作区根目录执行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；`xcgui-acceptance-steps.json` 记录 **29 个子命令全部退出 0**，其中：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `142 = 130 SDK + 12 documented-by-static-evidence` |
| 离线 PE | `exports 142, slots=142, no forwarders`；13 个 EXE 导入新 DLL，1 个动态卸载 EXE 无静态导入 |
| 旧 265 / XML 2786 | 零失败 |
| 九轮卸载 / 动画时钟 / 调试输出 | `165` / `49` / `4` 项检查全通过 |
| 核心初始化（本批新增） | `16` 项检查（`RESULT=PASS`） |
| 初始化状态/类注册对照（本批新增） | `3 identical observations` |
| CTest | **24/24 passed** |
| 台账 | `implemented=142; not_implemented=1864; remaining XTemp_*=7` |

阶段分类随之调整并写入断言：`XInitXCGUI`/`XExitXCGUI` 无 `_` 家族前缀，此前落入阶段 5 默认分支；显式分类后阶段 3 由 **1182 → 1184**、阶段 5 由 **451 → 449**（`XC_IsInit`/`XC_RegisterWindowClassName` 本来就在阶段 3）。

全库门禁如实退出 **1**：`names=142/2006; slots=142/2006; missing=1864; extra=0; original-ordinal mismatches=142`。

## 六、交付哈希（`dist/x64/`，19 个文件 + 4 个 fixtures）

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 161280 | `af072e19b829e217cbcc8c29c6c047356e51395f9368dadc474235b4afabc89d` |
| `XCGUI_rebuilt.lib` | 31008 | `11dfa6c97f8a7aec67c53d5996272b9a6073ec4412df7850e36f2db628290246` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 2318 | `9949466c97ca15b9d0f1e70db069de0b636506ec669ad2a3d49365dfb82e0bc9` |
| `xcgui_temp_test.exe` | 45056 | `fdf9d93892d0354a9c916f5a3ee48db4bd8f3f511ad3ba19dd21e399c9c10761` |
| `xcgui_xml_test.exe` | 115712 | `48b3ed9c0756818685315b359d947914541202595edad0524ca63e8b9fd9b463` |
| `xcgui_utility_test.exe` | 20480 | `2733cad190c24bc325e9964527daf3015411321018839dc9d2c8e991a0130980` |
| `xcgui_ease_test.exe` | 16896 | `2070ed5dc9b6006a8862b77113468ae3ba4d7f587bd61a74a1e3656450787974` |
| `xcgui_loader_path_test.exe` | 16896 | `96dee549dfdfea2ab168f7efb060e32c973a42a16de38153a614e22951f8aa65` |
| `xcgui_object_model_test.exe` | 22016 | `ca7fbeee797fd35a05f067fe4b37decc9d4a69349f1d0433aedbbb0485ec6fb8` |
| `xcgui_font_test.exe` | 16896 | `2f3c59be8b375ca28aacc9b1f00041366f9f59bf294e8595aedda12c7d3bd54f` |
| `xcgui_font_sources_test.exe` | 72192 | `5743f802f762e5ccfacc85a0eb4b07395c88351576659ec44f76543e769a03ef` |
| `xcgui_text_measure_test.exe` | 59392 | `b50fd59aa51272fee21097c318a542949dab849d8bc1e080b82d2a943a28437b` |
| `xcgui_default_font_unload_test.exe` | 36864 | `b955577b588a7a255640a2ff70d4b2fc60e93415bbdf130dd28f7138a4b1e8c2` |
| `xcgui_anima_lifecycle_test.exe` | 25600 | `6163e5a6fd2afc3815978cf7bf2cb4db50204a61abcb83e8c0af59b72fb04106` |
| `xcgui_anima_state_test.exe` | 18944 | `df13066ab54675980a8638ab2d7c48618d98acaf72f2499b0a375c87e067abf5` |
| `xcgui_debug_test.exe` | 24064 | `fb181fa6dd9d0cde9c7e0b19c858966edc1932d3de15fc9dc0bc0d59bb01a545` |
| `xcgui_init_test.exe` | 14336 | `e3b0e56e872450a6de03e937a022d1197961a4e08f43fd55bba0346bc8e1d404` |

另含 `fixtures/tree.xml`、`listbox.xml`、`list.xml`、`listview.xml`；每个交付件都由 `Copy-Verified` 与构建输出逐字节校验。DLL 新增导入 `ole32.dll`（`CoInitialize`/`CoCreateInstance`）与 `gdiplus.dll`（`GdiplusStartup`）。

## 七、原件与历史保护

`XCGUI.dll`=`fd3e5d32…880d`、`XCGUI.lib`=`332f408a…8ca`、`module_xcgui.h`=`08a1e357…882e` 前后一致；`xcgui_recovered/` 全树不变、旧校验器两次退出 0；`VERIFICATION-*.md` 与 `EVIDENCE*.md` 历史报告未被改写（本批只新增 `VERIFICATION-142.md`）。

## 八、本批未满足的合同条目

1. 仍是 142 个临时压缩序号，`missing=1864`、`original-ordinal mismatches=142`，全库门禁退出 1；
2. `implemented=142`、`not_implemented=1864`，未达到 2006/0；
3. 原件 `XInitXCGUI` 在本机无头环境挂起（>120 s），初始化链未能做隔离对照，只做 rebuilt 侧断言；
4. 原库退出路径中依赖真实窗口/控件与后端体系的部分（关闭内部窗口、停止动画、自定义退出回调、剪贴板格式注销）在本批无对应模型，未实现也未声明完成；
5. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现。
