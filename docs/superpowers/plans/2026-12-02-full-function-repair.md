# XCGUI 全库剩余函数修复 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将规划起点尚未正式交付的 1809 个导出全部纳入可追踪的修复波次，先完成已有 17 项 GDI+ 的审查/发布、原序号修复和四个画布入口，再按依赖闭合全库 2006 项。

**Architecture:** 保留当前 C++ 对象模型和已交付子集，先收口现有候选代码，再以真实对象、资源、事件及渲染依赖划分子项目。每个导出在机器清单中绑定证据、ABI 门禁、源文件/测试边界和验收场景；大子系统使用独立子计划，不合并成几百个函数的单一任务。

**Tech Stack:** Windows x64、C++17、MSVC/Windows SDK、Win32/GDI/GDI+/D2D/WIC/DirectWrite、CMake、PowerShell、Python 标准库。

**Spec:** [2026-12-02-full-function-repair-design.md](../specs/2026-12-02-full-function-repair-design.md)，近期 GDI+ 另读 [既有设计](../specs/2026-12-01-gdiplus-exports-design.md)。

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

## Review Focus

- 开发候选、正式包、台账与原 ordinal 的稀疏槽位：测试分别证明实际名称、可调用序号和已交付状态，禁止数量相互冒充（Task 2/3）。
- 伪代码遗漏参数、const 指针实际写入、按值坐标：用 SDK 原型、机器码和护栏测试确定颜色参数与可观察副作用（Task 4/5）。
- 可见窗口、负 DPI/边距和 shadow/maximized：验收完整数值与延迟重绘路径，不能只测试隐藏窗口默认值（Task 7 的 W03 子计划）。
- 回调重入、销毁和动画 UI 线程：真实消息泵验证事件顺序和生命周期，不能以独立时钟线程替代原行为验收（Task 7 的 W02/W08/W10 子计划）。
- 私有字体、画布及 DLL 卸载：测试调用方资源存活、实际模块卸载和退出时活对象合同，禁止通过跳过释放消除失败（Task 1/2、Task 7 的 W05/W06 子计划）。

---

## 当前状态与完整清单

当前公共包验收 **374/2006 个行为入口，剩余1632项行为未完成**。PE导出429项，其中55项仍待补完整行为，另有1577项尚未导出。公共Release 144/144步骤、454/454 CTest通过；实际dist新编动态及LIB链接消费者通过，原ordinal零差异。 [正式报告](../../VERIFICATION-374.md)。

| 任务 | 当前状态 | 决定性证据／剩余工作 |
|---|---|---|
| Task1 GDI+审查 | 完成 | [审查PASS](../../../.scratch/repair-20261202/task-1/gdiplus-review.json) |
| Task2 正式214 | 完成 | [41步公共验收、37项CTest](../../../.scratch/repair-20261202/task-2/receipt.json) |
| Task3 原ordinal | 完成 | [公共验收PASS](../../../.scratch/repair-20261203/release-214-ordinals/receipt.json)，214项原ordinal零差异 |
| Task4 ConvRect/ConvXY | 完成 | [公共验收PASS](../../../.scratch/repair-20261203/release-216-helpers/receipt.json)，正式216／剩余1790 |
| Task5 两个颜色填充入口 | 完成 | [公共验收PASS](../../../.scratch/repair-20261203/release-218-fill-color/receipt.json)，正式218／剩余1788；W01四项全部验收 |
| Task6 未公开ABI | 4/5步骤完成，GetOffsetWnd待核定 | 返回ABI及真实getter调用方仍缺；SDK扫描遗漏的3条公开声明已修正，当前待核定233项，未新增未公开入口批准 |
| Task7 后续基础子项目 | 基础适配器、窗口操作、图片裁剪/复制、Map/Table图片7项和分组24项及ListView图片/命名文本13项、图片居中2项、六个绘制模式、两个自适应加载、两个图标提取、尺寸/等分两入口、旋转、透明色三入口、文件输入七入口、ImgFrame_Attach及私有字体三入口已纳入374行为子集 | 44项ListView支撑及11项Table绑定/销毁仍待完整行为；当前W02余46、W03余93、W05余18、W09余48 |
| Task8 全库收口 | 待实施 | 其余1632项行为及2006导出最终门禁待闭合；当前429导出中55项行为待补，另1577项尚未导出 |

当前执行记录见[进度](../../PROGRESS.md)、[唯一续作检查点](../../../.scratch/repair-20261204/progress.md)及[当前1632项清单](../../../.scratch/repair-20261204/pending-functions.csv)。下面的197起点和1809项清单是规划基线；其中3条SDK来源误分类已在当前清单修正，历史证据保留。正式行为完成数量以最新公共验收和[coverage](../../COVERAGE.md)为准；导出数与行为核定数分别记录。

### 规划起点快照（2026-12-02，保留原始证据）

本计划的**正式起点是 197/2006，剩余 1809**。源码中已有 17 个新增 GDI+，候选数 214；九个变更文件和 scoped 完成凭证已核实一致。当时正式 coverage 和 dist 尚未升到 214。全部待办见 [remaining-functions.csv](../evidence/2026-12-02-function-repair-plan/remaining-functions.csv)，其中 17 行为 `scoped_candidate`，1792 行为 `not_implemented`。

CSV 每行固定 `name/ordinal/va/target_va/artifact_path/artifact_sha256`，提供 SDK 完整 `api_signature` 或 `x64_evidence_before_code` 门禁，以及 `wave/contract_slice/dependencies/source_path/test_path/acceptance_scenario`。236 个未交付项缺官方声明，必须先取 x64 证据；不得照 Hex-Rays 猜参数或返回类型。

本轮实际验证见 [verification-results.json](../evidence/2026-12-02-function-repair-plan/verification-results.json)：正式 GDI/DPI/默认字体卸载分别 6732/884/165 检查通过；保护、恢复和源码 ABI 通过；覆盖和正式包精确导出检查因 214/197 阶段差异退出 1；全库门禁缺 1809，ordinal 差异 197，退出 1。这些失败是仍需完成的交付状态，不得改门禁为忽略缺项。

## 文件结构

| 文件 | 责任与本计划动作 |
|---|---|
| `src/draw_core.cpp` | 现有 HDRAW/GDI/GDI+；Task 1 按审查修复，Task 4/5 增加四个准确入口 |
| `tests/draw_gdiplus_test.cpp`、`tools/compare_draw_gdiplus_oracle.py` | 复用已有 17 项整缓冲/状态/卸载证明，具体缺陷才补测试 |
| `src/exports.def` | 仅加入已真实实现的名称；Task 3 恢复它们的原 ordinal |
| `tools/export_contract.py`（新） | 稀疏子集的原 ordinal 和槽位布局模型 |
| `tools/check_binary.py`、`tools/check_full_exports.py` | 子集名称/槽位/序号与最终完整合同；不加载 DLL |
| `tests/test_export_contract.py`（新）、`tests/ordinal_load_test.cpp`（新） | 有意义的稀疏槽位/错误序号测试及真实按名/按序号加载 |
| `tests/draw_helpers_test.cpp`（新） | 四个画布入口的公共 ABI、RECT 护栏、状态、整缓冲对照 |
| `tools/compare_draw_helpers_oracle.py`（新） | 原件/重建独立进程及完整像素/调用计数比较 |
| `tools/check_pending_abi.py`（新） | 未公开 ABI 合同的证据完整性门禁 |
| `docs/pending-abi-contracts.json`（新） | 分批确定的签名与指令/调用方证据，未定项不写伪声明 |
| `CMakeLists.txt`、`build.ps1` | 单一整合者接入测试、实际 package smoke 和公共验收 |
| `tools/api_catalog.py`、`tools/generate_coverage.py` | 开发测试集合与正式验收后的台账生成；不能先更新正式完成数 |
| `docs/VERIFICATION-214.md`、后续实际数量报告 | 真实公共验收后生成；包括已验证/未验证、原始退出码、实际包哈希 |
| `docs/superpowers/plans/` 的后继子计划 | W02–W14 的独立小批，明确自己消耗的对象接口和具体函数集合 |

以下命令均从工作区根 `x64/` 执行。多命令/环境配置放进保存的 `.ps1`；单命令尾部必须显式处理退出码。`$run` 和 `$buildDir` 是该执行轮的已核实绝对目录，不使用历史目录覆盖既有证据。

## 首轮详细任务

### Task 1: 独立复核已有 GDI+，修复实际审查缺陷

**Files:** Read `docs/EVIDENCE-XDRAW-GDIPLUS.md:1`、`.scratch/sdd-20261201-gdiplus/task-1-report.md:1`、`.scratch/sdd-20261201-gdiplus/implementation/tom-acceptance/final-receipt.json`；必要时 Modify `src/draw_core.cpp:25`、`tests/draw_gdiplus_test.cpp:122`、`tools/compare_draw_gdiplus_oracle.py:110`；Create 本轮 scratch `gdiplus-review.md`、输入哈希清单和结构化决定。

**Interfaces:** Consumes `DRAW_GDIPLUS_APIS: frozenset[str]`（17 名）、`XDraw_CreateGDI(HWINDOW,HDC)->HDRAW`、`XDraw_Destroy(HDRAW)->void` 和现有 normal/original/native/unload 四个构建目标。Produces `gdiplus-review.json` 的 `{status: "PASS"|"CHANGES_REQUIRED", reviewed_hashes: dict[str,str], findings: list, verified: list, unverified: list}`；Task 2 只接受 PASS 且当前文件哈希相同。

- [x] **Step 1: 核验完成凭证和当前文件，而非重新实施。** 对照 `final-audit.json.allowedChangedFiles` 九个 SHA256 和 `final-receipt.json` 的 report/audit 哈希；检查已存在的 RED、5574 次缓冲比较、37/37 CTest 和九轮卸载原始证据。结果应为九文件匹配、报告 DONE，独立审查仍未完成。
- [x] **Step 2: 对精确差异和五类风险作独立代码审查。** 使用现有基线快照生成差异包，检查颜色/浮点参数、clip replace、smoothing 状态顺序、同 HDC GDI 混合、caller ownership 和真正卸载。每个结论给文件/行/哈希，原始日志留 evidence。复核实际角色和活动后才能报告派发。
- [x] **Step 3: 仅对实际问题写失败回归并修复。** 如果有 finding，先在现有测试里加入对应断言并记录原件 PASS/重建 FAIL；修改该 finding 的最小实现，再只跑受影响的测试。无 finding 则本步骤记录 `no code change required`，不制造新测试或重做已有静态分析。
- [x] **Step 4: 跑已验收候选的实际加载/绘制/卸载入口并保存结果。** 从 receipt 定位其真正 EXE/DLL 目录，运行 normal GDI+ 与 unload EXE，各写新的 `--evidence-dir`。要求 `RESULT=PASS`、17 个实际调用计数大于 0、九次模块确实卸载且 caller DC 存活；正常进程没有加载原件。完整旧 CTest 留给 Task 2 的公共验收，不重复跑整套 scoped 流程。
- [x] **Step 5: 保存审查门禁和检查点。** 记录 PASS/CHANGES_REQUIRED、代码哈希、实际入口/退出码、未验证 live canvas at exit/D2D targets/并发/其他 OS。存在修复则重新审查对应 finding，直到 PASS 后交给 Task 2。

### Task 2: 完成公共 Release 与 214 项正式交付

**Files:** Modify `build.ps1:1` / `CMakeLists.txt:1` 仅限实测发现的接入问题；Generate `dist/x64/`、`docs/coverage.csv`、`docs/COVERAGE.md`、`docs/VERIFICATION-214.md`；Update `README.md:1`、`docs/PLAN.md:1`、`docs/HANDOFF.md:1`、`docs/PROGRESS.md:1`。

**Interfaces:** Consumes Task 1 PASS、现有 `build.ps1 -Configuration Release`、已存在 `.scratch/sdd-20261201-gdiplus/run-public-release.ps1 -RunName <new-name>`。Produces 正式包 `XCGUI_rebuilt.dll/LIB` 和 GDI+ normal/unload EXE、逐步退出码与文件哈希、`implemented=214/not_implemented=1792` 的正式台账（仅全部门禁通过时）。

- [x] **Step 1: 固定实际交付验收断言。** 将以下条件写入本轮 receipt 的验证步骤，不改旧 265/2786 测试：

```python
assert named_exports == accepted_api_names
assert len(named_exports) == 214
assert gdiplus_calls.keys() >= gdiplus_17_names
assert all(gdiplus_calls[name] > 0 for name in gdiplus_17_names)
assert pixel_differences == 0
assert real_unload_cycles == 9
assert imported_original_dll is False
```

- [x] **Step 2: 在当前正式 197 包上核验差异确实存在。** 保存现有 `check_binary.py --dll dist/x64/XCGUI_rebuilt.dll --test dist/x64/xcgui_draw_gdi_test.exe` 的退出 1，以及缺少准确 17 名的输出；当前 fresh 证据可复用，不重新跑得到相同结果。
- [x] **Step 3: 在独立审查之后执行一次完整公共构建。** 保存 wrapper 到本轮脚本，核对 `PI_SCRATCH_DIR` 的绝对 cleanup 目标，再调用现有 `run-public-release.ps1 -RunName 'release-214-<unique>'`。通过公共入口完成构建、原件/native 比较、全部 CTest、GDI+/GDI/DPI 实际包调用和卸载；修复失败接入时保留失败证据，只复验受影响路径。
- [x] **Step 4: 复核正式包及已测台账。** 检查实际 dist 与接受的 build 字节一致、输入未在构建中改变；`check_abi.py`、`check_binary.py`、`check_coverage.py`、保护和 recovery verifier 均退出 0。要求所有 CTest 和公共步骤通过，记录实际数量而非硬编码旧 39/33。
- [x] **Step 5: 保留全库失败并发布准确当前报告。** 严格 `check_full_exports.py --dll dist/x64/XCGUI_rebuilt.dll` 仍退出 1，missing/remaining 应为1792；Task 3 前仍报告实际 original-ordinal 差异。只在本批全部 subset 门禁通过后发布214/192对照集合及报告；历史验证报告保留原文。保存整合/报告检查点。

### Task 3: 修复已实现子集的原 ordinal，并正确核验稀疏槽位

**Files:** Create `tools/export_contract.py`、`tests/test_export_contract.py`、`tests/ordinal_load_test.cpp`；Modify `tools/check_binary.py:115`、`src/exports.def:1`、`CMakeLists.txt:1`、`build.ps1:1`；Update `docs/VERIFICATION-214.md` 的序号结果。最终 2006/alias 完整门禁仍保留。

**Interfaces:** Consumes 原 `exports.json.named_entries[{name,ordinal,va}]`、`ALL_APIS: frozenset[str]`。Produces `ExportLayout(base: int, slot_count: int, ordinals: dict[str,int], empty_ordinals: tuple[int,...])`、`expected_subset_layout(original_ordinals: dict[str,int], implemented_names: set[str]) -> ExportLayout`；`PEImage.export_base: int`、`PEImage.export_rvas_by_ordinal: dict[int,int]`（包括零值未命名空洞）。真实动态测试对每个 accepted name 比较按名与按 ordinal 取得的入口地址。

- [x] **Step 1: 写有意义的布局失败测试。** `tests/test_export_contract.py` 使用标准库 unittest，固定原表 `{A:2,B:7,C:9}` 和实现 `{A,C}`：

```python
layout = expected_subset_layout({"A": 2, "B": 7, "C": 9}, {"A", "C"})
self.assertEqual((layout.base, layout.slot_count), (2, 8))
self.assertEqual(layout.ordinals, {"A": 2, "C": 9})
self.assertEqual(layout.empty_ordinals, (3, 4, 5, 6, 7, 8))
with self.assertRaises(ValueError):
    expected_subset_layout({"A": 2}, {"Unknown"})
```

另外断言命名导出指向 NULL/forwarder、重复 ordinal、把空洞当实现、错误序号各被拒绝。增加 `ordinal_load_test.cpp`，实际 LoadLibraryExW 后要求同名称/原序号地址相同，并确认没有原件模块。
- [x] **Step 2: 跑 RED。** `& 'C:\Program Files\Python314\python.exe' -B -m unittest discover -s '.\xcgui_rebuild\tests' -p 'test_export_contract.py' -v; exit $LASTEXITCODE` 应因新模块缺失失败；动态序号测试在现有214包应至少发现一个原序号不匹配，保留输出。
- [x] **Step 3: 实现布局和精确门禁。** `expected_subset_layout` 对空集合/未知名称/重复 ordinal 抛 ValueError；base=min，slot_count=max-min+1，空洞只允许未命名零槽位。PE reader 保存完整槽位图；subset gate 比较名称集合、原序号、命名非零入口和所有空洞，不再断言 `slots == implemented count`。不放宽机器/导入/forwarder检查。
- [x] **Step 4: 给当前已实现名称写原 ordinal 并运行测试。** 只从原导出表生成当前214名的 `@ordinal`，不导出任何其余占位函数；构建并通过 unittest、动态按名/序号测试及精确 subset PE检查。原址别名的最终闭合仍需各关联 ABI/实现合同，不因 ordinal 修复声称全部兼容。
- [x] **Step 5: 公共包复验和保存检查点。** 通过公共 build 的既有回归/包验证，完成数仍214、剩余1792；全库检查仍退出1，但已实现项 original-ordinal mismatches=0。报告实际 export base/slots/holes，以及包/SDK/保护哈希；不把零槽位计入已实现。

### Task 4: 实现并验收 ConvRect / ConvXY

**Files:** Modify `src/draw_core.cpp:25`、`src/exports.def:1`、`tools/api_catalog.py`、`tools/generate_coverage.py`；Create `tests/draw_helpers_test.cpp`、`tools/compare_draw_helpers_oracle.py`、`docs/EVIDENCE-XDRAW-HELPERS.md`；Integrate `CMakeLists.txt` / `build.ps1`。

**Interfaces:** Consumes 现有 `DrawObject`、`ResolveDraw(HDRAW)->DrawObject*`（在 `g_draw_mutex` 下）、`SubtractOffset(int,int)->int`、`XDraw_SetOffset/GetOffset`；Produces准确 SDK `void WINAPI XDraw_ConvRect(HDRAW,const RECT*)`、`void WINAPI XDraw_ConvXY(HDRAW,int,int)`。测试 EXE 提供 `--case coords --evidence-dir <absolute>`，original 变体只在 SHA-gated 独立进程加载原件；比较工具 CLI 为 `--original <exe> --rebuilt <exe> --original-dll <absolute dll> --evidence-dir <absolute>`，比较观测行、guard及完整buffer，差异退出1。

新测试在本翻译单元定义 `Surface`（64×64 top-down 32bpp BGRA DIB，测试方拥有DC与buffer、画布借用，按现有GDI+测试的RAII规则）、`check_rect(const RECT&,const RECT&)->void`、`check_bgra(const Surface&,int x,int y,BYTE b,BYTE g,BYTE r,BYTE a)->void`、`reset_surface(Surface&,std::array<BYTE,4> bgra)->void`。这些测试工具属于Task4，不新增产品ABI；Task5复用同一翻译单元。

- [x] **Step 1: 编写失败公共调用测试 `test_coords_guard_and_value_args`。** 可写 backing RECT `{12,16,28,30}`，offset `{3,4}`，ConvRect 后严格等于 `{9,12,25,26}`，两侧64位 guard不变；零/负 offset 和INT32边界逐项与原件比较。ConvXY 输入按值，调用后 caller值、画布offset、像素和句柄数量不变，实际调用计数大于0。

```cpp
RECT rect{12,16,28,30};
XDraw_SetOffset(draw, 3, 4);
XDraw_ConvRect(draw, &rect);
check_rect(rect, RECT{9,12,25,26});
const int x=12, y=16;
XDraw_ConvXY(draw, x, y);
check(x==12 && y==16, "ConvXY keeps by-value caller data");
```

- [x] **Step 2: 在旧包上保存 RED。** 先以新公共头编译原件动态探针确认上述固定断言；正常测试链接旧重建LIB应失败缺两名，或动态重建probe明确报告missing name。既有非96窗口DPI不会自行设置GDI画布DPI，不把它伪装成非96画布测试。
- [x] **Step 3: 实现两个准确入口。** 复用原文件中的锁、解析和32位offset运算；ConvRect向可写 backing storage就地写结果，ConvXY按值构造局部并走对应坐标转换。以 `sub_18006FE20`/`sub_180070630` 为控制流依据，不改为输出指针、不增加假返回值。非96 paint画布分支的依赖记入W06并在最终验收前闭合。
- [x] **Step 4: 跑本批 GREEN 和隔离比较。** 构建 normal/original 两目标并运行 `--case coords`，准确两名/原ordinal/ABI、guards、调用计数和逐值结果通过；旧GDI+/GDI/DPI和实际卸载回归通过。新安全空句柄行为单独记录，不等同原件fatal路径。
- [x] **Step 5: 经审查、公共包验收后发布并保存检查点。** 正式名数若仅加两项为216，remaining1790；更新台账/报告需真实包验收。精确原序号继续保持，full gate仍1。保存源码、测试、整合和证据哈希。

### Task 5: 实现并验收 FillRectColor / FillRectColorF

**Files:** Modify `src/draw_core.cpp`、`src/exports.def`、`tests/draw_helpers_test.cpp`、`tools/compare_draw_helpers_oracle.py`、`tools/api_catalog.py`、`tools/generate_coverage.py`、`CMakeLists.txt` / `build.ps1`；Update `docs/EVIDENCE-XDRAW-HELPERS.md`，正式验收后生成实际数量报告。

**Interfaces:** Consumes Task 4 normal/original测试入口、现有 Graphics/SolidBrush/transparent 状态、Task 1 的 RGBA 和矩形算法。Produces `void WINAPI XDraw_FillRectColor(HDRAW,const RECT*,COLORREF)` 和 `void WINAPI XDraw_FillRectColorF(HDRAW,const RECTF*,COLORREF)`；测试增加 `--case fill-color`，保存baseline/draw/GdiFlush/destroy完整BGRA和颜色序列中间状态。

- [x] **Step 1: 固定被伪代码漏掉的第三参数证据。** 根据原件RVA `0x7a140/0x7a260`、helper `0x70fa0`、`0x827f0` 核验颜色R8D传递、ARGB转换和brush是否保留；记录指令地址/字节和哈希。未核定前不写函数体。原公开原型必须保留三参数。
- [x] **Step 2: 写 `test_fill_color_pixels_and_persistent_brush` 失败测试。** 灰底64×64、RECT `{12,16,28,30}`：alpha255红内部BGRA `{0,0,255,255}`，alpha128红内部 `{64,64,192,255}`，alpha0无变化；正offset `{3,4}`区域 `[9,25)×[12,26)`、224像素。分别调用F/整数版本并检查完整输入/guards未变。颜色调用之后用普通FillRect检验实际brush是否保留；开启WndTransparent再调用颜色检验255→254规则，分数/反向/零边序与原件完整缓冲比较。

```cpp
reset_surface(surface, {128,128,128,255});
XDraw_FillRectColor(draw, &rect, 0xFF0000FFu);
check_bgra(surface, 16, 20, 0,0,255,255);
reset_surface(surface, {128,128,128,255});
XDraw_FillRectColor(draw, &rect, 0x800000FFu);
check_bgra(surface, 16, 20, 64,64,192,255);
```

- [x] **Step 3: 跑原件合同和重建 RED。** 原件动态目标执行 `--case fill-color`，验证固定像素、完整缓冲和真实颜色状态；旧重建缺两名，确认RED来自缺入口。若动态观测推翻伪代码判断，把观测和指令依据写入合同，再按它修正失败测试。
- [x] **Step 4: 实现三参数入口并跑 GREEN。** 在现有锁/画布对象下复用RGBA/透明度与真实GDI+矩形调用，保留步骤1确定的brush副作用；不用恒定颜色、不绕过输入变换。两端所有完整buffer与状态一致、实际两API调用>0、输入guards和释放/旧绘制回归通过。
- [x] **Step 5: 审查、公共验收并保存检查点。** 如果首轮四项全部实际通过，正式数218、对照集合196、remaining1788；数量以本次公共输出为准。保留完整包、原ordinal/ABI、旧回归、严格full gate退出1和保护结果。更新W01状态，不移动W14的GetOffsetWnd凑数量。

本批验收完成：原件／重建完整像素和持久画刷状态一致，两个入口均保留三参数和原ordinal539/540。公共Release 46/46、CTest 41/41，正式218／剩余1788；W01四项完成。[验收报告](../../VERIFICATION-218.md)记录实际包、审查和资源测量范围。

### Task 6: 建立未公开 ABI 的前置门禁，先核定 GetOffsetWnd

**Files:** Create `tools/check_pending_abi.py`、`tests/test_pending_abi.py`、`docs/pending-abi-contracts.json`；Read 全量 CSV 的 `abi_gate=x64_evidence_before_code` 行及原恢复指令/调用方；仅在ABI核定后才修改 `include/xcgui_undocumented.h` / `docs/undocumented-abi.csv`。

**Interfaces:** `validate_contract(record: dict, project_root: Path) -> None`：要求 `name, return_type, parameters, calling_convention="WINAPI", evidence[]`；每个参数与返回都有指令/调用方位置，证据文件存在且sha256匹配，所有权/可空/输出在record内明确。CLI `--contracts <json> --names <utf8 names file>` 只验证这一小批，不要求先分析全236项；输出逐名PASS，缺证据退出1。

- [x] **Step 1: 写 `test_missing_return_evidence_rejected`、`test_bad_artifact_hash_rejected`、`test_complete_x64_contract_accepted`。** 前两项断言 ValueError；合法夹具必须WINAPI且参数与返回分别关联存在的指令证据。仅写“Hex-Rays如此显示”的record必须被拒绝。
- [x] **Step 2: 用unittest运行RED。** 新模块缺失导致失败；不引入pytest或安装依赖。
- [x] **Step 3: 实现证据验证器。** 按上述准确schema逐字段/文件哈希检查，不替分析员选择返回类型，不允许遗漏float、stack或this参数。输出机器报告供每个子计划消费。
- [ ] **Step 4: 核定 `XDraw_GetOffsetWnd`。** 从原入口RVA `0x77560` 和实际调用方确认返回ABI/两个输出指针宽度及canvas窗口offset来源，记录证据。此前伪代码返回y值不是足够的公开返回类型依据；不在本任务导出猜测实现。合法记录运行门禁应PASS。
- [x] **Step 5: 把门禁接入后继小批并保存检查点。** 每批分析自身未公开函数，按CSV波次归属推进236项，不阻塞已有SDK接口；正式implemented仍取包/行为证据。记录本批确定名数和剩余数，供后续审查直接复用。

2026-12-03接收门禁与后继小批工作流：[使用说明](../../pending-abi-usage.md)、[本批names](../../abi-batches/getoffsetwnd.names.txt)、[44项测试及实机CLI](../../../.scratch/repair-20261203/task6/final-acceptance.json)、[236项队列核对](../../../.scratch/repair-20261203/task6-queue-verification.json)。目标PE名称、原ordinal、RVA及入口映像绑定已修复；同一改名合同由旧版误放行变为正确拒绝。原15个未读归档、5个已知内层及7个新发现内层已全部读取，共384个相关成员、298,187,723字节、76个PE，未找到getter声明或真实调用方；[归档覆盖及当前CLI验收](../../../.scratch/repair-20261203/task6-archives/acceptance.json)记录真实合同退出1、passed为空。返回类型、输出符号性及完整参数清单仍需目标版本的类型资料，Step4保持未验收；[调查记录](../evidence/2026-12-03-getoffsetwnd/investigation.md)保存上级项目搜索范围。ABI核定0/236，正式implemented仍218。

## 后续子项目的完整修复队列

Task 1–6 是近期可执行详细计划。下面固定全部大块的范围、依赖、验收以及后继文件名；进入某个子项目时按CSV的具体函数集合形成小批计划。一个小批通常6–12个有关入口，生命周期与其读写/事件一起闭合；超大CRUD族再按可独立评审的行为拆分，不能把一个完整家族作为单一Task。`contract_slice` 是分组提示，不能取代对象依赖分析。

### Task 7: 为下一组基础子项目落地具体合同与子计划

2026-12-04后继9图片来源已验收，正式299→308。Memory/Res/HBITMAP/HICON和GetFile、输入寿命、失败清理、原件对照184观察、包新消费者通过；公共76要求/78CTest、独立审查接受。继续[Map/Table图片11项](2026-12-04-adapter-images.md)及真实分组绑定。

2026-12-04已验收：W09数据38项、W03窗口11项、W05图片基础24项，正式226→299。图片容量和失败回滚、窗口外部原生销毁后的回收均闭合；公共68步骤、62项CTest和新编实际包消费者通过。[基础续作](2026-12-04-foundation-continuation.md) · [图片基础](2026-12-04-image-foundation.md) · [正式报告](../../VERIFICATION-299.md)。分组24保留scoped候选，10项真实绑定义务仍待实现；继续[图片来源9项](2026-12-04-image-inputs.md)。

2026-12-03第三小批已验收：W03窗口状态三项，正式223→226、原件对照201→204。[设计](../specs/2026-12-03-window-state-design.md) · [实施计划](2026-12-03-window-state.md) · [实机报告](../../VERIFICATION-226.md)。本批四步完成；总任务仍包含其他子批，保留待办。

2026-12-03第二小批已验收：W03计时器两项，正式221→223、原件对照199→201。[设计](../specs/2026-12-03-window-timers-design.md) · [实施计划](2026-12-03-window-timers.md) · [实机报告](../../VERIFICATION-223.md)。本批四步完成；总任务仍包含其他子批，保留待办。

2026-12-03首个小批已验收：W02消息三项，正式218→221，原件对照196→199。该小批的选名、原件probe、具体计划和执行四步均完成；下面四步同时约束其他未展开子项目，因此保留总任务待办。[小批设计](../specs/2026-12-03-core-runtime-messages-design.md) · [小批实施与验收](2026-12-03-core-runtime-messages.md) · [正式包](../../VERIFICATION-221.md)。

**Files:** Create 下表指定的 `docs/superpowers/specs/2026-12-02-<topic>-design.md` 与 `docs/superpowers/plans/2026-12-02-<topic>.md`；Read CSV具体函数行、恢复源码和现有对象模块；Create 各小批scratch的原件probe和合同结果。新产品源码/共享内部接口只在各子计划执行时创建。

**Interfaces:** Consumes CSV 的 `wave/name/api_signature/artifact_sha256/abi_gate/dependencies`、Task 6验证器。Produces 每个子计划的明确names、创建/释放/事件/渲染测试、共享接口签名、原件可观测合同和真实package验收命令。已存在库可复用的接口必须从当前头/实现引用，禁止自创相邻任务不存在的类型。

- [ ] **Step 1: 先固定下一小批的名称与对象依赖。** W02消息/配置核、W03数值/创建样式、W04来源/模板缓存、W05资源解码、W07窗口背景、W08元素核、W09数据核分别取依赖闭合集合；未公开项先走Task6。把同批names和CSV原身份存入清单，拒绝漏项/重复。
- [ ] **Step 2: 运行原件合同probe，保存将证明实现的失败测试期望。** 对下表每个子项目的给定输入，取得真实对象、输出/事件/像素和释放证据。窗口测试必须含DPI120/144的固定Body/Layout断言、可见setter后消息消费和shadow/maximized；消息/动画测试断言回调UI线程、销毁重入和完成事件唯一性；资源测试断言私有集合实际销毁和模块真实卸载。这些条件进入所属子计划具体测试步骤。
- [ ] **Step 3: 写有Interfaces块的小批实施计划。** 每批准确列Create/Modify/Test路径、所有新增共享函数/参数/返回类型、RED命令、最小实现、GREEN命令、独立review和公共包门禁；将来源容器/创建UI、窗口数值核/布局重绘分开，避免依赖环。这里不猜尚未证实的原件行为。
- [ ] **Step 4: 自审覆盖和进入执行。** 验证每个选中names都有测试/实现步骤，五个Review Focus都有所属测试；未确定合同是待完成技术工作，记录具体证据任务，不用空成功接口绕过。完成对应子计划的实施/正式包验收后，再推进它的依赖方。

| 子计划 topic | 波次/待交付数 | 分解与验收重点 |
|---|---:|---|
| `core-runtime` | W02 / 49 | 配置/注册 → 真实消息循环/事件 → 默认资源/退出；补偿动画UI线程和重入合同 |
| `window-contract` | W03 / 109 | 创建XCStyle/身份 → border/padding/overlay → dirty/layout/paint → shadow/maximized → 自动DPI → modal/float；先修既有Create忽略样式 |
| `resource-sources` | W04 / 49 | source/file/memory/RC/ZIP/cache → XTemp_Get及6ZIP入口 → 元素就绪后XC_Load/XLayout创建UI；坏ZIP/密码/Ex输出失败原子性 |
| `image-font-sources` | W05 / 81 | XImgSrc生命周期 → PNG/GIF等解码 → 图片引用/克隆/缩放 → 私有字体file/memory/RC/ZIP清理；2×2RGBA和九次真实卸载 |
| `draw-render-svg` | W06 / 125 | 剩余GDI+状态/图元 → 图像/文字/渐变 → 实际D2D target/重建 → SVG；完整buffer和非96真实paint路径 |
| `background-shapes` | W07 / 116 | 窗口拥有XBkM并使句柄增量2 → 背景状态/对象 → 图像/渐变 → 形状；实际WM_PAINT、移除/clone/destroy |
| `element-layout` | W08 / 158 | Widget/Ele创建释放和树 → 位置/尺寸 → 容器布局 → 焦点/命中/事件；嵌套树和销毁重入 |
| `data-adapters` | W09 / 119 | XAd基类 → Table/Map → ListView/Tree；12×3数据、字符串/图片所有权、插删排序和绑定 |
| `basic-widgets` | W10 / 173 | Btn/XSBar/XSView → 文本/数值控件 → 日期/通知/托盘；实际点击/键盘/滚动/绘制/释放 |
| `collection-widgets` | W11 / 466 | 先List/ListBox/ListView，再Tree/ComboBox/Table/TableUI；每家族创建/数据/选择/滚动/模板/事件分批，不能一次交付466个 |
| `editors-properties` | W12 / 212 | Edit Unicode/selection → IME/undo → Editor/Table → PGrid/file/color/folder；固定`A中\r\n😀\tZ`输入和真实用户交互 |
| `menus-panes-frame` | W13 / 86 | Menu/MenuBar → Pane → FrameWnd；嵌套命令、停靠浮动、焦点/resize与关闭时回调 |
| `compat-css-bridges` | W14 / 45 | CSS/get/set/特殊导出按所属对象切片；先ABI再实现；GetOffsetWnd与W06画布合同共同验收 |

### Task 8: 收口全部功能、别名与最终正式包验收

**Files:** Modify `tools/check_full_exports.py`、必要的ABI/精确binary工具、`src/exports.def` 的真实别名绑定；Create `tests/full_install_smoke.cpp` 和末轮验收脚本；Generate 全库正式coverage/报告/实际dist文件清单。

**Interfaces:** Consumes 所有波次的正式PASS与逐API证据、2006原导出身份/ordinal及36共享地址组。Produces 严格门禁退出0、正式完整包、真实Windows运行与未测环境范围报告。

- [ ] **Step 1: 写最终失败合同测试。** 增加名称2006、原ordinal逐项匹配、槽位2006、36共享地址关系、每项行为证据和正常进程无原库依赖断言。并以错误ordinal、漏一个API、伪造别名关系或缺行为证据的fixture确认门禁会失败。
- [ ] **Step 2: 检查全部波次与既有197行为补偿。** CSV原名全集恰好2006、not_implemented=0、各ABI已确定且与实际调用一致；窗口XBkM/样式/自动DPI、默认字体、动画UI事件、退出活对象等补偿项必须有自己的实际证据，不因无新增export漏验。
- [ ] **Step 3: 实现已证实的别名绑定并完成实际全库测试。** 依据ABI和原共享地址组复用真实实现，正确`.def name=canonical @ordinal`；禁止用未知原地址/转发/零函数体模拟别名。测试DLL的真实名称/序号/地址关系与原表一致。
- [ ] **Step 4: 跑干净公共构建和真实安装包场景。** 从实际dist或独立安装目录加载新库，经公共头/LIB逐项调用，运行可见窗口、事件/布局、资源/XML/ZIP/RC、图片/字体/SVG/GDI+/D2D矩阵和真实卸载。原件只在独立SHA-gated对照进程，正常包没有它。保护、ABI、PE、coverage、全部回归和full gate都退出0。
- [ ] **Step 5: 发布最终可追溯结果。** 记录actual package paths/hashes、每步退出码、2006逐项证据和36别名组；交付已验证/未验证范围、真机验收清单和最终进度。只有此时才能称全库目标完成。

## 执行安排与完成数

推荐继续按小批子代理实施并由独立审查者检查。负责人先核验当前可用团队/角色/活动；历史Tom或Paseo身份不能当作仍在运行的证据。若采用本会话直接执行，保留同样的检查点和最终独立审查，用户选择的方式优先。

每批顺序：固定证据/ABI → 失败行为测试 → 最小修复 → scoped比较 → 审查 → 公共Release与实际包smoke → 更新台账。公共入口、exports/catalog、coverage和报告只由一位整合者写。原件对照/只读ABI调研及纯数据适配器可在文件边界明确后并行。

近期理论节点为 **197 → 214 → 原ordinal修复（仍214）→ 216 → 218**；之后剩余1788项按W02–W14推进。节点只有在真实正式验收通过后生效，不作为当前完成事实或工期承诺。236个未公开ABI、对象依赖和UI行为会决定后续小批规模，因此不凭数量承诺天数。

## 规划建立时的验证与真环境验收清单（历史快照）

- [x] 当前原件/SDK/恢复树及旧源码保护通过；recovery verifier通过6435识别/6433伪代码/2回退、2006导出记录。
- [x] 当前实际dist的名称197/槽位197与正式coverage197一致；源码候选214及17项差异、九个scoped文件哈希已核实。
- [x] 本轮真实Windows正式dist GDI6732、DPI884、默认字体卸载165检查零失败；源码/测试/工具/dist共97文件在审计前后字节未变。
- [x] 1809待交付函数全部恰好分配一次，包含236个未公开ABI门禁；所有原函数证据文件存在且SHA256已记录。
- [ ] Task1独立代码审查与候选包新鲜smoke；Task2完整公共Release和214正式交付。
- [ ] 原ordinal稀疏子集修复、四个画布函数及其真实package验收。
- [ ] 可见窗口/消息/布局/控件、ZIP/RC/私有字体、D2D/SVG和所有其余波次验收。
- [ ] 2006真实行为、原ordinal/2006槽位/36别名组、not_implemented=0、严格full gate退出0。

## 计划自审记录

已检查Spec的全库目标/保护/独立性/ABI/对象依赖/实际包验收分别有清单、Task或子计划归属；总数17+4+49+109+49+81+125+116+158+119+173+466+212+86+45=1809。近期准确SDK签名、原ordinal和helper来源互相一致；GetOffsetWnd保持ABI前置状态。五个Review Focus已分配测试，后继子计划需将其展开为自己的RED/GREEN步骤。所有近期步骤都有可检查的产物或命令，不提前编写整个程序；大块按子项目拆分。尚未实施的技术合同和测试明确保留为后续工作，不伪称全库行为已经验证。


2026-12-04续作更新：实际公共dist通过87步骤、104 CTest及30场景消费者验收，正式行为数更新为332，coverage与387候选导出分开计数。详见[VERIFICATION-332](../../VERIFICATION-332.md)及[最新续作计划](2026-12-04-foundation-continuation.md)。
