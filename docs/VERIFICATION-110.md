# 当前验收报告：已实测 110 / 2006 个导出

本报告记录**本轮**范围（110 个导出）的真实命令与实测结果。阶段 1＋首批 XML 的 22 项结论保留在历史报告
[VERIFICATION.md](<.\docs\VERIFICATION.md>)，不随本轮改写。

- 原始导出全集：**2006** 个唯一命名导出（只读 `xcgui_recovered/exports.json`）。
- 本轮台账：`implemented = 110`、`not_implemented = 1896`。
- 已实测分组：16 模板/节点 + 6 XML 加载 + 26 底层工具 + 4 加载／路径 + 12 缓动 + 10 句柄表／类型查询 +
  6 动画序列 + 17 动画项 + **13 字体对象**。
- **全库 2006 项目标尚未达成**；下面逐条说明哪些验收项已满足、哪些未满足。

## 一条命令跑完整条链

在工作区根目录 `.` 执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release
```

实测退出码 **0**。链中各步骤实测输出（本轮真实运行）：

| 步骤 | 实测结果 | 退出码 |
|---|---|---|
| 保护基线捕获 | `PASS protection baseline captured` | 0 |
| 旧恢复校验器（构建前／后） | `functions=6435 decompiled=6433 unrecovered=2 exports=2006/2006` | 0 / 0 |
| ABI／未公开证据／`.def` | `PASS verified API declarations: 110 = 102 SDK + 8 documented-by-static-evidence` | 0 |
| 干净 MSVC x64 配置＋编译 | 全部目标生成 | 0 |
| 交付件字节一致性 | `PASS delivery artifacts/headers/fixtures match their build/source inputs byte-for-byte` | 0 |
| 离线 PE 检查 | `PASS architecture dll=PE32+/0x8664; 7 x64 test executables`；`PASS exports 110, slots=110, no forwarders` | 0 |
| 旧 265 项回归 | `PASS: 265 checks, 0 failures` | 0 |
| XML 2786 项回归 | `PASS XML: 2786 checks, 0 failures` | 0 |
| 原库 SHA-256 门禁 | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` | 0 |
| 26 项工具 vs 隔离原库 | `PASS XC_* utility 26 exports: 50 identical observations` | 0 |
| 12 项缓动 vs 隔离原库 | `PASS XEase_* 12 exports: 624 identical observations` | 0 |
| 4 项加载／路径 vs 隔离原库 | `PASS XC_Load*/XC_MakeFullPath 4 exports: 22 identical observations` | 0 |
| 33 项句柄表／动画 vs 隔离原库 | `PASS object model + XAnima_* 33 exports: 24 identical observations` | 0 |
| **13 项字体 vs 隔离原库** | `PASS XFont_* 13 exports: 10 identical observations` | 0 |
| CTest | `100% tests passed, 0 tests failed out of 12` | 0 |
| 保护基线复核 | `PASS protected inputs and original 265-check test source unchanged` | 0 |
| 覆盖台账生成＋独立核对 | `implemented=110; not_implemented=1896` | 0 |

五组隔离对照合计 **730 条观测完全一致**（50 + 624 + 22 + 24 + 10）。

## 本轮新增：13 项字体对象（首个真实 GDI 后端）

`XFont_Create`、`CreateEx`、`CreateFromLOGFONTW`、`CreateFromHFONT`、`GetFontInfo`、`GetLOGFONTW`、
`SetUnderlineEdit`、`GetUnderlineEdit`、`EnableAutoDestroy`、`AddRef`、`GetRefCount`、`Release`、`Destroy`。

每个 `HFONTX` 背后是一个**真实的 Win32 GDI 字体对象**：`GetLOGFONTW` 用 `GetObjectW` 读回实际 HFONT，
而不是把创建参数复述一遍。

### 实测确定并复现的语义

| 观察点 | 原库 | 本工程 |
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

**默认字体名是"微软雅黑"而不是空名**这一处，是把原库名字按码点打出来（`U+5FAE U+8F6F U+96C5 U+9ED1`）确认的，
不是猜的。

### 对照口径：为什么只比增量和字段

原库的 `XFont_Create` **必须先 `XInitXCGUI`**，之后句柄从 **6** 开始（已存在 5 个内置对象），而本工程没有该前置要求。
因此**绝对句柄号与绝对存活计数不参与对照**，只对照对象类型、引用计数、字体字段、LOGFONTW 字段以及**计数增量**。
报告中的"10 条观测一致"全部是这个口径，未宣称内部对象布局或全局基线相同。

### 本轮顺带验证／排除的方向（实测，避免后人重复踩坑）

- `XEle_Create`：原库在隔离进程中**直接终止**，因此 `XEle_*` 目前无法对照。
- `XInitXCGUI` **第二次调用即终止进程**，且会创建 5 个内置对象；只造 5 个空壳凑计数就是造假，故本轮未实现它。
- `CSS_ObjectTypeToInt/ToString`、`CSS_ObjectStyleToInt/ToString`：DLL 加载后**表为空**（要等 CSS 加载），
  现在恒返回 0/NULL，若照抄就是固定值，故未实现。

## 交付哈希（本次构建）

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 130048 | `f819076249ccca6112f353d02a9e07198e4be2dc298492a5f2a20d87ad604a1c` |
| `XCGUI_rebuilt.lib` | 23834 | `f45642d17542b8dfcccbc50abedc37721a5636b45cce44dc2d51be8586e0b933` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 1516 | `fcbef71705bdcf6dae29e93c73ded4b18fd47c884a086a2e42753f67b7f4a5b8` |
| `xcgui_temp_test.exe` | 45056 | `3d6dd38f8bc0685ff62c8d183cd0f57cf258632fc20920c3a466b8ee62718fac` |
| `xcgui_xml_test.exe` | 115712 | `bfae6543b27836ddac7276010c7500b5c0943d8cc29f32a01f189fd5200c9afc` |
| `xcgui_utility_test.exe` | 20480 | `73464445b2b0ee4b6c922b3fd6ac0feddb7fd1ec618a1333dddc477f04fc84ef` |
| `xcgui_ease_test.exe` | 16896 | `b09164a699c76627efcbd1b0035a2340ba985767189e86840300ecd8f6236c23` |
| `xcgui_loader_path_test.exe` | 16896 | `9cbbbe9ab33ddb4fe6e1125589577ee0691227a607d253ac0caba97af5e1cc44` |
| `xcgui_object_model_test.exe` | 22016 | `9ffd3a99f2d49ec47f22d840c9a041a513214f0367915861b601ff7bd6f00f46` |
| `xcgui_font_test.exe` | 16896 | `a9abde7bed3d6439e3cc03f6ae0ad1572fd687483691119a683922301aef17b3` |

> MSVC 每次链接写入新的时间戳／PDB 标识，因此 DLL 与 EXE 的哈希是**本次构建**的值，不是跨构建不变量；
> 跨构建不变量是源码、公共头与验收结果。`.lib` 与三份公共头在同一源码下保持稳定。

原件保持基线：

| 原件 | SHA-256 |
|---|---|
| `XCGUI.dll` | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |
| `XCGUI.lib` | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |
| `module_xcgui.h` | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |

## 全库 8 项验收的当前状态

| 验收项 | 状态 | 依据 |
|---|---|---|
| 1 全量 2006 导出及 ABI 完整 | **未满足** | 交付 DLL 当前恰有 **110** 个非转发导出／**110** 个槽位；其余 1896 项未实现 |
| 2 2006 项全部有可验证真实行为 | **未满足** | 110 项有真实实现＋实际调用测试；1896 项为 `not_implemented` |
| 3 旧成果与全量回归通过 | **满足** | 265 项与 2786 项源码未改且零失败；CTest 12/12；干净构建退出码 0 |
| 4 真实窗口／控件／事件／布局 | **未满足** | 尚无窗口／控件导出；本轮只到字体对象层 |
| 5 资源／格式／绘图／系统接口完整 | **未满足** | 字体已用真实 GDI 后端，但 ZIP／RC 资源、图像、SVG、D2D 仍未实现 |
| 6 隔离原库对照与新库独立性 | **满足（对本子集）** | 88 项对照共 **730 条观测**位级一致；DLL 不导入、不转发、不加载原库；无延迟导入 |
| 7 交付／证据／路线一致 | **部分满足** | 110 项范围内一致；全库范围仍缺 1896 项 |
| 8 原件、旧反编译与无关成果不变 | **满足** | 构建前后保护基线完全一致；旧恢复校验器前后均退出 0 |

## 明确未做的部分

- 1896 个未实现导出仍为 `not_implemented`，无任何占位、固定成功值、转发或空壳。
- 未实现窗口、控件、布局、事件、绘图或资源解码导出；验收项 4、5 不可能通过。
- `XInitXCGUI` 未实现：它会创建 5 个内置对象，只造空壳凑计数就是造假，本轮未做。
- `XAnima_*` 剩余 6 项与 `CSS_*` 4 项因缺少可观测判据／需要 CSS 加载而未实现。
- 不承诺任意无效指针、悬空指针或不足长度缓冲区可安全恢复。
