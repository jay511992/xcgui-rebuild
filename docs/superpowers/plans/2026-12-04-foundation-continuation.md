# 基础对象与窗口续作计划

> 执行已有全库修复契约；主会话负责集成与验收，两个独立实现者拥有各自完整行为及测试。

**目标：** 在正式345个行为入口子集上继续补全剩余函数；不把导出候选或控件支撑数量当作完成数。本文件的小批不是全库完成条件。

**依据：** [总契约](../specs/2026-12-02-full-function-repair-design.md)、[总计划](2026-12-02-full-function-repair.md)。参考实现/SDK/恢复目录与旧测试只读；禁止转发、占位或固定成功充数。未公开ABI逐项举证；正式计数须经过公共构建、参考实现对照和实际包调用。

## Task A：适配器生命周期及Map/Table文本、数值

- 由一个实现者负责 `src/adapters/`、`src/object_model.h`中新增类型、相关独立测试与比较工具。沿用现有RegisterObject/LookupObject/UnregisterObject；新对象不能破坏旧Kind值及类型查询。
- 函数来自remaining-functions.csv的XAd_、XAdMap_、XAdTable_。先完成五个生命周期入口，以及Map文本、Table列/行/文本/整数/浮点/类型/排序等SDK入口。图片入口必须等真实图片生命周期证据；未公开Item别名必须通过ABI门禁后纳入。
- [x] 读SDK与参考实现实现链，保存逐项签名/ordinal和实际行为观察。
- [x] 新测试对226正式包因缺入口失败；隔离参考实现验证12×3数据、空表、重名/大小写、插删、类型覆盖、输出护栏、引用和销毁。Sort需绑定控件，移至W11。
- [x] 实现38项闭合集合，scoped构建和双端对照通过，交付实际新增清单与集成片段。
- [x] 独立审查、公共验收、实际dist新消费者和卸载通过后更新正式覆盖。

## Task B：原生窗口操作

- 单写 `src/window_core.cpp`、`src/window_core.h`、必要的 `src/init_core.cpp` 及新增窗口测试/比较工具。
- 候选为XWnd_Center、CenterEx、AdjustInScreen、SetWindowPos、GetCursorPos、CloseWindow、SetMinimumSize、EnableLimitWindowSize、EnableMaxWindow、GetCursor、SetCursor、SetCursorSys、EnableDragFiles。按参考实现依赖决定完整可验收集合，候选不等于交付。
- [x] 核实SDK/恢复代码及真实窗口行为，先对226包运行失败测试。
- [x] 覆盖可见窗口、父窗/屏幕坐标、工作区、手动DPI、同步消息、最小尺寸、光标所有权和关闭销毁。EnableMaxWindow及SetWindowPos依赖命中/重绘，另批闭合。
- [x] scoped构建、参考实现对照及既有窗口回归通过，保存逐项证据和集成片段。
- [x] 独立审查与公共正式包验收后计数；11项纳入正式299，外部HWND先销毁后的显式释放回归已修复。

## 共享整合和后续

主会话唯一写入CMake、exports.def、api_catalog、公共build、正式coverage与发布文档。实现者使用scratch中的候选副本构建，避免相互污染和提前改变正式dist。先检查两组接口，再一次整合；出现具体问题由原实现者闭环修正。

- [x] 保存226基线的真实包smoke和当前覆盖核验。
- [x] 对收到的候选审查完整diff，接入公共构建和逐函数原ordinal/ABI检查。
- [x] 运行公共Release、必要回归/参考实现对照、实际dist消费者；严格全库检查仍如实报告未完成项。
- [x] 更新PROGRESS/总计划及本轮报告；后续已转入图片来源、图片单元及分组绑定工作。

2026-12-05当前验收见[VERIFICATION-345](../../VERIFICATION-345.md)：400个导出中345个行为核定、55个待补；正式Release 89步骤/113 CTest及实际dist 34场景消费者通过，原ordinal零差异。

审查重点：句柄寿命与引用、指针返回稳定性、输出失败原子性、原生回调重入、DPI单位、窗口过程的实际消费者。未验证部分逐项保留，不通过降低原契约授予完成。


## 已验收小批：ListView分组文本/图片13项

本批已完成 `XAdListView_Group_GetTextEx`（ordinal 100），以及 Group/Item 的 AddItemImage、AddItemImageEx、GetImage、GetImageEx、SetImage、SetImageEx 共12项（ordinals 90、91、97、98、101、102、106、107、112、113、116、117）。图片单元复用现有 `Cell` 图片持有及XImage生命周期，真实模板消费、引用和卸载已通过。

参考实现对照、分配失败、绑定更新回归、动态/链接包和原ordinal已验收；行为数332→345，44个支撑入口仍待完整行为。144DPI边缘插值差异保留在正式报告。下一批按[图片居中计划](2026-12-05-image-center.md)完成两项状态及真实消费，其他绘图模式沿[参考实现研究](../../../.scratch/repair-20261204/image-draw-contract/report.md)继续。
