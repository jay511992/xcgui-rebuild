# 193 / 2006 导出：正式 Release 子集验收

2026-12-01 指挥通过公共 `build.ps1 -Configuration Release` 完成统一干净构建与真实交付验收：**37/37 子命令退出 0，32/32 CTest 通过，28 件 dist 交付**。当前 **193 implemented / 1813 not_implemented**，即原 173 项加全部 20 项 `XDraw_GDI_*`。隔离原件已对比 **171 个唯一导出**，合计 **2659 条一致观测（1722 + 937）**；不是 193 项全部都已新旧对照。

全库目标仍未达成：严格门禁退出 **1**，`names=193/2006, slots=193/2006, missing=1813, extra=0, original-ordinal mismatches=193`。不得用子集链成功替代 2006 项／原序号／完整行为合同。`XDraw_*` 总计 134 项，已实现 **28=8 core+20 GDI**，剩余 **106**。七个剩余 `XTemp_*` 与阶段分类均保持。

## 正式公共入口与证据

从工作区根目录执行以下入口；`PI_SCRATCH_DIR` 必须是会话获准的绝对目录，不使用系统临时目录兜底：

```powershell
$ErrorActionPreference = 'Stop'
$env:PI_SCRATCH_DIR = '.\.scratch\xcgui-510b546b'
$env:PYTHONIOENCODING = 'utf-8'
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PATH = 'I:\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;' + $env:PATH
& 'C:\Program Files\PowerShell\7\pwsh.exe' -NoProfile -ExecutionPolicy Bypass -File '.\xcgui_rebuild\build.ps1' -Configuration Release
exit $LASTEXITCODE
```

这段路由仅影响当前 PowerShell 进程及其子进程 PATH，不改全局环境。本机已安装 VS 内置 CMake **3.31.6-msvc6**；验收使用 MSVC **19.44.35227.0**、Windows SDK **10.0.26100.0**、Windows **10.0.19045**。无需联网、下载或安装。PATH 中另一份 CMake 4.2.1 的 `--version` 可成功，但配置曾异常退出；已通过的入口采用上述明确的本机路由。构建日志保留 MSB8029 / LNK4217 警告，不宣称零警告。

| 证据 | 内容与范围 |
|---|---|
| [正式原始日志](../.scratch/xcgui-510b546b/evidence/acceptance-release-20261201-191238.log) | 正式入口、37 子命令、32 CTest、交付路径 GDI smoke、937 条隔离一致记录、保护与覆盖校验 |
| [命令与路由](../.scratch/xcgui-510b546b/evidence/acceptance-latest.json) | 实际 pwsh/build.ps1 命令、退出 0、CMake 绝对路径及版本 |
| [37 步退出码](../.scratch/xcgui-510b546b/evidence/acceptance-steps-verified.json) | 每个 executable、参数与 exitCode，全部为 0 |
| [66 文件构建快照](../.scratch/xcgui-510b546b/evidence/acceptance-source-freeze-20261201-191238.json) | 正式构建期间生产源码、测试、工具哈希未变化；本次验收后仅授权修改两项目录工具与文档 |
| [28 件产物与门禁核对](../.scratch/xcgui-510b546b/evidence/release-193-reconciliation.json) | 正式 dist 字节数／SHA-256、子集成功、全库门禁仍失败 |
| [严格全库门禁原始结果](../.scratch/xcgui-510b546b/evidence/full-gate-193.log) | 1813 个导出缺失、193 个原序号不匹配，exit 1 |
| [QA 完整 BGRA 审计](../.scratch/xcgui-510b546b/qa/audit.json) | scoped 测试的 79 份独立 buffer／哈希、四组逐字节一致和 API/import 清单；不能替代正式入口日志 |
| [scoped 对账](../.scratch/xcgui-510b546b/evidence/gdi-scoped-reconciliation.json) | 明确标注 P2 修正后的 scoped 验证，含源码／测试哈希 |
| [独立 reviewer 复核](../.scratch/xcgui-510b546b/evidence/reviewer-followup-final.json) | 三项 P2 闭合；保留一项非阻断 P3 测试盲点 |

## 本批真实行为与独立性

正式 `dist/x64/xcgui_draw_gdi_test.exe` **6732 项检查、0 失败**；隔离原件 **6798 项检查、0 失败**；正式对照汇总 **937 条一致观测**。所有 20 项均有实际调用；官方 ABI 与精确 `.def` 检查为 **193 = 181 SDK + 12 静态证据声明**。正常新测试实际导入 20 个 GDI 导出，DLL 使用系统 `MSIMG32!AlphaBlend`。PE 为 x64／PE32+、193 非转发导出及槽位，无原件／延迟导入；专用原件探针不静态导入两种 XCGUI 映像，运行时按绝对路径和 SHA 校验后加载，双端均检查对方映像未加载。

QA scoped 审计的 **79 份独立完整 BGRA，每份 64×64×4=16384 字节，共 1,294,336 字节**，在原件、重建及两侧 native 参考四组中逐字节一致。每侧四轮共 **316 次全缓冲比较、5,177,344 字节**。这些计数是像素检查的输入／重复次数，不是额外唯一 API 或额外 937 条记录；正式 full 路径单独记录了 937 条一致观测。

覆盖真实图元、region、剪裁、icon、源／目标偏移、BitBlt2 源 y 加法、alpha BYTE 截断和 AlphaFormat=0、点数组不变，以及同一 HDRAW 经 Restore 后重新创建五类对象并再次清理。外部 HRGN 实际经过 SelectClipRgn/FillRgn/FrameRgn，Restore/Destroy 后仍可查询使用并由调用方删除。反向／零宽高 Ellipse、Polygon 零／负 count、Polyline 零／负／单点、MoveToEx NULL 输出及原生失败返回均有对应检查。无效句柄／NULL 防护仅作为重建端安全扩展，不冒充原件 fatal 路径等价。

最终所有权测试在同一调用线程撤选并实现替代 brush/pen，GdiFlush 后使用 GetObjectW/GetRgnBox 验证，避免 GetObjectType 缓存误报；32 生命周期循环及固定两轮完整预热后的重复测试要求 GDI／句柄计数精确回落。fallback 清理不会撤销已记录失败。先前 backend 3294 项 smoke 是开发检查点，**不是本次正式发布依据**。

## 源码、产物与保护哈希

已测 `src/draw_core.cpp` SHA-256：`c5465beef559d7a73a0b9eeeebfb4e537c0322e1043f1223ba0b6be39730aaf7`；`tests/draw_gdi_test.cpp`：`aaeb6782329278b2cca31d4f88d6be77ca4665a8aa49156bd3bef68ae07756b3`。正式构建期间 66 文件哈希未变；本次文档／元数据发布不修改源码、测试、头、构建入口或已测产物。

原件 SHA-256 为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。正式保护门禁确认原 DLL/LIB、官方头、恢复树全部 **6449 文件**和旧 265／2786 测试源码保持不变，旧恢复校验器前后通过。原始任务保护快照见 [protected-inputs-before.json](../.scratch/xcgui-510b546b/evidence/protected-inputs-before.json)。本次发布只读取这些证据，不再次执行原件。

正式交付 SHA-256 如下；这些标识本次交付，不承诺跨构建逐字节复现：

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| [dist/x64/fixtures/list.xml](../dist/x64/fixtures/list.xml) | 857 | `d66035b11663ac1487bafddc67d164d745a0ddb5831458dafcc2d30976838a85` |
| [dist/x64/fixtures/listbox.xml](../dist/x64/fixtures/listbox.xml) | 364 | `41449effadd1e8358a575d3fcd53d3d0250dd0f4a06a8c5d617d3e228ae75e6a` |
| [dist/x64/fixtures/listview.xml](../dist/x64/fixtures/listview.xml) | 533 | `e49b64a9b54d9f7880696462e4db06ffe1dcc21013a2bd52a97ff5e707e529ac` |
| [dist/x64/fixtures/tree.xml](../dist/x64/fixtures/tree.xml) | 657 | `95676c8a2b271c06a585141f4c16c1d5ef0eec9c8271fcb5d7c738e7956aff9c` |
| [dist/x64/xcgui_anima_lifecycle_test.exe](../dist/x64/xcgui_anima_lifecycle_test.exe) | 25600 | `e15891aa814037fb60613c65b65df4b8be0030830b288c50a193c4af7cbbf859` |
| [dist/x64/xcgui_anima_state_test.exe](../dist/x64/xcgui_anima_state_test.exe) | 18944 | `5eb8dac6d534cb34d6d29b2c1cc92b9d75fd396188de5f65e17e2951a141fbad` |
| [dist/x64/xcgui_debug_test.exe](../dist/x64/xcgui_debug_test.exe) | 24064 | `821e6d36fa9cb0cd9bfcc428763322f8f986b2f44f6b9e2a28726ee4ae110543` |
| [dist/x64/xcgui_default_font_unload_test.exe](../dist/x64/xcgui_default_font_unload_test.exe) | 36864 | `2b403d334954c92e15d499a39234fffe673545a047b3e32923a2ec8f24aa4cda` |
| [dist/x64/xcgui_draw_gdi_test.exe](../dist/x64/xcgui_draw_gdi_test.exe) | 82432 | `a4e12c7c54aa245664795bd4c57a89b249153a2f0056872b9f6266f692b91b24` |
| [dist/x64/xcgui_draw_test.exe](../dist/x64/xcgui_draw_test.exe) | 16896 | `0ea667b6e9b2bb282be0e909caf6b9ec3db5b2135274787319164ea8447547d6` |
| [dist/x64/xcgui_ease_test.exe](../dist/x64/xcgui_ease_test.exe) | 16896 | `b30a70a2c37275822dadbf7191caafcd77b9b612fea82c78f3b302433a1df9f9` |
| [dist/x64/xcgui_factory_test.exe](../dist/x64/xcgui_factory_test.exe) | 16896 | `bce96800d99abc2475037d30b02ad439de563fc0351eb2f5ba531112fff9a735` |
| [dist/x64/xcgui_font_sources_test.exe](../dist/x64/xcgui_font_sources_test.exe) | 72192 | `ad0f7528f36083e7abf334ceceb96735ea47840ebbe5bf43326a4477ed391985` |
| [dist/x64/xcgui_font_test.exe](../dist/x64/xcgui_font_test.exe) | 16896 | `5e34239636119baefe72f65b4a1a7e36b57316a7246fa2f56760ece819caf381` |
| [dist/x64/xcgui_init_test.exe](../dist/x64/xcgui_init_test.exe) | 20992 | `bcd90e92a76ab8660a073fc6dbedf41595833fa56762f10ff5a9a14f755f68ee` |
| [dist/x64/xcgui_load_dll_fixture.dll](../dist/x64/xcgui_load_dll_fixture.dll) | 9728 | `cfc68ec79100cf5da66ec56dfc8713db3b413c22175525a8962f4e5059b5891a` |
| [dist/x64/xcgui_loader_path_test.exe](../dist/x64/xcgui_loader_path_test.exe) | 16896 | `c20caa0f9b7deb35378ecab609f358ebada04b4d6cc085567a108b3b3577a491` |
| [dist/x64/xcgui_object_model_test.exe](../dist/x64/xcgui_object_model_test.exe) | 22016 | `4dd110df055d98a0f7b4362da0cd02d05ae55fead8704a791b896ee9132bfa58` |
| [dist/x64/xcgui_rebuild.h](../dist/x64/xcgui_rebuild.h) | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| [dist/x64/XCGUI_rebuilt.dll](../dist/x64/XCGUI_rebuilt.dll) | 172544 | `c2b10aa9f62ceb08565de64ad540f87031b38196c1657ebcff608d382085b468` |
| [dist/x64/XCGUI_rebuilt.lib](../dist/x64/XCGUI_rebuilt.lib) | 41992 | `b7e49ca54423ef3308f81ef0a937b346b8573e24b1b2b250c20a5d2244eacbce` |
| [dist/x64/xcgui_temp.h](../dist/x64/xcgui_temp.h) | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| [dist/x64/xcgui_temp_test.exe](../dist/x64/xcgui_temp_test.exe) | 45056 | `e6fb114849b1e7a6d7f9b62e260b0476ac21ca739fa4d267d4ebfeebee30cbdc` |
| [dist/x64/xcgui_text_measure_test.exe](../dist/x64/xcgui_text_measure_test.exe) | 59392 | `5dae14e6e5a417a57dbe67acd4c0bebc3611e8b77ecfdbe00c17865133cd4076` |
| [dist/x64/xcgui_undocumented.h](../dist/x64/xcgui_undocumented.h) | 2318 | `9949466c97ca15b9d0f1e70db069de0b636506ec669ad2a3d49365dfb82e0bc9` |
| [dist/x64/xcgui_utility_test.exe](../dist/x64/xcgui_utility_test.exe) | 20480 | `6268e3cf3a62eedca1c7501ac946778f51ea9b2b032a3a83705f5442c2d5bb8f` |
| [dist/x64/xcgui_window_test.exe](../dist/x64/xcgui_window_test.exe) | 19968 | `eb30e52020d2fb96e888c63975c5d3fd686123818b375f726cfe36ec6f46a74f` |
| [dist/x64/xcgui_xml_test.exe](../dist/x64/xcgui_xml_test.exe) | 115712 | `958bc5ef02e0eae9213d1720277a0db103d853109d687c108c4efcfd2bfc2763` |

## 限制与未验证项

`XDraw_GDI_*` 直接调用 Win32 GDI，调用方借出 HDC，五类创建对象由画布清理且不自动选入。调用方须恢复原选择再清理借用对象；外部 DC／stock／region／icon 不归本库所有。Ellipse 原样返回 native BOOL，机码证据已修正，但普通 DIB 触发非 1 成功返回仍为 unknown。OOM 注入、悬空指针、任意调用方 HDC 并发修改、其他 Windows／驱动／线程缓存配置未全面验证。

reviewer 的非阻断 P3：Polygon 失败后资源计数目前在 Restore 之后检查；未来若错误实现返回 NULL 却登记新对象，清理可能掩盖该瞬时资源副作用。当前实现未发现此错误，此盲点不影响本次已核验输入的结论，不能写成该检查已补齐。

窗口第二对象解释补正：普通窗口既有运行观测仍为原件句柄增量 **2**、重建增量 **1**。原构造器 RVA `0x1F7100:123` 创建并持有 XBkM，`XBkM_Create` RVA `0x2EEF0:48` 登记该对象，故撤回旧“body 元素”解释，改为 **XBkM 背景管理对象**。这是[advisor 的静态复核](../.scratch/xcgui-510b546b/evidence/advisor-window-contract-REPORT.md)，本轮没有额外动态查询 XBkM 状态；[窗口证据](EVIDENCE-XWND-CORE.md)保留**句柄计数／背景绘制仍不等价**限制。旧 265／2786／窗口测试及历史报告不改，不注册假 body，不增加已实现导出，也不代表 W1 已实现或通过验收。

旧“空 paint 矩形裁剪／必须先 WM_PAINT”推断已在 [画布核证据](EVIDENCE-XDRAW-CORE.md) 撤回。SDK `RGBA` 是 `0xAABBGGRR`，旧首例 `RGB(255,0,0)` 的 alpha=0。旧零像素观察保留；新的不透明 GDI+ 矩阵**未运行**，advisor 建议的 **17 项 GDI+ 导出仍未实现**。`XDraw_Create`、D2D 目标／完整绘图与其他未列入目录的导出仍不提供；本次不授权或实施下一批窗口业务。

## 真实环境验收清单

- [x] 正式公共入口干净 Release：37/37 子命令退出 0、32/32 CTest。
- [x] 正式 dist 路径 GDI smoke 与隔离原件 937 条观测一致；旧 265／2786 等回归未降级。
- [x] 真实完整 BGRA／状态／所有权检查，20 API 调用和导入、193 项 ABI／PE 检查。
- [x] 28 件交付哈希、66 文件构建期冻结、原件／官方头／恢复树／旧测试保护门禁。
- [x] 已验收目录仅 193 项；171 个唯一导出对照；其余 1813 项保留未实现；全库门禁 exit 1。
- [ ] Polygon 失败后、Restore 前的瞬时资源检查增强；OOM／其他 OS／任意 caller-HDC 并发保证。
- [ ] XBkM 运行状态及完整背景绘制／句柄计数等价；本轮仅补正静态第二对象解释。
- [ ] 不透明 GDI+ 矩阵、17 项 GDI+、D2D 目标和全部剩余 1813 项／原序号兼容／完整行为目标。

本次元数据发布只将已通过正式隔离对照的 `DRAW_GDI_APIS` 加入 `ORACLE_COMPARED_APIS`（151→171），`ALL_APIS` 保持 193；台账只经现有 generate_coverage.py 生成，并由现有 check_coverage.py 核对原 2006 顺序、ordinal、phase 与七个剩余 XTemp。发布命令及退出码另存 backend/metadata-publication/，不重新构建、不重跑原件。

验收后元数据三命令均已退出 **0**：[check_abi](../.scratch/xcgui-510b546b/backend/metadata-publication/check_abi.json)、[generate_coverage](../.scratch/xcgui-510b546b/backend/metadata-publication/generate_coverage.json)、[check_coverage](../.scratch/xcgui-510b546b/backend/metadata-publication/check_coverage.json)。各 JSON 含完整执行路径／参数；同目录同名 `.log` 保存原始输出。生成后的 2006 项顺序、ordinal、VA、phase 和七个剩余 XTemp 身份均由现有校验器通过。
