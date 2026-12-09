# 私有字体File/Mem/Res Implementation Plan

> **For agentic workers:** 接在ImgFrame_Attach之后执行。Attach最终审查期间可读当前稳定字体消费者、准备独立fixture/probe材料；Attach采用后才从真实根建立base/candidate，并在根公共371运行期间继续离线准备。参考实现/native/GUI运行须等正式371通过并由父明确转交。一个owner负责私有字体模型、直接消费者和交付；父负责独立审查、采用和公共验收。

**Goal:** 完成`XFont_CreateFromFile@905`、`XFont_CreateFromMem@909`、`XFont_CreateFromRes@910`，使真实私有家族能够查询、测量、显示并完整清理。

**Architecture:** 扩展现有FontObject，以真实GDI+私有集合或DirectWrite字体对象承载各后端，按参考实现合同保存来源、家族、样式、大小和引用。内部测量/绘制读取相应字体状态；公开native getter继续遵守实测参考实现语义。普通字体原有入口及初始化条件保持，禁止系统字体回退冒充私有来源成功。

**Tech Stack:** 现有Windows x64/C++17、GDI+、DirectWrite、D2D/WIC、MSVC/CMake与Python3.14；不加网络依赖或安装字体。

**Spec:** [全库契约](../specs/2026-12-02-full-function-repair-design.md)、[私有字体静态合同](../../../.scratch/repair-20261204/font-private-contract/contract.md)、[当前消费者](../../../.scratch/repair-20261204/font-private-contract/consumer-followup.md)。

## Global Constraints

- 参考实现版本`<reference-version>`，只能在现有固定完整性gate的隔离进程中调用；产品及正常包不得链接/加载/转发参考实现。
- 原动态库/导入库、SDK、整个recovered及两旧temp测试只读。新参考字体数据从本机已安装字体只读取得，改名与fixture仅在scratch，不改变系统字体或配置。
- owner唯一写`.scratch/repair-20261204/font-private-direct-inputs/**`；从届时真实正式根建base/candidate。root业务修改由主采用完成；无Git、网络、安装、秘密读取、全局配置和嵌套代理。
- 当前GUI/DBWIN按前批归属；没有主明确转交前只离线。任何供应商cyber错误均硬停、报告并等待明确指示，不自动重试。PowerShell单命令或ps1、UTF-8、literal路径、显式退出码，长日志入证据。
- 两个ZIP字体入口另依赖成熟ZIP提取层的完整源码/许可与实际构建，本批不计入。历史`0xC0000002`清理失败必须诊断或保留真实依赖，不能将其从报告删除、漏释放私有集合或使用系统回退来凑通过。

## Review Focus

1. 唯一改名私有fixture的真实家族、字形和指标，区别参考实现成功、系统fallback与坏输入。
2. GDI+通知模式与collection/family/Font的释放；Destroy、FreeLibrary与进程退出必须分别有观察。
3. GDI+借用输入与DirectWrite复制输入的差异；文件锁、资源模块卸载及最后字体访问的实际寿命。
4. DirectWrite私有字体的公开GetFont可能为NULL；已交付文本测量和界面显示仍应消费真实私有字体，而非返回零尺寸或回退系统HFONT。
5. refs0、auto-destroy、默认字体/元素持有、发布失败与native失败回滚，普通字体旧调用合同和现有回归不变。

## Task 1：诊断清理并冻结可区分输入

**Files:** 本批scratch中的最小系统复现、probe/fixtures/参考实现记录；candidate新增`tests/font_private_inputs_*`与对应比较器输入。

- [x] 复用`font-private-contract/evidence.json`中的三条准确SDK签名和ordinal；File路径不提前套用图片搜索模块。Mem的length为UINT，Res id与资源类型/模块按SDK及机器证据核实，不从伪代码猜类型。
- [x] 历史参考清理实验未找到，保存新的最小系统collection-only实验；分别改变GDI+正常后台线程与SuppressBackgroundThread+NotificationHook，使用同一唯一改名私有font，逐步加入family/Font/实际绘制、Destroy/Shutdown/Unload。保留参考退出码及失败位置，从可复现证据选清理实现；若参考实现只在清理崩溃，成功观测与失败应明确分列，不伪造参考实现完整PASS。
- [x] 两后端独立探针分别冻结File/Mem/Res的正常/缺失/坏输入、大小/样式、family/native/LOGFONT、引用与默认字体持有；资源类型字符串与整数、NULL/指定HMODULE、id低16位按机器证据选可判别输入。Mem只在已证实允许时释放或改写caller数据；借用合同保留前提。
- [x] 使用未安装的唯一改名家族验证绘制及四个现有文本测量消费者；type62实际显示也要有字形内容见证。两后端/96与144DPI输入分别绑定，完整画布或客户区RGB零容差，系统fallback须被拒绝。先捕获基线缺符号或实际行为RED。

## Task 2：实现完整私有字体与直接消费者

**Files:** candidate的`src/font_model.cpp`、必要内部字体接口、`src/text_measure.cpp`、`src/element_model.cpp`及直接后端依赖；`src/exports.def`、catalog/coverage、CMake/build及本批测试工具。

- [x] 单一owner在现有FontObject内管理私有集合/字体对象/所需字节与注册loader，按实测后端语义实现三个入口。新capability不增加旧普通字体的前置条件，不把所有后端统一成GDI+的公开GetFont返回。
- [x] 接完整getter/LOGFONT、内部文字测量、默认字体及现有type62绘制消费者；内部接口由owner依据对象生命周期定义和接完。复用已有GDI+/DirectWrite/D2D组件，避免新增无用户意义的全局框架。普通字体与现有template/ListView文本用法回归。
- [x] 判别同一DWrite私有字体的aligned/rectangle→plain/show调用是否按参考实现共享格式状态；比较新字体的plain/show，避免测量顺序产生未经证实的状态污染。GDI+私有字体输出再接`GetFont→CreateFromFont`的原生克隆桥接：按参考实现GdipCloneFont实际字形/指标与原font释放后的寿命完成直接消费者，保留参考实现真实限制。旧906不计入本批新增数。
- [x] 在拥有分配/注册/加载失败的实际边界注入失败，验证资源计数回基线、文件/loader释放以及后续成功加载、测量和完整像素恢复；使用既有故障机制，不加产品开关。比较器拒绝错误family、系统fallback、缺入口/场景、单通道差异、漏释放与漏动态卸载。

## Task 3：真实包与正式接受

- [x] 最终candidate包公头/LIB fresh dynamic与linked消费者，三入口逐一调用；真实文件/内存/资源及模块寿命、窗口/文本绘制、正常Destroy和动态真卸载有证据。运行受影响旧字体/测量/默认字体及直接UI回归。
- [x] 冻结同版report、逐API证据、环境与未验证范围、manifest、diff、FROZEN，归还GUI。同次独立审查接受后交主最小采用；未解决参考实现故障或候选清理不能以文档措辞替代实际完成。
- [x] 主运行fresh根公共Release与实际dist，完成全量台账和原ordinal检查、当前文档与恢复点；仅在正式验收成功后将三个入口加入完成数。届时基线若为371/426/55/349，目标为374/429/55/352，W05余18，严格全库remaining1632、missing1577。

## 正式验收 · 2026-12-08

File@905、Mem@909、Res@910已通过准确ABI/原ordinal、参考实现行为对照、公共Release 144/144步骤、454/454 CTest及实际包验收。普通入口906按真实native克隆修正，不增加本批新增数。[验收证据与来源寿命条件](../../VERIFICATION-374.md)。
