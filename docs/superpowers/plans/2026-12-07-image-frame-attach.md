# ImgFrame_Attach Implementation Plan

> **For agentic workers:** 沿已授权全库续作，以单一实现者执行本批，主负责最终独立审查、采用和公共验收。继续现有base/candidate与证据工作流。

**Goal:** 完成`ImgFrame_Attach@22`的未公开ABI、调用者图片槽替换及真实引用寿命，并交付准确的公开声明与原ordinal。

**Architecture:** 在现有图片对象模型内实现slot替换，复用frame查找、AddRef和Release。按参考实现顺序先释放旧frame、清slot，再验证并引用新frame；同一参考句柄值直接返回。已有adapter的ImageCell::Set拥有不同引用顺序，不直接复用它来冒充本入口，也不因此改写既有adapter合同。

**Tech Stack:** Windows x64、C++17、MSVC、VS内置CMake、Python3.14，沿用现有GDI+/WIC与对象注册表。

**Spec:** [全库修复契约](../specs/2026-12-02-full-function-repair-design.md)、[已读机器合同](../../../.scratch/repair-20261204/image-attach-contract/contract.md)、[未公开ABI门禁](../../pending-abi-usage.md)。文件输入七入口的正式370为运行前置；静态准备可在它的根公共Release期间进行。

## Global Constraints

- 目标版本`<reference-version>`，固定原动态库完整性gate；参考实现只经独立绝对路径探针加载。产品与正常包不得依赖参考实现。
- 原动态库/导入库、SDK、整个recovered、`tests/temp_api_test.cpp`及`tests/temp_xml_test.cpp`只读。
- owner唯一写`.scratch/repair-20261204/image-frame-attach/**`；从父已采用文件输入的真实根建立base/candidate，基线运行计数待正式370收据绑定。主不直接修改业务源码。
- 不初始化Git，不联网/安装/读取秘密/改全局配置；无嵌套代理，最多两名活动子代理。qiandao cyber错误硬停不自动重试。
- PowerShell单命令或保存ps1、UTF-8、literal路径、显式退出码，长日志进证据。参考实现/GUI/native/设备运行须等主明确交还GUI/DBWIN。
- 仅在未公开ABI门禁完整PASS后实现入口；ABI核定不等于行为完成。当前历史GetOffsetWnd未决项保持其原状态。

## Review Focus

1. 同值不应触发验证或引用变化，连slot保存的失效值或错误类型相同也应保持。
2. 释放旧frame先于验证新frame；低32位同一注册对象、参考64位值不同的别名需由机器与实际有效调用共同判别。
3. refs0、auto-destroy关闭、已Destroy旧句柄、非frame值不能造成错误对象释放或漏清slot。
4. 两frame共享source及外持有native时，替换/清空slot的生存期必须与引用计数和完整像素相符。
5. 公共声明、按名称和ordinal调用、fresh dynamic/linked消费者与真实卸载共同覆盖实际包；不得将内部helper测试当作导出完成。

## Task 1：核定ABI并冻结可判别输入

**Files:** 本批candidate中的`docs/abi-batches/image-frame-attach.names.txt`、`docs/pending-abi-contracts.json`及必要ABI证据；本批scratch中的probe、参考实现记录与失败日志。

**Interface:** 候选声明`void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image)`，RVA`0xf6340`、ordinal22。slot是调用者有效且可写的8字节存储；image为借用frame句柄，成功存入后新增一份引用。源码指针拼写为本项目接口决策，机器x64参数为RCX/RDX。

- [x] 复用`image-attach-contract/attach-assembly.txt`与同目录caller证据；核void SDK调用方`XBkObj_SetImage`的直接尾跳、完整两参数及8字节写入，补齐target-bound ABI记录。保留原队列其它项。运行`tools/check_pending_abi.py --contracts docs/pending-abi-contracts.json --names docs/abi-batches/image-frame-attach.names.txt`，要求exit0、failed为空、passed精确只有本入口，再开始产品实现。
- [x] 从正式包记录缺导出/链接RED；固定gate参考实现使用真实可写slot和护栏，覆盖空slot、NULL新值、同值、两frame替换、共source、refs0/auto-destroy关闭、失效旧值/新值和非frame对象。高位别名仅在静态证据与现有句柄使用方式支持的有效存储上测，记录slot参考64位值及对象是否存活，避免访问已销毁对象。
- [x] 两后端分别记录逐API调用、frame/source引用数、类型/生存状态、native身份和像素、slot护栏、资源基线与释放。同值/失效同值必须能判别先验证的错误实现；别名与refs0场景必须能判别先AddRef后Release的错误实现。不将NULL slot的AV当作正常可调用合同。

## Task 2：实现入口并接入完整消费者

**Files:** candidate的`src/images/image_model.cpp`、`include/xcgui_undocumented.h`、`src/exports.def`、`tools/api_catalog.py`、ABI清单/声明检查、CMake/build及新增`tests/image_frame_attach_*`、比较器与包脚本。

- [x] 将已冻结观测写成真实失败断言，保留RED；在现有frame模型实现准确的同值短路、旧frame查找/Release、清slot、新frame验证/赋值/AddRef顺序。按参考实现存储完整句柄值，不推测规范化行为；无新框架或生产测试开关。
- [x] 补准确未公开声明、ordinal22、ABI证据绑定和台账；保留原分类。所有必要直接消费者、导出检查、正常包头文件和构建接线由同一owner完成；无需改变的旧adapter路径保持原合同。回归现有图片对象/共享source/adapter持有与销毁路径。
- [x] 比较器逐字段绑定实际slot、引用、身份/像素与释放，加入错误顺序、漏调用、护栏覆盖、漏释放/卸载等有实质意义的拒错输入；不为纯转录重复制造测试。两后端与恢复路径按冻结观测通过。

## Task 3：实际包、审查与正式371验收

**Files:** 本批report.md/json、manifest、可读diff、FROZEN及candidate的`docs/EVIDENCE-IMAGE-FRAME-ATTACH.md`；根正式采用由主负责。

- [x] 以实际candidate包公头/LIB新编dynamic与linked消费者，通过名称和ordinal22调用；slot替换后从真实公开图片消费者观察完整native像素/共享source寿命。沿已有可维护探针结构覆盖正常销毁和动态真卸载，保存命令/退出码/逐API记录及环境。
- [x] 运行受影响回归；将ABI/参考实现/实际包绑定同一最终candidate，写manifest、diff、report和FROZEN并归还GUI/DBWIN。同一次独立审查结论稳定后供主采用，不预填根已成功。
- [x] 主核base/root差异并备份后最小采用，运行根公共Release与实际dist，核371行为/426导出/55已导出待行为/349参考实现对照、原ordinal零差异；严格全库仍应exit1，remaining1635、missing1580。通过后更新正式文档、pending（W05余21）和完整恢复点。

## 完成边界

正式计数只在同一候选的根公共验收之后晋升。NULL/不可写slot不属于可调用前提；其他OS及未执行的输入范围按证据列明。文件输入保留的preinit-relative模板合同、55项既有pending及ListView滚动条反例保持各自归属。

## 正式验收 · 2026-12-07

ImgFrame_Attach@22已通过ABI门禁、参考实现对照、根公共Release 134/134步骤、433/433 CTest聚合及实际包验收。正式371行为/426导出/55待行为/349参考实现对照；[完整证据与环境边界](../../VERIFICATION-371.md)。
