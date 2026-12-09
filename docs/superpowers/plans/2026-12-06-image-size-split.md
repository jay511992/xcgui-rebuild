# 图片缩放尺寸与等分 Implementation Plan

> **For agentic workers:** 使用executing-plans或现有单一实现者工作流，沿已批准的全库续作计划执行；下列任务由同一实现者完整负责。

**目标：** 完成`void WINAPI XImage_SetScaleSize(HIMAGE, int width, int height)@984`与`void WINAPI XImage_SetSplitEqual(HIMAGE, int nCount, int iIndex)@985`，包括现有getter、真实type63绘制、共享source和实际包的行为。

**实现方向：** 扩展frame独立绘制状态，保留参考source像素及尺寸。renderer分别使用原图尺寸、分片源矩形与frame有效尺寸。只增加两个setter而没有消费者行为不能晋升完成。

**技术：** 当前Windows x64/C++17、GDI+/硬件D2D、MSVC/Windows SDK、VS内置CMake及Python标准库。

**依据：** [全库设计](../specs/2026-12-02-full-function-repair-design.md)、[静态合同](../../../.scratch/repair-20261204/image-size-split-contract/static.md)。adaptive两入口已正式接受，当前355；前置ExtractIcon两入口接受后357，本批全部接受后才359行为/414导出/55待行为，剩余1647行为。本批不与ExtractIcon并发修改image_model或renderer。

## 约束与验收重点

沿全库固定参考实现gate、原ordinal、公开SDK ABI、无转发要求；参考实现/SDK/recovered及两份temp旧测试只读。不联网、安装、改全局配置或初始化Git。唯一写权为`.scratch/repair-20261204/image-size-split/`，base取届时正式根源码；主负责根采用、公共Release及恢复点。GUI/DBWIN获得前一个owner明确释放后才能使用；不得嵌套代理，qiandao cyber错误立即停下报告。

重点覆盖：无效SplitEqual保留旧状态；scale两尺寸必须同时为正且draw type非0；source宽度除不尽和count大于宽度；两个frame共享source且后续ModifyData；两个setter不同顺序、模式切换及实际父clip。所有图片比较使用固定几何完整RGB零容差，不能按颜色选区。

## Task 1：冻结尺寸与分片的参考实现合同

**文件：** 本批`tests/image_size_split_cases.h`、`tests/image_size_split_public_probe.cpp`、`tests/fixtures/image_size_split_expected.json`，隔离目录中的探针与证据。

- [x] 从当前实际dist记录两个入口缺失的RED；按SDK核两个WINAPI声明及984/985原ordinal。
- [x] 复用现有参考实现gate/native读取/type63模板，以9×5和10×7的非对称像素图确认默认、三个分片索引、count=1/3/超过源宽、无效count/index（0、负值、index=count、INT_MIN/MAX）保留与恢复。为有符号极值先做状态/getter检查，实际绘制仅消费由参考实现证明可画的组合。
- [x] 交叉测量type0/1/2/3/4/5、scale `(13,11)`、`(0,11)`、`(13,0)`、负值及恢复，冻结GetWidth/GetHeight数值。验证设置顺序、mode切换、共享source的frame独立性及ModifyData后重新计算宽度。
- [x] 在96/144 DPI、偶数/奇数原点下冻结两后端实际分片源矩形、缩放、居中、透明、刷新及父clip的完整RGB。保留除不尽源宽的边缘，不以整除测试代替。记录source/native实际尺寸与frame getter的区别。

## Task 2：完整实现和候选包

**修改：** `src/images/image_model.cpp`、`src/images/natural_renderer.h`与`.cpp`、`src/element_model.cpp`中的直接消费者；公开导出/catalog/ordinal、CMake/build接线。

**测试及交付：** `tests/image_size_split_test.cpp`、上述公开probe/fixture、`tools/compare_image_size_split.py`及其拒错测试、`docs/EVIDENCE-XIMAGE-SIZE-SPLIT.md`。沿当前图片批次的实际包dynamic/linked消费者范例。

- [x] 将参考实现有效/无效状态转换和frame getter数值加入失败测试，确认未实现状态下失败原因对应本批两入口/消费者。
- [x] 保存frame的scale和split值，精确实现参考实现生效条件；同步getter与renderer，源参考尺寸/像素/refs和其他frame保持原合同。保留默认状态下所有既有调用行为。
- [x] 固定参考实现RGB比较通过；加入缺调用、缺场景、缩小几何、单通道/灰阶错误、残留句柄及缺卸载的拒错检查。零有效尺寸按参考实现行为处理，tile不能出现步长0循环。
- [x] 验证受影响自然尺寸、六模式、adaptive和图片输入/ModifyData/寿命回归；若需要新分配，注入失败并证明caller clip、native与引用恢复。已有同候选证据可以复用。
- [x] 从候选实际包公开头/LIB新编dynamic和linked消费者；两后端/96、144DPI通过真实type63、父clip及卸载。冻结report.md/json、changed-files.json、可读diff及命令证据，并释放GUI/DBWIN。
- [x] 主完成一次独立合同审查、最小采用、根公共Release及实际dist消费者验收后，更新两项正式行为、coverage/进度/文档与恢复点。报告列明已验证、未验证及部署机器实际验收范围。

## 正式验收 · 2026-12-07

两入口及22个像素反例均已闭合，公共Release 126/126步骤、165/165 CTest通过。本批正式359行为/414导出/55待行为/337参考实现对照；[完整收据与环境边界](../../VERIFICATION-359.md)。
