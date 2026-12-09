# 私有字体 File/Mem/Res 的合同与验收

三个直接来源已在同一字体模型中实现，并完成查询、四种文本测量、默认字体/元素持有、type62显示和清理。候选计数374/429/55/352；正式根以父公共Release接受为准。本批新增三个入口，既有906的合同纠正不增加数量。

| 入口 | 原ordinal | 公开参数 |
|---|---:|---|
| XFont_CreateFromFile | 905 | const wchar_t* path, int size, int style |
| XFont_CreateFromMem | 909 | const void* data, UINT length, int size, int style |
| XFont_CreateFromRes | 910 | int id, const wchar_t* type, int size, int style, HMODULE module |

签名与SDK及原PE一致。File直接使用传入路径；Res使用id低16位，接受字符串/整数资源类型及NULL/指定模块。ZIP两入口留在独立后续批次。

## 后端状态、所有权与直接消费者

GDI+持有真实PrivateFontCollection、family和Font。Mem借用caller字节，Res借用资源模块；字节与模块必须存活至最后字体或共享集合的clone结束访问。DirectWrite复制内存并拥有loader、collection、format及face；参考实现与候选公开GetFont均为NULL，GetLOGFONTW失败且不写输出。内部测量和绘制直接消费相应后端，保持公开getter合同。

四种测量与type62均使用真实字体。DWrite宽度采用widthIncludingTrailingWhitespace，type62的D2D逻辑left+2有参考实现16eb80及完整像素证据。参考实现72项顺序输入确认同HFONTX的aligned/rectangle修改共享format，后续plain/show继承状态；新字体对照不继承。绘制的layout设置不反写共享format。

普通font的GDI+ MeasureString失败时，仍按成功的GetSize选择舍入：size≥9保持0×0；只有native size查询自身失败才使用确定性1×0。measure-padding-red3记录旧差异，green1的10445 checks包含有效测量失败、恢复和原普通合同。

默认字体与内部SetWidgetFont持有引用，销毁对称释放。公开场景验证先选择default再新建type62；未验证既有控件动态切default。元素显式持有由现有内部subject故障测试覆盖，本批没有增加setter导出。

906现在调用真实GdipCloneFont，保留字形与单位/指标，修正此前按family实现的行为。未XInit及GDI init下有效外部Font可clone；D2D init时同一有效非空入参返回NULL，符合原dca90后端gate，clone-gate1六进程覆盖。库内私有clone共享collection；外部private collection仍由caller保活。

参考实现source-first在源collection销毁后访问clone触发0xC0000005；clone-first可绘字形、测量源，但最终source Destroy在三来源触发0xC0000002。候选共享collection保证两顺序完整可用与清理。两种参考实现失败分别保留，不记作参考实现完整成功。

## 清理与故障恢复

纯系统collection矩阵32/32通过。当前最小复现定位到删除借用family会破坏清理；使用显式CloneFontFamily后成功。历史缺失实验不能据此推断全部同根因。name_of读取GdipGetFamily借用指针，不删除它。

core/font统一一个GDI+ startup/notification注册，最后owner对称释放。两个独立token即使都SuppressBackgroundThread仍会在动态库 loader lock内死锁，旧超时保留。最终覆盖Destroy/XExit后真卸载、font-first/core-first、clean/live卸载及未XInit普通font。

故障注入覆盖分配、句柄发布和DWrite九个loader/native边界；后续合法输入恢复。最终GDI624、DWrite699检查及DWrite专用161检查通过。文件在进程退出后可能暂被系统FontCache锁定：Restart Manager实测Windows Font Cache Service PID6136持锁，1.573秒后独占可写，未加载同字节对照始终可写。runner仅在error32下最多31次、间隔0.1秒复查，其他错误立即失败；最终两后端wrapper均验证释放。旧fault3的1秒检查FAIL保持。

## Mem/Res目录校验的范围

`fault-diag2/0.log`中的22字节坏资源AddMemoryFont返回status0/families1，来自已加载候选并创建私有字体后的进程内直接系统调用。另一次`cache-key3`纯系统进程未加载XCGUI，记录坏输入families0、后续合法输入复用GDI+内部stream key并命中空集合。这两组观察分别保留，不据families1这一结果推定caller资源地址是原因。

Mem入口在交给native前检查SFNT/TTC目录，Res沿同入口；File仍交native读取。只校验header、face/table目录与offset/length范围，不要求特定表集合、排序、对齐、checksum或字形内容；允许表共享。接受00010000、OTTO、true、typ1签名，TTC v1/v2；TTC表偏移按整个collection绝对地址判定。

合法TTF与同字体生成的两face TTC v1/v2，在File/Mem/Res×两后端的参考实现和候选各18次创建中均成功；每后端63项家族/native/四测量观测逐值一致。TTC v2覆盖无DSIG形式。目录越界输入被拒绝。当前机器没有可用CFF/OTTO样本，CFF、legacy true/typ1和其他TTC布局只有上述源码范围依据，未声称运行覆盖。

formats1中，参考实现GDI拒绝坏资源，参考实现DWrite在坏资源处AV；候选两后端拒绝并恢复。cache3进一步覆盖GDI实际绘制有效资源后，坏资源拒绝、重新加载合法资源、测量及真卸载。

cache2的外部直接GDI+ AddMemoryFont(bad)控制保留为恢复差异：参考实现exit0/35 checks，候选在valid resource recovers失败；双方外部调用status0/families0，库入口坏资源观察均为cached.present0。这些结果属于旧日志，旧控制源码/exe未单独保存；后续实现控制保存完整源码、输入和实物，分开引用。

两次实现运行的参考实现坏资源结果不同：`cache-diag7/original.log`为cached.present1、cached.family=XCPriv_20261207_A；`cache-key-pair1/original.log`为cached.present0。候选在这两次均拒绝坏资源，随后合法恢复仍NULL；两次参考实现的合法恢复均核实真实私有family、四指标及8192像素与暖身对照一致。未见caller内存/collection/runtime寿命违约。

cache-key3纯系统和cache-key-pair1成对动态追踪定位了具体native机制：GDI+把内部stream指针用作DWrite的8字节collection/file key；坏输入产生空集合后stream已最终释放。候选恢复时内部stream地址复用，两个loader均未重入，得到原来的空集合。参考实现这一次用不同stream key重新解析成功。改变释放顺序或name+collection构造均不能稳定恢复，因此未以这些布局变化修生产。调用者直接向同一GDI+注册坏字体之后，当前候选仍可能拒绝后续合法Mem/Res；这是已实证的底层缓存负边界与兼容差异，不能计为候选恢复PASS。完整因果、反例及源快照缺口见`evidence/cache2-ruling.md`；cache3和实际包不替代这项。

cache-library1另以目录范围合法、缺必要表的28字节SFNT，仅通过本库Mem/Res各执行一次坏输入→合法恢复。两端native均产生status0/families0、本库拒绝，随后真实私有family、四指标、8192像素及真卸载均通过，8232 checks/进程。此输入未复现本库自污染；目录校验并非完整字体解析器，不把这次结果推广到所有畸形字体或heap序列。

## 实际输入与包证据

fixture只读本机Arial，生成未安装家族XCPriv_20261207_A，ABCD映射为WiMl，advance5690→4549。独立SFNT/name/cmap/checksum验证及参考实现/候选系统字体枚举排除安装回退。12场景覆盖GDI+/DWrite、三来源、96/144DPI，每套5,184,000 RGB通道零差异；包含普通Arial ABCD与私有字形对照。

184合同聚合PASS，17项参考实现native负边界单列；上述定向坏资源DWrite AV另记，不并入17。实际p4包与f4 fresh公头/LIB消费者完成386进程：dynamic196、linked190（208复用+178新增），两类各12场景及184/178合同。linked生命周期不含FreeLibrary，dynamic严格验证真卸载。普通default/core/font_sources/测量四项回归、最终template/ListView八项UI回归通过。

所有参考证据位于`.scratch/repair-20261204/font-private-direct-inputs/`：

- `evidence/cl4/collection-receipt.json`、`evidence/or1/receipt.json`、`evidence/contract4/contract-receipt.json`。
- `evidence/clone-gate1/receipt.json`、`evidence/core-order1/receipt.json`、`evidence/unload-findings.md`。
- `evidence/sc2/scene-receipt.json`、`evidence/package4/package-receipt.json`，实物`p4/`与`f4/`。
- `evidence/measure-padding-green1/receipt.json`、`evidence/core-smoke1/receipt.json`、`evidence/ctest-final1/receipt.json`。
- `evidence/file-owner1/receipt.json`、`evidence/formats1/receipt.json`、`evidence/cache2/receipt.json`、`evidence/cache3/receipt.json`。
- `evidence/cache-final-dwrite/receipt.json`：最终暖身分支的DWrite拒绝/恢复定向CTest PASS。
- `evidence/cache2-ruling.md`、`evidence/cache-diag7/receipt.json`、`evidence/cache-key3/receipt.json`、`evidence/cache-key-pair1/receipt.json`：外部native坏输入后的真实兼容差异及stream key复用机制。
- `report.json`、`changed-files.json`、`candidate.diff`、`FROZEN.json`绑定最终文件与环境；`evidence/actual-public-paths.json`记录父按实际正式会话`.scratch/repair-20261204/release-374-font-private-inputs-r1`核验的4688项路径PASS，最长190、exe最长164字符。`evidence/final-offline/`中的174/148使用少一层repair-20261204的旧路径，保留为历史。

新增可执行文件使用短名称，CTest/包场景使用font/编号/backend/编号路径，不以长suite名称叠加exe路径。实际环境为Windows x64、MSVC Release、SDK10.0.26100.0、本机GDI+/DirectWrite和参考实现<reference-version>。跨OS/字体/驱动版本、CFF及其他未列输入未覆盖。父在同次最终独立审查接受后采用，再运行根公共Release与实际dist验收，生成正式coverage及374记录。

## 正式根验收 · 2026-12-08

公共Release 144/144步骤、454/454 CTest及实际dist消费者通过。正式374行为/429导出/55待行为/352参考实现对照；[正式报告与调用条件](VERIFICATION-374.md)。
