# 193 / 2006 导出：正式 Release 子集验收

2026-12-01 指挥通过公共 `build.ps1 -Configuration Release` 完成统一干净构建与真实交付验收：**37/37 子命令退出 0，32/32 CTest 通过，28 件 dist 交付**。当前 **193 implemented / 1813 not_implemented**，即原 173 项加全部 20 项 `XDraw_GDI_*`。隔离参考实现已对比 **171 个唯一导出**，合计 **2659 条一致观测（1722 + 937）**；不是 193 项全部都已新旧对照。

全库目标仍未达成：严格门禁退出 **1**，`names=193/2006, slots=193/2006, missing=1813, extra=0, export-ordinal mismatches=193`。不得用子集链成功替代 2006 项／原序号／完整行为合同。`XDraw_*` 总计 134 项，已实现 **28=8 core+20 GDI**，剩余 **106**。七个剩余 `XTemp_*` 与阶段分类均保持。

## 正式公共入口与证据

这段路由仅影响当前 PowerShell 进程及其子进程 PATH，不改全局环境。本机已安装 VS 内置 CMake **3.31.6-msvc6**；验收使用 MSVC **19.44.35227.0**、Windows SDK **10.0.26100.0**、Windows **10.0.19045**。无需联网、下载或安装。PATH 中另一份 CMake 4.2.1 的 `--version` 可成功，但配置曾异常退出；已通过的入口采用上述明确的本机路由。构建日志保留 MSB8029 / LNK4217 警告，不宣称零警告。

| 证据 | 内容与范围 |
|---|---|
| 正式参考日志 | 正式入口、37 子命令、32 CTest、交付路径 GDI smoke、937 条隔离一致记录、保护与覆盖校验 |
| 命令与路由 | 实际 pwsh/build.ps1 命令、退出 0、CMake 绝对路径及版本 |
| 37 步退出码 | 每个 executable、参数与 exitCode，全部为 0 |
| 66 文件构建快照 | 正式构建期间生产源码、测试、工具哈希未变化；本次验收后仅授权修改两项目录工具与文档 |
| 实际包与导出检查 | 共 28 件产物；已验收子集通过，全库覆盖不足 |
| 严格全库门禁参考结果 | 1813 个导出缺失、193 个原序号不匹配，exit 1 |
| QA 完整 BGRA 审计 | scoped 测试的 79 份独立 buffer／哈希、四组逐字节一致和 API/import 清单；不能替代正式入口日志 |
| scoped 对账 | 明确标注 P2 修正后的 scoped 验证，含源码／测试哈希 |
| 独立 reviewer 复核 | 三项 P2 闭合；保留一项非阻断 P3 测试盲点 |

## 本批真实行为与独立性

正式 `dist/x64/xcgui_draw_gdi_test.exe` **6732 项检查、0 失败**；隔离参考实现 **6798 项检查、0 失败**；正式对照汇总 **937 条一致观测**。所有 20 项均有实际调用；参考 ABI 与精确 `.def` 检查为 **193 = 181 SDK + 12 静态证据声明**。正常新测试实际导入 20 个 GDI 导出，动态库 使用系统 `MSIMG32!AlphaBlend`。PE 为 x64／PE32+、193 非转发导出及槽位，无参考实现／延迟导入；专用参考实现探针不静态导入两种 XCGUI 映像，运行时按绝对路径和 SHA 校验后加载，双端均检查对方映像未加载。

QA scoped 审计的 **79 份独立完整 BGRA，每份 64×64×4=16384 字节，共 1,294,336 字节**，在参考实现、实现及两侧 native 参考四组中逐字节一致。每侧四轮共 **316 次全缓冲比较、5,177,344 字节**。这些计数是像素检查的输入／重复次数，不是额外唯一 API 或额外 937 条记录；正式 full 路径单独记录了 937 条一致观测。

覆盖真实图元、region、剪裁、icon、源／目标偏移、BitBlt2 源 y 加法、alpha BYTE 截断和 AlphaFormat=0、点数组不变，以及同一 HDRAW 经 Restore 后重新创建五类对象并再次清理。外部 HRGN 实际经过 SelectClipRgn/FillRgn/FrameRgn，Restore/Destroy 后仍可查询使用并由调用方删除。反向／零宽高 Ellipse、Polygon 零／负 count、Polyline 零／负／单点、MoveToEx NULL 输出及原生失败返回均有对应检查。无效句柄／NULL 防护仅作为实现端安全扩展，不冒充参考实现 fatal 路径等价。

最终所有权测试在同一调用线程撤选并实现替代 brush/pen，GdiFlush 后使用 GetObjectW/GetRgnBox 验证，避免 GetObjectType 缓存误报；32 生命周期循环及固定两轮完整预热后的重复测试要求 GDI／句柄计数精确回落。fallback 清理不会撤销已记录失败。先前 backend 3294 项 smoke 是开发检查点，**不是本次正式发布依据**。

## 限制与未验证项

`XDraw_GDI_*` 直接调用 Win32 GDI，调用方借出 HDC，五类创建对象由画布清理且不自动选入。调用方须恢复原选择再清理借用对象；外部 DC／stock／region／icon 不归本库所有。Ellipse 原样返回 native BOOL，机码证据已修正，但普通 DIB 触发非 1 成功返回仍为 unknown。OOM 注入、悬空指针、任意调用方 HDC 并发修改、其他 Windows／驱动／线程缓存配置未全面验证。

reviewer 的非阻断 P3：Polygon 失败后资源计数目前在 Restore 之后检查；未来若错误实现返回 NULL 却登记新对象，清理可能掩盖该瞬时资源副作用。当前实现未发现此错误，此盲点不影响本次已核验输入的结论，不能写成该检查已补齐。

普通窗口的历史观测是对照增加 **2** 个句柄、本实现增加 **1** 个。第二个对象对应 **XBkM 背景管理对象**，没有新增动态状态观测；窗体的句柄计数与背景绘制差异仍见[窗口行为记录](EVIDENCE-XWND-CORE.md)。

旧“空 paint 矩形裁剪／必须先 WM_PAINT”推断已在 [画布核证据](EVIDENCE-XDRAW-CORE.md) 撤回。SDK `RGBA` 是 `0xAABBGGRR`，旧首例 `RGB(255,0,0)` 的 alpha=0。旧零像素观察保留；新的不透明 GDI+ 矩阵**未运行**，advisor 建议的 **17 项 GDI+ 导出仍未实现**。`XDraw_Create`、D2D 目标／完整绘图与其他未列入目录的导出仍不提供；本次不授权或实施下一批窗口业务。

## 真实环境验收清单

- [x] 正式公共入口干净 Release：37/37 子命令退出 0、32/32 CTest。
- [x] 正式 dist 路径 GDI smoke 与隔离参考实现 937 条观测一致；旧 265／2786 等回归未降级。
- [x] 真实完整 BGRA／状态／所有权检查，20 API 调用和导入、193 项 ABI／PE 检查。
- [x] 核对 28 件交付物，确认与通过验收的构建一致。
- [x] 已验收目录仅 193 项；171 个唯一导出对照；其余 1813 项保留未实现；全库门禁 exit 1。
- [ ] Polygon 失败后、Restore 前的瞬时资源检查增强；OOM／其他 OS／任意 caller-HDC 并发保证。
- [ ] XBkM 运行状态及完整背景绘制／句柄计数等价；本轮仅补正静态第二对象解释。
- [ ] 不透明 GDI+ 矩阵、17 项 GDI+、D2D 目标和全部剩余 1813 项／原序号兼容／完整行为目标。

本次元数据发布只将已通过正式隔离对照的 `DRAW_GDI_APIS` 加入 `ORACLE_COMPARED_APIS`（151→171），`ALL_APIS` 保持 193；台账只经现有 generate_coverage.py 生成，并由现有 check_coverage.py 核对原 2006 顺序、ordinal、phase 与七个剩余 XTemp。发布命令及退出码另存 backend/metadata-publication/，不重新构建、不重跑参考实现。

`check_abi`、`generate_coverage` 和 `check_coverage` 均通过。台账核对了 2,006 个名称的顺序、序号与阶段，以及七个仍待完成的 `XTemp_*` 入口。
