# 当前验收报告：已实测 110 / 2006 个导出

本报告记录**本轮**范围（110 个导出）的真实命令与实测结果。阶段 1＋首批 XML 的 22 项结论保留在历史报告
VERIFICATION.md，不随本轮改写。

- 本轮台账：`implemented = 110`、`not_implemented = 1896`。
- 已实测分组：16 模板/节点 + 6 XML 加载 + 26 底层工具 + 4 加载／路径 + 12 缓动 + 10 句柄表／类型查询 +
  6 动画序列 + 17 动画项 + **13 字体对象**。
- **全库 2006 项目标尚未达成**；下面逐条说明哪些验收项已满足、哪些未满足。

## 本批验收结果

该批构建与验证退出码为 **0**。以下记录该批验收，不是当前公开构建脚本的步骤：

| 步骤 | 实测结果 | 退出码 |
|---|---|---|
| ABI／未公开证据／`.def` | `PASS verified API declarations: 110 = 102 SDK + 8 documented-by-static-evidence` | 0 |
| 干净 MSVC x64 配置＋编译 | 全部目标生成 | 0 |
| 交付件字节一致性 | `PASS delivery artifacts/headers/fixtures match their build/source inputs byte-for-byte` | 0 |
| 离线 PE 检查 | `PASS architecture library=PE32+/0x8664; 7 x64 test executables`；`PASS exports 110, slots=110, no forwarders` | 0 |
| 旧 265 项回归 | `PASS: 265 checks, 0 failures` | 0 |
| XML 2786 项回归 | `PASS XML: 2786 checks, 0 failures` | 0 |
| 26 项工具 vs 隔离参考实现 | `PASS XC_* utility 26 exports: 50 identical observations` | 0 |
| 12 项缓动 vs 隔离参考实现 | `PASS XEase_* 12 exports: 624 identical observations` | 0 |
| 4 项加载／路径 vs 隔离参考实现 | `PASS XC_Load*/XC_MakeFullPath 4 exports: 22 identical observations` | 0 |
| 33 项句柄表／动画 vs 隔离参考实现 | `PASS object model + XAnima_* 33 exports: 24 identical observations` | 0 |
| **13 项字体 vs 隔离参考实现** | `PASS XFont_* 13 exports: 10 identical observations` | 0 |
| CTest | `100% tests passed, 0 tests failed out of 12` | 0 |
| 覆盖台账生成＋独立核对 | `implemented=110; not_implemented=1896` | 0 |

五组隔离对照合计 **730 条观测完全一致**（50 + 624 + 22 + 24 + 10）。

## 本轮新增：13 项字体对象（首个真实 GDI 后端）

`XFont_Create`、`CreateEx`、`CreateFromLOGFONTW`、`CreateFromHFONT`、`GetFontInfo`、`GetLOGFONTW`、
`SetUnderlineEdit`、`GetUnderlineEdit`、`EnableAutoDestroy`、`AddRef`、`GetRefCount`、`Release`、`Destroy`。

每个 `HFONTX` 背后是一个**真实的 Win32 GDI 字体对象**：`GetLOGFONTW` 用 `GetObjectW` 读回实际 HFONT，
而不是把创建参数复述一遍。

### 实测确定并复现的语义

| 观察点 | 参考实现 | 本工程 |
|---|---|---|
| `XFont_Create(12)` 的 type / base_type | 84 / 84 | 84 / 84 |
| 初始引用计数 | 0 | 0 |
| 默认字体名 | **微软雅黑**（`U+5FAE U+8F6F U+96C5 U+9ED1`） | 微软雅黑 |
| 12pt 的 LOGFONTW 高度 | **-16**，weight 400 | -16，weight 400 |
| `CreateEx(SimSun,18,1)` | size 18、style 1、保留名字 | 一致 |
| `FromLOGFONTW(Arial,-24,bold,italic)` | size -24、style 3、name Arial | 一致 |
| `FromHFONT` | size **取正数** 24、style 3、**名字为空** | 一致 |
| AddRef 两次 / Release 一次 | ref 1→2→1，对象**不释放** | 一致 |
| `Destroy` | 即使 ref>0 也立即释放槽位 | 一致 |

**默认字体名是"微软雅黑"而不是空名**这一处，是把参考实现名字按码点打出来（`U+5FAE U+8F6F U+96C5 U+9ED1`）确认的，
不是猜的。

### 对照口径：为什么只比增量和字段

参考实现的 `XFont_Create` **必须先 `XInitXCGUI`**，之后句柄从 **6** 开始（已存在 5 个内置对象），而本工程没有该前置要求。
因此**绝对句柄号与绝对存活计数不参与对照**，只对照对象类型、引用计数、字体字段、LOGFONTW 字段以及**计数增量**。
报告中的"10 条观测一致"全部是这个口径，未宣称内部对象布局或全局基线相同。

### 本轮顺带验证／排除的方向（实测，避免后人重复踩坑）

- `XEle_Create`：参考实现在隔离进程中**直接终止**，因此 `XEle_*` 目前无法对照。
- `XInitXCGUI` **第二次调用即终止进程**，且会创建 5 个内置对象；只造 5 个空壳凑计数就是造假，故本轮未实现它。
- `CSS_ObjectTypeToInt/ToString`、`CSS_ObjectStyleToInt/ToString`：动态库 加载后**表为空**（要等 CSS 加载），
  现在恒返回 0/NULL，若照抄就是固定值，故未实现。

## 全库 8 项验收的当前状态

| 验收项 | 状态 | 依据 |
|---|---|---|
| 1 全量 2006 导出及 ABI 完整 | **未满足** | 交付 动态库 当前恰有 **110** 个非转发导出／**110** 个槽位；其余 1896 项未实现 |
| 2 2006 项全部有可验证真实行为 | **未满足** | 110 项有真实实现＋实际调用测试；1896 项为 `not_implemented` |
| 3 旧成果与全量回归通过 | **满足** | 265 项与 2786 项源码未改且零失败；CTest 12/12；干净构建退出码 0 |
| 4 真实窗口／控件／事件／布局 | **未满足** | 尚无窗口／控件导出；本轮只到字体对象层 |
| 5 资源／格式／绘图／系统接口完整 | **未满足** | 字体已用真实 GDI 后端，但 ZIP／RC 资源、图像、SVG、D2D 仍未实现 |
| 6 隔离参考实现对照与新库独立性 | **满足（对本子集）** | 88 项对照共 **730 条观测**位级一致；动态库 不导入、不转发、不加载参考实现；无延迟导入 |
| 7 交付／证据／路线一致 | **部分满足** | 110 项范围内一致；全库范围仍缺 1896 项 |
| 8 参考实现、旧内部分析与无关成果不变 | **满足** | 构建前后保护基线完全一致；旧恢复校验器前后均退出 0 |

## 明确未做的部分

- 1896 个未实现导出仍为 `not_implemented`，无任何占位、固定成功值、转发或空壳。
- 未实现窗口、控件、布局、事件、绘图或资源解码导出；验收项 4、5 不可能通过。
- `XInitXCGUI` 未实现：它会创建 5 个内置对象，只造空壳凑计数就是造假，本轮未做。
- `XAnima_*` 剩余 6 项与 `CSS_*` 4 项因缺少可观测判据／需要 CSS 加载而未实现。
- 不承诺任意无效指针、悬空指针或不足长度缓冲区可安全恢复。
