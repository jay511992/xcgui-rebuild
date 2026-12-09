# SVG对象、直接来源和绘制实施计划

> **For agentic workers:** 沿既有全库续作授权执行，使用subagent-driven-development。字体File/Mem/Res完成后，由一个owner统一实现SVG模型及其所有直接消费者；父负责证据判断、独立审查、采用和公共验收。字体期间只准备独立输入，不从旧根建立实施副本。

**Goal:** 完成非ZIP SVG来源、对象状态和引用、图片包装、四个直接绘图入口及实际图片元素显示，使SVG能够从加载到显示再到释放完整工作。

**Architecture:** 一个注册的类型89对象拥有解析后的SVG树、尺寸/视口、绘制状态和引用；图片frame持有同一SVG对象，直接draw和type63/ListView调用同一渲染实现。复用已有资源文件查找、字体和native图形组件。XML语法优先使用已定位的pugixml 1.15；SVG节点、路径、样式及像素行为以参考实现实测确定。

**Tech Stack:** Windows x64/C++17、MSVC、VS内置CMake、Python3.14、GDI+/DirectWrite/D2D/WIC及本地pugixml源码。

**Spec:** [全库合同](../specs/2026-12-02-full-function-repair-design.md)、[已核SVG接口和消费者](../../../.scratch/repair-20261204/svg-contract/contract.md)、[逐项SDK与ordinal](../../../.scratch/repair-20261204/svg-contract/evidence.json)。本计划的路线属于实施判断，未知参考实现语义由第一任务判别。

## 范围和接受口径

已有接口证据共46项。本批选取其中42个参考SDK入口：`XC_ShowSvgFrame@400`，`XDraw_DrawSvg/Ex/Size/Src@519–522`，`XImage_GetSvg@948`、`XImage_LoadFile@955`、`XImage_LoadSvg/File/String/StringUtf8/StringW@969–973`，以及`XSvg_*@1585–1617`中除`XSvg_LoadZip/ZipMem/ZipRes@1606–1608`之外的30项。完整原型从上述evidence逐项读取，不从名称推断。2026-12-07的根catalog中这42项均未导出、未计行为完成。

`Svg_GetSizeSrc@29`的返回类型尚无调用合同证据，保留在ABI待办；三个ZIP来源沿共享ZIP依赖另做。`XImage_LoadFile@955`须同时完成SVG分支和既有位图调用条件，才能整体晋升。若字体基线最终为374/429/55/352，42项全部满足验收后才可能达到416/471/55/394；这只是完整候选目标，不是当前完成数。

## Global Constraints

- 参考实现固定为Windows x64 `<reference-version>`，仅由隔离进程以现有绝对路径及完整性gate加载；产品不得转发或链接参考实现。
- 原动态库/导入库、SDK、整个recovered、两旧temp测试只读。无Git初始化、联网、安装、全局设置或秘密读取。本地第三方源码连同许可采用，不能只引入未知来源二进制。
- owner只写`.scratch/repair-20261204/svg-direct-inputs/**`，全部直接消费者由该owner完成；不派嵌套代理。正式字体采用后，从最新根建立一次base/candidate，保留变更文件的真实base。父不直接写业务实现。
- GUI/native/DBWIN/设备/窗口/参考实现独占需父明确转交；字体仍运行时仅离线。任何供应商cyber错误均硬停、报告并等待明确指示，不自动重试。PowerShell单命令或ps1、UTF-8、literal路径、显式退出码，长日志入证据。
- implemented要求准确ABI、原ordinal、真实调用和结果、恢复/卸载及实际包。只支持矩形、返回有效句柄或未知节点一律忽略，不能证明本批SVG能力完成；计数按实际已闭合的完整入口授予。
- 普通图片/字体/模板原有合同继续有效。SVG新增前提只用于新能力，不能更改模板XML解析或让已支持位图路径要求SVG运行时。

## Review Focus

1. viewBox非零原点、缺省/百分比尺寸和单位，最终尺寸、坐标变换与高DPI实际显示是否一致。
2. 路径曲线/弧、多子路径填充、样式继承、嵌套transform、渐变、clip/mask/use及defs/filter的feGaussianBlur是否有可区分的参考实现输入和完整像素。
3. text/CDATA/编码、SVG内image及相对文件资源是否保留真实内容、来源目录和字体寿命。
4. 同一SVG被多个frame持有、借用getter、refs0/auto-destroy、显式Destroy、无效句柄和发布失败是否遵守参考实现引用顺序。
5. XDraw四入口、XC_ShowSvgFrame及SVG状态setter是否真的改变同一对象的后续显示，调用者clip/transform和随后普通位图绘制的状态是否与参考实现一致。

## Task 1：取得能决定实现路线的参考实现合同

**Files:** 本批scratch内独立probe、SVG文本/文件/资源fixture、机器码摘录和运行记录；候选`tests/svg_direct_inputs_probe.cpp`、`tools/compare_svg_direct_inputs.py`及分组输入清单。参考实现资料路径沿用svg-contract，不重复全目录检索。

- [ ] 将42个名称和SDK原型/ordinal绑定输入清单，验证当前缺入口的RED。对每个未公开辅助函数只保存证据，不据伪代码新增公共ABI。
- [ ] 先用少量独立SVG判别：非零viewBox、默认/百分比/单位尺寸、嵌套transform、曲线与弧、复合填充、alpha、线性/径向渐变、clip/mask/use、defs/filter的feGaussianBlur、文本和嵌入image。每个输入同时观察加载结果、对象属性和实际绘制；记录不支持或失败节点如何影响整体加载。节点/虚表机器定位见svg-contract/node-map.md；use目标和滤镜单/双值stdDeviation按该线索选可判别输入，不从SVG标准外推参考实现支持范围。
- [ ] 按已核机器证据判别四个Draw入口的初始化前后、偏移和DPI条件：外层n2与XC_IsInit同址`0x18033a350`，初始化/XRun/退出分别写1/2/0；sub_1801B5A50后端仍由draw上下文决定。继续追踪节点分派的native路径，根据实际输入选择与参考实现匹配的绘制方式。XC_ShowSvgFrame原样写入`0x18033a3fc`，以0/1/非标准非零值核边角线及后续状态。
- [ ] 分别判别File/Res/String/StringUtf8/StringW的编码、文件扩展名大小写、搜索目录和callback、相对image来源、资源类型及模块寿命。依据svg-contract/input-routes.md的机器证据，配对`.svg/.SVG`和混合大小写入口；String会检测XML编码，须区分声明Latin-1、UTF-8、宽字符与系统代码页字节，不能预设为ACP。image输入使用SVG旁和全局目录的同名异内容图片，核相对路径优先级、href/xlink、空白/fragment、data URI负分支及回调；资源解析未传字节长度，正常fixture明确NUL，非终止边界独立隔离验证。
- [ ] 冻结引用、所有getter/setter和可见性输入：初始化值、精确BOOL/整型/浮点、无效/错误类型句柄、getter是否借用、共享SVG的两个frame、最后释放和auto-destroy关闭。复用svg-contract/state-contract.md的25项机器证据，特别区分SetSize的0维恢复、参考角度与截断余角、完整BOOL保存与byte归一、fill/stroke的NULL输出合同。用实际后续draw核定状态副作用，不只看getter往返。

## Task 2：实现共享模型、解析与所有直接消费者

**Files:** 新增`src/svg/svg_model.*`、`src/svg/svg_parse.*`、`src/svg/svg_render.*`及本地XML依赖/许可；修改`src/images/image_model.*`、`src/element_model.cpp`、`src/draw_core.cpp`与必要生命周期入口、`src/exports.def`、catalog/coverage和CMake/build。最终私有接口由同一owner定义并接完，不让多个owner猜测接口。

- [ ] 采用本地pugixml完整源码和MIT正文，保持模板专用parser不变。为实际需要的文本/CDATA/namespace、属性与编码建立解析输入；XML语法树不替代SVG节点语义。
- [ ] 在现有注册表实现类型89的状态、引用与来源；按参考实现规则构造节点、尺寸、视口、样式及变换。所有观察到的节点分支和属性按Task 1证据完成，坏输入、部分节点失败及外部资源失败保持准确结果。
- [ ] 建立唯一SVG渲染入口，四个XDraw API及frame/type63/ListView共同消费。复用正式字体内部接口完成text，完成路径、描边/填充、透明度、渐变、clip/mask/use、defs/filter与image；每个参考实现支持的输入必须产生同等完整画布，不能用系统fallback或近似成功掩盖差异。
- [ ] 完成42入口和frame/svg持有、发布回滚、默认图片路径与资源回收。特别验证`XImage_LoadFile`的两分支、普通frame与SVG frame混合替换、Attach、复制/裁剪/尺寸/绘制模式消费者在参考实现中的适用条件；不能将位图native字段复用为SVG句柄。
- [ ] 在拥有分配、解析、native目标及资源获取的真实边界验证失败与恢复；保留参考实现/候选反例。每个状态setter接入后续显示，绘制后clip/transform/native状态以参考实现后置状态为准。GDI+伪代码尾部出现`GdipResetWorldTransform`，先验证调用者已有变换及后继绘图，不能预设保存并恢复原变换的合同。

## Task 3：完整像素、实际包和正式采用

- [ ] 两后端及96/144 DPI，逐项比较对象状态、几何、完整RGB、字体和图片内容、引用与资源释放。比较器拒绝缺入口、缺场景、系统fallback、单像素/单通道差异及漏卸载；有明确参考实现限制时将其条件与结论一起记录。
- [ ] fresh动态及LIB链接消费者使用实际candidate公头/包完成所有42入口、文件/内存文本/资源来源、direct draw与真实窗口type63/ListView显示。动态执行须实际卸载；保留参考实现、候选和包的完整命令与退出码。
- [ ] 回归直接受影响的普通图片、Attach、文件搜索/回调、字体/文本、native渲染、模板及控件路径；复用同候选未变化证据，按变更补验。单次回归失败先定位原因，不盲重跑矩阵。
- [ ] 交同版manifest、diff、逐API证据、report和最终FROZEN并归还GUI；同一次独立审查接受后，父最小采用并运行正式公共Release、实际dist及完整导出/覆盖验收。更新当前文档、剩余清单和恢复点后才晋升完成数。

## 当前进度

正式字体374已发布：374行为、429导出、55待行为、352参考实现对照。SVG owner已从该基线建立356项base/candidate，并持有native运行独占。42个入口已接入候选，但绘制和消费者行为仍在实施，未晋升正式计数。最新实现、参考实现对照与未完成项目统一见`.scratch/repair-20261204/svg-direct-inputs/progress.md`；父整合状态见同级`svg-direct-inputs-integration/progress.md`。
