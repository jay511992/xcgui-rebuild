# XCGUI 独立重建续作进度



## 当前续作入口 · 2026-12-07



当前公共包验收 **374/2006 个行为入口，剩余1632项行为未完成**。PE导出429项，其中55项仍待补完整行为，另有1577项尚未导出。公共Release 144/144步骤、454/454 CTest通过；实际dist新编动态及LIB链接消费者通过，原ordinal零差异。



新增XFont_CreateFromFile@905、XFont_CreateFromMem@909、XFont_CreateFromRes@910，支持真实私有字体查询、四种文本测量、默认字体和type62显示。GDI+/DWrite在96/144 DPI的普通字体及私有字形完整RGB对照通过；原生克隆、来源寿命、失败恢复和真实卸载已验证，具体条件见本轮报告。接续SVG及ZIP来源；44个ListView支撑入口及11个Table绑定/销毁入口仍待完整行为。



[本轮报告](VERIFICATION-374.md) · [公共收据](../.scratch/repair-20261204/release-374-font-private-inputs-r1/receipt.json) · [唯一详细检查点](../.scratch/repair-20261204/progress.md) · [剩余函数清单](../.scratch/repair-20261204/pending-functions.csv)。



以下均为历史发布/阶段记录。



## 当前执行入口 · 2026-12-03，Task7窗口状态小批已验收



当前正式交付 **226/2006（11.27%），剩余1780**。本批完成W03的 `XWnd_MaxWindow`、`XWnd_IsMaxWindow`、`XWnd_SetTop`，52项公共验收要求完成（含覆盖台账补验）、CTest 44/44通过，原件对照集合204。226项原序号全部匹配；严格全库门禁仍退出1，缺少1780项。



- Task7已验收W02消息三项、W03计时器两项和窗口状态三项；W02规划余46项、W03规划余104项，其他小批及Task8仍待推进。[本批计划](superpowers/plans/2026-12-03-window-state.md) · [正式报告](VERIFICATION-226.md)。

- 当前正式包为 `dist/x64/`；[验收记录与源码/包检查点](../.scratch/repair-20261203/release-226-window-state-r1/receipt.json)。

- Task1–5已完成；既有回归继续纳入当前公共验收。

- Task6保持4/5步骤，GetOffsetWnd待核定，未公开ABI获准0/236；本批三项均有SDK声明。[Task6报告](VERIFICATION-TASK6.md)。已列归档全部读完，未发现getter权威类型或真实调用方。

- GetOffsetWnd仍需绑定2026.4.13.0的权威声明、匹配类型符号或能消除歧义的实际getter调用方。

- [总计划](superpowers/plans/2026-12-02-full-function-repair.md) · [本轮接续记录](../.scratch/repair-20261203/progress.md)。压缩后先读本文件。



以下是执行前历史记录，不能用旧状态覆盖以上入口。





## 当前规划入口 · 2026-12-02 全库剩余函数修复



用户本轮要求建立修复计划；本轮只新增计划、逐函数清单和验证证据，未实施业务修复、未重建或更新正式 dist/coverage。



- 总计划：[2026-12-02-full-function-repair.md](superpowers/plans/2026-12-02-full-function-repair.md)；依据：[修复契约](superpowers/specs/2026-12-02-full-function-repair-design.md)。压缩后只先读本文件，再按需要打开所引用文件。

- 当前正式基线 **197/2006，待交付1809**；源码候选214，其中17个GDI+已有DONE scoped报告，九个产品文件与该报告审计哈希一致。**独立审查和Task2完整公共Release仍未完成**，不能把214写为正式完成数。最新报告是 `.scratch/sdd-20261201-gdiplus/task-1-report.md`，旧批次progress中的IN_PROGRESS条目已过时。

- 全部1809项已逐行分配到15个波次，17候选+1792其余项、236项需未公开x64 ABI分析。清单：[remaining-functions.csv](superpowers/evidence/2026-12-02-function-repair-plan/remaining-functions.csv)；机器波次：[workstreams.json](superpowers/evidence/2026-12-02-function-repair-plan/workstreams.json)。近期顺序：17项审查/正式214 → 已实现子集原ordinal → 四个SDK画布入口（理论218）→ 基础对象/资源/窗口/控件子计划。

- fresh只读验收：[verification-results.json](superpowers/evidence/2026-12-02-function-repair-plan/verification-results.json)。正式dist GDI6732、DPI884、默认字体卸载165检查零失败；保护/recovery/源码ABI通过。覆盖及精确package检查因214/197阶段差异退出1；严格full gate退出1，missing1809、原ordinal差异197。审计期间97个实现/测试/工具/正式产物文件字节不变。

- 计划自审及完整性验证通过：8个Task、39个可检查步骤、5类Review Focus、11条与Spec一致的约束；全量清单身份/证据哈希、工作波次、本地链接、29件正式包及九个scoped文件均已核验。[计划验证结果](superpowers/evidence/2026-12-02-function-repair-plan/plan-validation.json)；[三份PowerShell脚本语法验证](superpowers/evidence/2026-12-02-function-repair-plan/powershell-validation.json)。计划可供审阅，尚未启动其实施。

- 本轮没有派发子代理或报告历史bot活动；后续执行须查实时团队/角色/路由和key配置，保留结构化摘要与检查点。本目录无Git，使用SHA256/差异包，不初始化仓库。



以下保留历史发布与实施记录，不以其中旧候选/活动描述回退上述已核实状态。



## 最新正式子集 · 2026-12-01 窗口手动 DPI，197 / 2006



**已发布。** `w1-release-197-published` 的公共 Release 39/39 步、33/33 CTest、29 件产物通过。68 项构建输入保持一致。正式包 DPI 检查 884/884，原件 883/883，854 条观测相同，累计 175 个对照导出、3513 条观测。全库门禁退出 1，缺 1809，原 ordinal 差异 197。下一批可按已经跑通的五行矩阵推进 17 项 GDI+，或沿 §9A 推进窗口边距与重绘依赖。[正式报告](VERIFICATION-197.md) · [交接入口](HANDOFF.md) · [逐件产物哈希](../.scratch/xcgui-510b546b/w1-release-197-published/artifacts.json)



### 本次实施过程记录（按当时状态）



当前工作区 `wks_6d3b22065c8b5652`，指挥 `28e61fcf-6d84-450d-99b4-3ea82c9fda54`。用户要求按 HANDOFF 继续。起点 193/2006 已在本次重新通过固定发布基线验证，含 64 个输入、28 件产物、ABI、覆盖、原件保护及 dist GDI 的 6732 项检查。见 [发布复验](../.scratch/xcgui-510b546b/evidence/handoff-publication-verification.json)。



- 正在落实 §9A 的 `XWnd_GetDPI`、`XWnd_SetDPI`、`XWnd_PointToDPI`、`XWnd_RectToDPI`。backend `8941e75a-1142-4b51-964b-f708655dfade` 单写窗口源码、导出、目录工具与该批逐接口证据。QA `ca7873c9-0bf2-46a3-9e6e-2b1057b512c4` 单写独立 DPI 测试、CMake 和公共构建入口。工作目录分别为会话 scratch 内的 `w1-backend/` 与 `w1-qa/`。

- frontend `ece73f27-5db4-4a13-bd5b-588dc085cc43` 已完成 §9B 五行原件/native 像素实验。在普通窗口 64×64 DIB，透明红改变 0 个像素，其余四组各改变 224 个，偏移后边界 `[9,12,25,26)`；两侧绘制缓冲一致，新进程复验 45 份缓冲。详见 [矩阵报告](../.scratch/xcgui-510b546b/gdiplus-matrix/REPORT.md)。17 项 GDI+ 实现仍待推进。

- 五个已交付的几何入口在非 96 手动 DPI 下读取窗口 DPI 字段。backend 与 QA 同步覆盖 GetRect、SetRect、GetClientRect、ClientToScreen、ScreenToClient，比较 Win32 物理几何和 API 逻辑坐标，保持 SetPosition 的物理坐标语义。独立验收协调入口为会话 scratch 的 `w1-release.ps1`，向全新子目录写日志，严格全库门禁单独保留原始退出码。

- 窗口源码 `c5695b9a03195beb62eb6c6dc9e66c429e0e80be73523a2b4b9c620a2e76c6e1` 的本机开发构建已通过 197 项 ABI/PE 检查和手动 DPI 调用。见 [实现与开发验证](EVIDENCE-XWND-DPI.md)。当前待 QA 的正式双端测试接入、reviewer `d0e14115-1313-4093-bbfa-e4de398cf221` 复核、覆盖元数据与正式 Release。

- reviewer 审查 1128 组 Point/Rect 和 9 组几何场景，原件/新库输出相同。[审查报告](../.scratch/xcgui-510b546b/evidence/w1-review.json) 指出首版 QA 测试缺头文件、若干期望值错误、额外的必填 CMake 参数、边界与覆盖说明遗漏。已修正覆盖生成器的阶段 3 和汇总算式，隔离对照集合现为 175。QA 正在完成其余整改和正式入口接入。报告草稿 [VERIFICATION-197.md](VERIFICATION-197.md) 待正式验证填数。

- 待验收顺序为核对双端调用与差异、审查源码和回归、运行公共 Release 与交付包、核验严格全库门禁、更新已测台账和交接入口。正式结果以复验后的数据为准。



## 上次交接文档发布记录



交接文件 [HANDOFF.md](HANDOFF.md) 已完成：229行、31个本地引用、8个实际文件SHA256及3段PowerShell命令语法均核验通过。验证证据在 `evidence/handoff-document-validation.json`。本文与交接文件均明确193子集已验收、1813项及193个原序号差异未完成；没有启动新的W1/GDI+业务任务。迟到的原生完成通知已作为历史事件收齐，不能据其旧173/未验收描述回退当前状态。



## 用户目标与边界



按本项目 README 完成全部 2006 个唯一命名 PE 导出的独立实现及真实行为验收。`../xcgui_recovered/` 是只读伪代码证据，不是可编译原工程。全库名称、原序号、槽位和行为目标尚未达成；不得用声明、空壳、固定成功值或原库转发计数。



指挥只读调研、派发和审查，不直接编辑业务代码。业务实现与测试由 Paseo 原生团队成员执行。



用户问卷已确认本次 Codex 成员使用 `full-access`；会话 scratch 为本项目 `.scratch/xcgui-510b546b/` 的绝对路径。仅本任务进程设置 `PI_SCRATCH_DIR`，不改变全局变量。不联网、不安装；原件/SDK、整个恢复目录和旧 265/2786 检查源码保持只读。



## 最新正式子集验收：193 / 2006（全库未完成）



- 正式 `build.ps1 -Configuration Release` 已真实执行：**37/37 子命令退出0，CTest 32/32**；66个实现/测试/工具文件在构建期间未变。

- 正式 `dist/x64/xcgui_draw_gdi_test.exe`：6732检查0失败；隔离原件6798检查0失败；**937条GDI观测一致**。

- 79份BGRA缓冲每份16384字节，共1,294,336字节，四方原件/新库/两端native参考逐字节一致。原件隔离对照合集共2659条（1722+937），已测导出对照集合已从151更新为171，发布后校验通过。

- 台账已由正式验收入口末尾生成：**193 implemented / 1813 not_implemented**；28件实际交付已记录哈希。原件、6449文件恢复树、旧265/2786源码前后保护门禁通过。

- 全库最终门禁仍严格退出1：names=193/2006，slots=193/2006，missing=1813，extra=0，original-ordinal mismatches=193。不能替换原库，不能称2006项目完成。

- 正式DLL SHA256：`c2b10aa9f62ceb08565de64ad540f87031b38196c1657ebcff608d382085b468`；LIB `b7e49ca54423ef3308f81ef0a937b346b8573e24b1b2b250c20a5d2244eacbce`；GDI EXE `a4e12c7c54aa245664795bd4c57a89b249153a2f0056872b9f6266f692b91b24`。

- 实际日志：`.scratch/xcgui-510b546b/evidence/acceptance-release-20261201-191238.log`；37命令：`evidence/acceptance-steps-verified.json`；28产物及门禁：`evidence/release-193-reconciliation.json`；`evidence/full-gate-193.log`。

- todo #3、审查 blocker #6、发布 #5 和交接文档 #7 已 completed。backend 193发布与XBkM补正已完成，生产源码/test/CMake/build/dist冻结保持；指挥再次实测ABI/覆盖/保护均0、64输入和28产物哈希一致，正式dist GDI smoke6732检查0失败，不重跑全构建或原件。新证据 `evidence/handoff-publication-verification.json`、`evidence/handoff-gdi-smoke.log`、`evidence/handoff-document-validation.json`。



## 历史发布基线：本次起点173 / 2006



- DLL / 覆盖台账：173 implemented，1833 not_implemented。

- 全库最终 PE/行为门禁：如实退出 1，173/2006 名称与槽位；173 个原序号仍不匹配。

- `verify_recovery.py`：退出 0；6435 个函数，6433 份伪代码，2 个汇编回退，2006/2006 导出记录。

- 发布包 `xcgui_draw_test.exe`：真实运行 13 项检查，0 失败。

- `check_coverage.py`：2006 行 CSV 与 Markdown 身份/状态/阶段一致，退出 0。

- 任务前保护快照已保存到 `.scratch/xcgui-510b546b/evidence/protected-inputs-before.json`。

- 原 DLL SHA-256：`fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。

- 恢复树：6449 文件，树 SHA-256 `45fa721da9e6354609c6f243da8e3b248305e545758b87dd1947d0c5b4cb1d95`。

- 旧模板测试源码 SHA-256：`e51ea2a4203fbaadbe9db4db8cc7f816334b04a9956040f1c9267c1dca12425d`。

- 旧 XML 测试源码 SHA-256：`def239c03ea421e802b5721b09a6c1ad496c1351da522fb3c9ca43bad97a5f2e`。



## 本轮增量：20 项 XDraw_GDI_*（已通过正式子集验收）



这组接口有真实 Win32 GDI 路径，可在调用方内存 DIB 上观察像素。`SetPixel` 的坐标明确减去画布偏移；不能把 GDI+ 图元的空白探针结果推广为整个 GDI 家族不可测。原 `sub_18006FF60` 直接证据是偏移/DPI 坐标变换，未看到旧报告所称的 paint-rectangle 裁剪判断。advisor 已建议撤销该旧阻碍：SDK `RGBA` 是 `0xAABBGGRR`，GDI+ 路径交换 R/B 后以最高字节作 alpha；旧 `RGB(255,0,0)` 探针 alpha=0。不透明矩阵仍未实测，不计图元覆盖。只读结论在 `.scratch/xcgui-510b546b/evidence/advisor-REPORT.md`。



### 独立审查与修正检查点



- reviewer 原始完整报告：`.scratch/xcgui-510b546b/evidence/reviewer-REPORT.md`（从原生完成记录提取，不重跑其调查）。除了下述 Ellipse 返回值，20 项静态签名、offset、BitBlt2 源 Y 加法、BYTE alpha 和真实所有权基本一致。

- **P2 实现修正已验证**：机器码 RVA `0x781E8` 直接返回 `GDI32!Ellipse` 的 EAX，不能把 Hex-Rays 的 `&&` 当作 BOOL 归一化依据。backend 已移除 `? TRUE : FALSE`，保留 signed 边界；纠正后源码 `c5465beef559d7a73a0b9eeeebfb4e537c0322e1043f1223ba0b6be39730aaf7` 经第二轮审查和正式构建/双端测试通过。

- **P2 测试补齐已验证**：反向/零尺寸 Ellipse、零/负/单点计数、NULL 输出和原生失败、同一 HDRAW Restore 后再次创建五类对象、external HRGN 独立所有权均通过。测试源码 `aaeb6782329278b2cca31d4f88d6be77ca4665a8aa49156bd3bef68ae07756b3`；只比较有效句柄，新库安全失败扩展不伪称原件等价。第二轮报告 `evidence/reviewer-followup-REPORT.md`。

- **P3非阻断测试盲点**：Polygon零/负count失败后先Restore再查资源，未来“失败却登记对象”的错误变种可能被该用例漏报；当前实现没有此错误。OOM注入、任意caller-HDC并发、其他OS及强制非1成功Ellipse返回未测，保持明确限制。

- Windows GDI 可能缓存已删除 pen 的 `GetObjectType`，原生 control 已复现。所有权验收须结合实际资源计数及对象使用，不能由缓存类型误判，也不能靠 fallback 清理掩盖真实泄漏。

- backend 历史 scratch 真实 smoke：3294 检查、20 项实际调用、13 项旧画布回归、ABI/PE 193 导出检查通过；该记录在 Ellipse 修正前，仅作历史证据，**不是本批正式验收**。纠正后的结果须单独核对。

- 本机 `E:/CMake/bin/cmake.exe` 的版本查询成功但 configure 实际崩溃；已安装 VS 内置 `cmake.exe`（`3.31.6-msvc6`）是通过配置/构建的路由。统一 wrapper 仅对当前任务 PATH 前置其 bin，不安装、不改全局。`run_acceptance.py` 的实际工具预检和构建期间源码冻结已通过，正式全链37步均0。步骤JSON实际在session根`xcgui-acceptance-steps.json`，wrapper路径已最小修正并对既有成功运行回填核验，无重复全构建。



### 已经核实活动的原生子智能体



| 角色 | 原生 agentId | 名册规定模型 | 可写文件边界 | 当前状态 |

|---|---|---|---|---|

| backend | `7ea277dd-5107-4727-9d80-4f445fc4cf75` | `codex/auto/gpt-6-astra` / xhigh / default tier | 193发布与XBkM补正均已交接，生产源码/产物保持冻结 | 发布及补正结果已收齐，无新业务派发 |

| qa | `b712346d-74a0-4858-a46c-6597d4bfe77d` | `codex/auto/gpt-6.1-sol` / xhigh / default tier | 前阶段新增测试/CMake/build已冻结 | Scoped QA交接完成，937观测、79缓冲；可复用 |

| reviewer | `af9c1151-71b7-464d-ba9d-0efc4406255d` | `codex/auto/gpt-6-astra` / xhigh / default tier | 严格只读 | 两轮审查完成，P2闭合；P3非阻断已记录 |

| explorer | `54107beb-a5dd-43df-aef6-14bee380eaa0` | `codex/auto/deepseek-v4.1-flash` / max | 严格只读 | 25项候选已返回；W1不能仅凭默认隐藏路径宣称全闭合 |

| advisor | `e0a12a84-761c-43ee-9fa7-2f899e265945` | `codex/auto/gpt-6.2-sol` / xhigh / default tier | 严格只读 | 图元及W1精确契约两份报告均已返回 |



模型/权限由实时 `team_get_roster` 和用户选择确定；所有派发使用 `notifyOnFinish: true`。完成后等待原生通知，不循环轮询。原始派发与一次性活动证据在 `.scratch/xcgui-510b546b/evidence/`。



### 当前验收契约



1. 官方 WINAPI 声明和逐函数伪代码对应；brush/pen/region 的所有权、旧选入对象恢复和销毁必须匹配。

2. 20 个名称经新导入库实际调用；有效窗口与 DIB；正/负偏移、clip、line/rect/ellipse/polyline、icon、双端 BitBlt2、AlphaBlend 及 SetPixel 有确定性非空像素断言。

3. 专用原件 oracle 绝对路径+SHA-256 门禁，双侧进程互不加载另一映像；比较所有缓冲/哈希及状态，而不是只断言 TRUE。

4. 独立代码审查后，统一干净 MSVC x64 Release 构建、全部旧回归、发布包 smoke、离线 PE/ABI、保护前后校验。

5. 只有上述全部通过后才生成并发布新的覆盖台账和准确报告；预计候选合计 193 不代表已验证。



## 后续待办



- 用户交接要求已完成，HANDOFF本地引用/命令语法/实际哈希验证均0。task #5发布通过指挥复验：171已对照导出、2659记录、2006身份、193/1813状态、64输入/28产物不变及原件保护均通过。历史173报告不改成193。以下仅是后继建议，不是本轮已经实施或正在派发的业务任务。

- 下一批候选W1十项契约见 `evidence/advisor-window-contract-REPORT.md`，独立核验已发现依赖：四个DPI入口可先闭合；GetBorderSize须正确处理Create的XCStyle；两个setter的自动重绘脏区/OnDrawT消费、两个Rect getter的transparent-shadow/IsZoomed分支不能用隐藏窗口避开宣称完整等价。LayoutOverlayBorder入口可以一起闭合；自动DPI/WM_DPICHANGED需另行窗口过程协调。

- W1精确数值：float单精度分步乘除+0.5f后向零截断，96原值，0/负DPI接受；除零/超范围CVTTPS2DQ为INT32_MIN，32位边距操作需避免C++UB；Body先DPI/阴影再border，Layout先DPI/阴影/padding，非overlay时再border。GetClientRect失败保留原buffer并仍做边距运算。原件普通窗口第二句柄静态确认为XBkM而非body元素，旧计数注释需纠正但旧测试源码不改。

- GDI+17项不透明矩阵待QA scratch公共API/native复测，不能再次因alpha=0猜测绘制被裁剪。D2D render-target与私有字体集合清理仍未闭合。

- 继续实现剩余API家族，直到全库门禁实际通过，不把一个增量当作整个任务完成。

