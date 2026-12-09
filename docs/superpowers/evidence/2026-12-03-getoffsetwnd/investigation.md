# GetOffsetWnd：本机调用方调查仍未闭合返回 ABI

指定目标为原件 `2026.4.13.0`、SHA256 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。其导出 `XDraw_GetOffsetWnd` 为 ordinal **578**、RVA **0x77560**。本轮继续保留 `status=unresolved`、`return_type=null`，核定数为 **0/236**。正式 DLL 仍为 **218**。

## 已证明与尚缺的事实

既有原始指令证据证明：RDX→RSI、R8→RDI；`0x77629` 与 `0x77633` 各写入 DWORD，源字段分别为 canvas `+0x60/+0x64`。指针为 64 位、被写入值为 32 位。setter 调用方说明字段来自窗口绘制偏移，但不能证明 getter 返回类型。

返回时 EAX 保留第二个字段。SDK 已声明为 `void` 的相邻 `XDraw_GetOffset` 也有同样结尾，因此残留寄存器值不能判定此函数是 `void`、有符号整数或其他返回类型。输出值符号性、完整源级参数清单和返回 ABI 仍缺实际 getter 调用方或权威类型资料。

旧调查对原 DLL 的 692,001 条已解码指令做过字节核验，未找到直接 getter 调用、尾跳或地址引用。前轮 `task6/final-acceptance.json` 验证了 live contract 引用的 8 项证据文件/原字节及目标导出绑定；本轮归档调查复用这些结果。

## 首轮本地搜索范围

首轮证据目录：`.scratch/repair-20261203/task6/`。本次归档续查目录为 `.scratch/repair-20261203/task6-archives/`。下表各清单保留精确文件/归档成员路径，合并计数不代表不同文件的去重数量。

| 范围 | 结果 | 可复查清单 |
|---|---|---|
| `I:/xcide` 下 1,020 个 PE（814 DLL、206 EXE），排除 rebuild/recovered | 40 个 XCGUI 导入方；普通和延迟导入均无 getter 名称导入，也无 XCGUI ordinal 导入 | `ecosystem-scan.json` |
| 2,135 个 LIB、240 个 PDB；以上 PE 的 ASCII/UTF-16 名称 | 命中仅为 XCGUI 自身导出或导入库符号；无外部动态名称命中或 PDB 类型线索 | `ecosystem-scan.json` |
| 26,749 个源码/声明/文本文件，包含 `.h/.hpp/.cpp/.xc/.mdc/.idl` 等 | 唯一命中是 `xc-plugin/代码补全/out/sdk-verified/XCGUI.lib.headers.txt`，内容为 short import object 符号清单，无返回或参数类型 | `declaration-scan.json` |
| 293 个 ZIP，13,697 个源码/符号/二进制候选成员 | 11 个命中仅是导出 DLL / import LIB，无权威声明或 getter 调用方 | `archive-scan.json` |
| ZIP 中 420 个 PE，独立检查普通/延迟导入 | 19 个 XCGUI 导入方；无 getter 名称或 ordinal 导入 | `archive-imports.json` |
| 首轮 14 个 RAR、5 个 7z | tar 曾有 10 个 RAR 读取超时、5 个 7z codec 失败；这些旧缺口已由下文 reader 续查全部解决 | `other-archive-scan.json`（历史）；新 `archive-summary.json` |
| 原目标 PE Debug Directory | 目录存在，但无 RSDS CodeView/PDB 身份可供匹配 | `original-debug-identity.json` |

ZIP 中旧版本同名导出出现 ordinal/RVA **563/0x74820**、**561/0x672f0** 等，不得替代指定目标。x86 LIB 的 `_XDraw_GetOffsetWnd@12` 也只是 x86 参数字节计数，不能证明 x64 返回类型和输出值符号性。

首轮工具检查的精确结果仍在 `task6/archive-tool-availability.json`：PATH 与常见 7-Zip/WinRAR/Bandizip 安装路径没有命中。后续主控找到 Rime 附带 reader，本轮已实际读完所有既定归档缺口，详见下文。搜索仍不能排除编码/动态解析路径或未提供的外部工程。

## 上级项目补查：遗漏格式与声明来源

用户指定 `I:/xcide` 后，复用前述清单，补查关键目录与此前遗漏的扩展名。`metadata-inventory.json`、`metadata-extension-files.txt` 记录候选，`supplemental-search.json` 逐文件/成员保存大小、格式前缀及名称搜索结果。

| 补查对象 | 实际结果 |
|---|---|
| 1,727 个本地文件 | 包括 505 `.xh`、672 `.xcproj`、11 `.xcs`、3 `.e`、1 `.ec`、9 `.dat`、7 `.tsv`、9 `.utf8`，另含配置、OBJ/PCH 和备份 PE；ASCII、UTF-16LE/BE 搜索均无 `GetOffsetWnd`。 |
| 既有 293 ZIP 中的 143 个归档、1,221 个遗漏格式成员 | 内存读取 `.xh/.xcproj/.xcs/.e/.ec/.inl/.utf8` 和配置/符号缓存等，无名称命中，无读取错误；这是补充成员数，不是新增 143 个归档。 |
| 4 个备份 PE | `炫彩IDE.exe.bak官方原版`、`data/plug/plug_xcmcp.dll.bak` 和 `XC-MCP-Next/_attic` 的两个插件备份，分别有 847、21、5、5 个 XCGUI 导入；普通/延迟导入均无 getter 名称或 XCGUI ordinal。 |
| `data/xml` 与 `UI样式` 的另 5 个工程/头文件 | 无 getter 名称；与前述 1,727 项分开计数。 |
| 686 个工程/解决方案 XML | 解析路径引用，未发现另一套 getter 声明数据源。一个文件有重复 UTF-8 BOM，仅在内存去掉后解析成功。引用记录见 `metadata-references.json`。 |
| `data/module-sdk/cache` | 184 个现有归档全部已在旧清单中，包括 `xcmall-炫彩界面库.zip`，复用此前内容搜索。顶层为模块工具及其库，未发现独立生成声明。 |

前轮还已完成 **60 个首层嵌套 ZIP** 的内存读取，搜索 **272 个候选源码/元数据/二进制成员**，无 getter 名称命中；其中 **22 个 PE** 无 XCGUI 导入。`.scratch/repair-20261203/task6/nested-zip-search.json` 保存每个归档、成员与结果，无读取错误。这是前轮独立完成的搜索范围，与下文 27 条 RAR/7z 及新发现内层归档分别记录。

`.xh` 样本为可放外部声明的源文本；`.xcproj/.xcs` 为工程/解决方案 XML。`.e/.ec` 样本是 `CNWTEPRG` 二进制；本轮对它们仅完成原始名称搜索，没有把未命中解释为完整语义排除。资源 `.ext` 等二进制同样保留这一限制。

代码补全来源追踪到 `xc-plugin/炫彩IDE-插件开发/plug_test/xcgui.h`。其第 10 行标注 **v3.3.9 / 2024-07-30**，第 4457 行声明 `void XDraw_GetOffset(HDRAW, int*, int*)`，未出现 getter。`代码补全/plugin/sdk/baseline/xcgui.h.dat` 与它逐字节相同。`tools/toolchain.json:7` 指向该来源；`tools/common.ps1:79` 读取 `doc/api_desc.tsv`，第 93 行写出 `out/generated/completion_catalog.inc`，供名称补全使用，没有另一份 GetOffsetWnd 类型声明。这里的旧 SDK 版本不能替代指定 2026.4.13.0 原件类型证据。

官方绑定也只有 `module_xcgui.h:10678` 的 `XDraw_GetOffset` 和 `module_xcgui_class.h:6542` 的对应包装。路径/行号及原文保存在 `metadata-references.json`。此前 `I:/xcide` 清单没有命名匹配的解压工具；后续通过 Rime 安装目录找到 reader，已完成归档读取。

本次补查没有发现实际 getter 调用方或权威返回签名，Step4 仍未验收。冻结期间只新增调查证据、报告和 contract 的 `analysis.external_search` 注记；工具、测试及 schema 保持同一候选，原 44 测试/CLI 实机证据继续适用。主控随后确认独立 review 为 gate/workflow PASS、findings=[]，已接收代码并勾选 Step5；Step4 保持未验收。

## 已安装 reader 已读完 15＋5 个旧缺口与 7 个内层归档

主控找到已安装的 `C:/Program Files/Rime/weasel-0.17.4/7z.exe`（7-Zip 24.05 x86，配套 `7z.dll`），并实际通过 RAR 与 7z 非空源码读取。此前 PATH/常见安装目录未命中，只说明当时的查找范围有限；“缺兼容解压工具”已解除。

本轮新证据位于 **`.scratch/repair-20261203/task6-archives/`**。精确接收旧 `task6/unread-inputs.json` 的 15 个原始归档和 5 个嵌套归档；继续发现并读完 7 个内层 ZIP（含 `UI_ZIP.zip.bak`）。共 **27 条归档路径链，剩余 0**，每条 list/extract 均 exit 0，无扫描错误。数量按来源路径链计数，保留独立缓存副本。

读取并搜索 **384 个相关成员、298,187,723 字节**；另有 **56 个目录项**，按完整清单排除 **162 个资产项**（11 ICO、128 SVG、2 MP4、18 CAT、3 BMP）。选中源码、声明、工程元数据、资源二进制、LIB/PDB/OBJ/PCH、PE 及内层归档；精确选择和排除原因保存在 `archive-state.json` 与 `archive-summary.json`。先校验所有成员路径和链接属性，再按名单批量解压到当前 scratch，并验证每个选中成员大小和实际输出路径。

**所有选中成员均无 ASCII/UTF-16LE/BE `GetOffsetWnd` 命中。** 文本按 UTF-8、UTF-16、GB18030 解码检索；`DX11 ImGui/imgui.ini` 混用 GBK 与 UTF-8 的窗口布局行，另存逐行解码记录 `mixed-encoding-note.json`。中文“窗口/偏移”宽搜仅命中 DWM/User32 参数说明和 ImGui 布局坐标，不构成此 getter 声明。

**76 个 PE**（57 x64、19 x86）完成普通和延迟导入解析；只有 `炫V8DLL调用例子.rar` 中 Debug64/Release64 的两个示例 EXE 导入 XCGUI，均无 getter 名称或 XCGUI ordinal 导入。8 个 LIB、2 个 PDB 及其他对象/缓存也无 getter 名称。新检索没有产生真实调用方或权威签名，返回类型、输出符号性和完整源级参数清单仍不成立。

| ID | 来源路径链（首段相对 `I:/xcide/`） | 已读相关成员 |
|---|---|---:|
| `a000` | `例子/远程控制源码.rar` | 34 |
| `a001` | `炫语言手册/炫语言提示词参考.rar` | 4 |
| `a002` | `炫语言手册/API合集初步处理.rar` | 11 |
| `a003` | `例子/炫语言ai入门教程.rar` | 18 |
| `a004` | `炫彩界面xml规则.rar` | 1 |
| `a005` | `MyProject/炫V8DLL调用例子.rar` | 47 |
| `a006` | `MyProject/植物大战僵尸绘制和人造指针.7z` | 8 |
| `a007` | `xc-plugin/mcp.7z` | 2 |
| `a008` | `例子/动态调用DLL.rar` | 8 |
| `a009` | `例子/内存调用DLL(DLL释放版).rar` | 8 |
| `a010` | `例子/DLL全局声明.rar` | 8 |
| `a011` | `data/XC-Module/核心[官方]/COM操作/示例-COM示例/xc-COM操作ATL组件/AmyCom1-COM源码.7z` | 30 |
| `a012` | `data/XC-Module/06_键鼠与自动化/nanxiaoyu-南_DD鼠标键盘/Drivers.7z` | 28 |
| `a013` | `data/XC-Module/07_网络与通信/Like-接码打码API封装/接码打码例子.rar` | 4 |
| `a014` | `data/XC-Module/01_基础与综合/u91584168-炫++扩展/DD鼠标键盘/Drivers.7z` | 28 |
| `a015` | `data/module-sdk/cache/xiaoxuan-小轩ImGui.zip → DX11 ImGui.rar` | 41 |
| `a016` | `data/module-sdk/cache/xcmall-COM操作.zip → 示例-COM示例/xc-COM操作ATL组件/AmyCom1-COM源码.7z` | 30 |
| `a017` | `data/module-sdk/cache/u91584168-炫++扩展.zip → DD鼠标键盘/Drivers.7z` | 28 |
| `a018` | `data/module-sdk/cache/Like-接码打码API封装.zip → 接码打码例子.rar` | 4 |
| `a019` | `data/module-sdk/cache/HDHeart-HD插件.zip → [新][炫语言]HD多线程框架.rar` | 12 |
| `a020` | `例子/远程控制源码.rar → 远程控制/主控端/UI_ZIP.zip` | 8 |
| `a021` | `例子/远程控制源码.rar → 远程控制/主控端/UI_ZIP.zip.bak` | 4 |
| `a022` | `例子/远程控制源码.rar → 远程控制/主控端/主控端.zip` | 8 |
| `a023` | `MyProject/炫V8DLL调用例子.rar → 炫V8调用例子/UI_ZIP.zip` | 2 |
| `a024` | `例子/动态调用DLL.rar → 动态调用DLL/UI_ZIP.zip` | 2 |
| `a025` | `例子/DLL全局声明.rar → DLL全局声明/UI_ZIP.zip` | 3 |
| `a026` | `data/module-sdk/cache/HDHeart-HD插件.zip → [新][炫语言]HD多线程框架.rar → HD中控程序实例/UI_ZIP.zip` | 3 |

归档读取缺口已经全部解决。仍未证明的是编码/动态解析调用链及二进制格式的完整源级类型语义，不能把名称未命中等同于不存在任意调用。完整归档命令、stdout/stderr、原样成员、来源链和检查结果均保存在本轮目录；旧失败记录仍留在只读 `task6/` 中。

## 真实依赖与恢复条件

需要原库提供方或实际消费者提供以下任一项，并能绑定到指定 DLL 版本：

- 权威头文件/源声明或含函数类型的匹配调试符号，明确返回类型和全部参数。
- 实际 getter 调用方二进制及可验证的 IAT/GetProcAddress 目标链，且调用后的返回值使用和输出存储能消除类型歧义；仅忽略返回寄存器不能证明 `void`。

获得输入后先核实版本/目标身份，补足返回、两个输出的符号性、隐藏/栈/浮点参数清单；如证据形式超出现有直接调用 schema，增加有具体负例的绑定校验，再运行 selected CLI。当前真实 CLI 返回 1，`passed=[]`，因此 Task6 Step4 继续未验收。

## 前轮已验收的独立门禁修复

旧 CLI 忽略 catalog `target`，也不把记录名称/ordinal/RVA 绑定到原 PE 导出目录。一个有效的 synthetic `Example_ReadOffset` 证据可改名成不存在的 `Other_Getter`；baseline 仍输出 `PASS Other_Getter`、退出 0。

当前 CLI 对带 `target` 的文档验证原件 SHA256 和 AMD64 PE32+，并校验 selected record 的导出名、ordinal、RVA 和入口证据映像身份。同一缺陷输入现在输出 `FAIL Other_Getter: Other_Getter: absent from target PE exports`、退出 1。完整输入保存在 `synthetic-cli-fixture/relabelled-contracts.json`；前后输出分别为 `baseline-relabelled-bypass.stdout.log`、`final-relabelled-rejected.stdout.log`。

直接调用证据规则和通用 `validate_contract(record, project_root)` 接口保留。真实目标 catalog 采用固定目标路径；synthetic fixture 仍明确用于工具校验，不能形成 XCGUI ABI PASS。

## 验收结果

本轮记录位于 `.scratch/repair-20261203/task6-archives/`，前轮记录位于相邻 `task6/`。

- [x] 本轮归档读取与成员覆盖检查 PASS：27 条归档路径链，384 个选中成员，剩余 0；`task6-archives/acceptance.json`。
- [x] 本轮真实 selected GetOffsetWnd CLI 返回 1、`passed=[]`；`task6-archives/real-cli.stdout.log`。这是未核定合同的正确拒绝。
- [x] 前轮聚焦测试 44/44，复用 `task6/final-focused-tests.stderr.log`；本轮新增测试 0。
- [x] 前轮 synthetic 完整 fixture CLI 返回 0，复用 `task6/final-synthetic-positive.stdout.log`；只验证工具，不授予真实 API ABI 核定。
- [x] 前轮 baseline 改名缺陷返回 0、修复后相同输入返回 1，以及 8 项真实证据/目标 578/0x77560 绑定通过；复用 `task6/final-acceptance.json`。
- [ ] 真实 getter 返回 ABI/符号性/完整参数证据闭合。

本次结构化结果见 `.scratch/repair-20261203/task6-archives/delivery.json`，完整报告见同目录 `report.md`。后继使用入口见 `docs/pending-abi-usage.md`；Step5 已由主控验收。后继实现和正式包验收在 ABI 获准后另行推进。
