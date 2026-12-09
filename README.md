# XCGUI 独立实现：已核验374 / 2006个行为入口

> 本仓库公开的是 XCGUI 导出入口的独立实现源码与验收记录。由参考实现生成的测试期望数据不在仓库内。源码以 MIT 许可发布，内置 pugixml 保留其原 MIT 许可。



当前公共包验收 **374/2006 个行为入口，剩余1632项行为未完成**。PE导出429项，其中55项仍待补完整行为，另有1577项尚未导出。公共Release 144/144步骤、454/454 CTest通过；实际dist新编动态及LIB链接消费者通过，原ordinal零差异。



新增XFont_CreateFromFile@905、XFont_CreateFromMem@909、XFont_CreateFromRes@910，支持真实私有字体查询、四种文本测量、默认字体和type62显示。GDI+/DWrite在96/144 DPI的普通字体及私有字形完整RGB对照通过；原生克隆、来源寿命、失败恢复和真实卸载已验证，具体条件见本轮报告。接续SVG及ZIP来源；44个ListView支撑入口及11个Table绑定/销毁入口仍待完整行为。



[本轮正式验收](docs/VERIFICATION-374.md) · [当前进度](docs/PROGRESS.md) · [行为覆盖台账](docs/COVERAGE.md)



以下197/193描述为历史发布记录。



当前发布 **197 项已实现、1809 项待实现**。本批新增四个窗口手动 DPI 导出，补齐五个既有窗口几何入口在非 96 DPI 下的坐标与返回值行为。公共 Release 39/39 步、33/33 CTest 通过；29 件交付含 `xcgui_window_dpi_test.exe`。DPI 的 854 条正式包与参考实现观测一致，累计 175 个唯一导出与参考实现对照。严格全库门禁退出 1，尚缺 1809 项，197 个序号与参考实现不符。[197 项正式报告与复验命令](docs/VERIFICATION-197.md) · [覆盖台账](docs/COVERAGE.md) · [交接文档](docs/HANDOFF.md)



GDI+ 五组填充实验在参考实现与系统 GDI+ 上逐字节匹配。结果覆盖透明度、红蓝通道和坐标偏移，候选的 17 个实现端接口仍待实现。[像素证据](docs/EVIDENCE-XDRAW-CORE.md)



## 193 项发布时的使用说明和历史验收



本目录是独立实现的 C++17 工程。当前 **193 项已实现、1813 项未实现**：原 173 项加全部 **20 个 `XDraw_GDI_*`**；其中 **171 个唯一导出**已与隔离参考实现对比，累计 **2659 条一致观测（原 1722 + 本批 937）**。正式 Release 公共入口 **37/37 子命令退出 0、32/32 CTest 通过、28 件 dist 交付**。



这是可用子集，完整 2006 项目标尚未完成。PE 只有 **193 个命名导出／槽位**，且 **193 个序号均与原序号不匹配**；全库门禁仍退出 **1**，不能作为完整实现替代物。七个 `XTemp_*` 仍未实现。`XDraw_*` 共 134 项，当前 **28=8 core+20 GDI** 已实现，余 **106**。



最新依据：[193 项正式验收报告](docs/VERIFICATION-193.md)、[覆盖台账](docs/COVERAGE.md)、[CSV](docs/coverage.csv)、[逐 GDI 接口证据](docs/EVIDENCE-XDRAW-GDI.md)。[173 项报告](docs/VERIFICATION-173.md)及更早各批报告保留历史原文；旧报告中的 paint 推断以[画布核证据的纠正](docs/EVIDENCE-XDRAW-CORE.md)为准。历史数量不代表当前覆盖。



## 正式公共验收入口



在仓库根目录执行：



```powershell

$ErrorActionPreference = 'Stop'

$env:PI_SCRATCH_DIR = Join-Path $PWD '.scratch\build'

$env:PYTHONIOENCODING = 'utf-8'

$env:PYTHONDONTWRITEBYTECODE = '1'

$env:PATH = 'I:\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;' + $env:PATH

& 'C:\Program Files\PowerShell\7\pwsh.exe' -NoProfile -ExecutionPolicy Bypass -File '.\xcgui_rebuild\build.ps1' -Configuration Release

exit $LASTEXITCODE

```



`PI_SCRATCH_DIR` 必须为获准的绝对会话目录；入口将中间文件放在其 `xcgui-rebuild-build/cmake-release` 下，无系统临时目录兜底。本机已安装 VS 内置 CMake **3.31.6-msvc6** 经当前进程 PATH 优先路由；不改全局环境、不联网、不下载、不安装。参考实现只由哈希验证后的专用隔离 probe 执行，构建产物 与正常测试不加载或链接参考实现。



入口依次核验参考实现与旧恢复成果、**193=181 SDK+12 静态证据**声明、干净 MSVC x64 构建、交付复制字节、精确 PE 导出／导入；运行全部旧回归、新 GDI smoke 和隔离对照、32 CTest；复核保护门禁后才生成并校验台账。[完整日志](.scratch/xcgui-510b546b/evidence/acceptance-release-20261201-191238.log)与[37 步命令／退出码](.scratch/xcgui-510b546b/evidence/acceptance-steps-verified.json)均保留。



严格全库门禁独立运行：`python -B .\xcgui_rebuild\tools\check_full_exports.py --dll .\xcgui_rebuild\dist\x64\XCGUI_rebuilt.dll`。本次结果仍为 `names=193/2006, slots=193/2006, missing=1813, extra=0, original-ordinal mismatches=193`，退出 1。



## 本批：原生 GDI 20 项



`XDraw_GDI_*` 在调用方 HDC 上真实绘制，包含 brush／pen／region 创建与释放、背景模式／裁剪、矩形／椭圆／线／图标、BitBlt／AlphaBlend 和 SetPixel。保留源代码证据确定的偏移、输入不变及所有权规则：CreateBrush/CreatePen 不自动选入；BitBlt2 源 y 加偏移；AlphaBlend 使用 BYTE(alpha) 且 AlphaFormat=0；Restore/Destroy 清理库建对象，调用方 DC／外部对象由调用方管理。



正式交付 `xcgui_draw_gdi_test.exe` **6732 检查通过**，隔离参考实现 **6798 检查通过**，正式对照 **937 条一致观测**。QA scoped 证据另核对 **79 份完整 BGRA／1,294,336 字节**，参考实现、构建产物与两端 native 参考四组逐字节相同；每侧四轮 **316 次／5,177,344 字节**的全缓冲检查。详见[正式报告](docs/VERIFICATION-193.md)与[QA buffer 审计](.scratch/xcgui-510b546b/qa/audit.json)，不把重复字节检查计算为额外 API 覆盖。



同 HDRAW 经 Restore 后重新创建五类对象、外部 HRGN 生命周期、边界／失败返回和实现端安全失败均已测试。无效句柄安全失败仍与参考实现 fatal 不同；OOM、其他 OS、任意 caller-HDC 并发修改未全面验证。Polygon 失败后在 Restore 之前核验瞬时资源的 P3 盲点仍保留。



## 交付



`dist/x64/` 共 **28 件**：DLL 与匹配 LIB、三份公共头、**17 个正常测试 EXE**（包括新增 `xcgui_draw_gdi_test.exe`）、一个动态卸载 EXE、一个插件夹具 DLL、四份 XML 样本。17 个正常测试导入新 DLL；动态卸载测试无静态新库导入。全量公共头中的声明不代表未实现 API 已导出。[正式报告的逐文件哈希表](docs/VERIFICATION-193.md)与[产物清单](.scratch/xcgui-510b546b/evidence/release-193-reconciliation.json)对应实际交付，不以早期 backend／QA scratch 产物替代。



## 画布核与 GDI+ 边界



旧 8 项画布核仍保留：CreateGDI／Destroy／GetHDC／SetOffset／GetOffset 和三个工厂 getter，13 条旧对照观测。旧零像素探针观察保留，但撤回“空 paint 矩形裁剪／必须先 WM_PAINT”的因果推断：`sub_18006FF60` 是坐标变换；SDK `RGBA=0xAABBGGRR`，首例 RGB 红色的 alpha=0。新的不透明绘制矩阵本轮未运行，建议的 **17 项 GDI+ 状态／图元仍未实现**，`XDraw_Create` 所需 D2D 目标也未实现。已验收的原生 GDI 20 项不依赖这些未实现状态／图元。[修正依据](docs/EVIDENCE-XDRAW-CORE.md)。



以下按批次保留既有实现记录，具体旧批次计数只属于当时验收。



## 上一批：窗口对象核（18 项）



`XWnd_Create`/`CreateEx`、`DestroyWindow`、`GetHWND`、id/名称/标题的读写、`GetRect`/`SetRect`/`SetPosition`/`GetClientRect`、`Show`/`ShowWindow`、`ClientToScreen`/`ScreenToClient` 共 **18 项**：句柄背后是**真实 Win32 窗口**（类名 `XCGUI`、`WS_POPUP`、创建即隐藏），对象类型 1 使 `XC_IsHWINDOW` 成立。逐项实测规范见 [窗口核证据](<.\docs\EVIDENCE-XWND-CORE.md>)。



双端对照 **17 条观测逐行一致**，包括 `ShowWindow(SW_HIDE)` 返回的参考值 `24`、`SetTitle` 不改 Win32 窗口文本、无边框窗口客户区等于请求尺寸、销毁后类型变 `-1`。既有计数观测为普通窗口参考实现增量 **2**、实现增量 **1**，旧测试仅断言参考实现“增量 > 0”。193 发布补正：静态构造／登记链确认第二个对象为窗口持有的 **XBkM 背景管理对象**，撤回旧“body 元素”解释；本轮未额外动态查询 XBkM，**句柄计数与背景绘制仍不等价**。见[窗口证据补正](docs/EVIDENCE-XWND-CORE.md)与[advisor 依据](.scratch/xcgui-510b546b/evidence/advisor-window-contract-REPORT.md)；[165 项报告](docs/VERIFICATION-165.md)和旧测试保留历史原文。本补正不增加导出或实现 W1。



## 上一批：初始化保真度校正与双端全量对照



上一批之后，本批**没有新增导出**，而是纠正三处与参考实现不一致的实现，并把此前"无法对照"的初始化链改为**双端全量对照**：



1. **WIC 类 ID 用错**：`CoCreateInstance` 传了 `IID_IWICImagingFactory`（返回 `REGDB_E_CLASSNOTREG`），导致 D2D 后端被静默放弃。改用 `CLSID_WICImagingFactory` 后，`XInitXCGUI(TRUE)` 在本机真实创建三个工厂并把后端标志设为 1，与参考实现一致。

2. **退出后后端标志**：参考实现 `XExitXCGUI` 只释放工厂、**不清零** `dword_18033A6E0`，实测退出后 `XC_IsEnableD2D()` 仍为 1。本工程原先会清零，已改为参考实现语义。

3. **终止语义**：二次 `XInitXCGUI` 与未初始化时的 `XExitXCGUI` 在参考实现中经 `XC_DebugPrintf(2, …)` → `XDebug_Print(2, …)` 走 `exit(0)`，调用者不会返回。本工程原先分别返回 `0` 和静默返回，现已照此实现。



**同时撤回一条错误结论**：142 批记录的"参考实现 `XInitXCGUI` 在本无头主机挂起 >120 s"经复测为**测量错误**——`XInitXCGUI(FALSE)` 与 `(TRUE)` 都在 1 秒内返回。因此初始化链、D2D 工厂与后端标志（含初始化后与退出后状态）现在全部进入隔离对照：初始化 **10 条**、D2D/插件 **14 条**观测逐行一致，其中两个"会终止进程"的行为用子进程退出码双向比对。详见 [152 项校正报告](<.\docs\VERIFICATION-152.md>)。



这一校正解除了后续大块家族的前置障碍：`XDraw_*`（134 项）与窗口/控件族需要一个**可初始化的参考实现进程**做像素与行为对照，现在这个前提成立。窗口核的实测规范（创建/几何/标题/显示/销毁的逐项结果）已固化在 [窗口核证据](<.\docs\EVIDENCE-XWND-CORE.md>)，下一步按它实现 `XWnd_*`。



## 上一批：Direct2D 后端查询与插件 DLL 加载器（5 项）



`XC_GetD2dFactory`、`XC_GetWicFactory`、`XC_GetDWriteFactory` 返回 `XInitXCGUI` 真正创建的 `ID2D1Factory`／`IWICImagingFactory`／`IDWriteFactory`，`XC_IsEnableD2D` 返回后端标志（参考实现全局状态 `+704`，由初始化写入）；四者与参考实现一样不加锁，初始化前全为 0。`XC_LoadDll` 执行 `LoadLibraryW`，命中 `LoadDll` 导出即以 `void(void)` 调用插件入口点，再返回模块句柄。



本批同时修正 142 批的一处偏差：反编译显示 **GDI+ 只在非 D2D 路径启动**（`bD2D` 为假或任一 D2D 步骤失败），D2D 全链成功时参考实现并不 `GdiplusStartup`；D3D11 探测参数也已对齐参考实现的 6 档 feature level／flags `0x20`／SDK 7。



测试 **22 项检查**覆盖未初始化全 0、GDI+ 路径不创建 D2D 对象、退出清态、`XInitXCGUI(TRUE)` 后"标志与三个工厂严格一致"（不存在部分初始化）、以及插件加载的完整成功／失败矩阵（夹具计数 0→1→2、重复加载同句柄、缺失模块、`nullptr`、无入口点模块）。隔离对照得 **14 条观测完全一致**（含初始化后与退出后的标志／工厂状态），其中参考实现同样把夹具计数推到 1 和 2，属真实行为对照。见 [147 项验收报告](<.\docs\VERIFICATION-146.md>)。



## 上一批：核心初始化（4 项）



`XInitXCGUI`、`XExitXCGUI`、`XC_IsInit`、`XC_RegisterWindowClassName` 按 `sub_180021900`／`XExitXCGUI_0` 的控制流独立实现：`CoInitialize`、`HeapSetInformation`、注册 `XCGUI` 窗口类（失败按 `XCGUI:%d` 重试 100 次）、两个剪贴板格式、`Shcore`、可选 D3D11 探测与 d2d1／DWrite／WIC 工厂、`GdiplusStartup`；退出时释放全部后端、`GdiplusShutdown`、`CoUninitialize`、逐个注销登记的窗口类。先置"正在初始化"标志再做事；二次调用与未初始化时的退出都会进入参考实现的 `XC_DebugPrintf(2, …)` 分支并**终止进程（exit 0）**，本工程照此实现（见 152 批校正）。



测试 **16 项检查**覆盖初始未初始化、类注册／重复注册／`nullptr` 拒绝、首次 init 置位与 `XCGUI` 类真实可查询、二次 init 返回 0、退出清态与类注销、`XInitXCGUI(TRUE)` 在本机真实启用 D2D、退出后可再次初始化。与隔离参考实现对照得 **10 条观测一致**；二次 init 与重复退出的终止语义由独立探针在参考实现上实测为退出码 0，实现侧以子进程断言同一行为。注意：142 批曾记录"参考实现 init 挂起 >120 s"，该结论是测量错误，本批已改为双端全量对照，详见 [152 项校正报告](<.\docs\VERIFICATION-152.md>)。见 [142 项验收报告](<.\docs\VERIFICATION-142.md>)。



## 上一批：调试输出（4 项）



`XDebug_OutputDebugStringA`、`XDebug_OutputDebugStringW`、`XDebug_Print`、`XDebug_Set_OutputDebugString_UTF8` 在原 PE 中没有官方声明，本批补齐 x64 静态证据（`docs/undocumented-abi.csv` 与 `include/xcgui_undocumented.h`）后按实测语义实现。



`XDebug_Set_OutputDebugString_UTF8(enable)` 写全局开关。`XDebug_OutputDebugStringW` 在开关开启时用手写编码器（每 UTF-16 码元 1–3 字节、2048 字节预算）转 UTF-8 后输出，字节级对照确认 `中`=`e4b8ad`、`é`=`c3a9`；关闭时直接 `OutputDebugStringW`。`XDebug_OutputDebugStringA` 在开关开启时参考实现只做 CP_ACP→UTF-16 转换而**不输出任何内容**，本工程复现该实测行为。`XDebug_Print` 先输出消息，`level >= 2` 在默认标志下按原控制流 `exit(0)`；文件追加入口由未实现的初始化标志控制，已在报告中列为不可达边界。



DBWIN 调试缓冲按 PID 过滤后逐字节抓取：**8 条观测与参考实现一致**；另有 NULL 安全扩展、负值开关与致命分支子进程退出码检查。见 [138 项验收报告](<.\docs\VERIFICATION-138.md>)。



## 上一批：动画生命周期、动画组与动画项状态（16 项）



`XAnima_Start`、`XAnima_Stop`、`XAnima_Pause`、`XAnima_Run`、`XAnima_SetCallback`、`XAnima_ReleaseEx` 驱动**单调时钟的真实调度线程**（4 ms 节拍）；`XAnimaGroup_Create`、`XAnimaGroup_AddItem` 建立 type-132 动画组并按插入顺序推进成员；`XAnimaItem_EnableAutoDestroy`、`XAnimaItem_EnableCompleteRelease`、`XAnimaItem_SetCallback`、`XAnimaItem_SetUserData`、`XAnimaItem_GetUserData` 管理 type-133 动画项状态；`XAnimaMove_SetFlag`、`XAnimaRotate_SetCenter`、`XAnimaScale_SetPosition` 按参考实现在 `+64` 记录的 1/2/3 类别判别器校验类别后写入参数。



**可观测语义**：开始／暂停／恢复／停止按真实经过时间推进；暂停期间帧数和插值值都不变；停止后不再完成；完成回调恰好触发一次并带 `flag = 1`；`auto_destroy` 项在自身完成时撤回首句，`complete_release` 项在序列完成时撤回首句，序列 `auto_destroy` 在完成时撤回序列句柄。每帧的 `funAnimationItem(hItem, pos)` 中 `pos` 按项类别取值：alpha 为 0..255 当前值，move 按 `animation_move_` 位选轴（两轴都开时报告 x+y），rotate 为角度加枢轴相位 `atan2(cy, cx)`，scale 按 `position_flag_` 选轴，其余为 0..1 进度。因此三个配置接口的取值会直接改变可观测插值，而不是写入不可读字段。



**与参考实现的边界**：参考实现在 UI 定时器（`sub_18012DA60`，由窗口消息泵驱动 `GetTickCount`）里推进动画，本工程没有窗口／消息循环，改用自带单调时钟线程；回调在调度线程执行，调用方需自行同步。`XAnima_ReleaseEx` 只按运行列表计数，因此同一对象会被重复报告，这与隔离对照测得的参考实现行为一致；本工程 `XAnima_Start` 会主动接入调度器（参考实现依赖先前的 `XAnima_Run` 挂接），这一组合已在对照中排除并在报告中记录。无效／越界句柄与类别不匹配调用是安全空操作，参考实现同类分支会经 `XC_DebugPrintf` 终止进程，故不参与逐值对照。



真实时钟测试 **49 项检查**（含暂停冻结、停止抑制完成、完成回调唯一性、组内顺序、三个配置接口的插值差异、10 组无效输入）；隔离对照新增 **10 条观测**，覆盖类型、user data 往返、ReleaseEx 计数与成员匹配。见 [138 项验收报告](<.\docs\VERIFICATION-138.md>)。



## 上一批：文本测量与默认字体（6 项）



`XC_GetDefaultFont`、`XC_SetDefaultFont` 管理一个真实字体句柄及其引用；`XC_GetTextSize`、`XC_GetTextShowSize`、`XC_GetTextShowSizeEx`、`XC_GetTextShowRect` 使用真实 `Gdiplus::Font` 和 `MeasureString`，不是固定尺寸或空成功值。



**使用前提**：`XInitXCGUI` 虽已实现，但参考实现初始化时创建的五个内置字体对象不属于本批范围，因此初始化后默认字体仍为 NULL。调用者需用已实现的字体创建 API 创建字体，再显式 `XC_SetDefaultFont`；设置持有一份引用、切换释放旧引用、重复设置同一句柄不增引用。测量传 NULL 字体时使用该默认值；未设置时安全返回零尺寸，不伪造那五个内置对象。



测试覆盖八组 Arial 字号／样式、中文／Unicode、TAB、尾随空格、显式跨度、换行、32 种标志和七种宽度。四接口的长度规则、取整、标志替换优先级及 GDI+ Rect 忽略对齐的原分支均有对照证据：**906 条新增观测、2,396 对 SIZE／19,168 字节完全一致**。另完成 **九轮真正 LoadLibrary／FreeLibrary、165 项检查**；默认字体在 GDI+ Runtime 前释放，实际关闭通知并调用 Shutdown，没有跳过清理或固定加载模块。见 [文本证据与边界](<.\docs\EVIDENCE-TEXT-MEASURE.md>)。



## 原生字体查询与克隆（继续保留）



`XFont_GetFont` 返回**真实、借用的 `Gdiplus::Font*`**，调用者不可删除它；其有效期直到字体对象销毁。`XFont_CreateFromFont` 为普通可枚举字体创建独立对象，保留家族、浮点字号、样式和单位。测试使用 Arial 的 6 种样式 × 像素／点两种单位，验证实际字形和源对象删除后的使用。`FromHFONT` 不再借用输入；引用计数、默认自动释放及字体类型链也已按证据修正。



**私有字体边界**：受控参考实现文件／内存试验能解码并画出私有字体，但本机连最小 GDI+ 集合生命周期试验都在删除集合时以 `0xC0000002` 退出。文件／内存／RC 三入口不导出、不计完成；RC 成功测试尚未到达，ZIP 两入口也未实现。外部不可枚举私有字体克隆及完整 D2D 不支持。本轮普通字体卸载修复不证明私有集合清理已解决。详见 [字体历史证据](<.\docs\EVIDENCE-FONT-NATIVE.md>)。



## 六项模板 XML 加载（继续保留）



| API | 输入 | 返回 |

|---|---|---|

| `XTemp_Load` | 本地宽字符文件路径 | 单个 `HTEMP`，失败为 NULL |

| `XTemp_LoadEx` | 本地宽字符文件路径 | `BOOL`，成功发布两个模板 |

| `XTemp_LoadFromString` | NUL 终止的 UTF-8 `const char*` | 单个 `HTEMP` |

| `XTemp_LoadFromStringEx` | NUL 终止的 UTF-8 `const char*` | `BOOL` 和两个模板 |

| `XTemp_LoadFromMem` | `const void*` + 显式字节长度 `int`，不要求末尾 NUL | 单个 `HTEMP` |

| `XTemp_LoadFromMemEx` | 同上 | `BOOL` 和两个模板 |



普通类型为 `{1, 2, 4, 8, 16, 32}`；Ex 只接受 `12` 和 `48`。Ex 输出顺序固定：**12 → 列表项(8)／列表头(4)**，**48 → 列表视项(32)／列表视组(16)**，与 XML 章节顺序无关。失败清空有效输出；成功的模板由调用者分别 `XTemp_Destroy`。



### 支持的 XML 模板格式



标签区分大小写，布局根可使用 `layoutEleUI` 或 `layoutObject`：



| 类型 | 模板外壳 | 章节与载荷 |

|---|---|---|

| 1 tree | `xc_template_tree` | 第一个子节点必须是布局根 |

| 2 listBox | `xc_template_listBox` | 同上 |

| 4 list header | `xc_template_list` | 第一个匹配的 `listHeader_item` 中全部直接布局根作为列 |

| 8 list item | `xc_template_list` | 第一个匹配的 `list_Item` 中全部直接布局根作为列 |

| 16 listView group | `xc_template_listView` | `listView_Group` 的第一个子节点必须是布局根 |

| 32 listView item | `xc_template_listView` | `listView_item` 的第一个子节点必须是布局根 |

| 12 Ex list | `xc_template_list` | 头章节必需、项章节可选；两边列数可不同，均允许零列 |

| 48 Ex listView | `xc_template_listView` | 组和项章节都必需，分别满足单根规则 |



支持模板主体前**并列**的一个可选 `<head/>`，不是 `<head>` 内嵌主体，也不是任意外层包装。注释和处理指令被跳过；不读取 `head` 资源或把外壳／章节属性映射为模板元数据。



**已确认的源差异**：普通列表 4／8 的文件接口允许匹配章节包含零／一／多列；字符串／内存接口要求至少两列。Ex12 的所有来源都允许零／一／多列。这是静态证据对应的控制流，不是自行制定的渲染规则。



嵌套元素、参考标签名、大小写、属性及节点顺序被保留。支持中文、补充平面 Unicode、`amp/lt/gt/quot/apos` 和十进制／十六进制字符实体。属性参考 TAB／换行按 XML 规则转换为空格；字符实体中的换行保持字符值。兼容原节点拷贝路径的重复同名属性采用最后值覆盖、保留首次位置；不同大小写名称仍是不同属性。



资源、图片、文件名和 `@资源名` 只作为属性文本，不代表已解析资源或已创建控件。未知后代标签也被保留；其内部派生分类为 125，不是 UI 对象句柄。



Ex12 仅解释顶层列的非空 `tempExtend.start`，按十进制前缀转换要求 ≥0；`tempExtend.count` 默认 0，范围 0..999。空 start／仅 count／嵌套节点不触发解释。不会扩展列、要求两侧列数相同或发明未确认的第三个元数据字段。



### 明确的支持限制和安全扩展



- 输入只支持合法 UTF-8（可选 BOM）；可选 XML 1.0 声明只允许 UTF-8 编码，伪属性使用字面值并按 `version`、可选 `encoding`、可选 `standalone` 顺序。

- 上限：16 MiB 输入、128 层元素、100,000 个元素、每元素 4,096 个属性；可接受一个末尾 NUL，显式跨度中的嵌入 NUL 拒绝。

- 拒绝 DTD／外部实体／其他声明编码／CDATA／有意义的文本节点；不访问网络、不展开外部实体。参考实现可能把 PCDATA／CDATA 保留成空标签子节点，本工程没有复现该路径。

- 文件路径只读本地磁盘，支持中文、空格和当前目录相对解析；拒绝 UNC／设备路径／网络盘。未实现参考实现全局搜索目录及加载回调，当前目录解析不宣称与其等价。

- NULL 输入、非法类型、非法长度及 NULL／别名 Ex 输出有安全失败路径。调用者仍须提供有效可读的输入跨度／NUL 字符串和有效可写输出；不保证任意无效地址、悬空指针或不足长度的缓冲区可恢复。



这是受限的**模板 XML 解析器**，不是通用 XML 验证器。限额、格式拒绝、NULL／别名守卫及更严格 UTF-8 校验属于明确的支持范围／安全扩展，不能据此推断参考实现全部未公开行为。



## 新增 26 项底层工具 API（`XC_*`）



字符串／UTF-8 转换、整数与浮点格式化、矩形运算、堆分配、字体初始化及颜色／十六进制转换。官方头已声明 19 项；`XC_i64tow`、`XC_fftow`、`XC_HexToColor`、`XC_HexToColorA`、`XC_HexToDec`、`XC_HexToDecA`、`XC_ColorToHex` 这 7 项在原 PE 中存在但官方头没有声明，其 x64 调用约定、参数与返回类型记录在 [未公开 ABI 证据](<.\docs\undocumented-abi.csv>)。



这 26 项全部在隔离进程中与目标库逐值对照：50 条观测完全一致，两侧进程各自校验未加载对方映像。



## 新增 12 项缓动 API（`XEase_*`）



`XEase_Linear`、`Quad`、`Cubic`、`Quart`、`Quint`、`Sine`、`Expo`、`Circ`、`Elastic`、`Back`、`Bounce` 与派发函数 `XEase_Ex`。公式取自参考实现静态反编译，并在隔离进程中对 7 个位置 × 3 种方向 × 10 种曲线逐值比对：**624 条观测浮点位级完全一致**，含 `XEase_Ex` 的 `flag = 曲线 | 0x10000/0x20000` 编码与未知曲线的原样返回。



已核实并保留的参考实现细节：`ease_flag_inOut`（`0x30000`）在 `XEase_Ex` 中按“先判 `0x10000`”的顺序落入“从慢到快”，与三个单独 `XEase_*` 函数的 `ease_type_ = 2` 分支不同；`XEase_Expo`／`XEase_Elastic` 的“从慢到快”使用 `2^(10·(p−1))`（指数按 double 计算），与直觉写法差 1 ULP。

## 新增 4 项加载／路径 API



| API | 语义 |

|---|---|

| `XC_LoadLibrary` | 直接转发 `LoadLibraryW`；成功返回句柄，缺失模块／NULL 返回 NULL 并置错误码 |

| `XC_GetProcAddress` | 直接转发 `GetProcAddress`；未知名与 NULL 模块返回 NULL |

| `XC_FreeLibrary` | 直接转发 `FreeLibrary`；NULL 与从未返回的句柄失败 |

| `XC_MakeFullPath` | 空／NULL 文件名返回稳定空串；盘符限定名原样返回调用方指针；其余用 `PathCombineW` 写入函数内静态缓冲区 |



`XC_MakeFullPath` 在原 PE 中存在但官方头未声明，其两个 `LPCWSTR` 参数与指针返回由 `0x180038770` 的静态证据确定，已记入 [未公开 ABI 证据](<.\docs\undocumented-abi.csv>)。对照中"是否返回调用方指针""是否复用同一静态缓冲""空串是否同一实例"三项也逐一比对一致。

## 原有 16 项（继续保留）



| API | 语义 |

|---|---|

| `XTemp_Create` | 创建六种有效模板类型；非法类型返回 NULL |

| `XTemp_Destroy` | 递归释放模板、根节点、子节点和属性 |

| `XTemp_Clone` | 深拷贝模板、节点及加载的属性／扩展元数据 |

| `XTemp_GetType` | 返回模板类型；空句柄返回 0 |

| `XTemp_CreateNode` | 创建带类型标识的节点 |

| `XTemp_AddNodeRoot` | 单根模板只允许一个根；列表模板追加根 |

| `XTemp_AddNode` | 追加子节点，拒绝重复挂接和环 |

| `XTemp_GetNode` | 按 `itemID` 深度优先查找自身及后代 |

| `XTemp_CloneNode` | 深拷贝节点、属性及全部子树 |

| `XTemp_SetNodeAttribute` | 新增或更新属性；空名称为成功的无操作 |

| `XTemp_SetNodeAttributeEx` | 先按 `itemID` 查找，再设置属性 |

| `XTemp_List_InsertNode` | 列表在 0..count 位置插入根节点 |

| `XTemp_List_DeleteNode` | 删除根节点及其子树 |

| `XTemp_List_GetCount` | 列表根数量；非列表返回 0 |

| `XTemp_List_GetNode` | 按索引取列表根 |

| `XTemp_List_MoveColumn` | 按移动前序列解释目标索引（见证据） |



## 使用与工程导航



- 使用全量 [公共头](<.\include\xcgui_rebuild.h>) 并链接新生成的 `XCGUI_rebuilt.lib`；不要同时包含官方 `module_xcgui.h`，同名类型／枚举会冲突。头中未实现声明仍无法链接调用。

- 只向本工程传入本工程创建的句柄；不支持参考实现句柄、内部布局、虚表或分配器互操作。

- Release 依赖已有的 Windows 系统 DLL 与 MSVC 2015–2022 x64 运行库；本任务不安装运行库。

- [独立解析器](<.\src\temp_xml.cpp>)、[六项加载桥接](<.\src\temp_api_load.cpp>)、[XML 实际调用测试](<.\tests\temp_xml_test.cpp>)、[不变的旧测试](<.\tests\temp_api_test.cpp>)。

- [逐 API 证据与边界](<.\docs\EVIDENCE.md>)；[CSV 台账](<.\docs\coverage.csv>)。



当前未覆盖：其余 **1,813** 个导出（包含七个 `XTemp_*`、五个字体加载入口）、ZIP／RC 资源、内置模板、完整控件／布局与完整绘图；已有 18 项窗口对象核不等于完整窗口／控件模型。动画六个家族已全部实现，但动画在真实控件几何上的应用仍需窗口／控件模型；字体像素与文本尺寸一致不代表完整 UI 一致；全库 2006 项、原序号及完整行为目标尚未达成。



















