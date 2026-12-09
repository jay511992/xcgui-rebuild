# 私有字体 File / Mem / Res 正式验收

当前公共包验收 **374/2006 个行为入口，剩余1632项行为未完成**。PE导出429项，其中55项仍待补完整行为，另有1577项尚未导出。公共Release 144/144步骤、454/454 CTest通过；实际dist新编动态及LIB链接消费者通过，原ordinal零差异。

本批新增三个入口，既有`XFont_CreateFromFont@906`修正为真实原生克隆，不增加新增函数数。

| 入口 | 原 ordinal | 已交付用途 |
|---|---:|---|
| `XFont_CreateFromFile` | 905 | 从传入路径创建私有字体 |
| `XFont_CreateFromMem` | 909 | 从指定长度的内存创建私有字体 |
| `XFont_CreateFromRes` | 910 | 从资源类型、低16位资源ID及指定模块创建私有字体 |

三入口使用真实GDI+/DirectWrite私有字体对象；查询、四种文本测量、默认字体和type62绘制消费同一对象。未安装家族`XCPriv_20261207_A`将ABCD映射为WiMl，参考字形和完整画布共同区分私有来源与系统字体回退。

## 已验证行为

公共Release完成144个步骤、454项CTest；最终356个构建输入与有效验收快照字节一致。正式动态库的429个导出保持原ordinal，新增三项纳入374个行为入口与352个参考实现对照入口。

184项合同覆盖文件、内存、资源类型/ID/模块、大小与样式、引用、调用者数据寿命、退出后访问及卸载。参考实现17项native失败按成功观测前缀和失败位置单独记录，候选须正常结束；这些参考实现进程没有被计成完整生命周期成功。

字体格式实测覆盖TrueType与TTC v1/v2双face集合，参考实现与候选的双后端观测一致。CFF/OTTO缺少本地样本；legacy true/typ1签名及其他TTC布局也尚未作运行验证。

12个File/Mem/Res × GDI+/DirectWrite × 96/144 DPI场景，普通对照及私有字体完整画布共5,184,000个RGB通道零差异。实际dist新编动态和LIB链接消费者共386个进程通过，动态消费者完成190次真实卸载。链接消费者的模块保留至进程结束，按该寿命检查文件释放。

正式dist故障恢复通过：GDI+ 624项检查（48次发布失败、9处分配失败）；DirectWrite 699项检查（48次发布失败、24处分配失败）。三种来源在失败后恢复完整画布，测试进程结束后字体文件和坏输入文件均已释放。受影响的普通字体、文本测量、默认字体、模板和ListView回归均纳入本次公共验收。

首次公共运行在CTest结束时为453/454，唯一失败为原生renderer释放后的进程句柄计数。同进程句柄创建栈将新增ETW注册定位到Windows多语言资源加载器，纯系统FormatMessageW对照复现相同路径。测试先完成这项已定位的系统初始化，再测renderer的两个创建、绘制和释放周期；GDI、USER和进程句柄仍要求逐次精确恢复。产品实现未改变。定向修复后复用451项输入和产物仍有效的通过结果，补验3项并执行剩余公共步骤。初次失败、修复及逐测试证据分别保存在root-failure-r1、root-repair相关记录和ctest-acceptance.json。

公共尾部的文本测量对照另发现两条候选专用正常诊断输出，通用比较器按原合同将其判为额外观测。测试删去这一条printf，保留10445项检查、失败尺寸断言及失败时的差异输出。修正后的参考实现和实际dist测试完成原逐行对照与二进制尺寸记录比对；生产动态库与字体包消费者未改变。该次失败完整保存在tail-failure-r1。

## 调用条件与参考实现边界

GDI+内存/资源字体借用调用者数据：内存和资源模块须保持至字体及共享私有集合的最后一个克隆结束。DirectWrite内存/资源路径复制数据。外部GDI+私有collection的寿命由调用者负责。DWrite私有字体公开GetFont返回NULL、LOGFONT查询失败且不写输出，内部测量与绘制仍可用。

GDI+参考实现source-first克隆访问发生0xC0000005；clone-first完成字形与指标访问后，最终源销毁发生0xC0000002。候选共持库内collection以延长克隆使用期，仍保留上述调用者数据前提。非正GDI+字号的参考实现会发布native不可用的外层对象；参考实现失败测量会读取未初始化值，候选仅在native字号查询失败时给确定性padding，有效普通字体的失败舍入保持原规则。

DirectWrite的aligned/rectangle测量会改变同一字体后续plain/show所用format；这是参考实现72项顺序输入确认的行为。绘制只修改局部layout，不重置该共享测量状态。

字体文件可能由Windows Font Cache Service在测试进程结束后短暂保留。独立系统探针通过Restart Manager定位到FontCache，已加载文件在1.573秒后释放，未加载对照始终可独占打开。验收记录有界等待后的实际释放结果，旧1秒超时失败保留。

仍存在一项外部GDI+混用差异：在本机GDI+ 1.1.19041.6456中，调用者直接注册22字节坏字体后，底层可能把已释放的stream地址复用为DirectWrite缓存键，使后续有效字体命中旧空集合。在该实现控制中，参考实现恢复了真实私有字形，候选返回NULL；此项没有修复或计为恢复通过。纯系统复现与成对loader追踪确认了该机制。本库Mem/Res分别接收28字节合法目录、缺必要表的坏输入时，已测两项均拒绝并恢复真实家族、四指标及8192像素。该结果不覆盖外部直接注册坏字体的操作。旧cache2日志保留，但当时probe/EXE没有独立快照，后续控制明确标作实现输入。

## 真实环境验收清单

- [x] 三个公开签名、x64 动态库/导入库、公头、原ordinal及隔离参考实现gate通过。
- [x] 私有家族、四测量、双后端96/144 DPI完整RGB和默认字体新建控件显示通过。
- [x] 两种core/font使用顺序、引用与来源寿命、失败恢复、动态卸载及进程结束通过。
- [x] 实际dist新编动态和LIB链接消费者、受影响普通字体及UI回归通过。
- [x] 公共Release、完整覆盖清单和源码/包恢复点已绑定。

实测环境：Windows-10-10.0.19045-SP0、Windows x64、MSVC Release、Windows SDK 10.0.26100.0；对照参考实现版本<reference-version>。

未验证范围：两个ZIP字体入口、后继SVG入口以及剩余1632项全库行为仍待完成；本轮默认字体画面验收覆盖选择字体后新建控件，同一既有控件切换默认字体的动态语义不在该组输入中。core/font卸载证据限定于已测同线程路径，不外推到任意外部GDI+ token或跨线程卸载。

严格2006项全库门禁仍退出1：missing=1577、extra=0、export-ordinal mismatches=0。当前交付是经过上述验收的子集。

## 产物与证据

- 正式包：`dist/x64/`。
- [公共收据](../.scratch/repair-20261204/release-374-font-private-inputs-r1/receipt.json)、[执行步骤](../.scratch/repair-20261204/release-374-font-private-inputs-r1/xcgui-acceptance-steps.json)、[实际包收据](../.scratch/repair-20261204/release-374-font-private-inputs-r1/font/4/package-receipt.json)。
- [独立审查](../.scratch/repair-20261204/review-font-private-direct-inputs/report.md)、[逐入口与实现证据](EVIDENCE-FONT-PRIVATE-INPUTS.md)。
- [接受恢复点](../.scratch/repair-20261204/release-374-font-private-inputs-r1/accepted-checkpoint/)、[剩余函数清单](../.scratch/repair-20261204/pending-functions.csv)。
