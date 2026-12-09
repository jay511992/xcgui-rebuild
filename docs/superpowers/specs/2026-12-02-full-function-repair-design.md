# XCGUI 全库剩余函数修复契约

本文件落实已有的独立重建目标：从当前正式交付的 197 个导出继续修复全部 2006 个命名 PE 导出，补齐原 ordinal、导出地址别名关系以及真实运行行为。它是本次修复计划的依据；本次只制作计划、清单和验证证据，产品实施由后续执行轮完成。依赖次序和任务拆分是本次规划判断，不表示用户已经批准新增实现。

## 已核实的起点

2026-12-02 的只读审计及真实 Windows 进程验证见 [current-state.json](../evidence/2026-12-02-function-repair-plan/current-state.json) 和 [verification-results.json](../evidence/2026-12-02-function-repair-plan/verification-results.json)。

| 口径 | 实际值 | 用途 |
|---|---:|---|
| 原件命名导出 / 槽位 | 2006 / 2006 | 全库最终合同 |
| 原件不同导出地址 / 共享地址组 | 1965 / 36 | 别名关系验收 |
| 正式 DLL 导出 / 正式台账 implemented | 197 / 197 | 当前可交付基线 |
| 尚未正式交付 | 1809 | 本次完整待办清单 |
| 源码 `.def` / `ALL_APIS` | 214 / 214 | 开发候选集合，不能充当正式完成数 |
| GDI+ 候选新增 | 17 | 已有 scoped 完成凭证，尚缺独立审查和完整公共 Release |
| 其余尚未列入源码导出集合 | 1792 | 后续真实实现 |
| SDK 已知签名 / 未公开签名 | 1758 / 248 | ABI 分流 |
| 未交付项中需要 x64 ABI 证据 | 236 | 必须分批分析，不能猜声明 |
| 正式包原 ordinal 差异 | 197 | 单独修复，不增加函数完成数 |

已有 GDI+ scoped receipt 为 DONE。其报告、审计摘要和九个产品文件的 SHA256 全部与当前文件一致。报告记载的 37/37 CTest、5574 次整缓冲比较和九次实际卸载属于之前的 scoped 验收，本轮没有重跑该完整矩阵，也没有替它作独立代码审查。正式 dist 仍为 29 件、197 项。

本轮真实运行正式 dist：GDI 6732 检查、DPI 884 检查、默认字体卸载 165 检查，均零失败。原件/SDK/恢复树保护与 recovery verifier 通过。源码 ABI 检查为 214=202 SDK+12 静态证据，通过；覆盖检查与正式包精确导出检查因 214/197 的阶段差异退出 1。严格全库检查仍为 names=197、slots=197、missing=1809、extra=0、ordinal mismatches=197，退出 1。

恢复目录的 6433 份伪代码与两份汇编回退是静态证据，不是 6435 个已修复的可编译实现。两处回退地址 `0x18000a630`、`0x18000a6c0` 只有在当前修复批的依赖链实际到达时才专项分析；不能额外计入 2006 项的完成数。

## Global Constraints

- 目标固定为 Windows x64、C++17、原件版本 `2026.4.13.0` 的 2006 个唯一命名 PE 导出；最终 original ordinal、2006 槽位和 36 组共享导出地址关系都必须核验。
- 原 `../XCGUI.dll`、`../XCGUI.lib`、`../../module_xcgui.h`、整个 `../xcgui_recovered/`、`tests/temp_api_test.cpp` 与 `tests/temp_xml_test.cpp` 保持逐字节不变。
- 原 DLL SHA256 固定为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`；原 LIB 为 `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca`；SDK 为 `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e`。
- 使用已安装 MSVC、Windows SDK、VS 内置 CMake `3.31.6-msvc6` 和 `C:\Program Files\Python314\python.exe`；不联网安装，不修改全局环境。
- 重建 DLL 和正常测试不得加载、链接或转发原库；原件仅由独立进程在绝对路径和 SHA256 门禁后加载。
- implemented 必须同时具有独立实现、准确 ABI/导出、逐 API 实际调用、可观察结果、回归及正式包验收；声明、空壳、固定成功值、scoped 报告和候选数量不能单独授予正式完成状态。
- 几百个入口的家族必须拆成依赖闭合的小批；同一批共用的对象状态由单写者修改，每批保留 RED/修复/验收/审查证据，正式台账只在该批公共验收后更新。
- PowerShell 使用单命令或保存的 `.ps1`、单引号路径、UTF-8 环境及明确退出码；所有递归操作先核对绝对目标在当前会话 scratch 内。
- 当前目录不是 Git 仓库；使用文件清单、SHA256、差异包和结构化报告建立检查点，不初始化仓库，不编造提交记录。
- 长运行前验证实际 provider、key 是否配置及模型路由且不输出秘密；SSE 超时先保存已完成/待办，再从检查点恢复。团队存在时先查实时角色与活动，子代理必须返回结构化摘要，等待通知或有变化检测的长等待。
- 本次新增规划资料在 `docs/superpowers/`；执行日志、缓冲与构建产物在该执行轮 `.scratch/`；`docs/PROGRESS.md` 是压缩后的唯一首读进度入口，再按它的引用读取证据。

## Approaches

三个可行方向是按名称顺序逐个实现、先分析全部未公开 ABI 后集中实现、按对象和运行依赖分波次。名称顺序会反复遇到尚不存在的窗口/资源/控件对象；全量 ABI 分析会推迟已有 GDI+ 成果进入正式包。本次采用第三种：先收口已完成的 17 项，再推进已有充分证据的四个画布入口，并让 ABI 分析随所属工作流进行。

不将 1809 个入口写成一个巨型实现任务。完整清单逐行固定函数名、原序号、原 VA、伪代码路径及哈希、SDK 原型或 ABI 前置门禁、所属波次、代码/测试边界和验收场景。近期批次给出详细步骤；大子系统单独制定可实施子计划，每个子计划必须使用这一清单明确列出自己的函数集合。

## 文件与边界

- [remaining-functions.csv](../evidence/2026-12-02-function-repair-plan/remaining-functions.csv)：全部 1809 个未正式交付函数，每个名称恰好出现一次，不修改正式 coverage。
- [workstreams.json](../evidence/2026-12-02-function-repair-plan/workstreams.json)：15 个工作流的数量、家族、依赖和未公开 ABI 数量。
- 现有 `src/draw_core.cpp` 继续负责 HDRAW 状态和同 HDC 操作，近期四个入口在原文件实现，保持互斥锁和资源所有权一致。
- 现有 `src/window_core.cpp` 保留窗口入口；消息过程、背景管理器、元素与资源的新模块按责任分开，由所属子计划定义具体共享接口。
- 适配器、基础控件、集合控件、编辑器按家族分文件；CSV 中给出的 `src/adapters/`、`src/widgets/`、`src/editors/` 是后续文件边界，不表示文件已经创建。
- ABI 和序号检查放在独立工具模块；CMake、公共 build 和覆盖发布由该批单一整合者顺序操作，不能让多个业务写者同时改这些文件。

## 工作流与先后关系

| 波次 | 尚未正式交付 | 范围 | 前置与验收重点 |
|---|---:|---|---|
| W00 | 17 | 既有 GDI+ 状态/图元 | 独立审查、正式 Release、实际 dist 像素与卸载 |
| W01 | 4 | ConvRect/ConvXY/FillRectColor/F | W00；可写矩形、按值坐标、临时颜色实际副作用 |
| W02 | 49 | XC 配置/核心运行时、XUI、XMsg | 核心消息循环先行，默认背景/字体部分再接 W07/W05 |
| W03 | 109 | 97 个 XWnd、模态与浮动窗口 | 先数值与创建样式，再真实可见重绘/阴影/自动 DPI |
| W04 | 49 | 27 个 XC_Load、XRes、XLayout、剩余 XTemp | 先来源/ZIP/RC/cache；创建 UI 的部分等 W08/W10 |
| W05 | 81 | XImage/XImgSrc/私有字体/ImgFrame | 解码一致、引用/输入所有权、私有集合释放与卸载 |
| W06 | 125 | 其余画布/D2D/Draw/SVG | 真实绘制目标、图像文字/渐变、重建目标与像素 |
| W07 | 116 | XBkM/XBkObj/BkObject 和形状 | 窗口拥有的真实第二句柄、布局状态与绘制 |
| W08 | 158 | Widget/Ele、布局容器与 helper | 元素树、父子关系、几何、焦点/命中和释放 |
| W09 | 119 | 数据适配器五家族 | 数据结构/绑定、字符串/图片所有权、空表与删除 |
| W10 | 173 | 基础控件/滚动/日期/通知/托盘 | 真窗口事件、属性往返、可见绘制和销毁 |
| W11 | 466 | 列表/树/组合框/表格 | 适配器/模板、选择/排序/滚动、复用与事件 |
| W12 | 212 | 编辑器/属性表/编辑辅助 | Unicode/IME、选区/撤销、表格和文件来源 |
| W13 | 86 | 菜单/面板/框架窗口 | 菜单命令、停靠/浮动、焦点与关闭过程 |
| W14 | 45 | 特殊导出/CSS/get/set 桥接 | 与所属对象共同验收；包含 ABI 未定的 GetOffsetWnd |
| **总计** | **1809** | **包含 17 项候选和 1792 项其余函数** | **无遗漏、无重复** |

工作流编号是索引，不能机械串行：资源来源与 UI 加载、窗口数值核与重绘核分别拆开，先消除依赖环。W09 的纯数据实现可与窗口/渲染工作并行；共享对象模型、画布状态及 build/覆盖整合仍顺序执行。

## 必须补偿的既有行为缺口

修复这类缺口不增加导出数。它们必须进入所属工作流的验收，直到全库最终交付前全部收口。

| 已存在入口 / 模块 | 目前证据或代码中的缺口 | 归属 |
|---|---|---|
| XWnd_Create/CreateEx、XC_GetHandleCount | 当前忽略 XCStyle；原件窗口拥有 XBkM，正常创建增量为 2，当前对象核为 1 | W03/W07 |
| XWnd_GetDPI/SetDPI 及几何 | 手动 DPI 已测；自动创建/父窗继承/WM_DPICHANGED 未完整交付 | W03 |
| XInitXCGUI、XC_GetDefaultFont | 初始化时五个内置字体/默认资源未完整恢复 | W02/W05 |
| XAnima_*、anima_engine.cpp | 独立线程调度与原件 UI 消息定时器不同，动画尚未完整作用于真实 UI | W02/W08/W10 |
| XExitXCGUI、DrawObject/FontObject | 正常先 destroy 再 exit 已测；exit 时仍存活对象、私有集合清理与跨线程行为需专项合同 | W02/W05/W06 |
| ABI/PE 工具 | 开发候选和正式发布要分别核验；原 ordinal 的稀疏槽位不能被误计成已实现 | 近期序号任务及最终门禁 |

## 近期输入与结果

W00 沿用 [已有设计](2026-12-01-gdiplus-exports-design.md) 和已完成 scoped 测试，不重做静态分析。只有独立审查和正式公共验收后才能把正式数从 197 升到 214。

W01 有四个 SDK 原型：

```cpp
void WINAPI XDraw_ConvRect(HDRAW hDraw, const RECT* pRect);
void WINAPI XDraw_ConvXY(HDRAW hDraw, int x, int y);
void WINAPI XDraw_FillRectColor(HDRAW hDraw, const RECT* pRect, COLORREF color);
void WINAPI XDraw_FillRectColorF(HDRAW hDraw, const RECTF* pRect, COLORREF color);
```

ConvRect 的 SDK const 指针在原件中被就地写入，因此测试必须以可写的 RECT 作为 backing storage 并检查护栏；96 DPI 画布对四边减去 offset。ConvXY 参数按值传递，不能自行改成输出指针。非 96 的真实 paint 画布路径交给 W06。

两个 FillRectColor 入口的第三个颜色参数被现有伪代码漏掉，代码编写前需补 R8D/调用链机器码证据。其公开行为必须检查颜色是否留在后续 brush、透明开关和整数/分数几何；不能只验证本次出现红色。测试沿用 64×64 灰底 DIB，RECT `{12,16,28,30}`、offset `{3,4}` 和 alpha 0/128/255。`XDraw_GetOffsetWnd` 无 SDK 声明，列入 W14 的 ABI 前置分析，不借用 ConvRect 的声明猜返回值。

窗口后继子计划必须覆盖 `Get/SetBorderSize`、`Get/SetPadding`、`GetBodyRect`、`GetLayoutRect` 和 `EnableLayoutOverlayBorder` 的实际依赖。客户区 `301×203`、border `{1,2,3,4}`、padding `{5,6,7,8}` 时，DPI120 的 Body/Layout 为 `{1,2,238,158}` / `{6,8,231,150}`，DPI144 为 `{1,2,198,131}` / `{6,8,191,123}`。setter 的延迟脏区/绘制消费、正常/最大化 shadow 和创建样式不能用隐藏窗口避开验收。

## 最终完成定义

全部 2006 项都有逐项独立实现与真实运行证据；正式包名称、原 ordinal、槽位、别名关系和 ABI 正确；coverage 的 not_implemented=0；严格全库门禁退出 0。通过真 Windows 可见窗口、事件/布局/资源/渲染与实际安装包的加载、调用、销毁、卸载验收，并如实注明尚未实测的 OS 版本或输入范围。单一批次通过、6433 份伪代码、2006 条声明或空白槽位都不等于这一目标已完成。
