# 图片透明色三个入口 Implementation Plan

> **For agentic workers:** 沿现有单一实现者工作流，使用executing-plans完成本批；主负责整合与公共验收。

**目标：** 实现`void WINAPI XImage_SetTranColor(HIMAGE, COLORREF)@986`、`void WINAPI XImage_SetTranColorEx(HIMAGE, COLORREF, BYTE)@987`及`void WINAPI XImage_EnableTranColor(HIMAGE, BOOL)@942`，连同所有已交付图片绘制模式消费其状态。

**实现方向：** 保存frame独立的启用标志及ARGB匹配颜色，GDI+在现有ImageAttributes中设置颜色remap，保持参考实现仅GDI+生效的边界。源像素及共享source不变；两setter不自行启用过滤。

**技术：** Windows x64/C++17、现有GDI+/硬件D2D、MSVC、Windows SDK、VS内置CMake、Python3.14，无新依赖。

**依据：** [全库契约](../specs/2026-12-02-full-function-repair-design.md)、[静态合同](../../../.scratch/repair-20261204/image-size-split-contract/transparent-color-contract.md)。前置依次为ExtractIcon、尺寸/等分、旋转；前置全部接受后360，本批接受后才363行为/418导出/55待行为，剩余1643行为。

## 约束和审查重点

沿全库参考实现版本`<reference-version>`、SDK/原ordinal、隔离参考实现固定gate、独立动态库和真实包验收合同。参考实现/SDK/recovered及两个temp旧测试只读；无Git、网络、安装、秘密或全局修改。唯一owner写`.scratch/repair-20261204/image-transparent-color/`，base取届时正式根，GUI/DBWIN须明确释放；无嵌套代理，cyber错误硬停。

- `COLORREF`的低字节为R，需转换为ARGB；普通setter匹配alpha255，Ex的BYTE是匹配颜色alpha，不是整个图片或结果的透明度。
- 参考实现constructor末尾将enable与color一并清零；启用但不调用setter的默认行为要运行确认，不能只看前面的黑色初始写入。
- 禁用/再次启用、setter顺序、共享source不同frame、源ModifyData须保持独立状态及参考像素。
- 自然、拉伸、adaptive九块、tile及调用级alpha不能出现遗漏或错误合成；D2D应保持参考实现不应用过滤的行为。
- 颜色变化不能污染clip、矩阵和相邻绘制，失败清理不能泄漏ImageAttributes。

## Task 1：参考实现颜色合同与RED

**文件：** `tests/image_transparent_color_cases.h`、`tests/image_transparent_color_public_probe.cpp`、`tests/image_transparent_color_test.cpp`、`tests/fixtures/image_transparent_color_expected.json`及本批隔离探针。

- [x] 用实际dist确认三入口缺失，按SDK核签名和942/986/987。调用参考实现前沿现有固定完整性gate，不增加参考实现链接。
- [x] 构造同RGB而alpha为0/128/255、相邻RGB不同一通道的非对称图。`COLORREF=0xaa563412`经普通setter的匹配色应区分`0xff123456`，Ex传0x80应区分`0x80123456`；以实际参考实现绘制决定最终颜色，不能仅断言内部字段。
- [x] 覆盖不调用setter直接启用、setter后未启用、enable参数0/1/2、Ex的0/128/255、禁用恢复、两frame共享source及ModifyData。检查source/native像素不变，frame配置互不影响。
- [x] 两后端、96/144DPI及奇偶原点冻结自然/拉伸/adaptive/tile、旋转/等分组合的完整RGB；在adaptive边角和中心均放匹配像素。带调用级alpha的参考实现路径单独区分remap与ColorMatrix效果，不从设置顺序推导运行处理顺序。
- [x] 每后端保留真实越过父viewport和相邻不透明色图片场景，检查clip外背景与后续绘制。固定比较区域包含完整picture、picture外背景和潜在错误外扩及滚动条重叠，不按候选颜色选mask；保留type63参考实现picture clip，不把外部覆盖范围当作已观察到可见外扩。

## Task 2：实现、失败清理及真实包

**修改：** `src/images/image_model.cpp`、`src/images/natural_renderer.h/.cpp`及必要的直接消费者，现有导出/catalog/ordinal、CMake/build。新增`tools/compare_image_transparent_color.py`、拒错测试及`docs/EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md`。

- [x] 先运行新断言观察缺失状态/颜色行为的真实失败，再扩展frame快照及GDI+ ImageAttributes；保持D2D原行为、既有零角/未启用路径和共享source所有权。不预处理源像素模拟过滤。
- [x] 新创建/设置ImageAttributes的失败分支采用能够命中新路径的系统调用失败注入或既有可复现方式，核失败后回收、clip/变换恢复及下一次成功绘制；静态与运行证据分别说明。
- [x] 比较器拒绝缺调用/场景、单通道/灰阶变化、漏掉边角/外扩区域、错误后端、残留句柄和缺真实卸载；运行受影响自然/六模式/adaptive/尺寸等分/旋转及输入寿命回归。
- [x] 实际candidate包公开头/LIB新编dynamic/linked消费者，consumer构建目录用短名`trancolor-build`；两后端、两DPI、真实窗口与卸载通过后冻结report、manifest/diff和执行证据并归还GUI。
- [x] 主消费同一次独立审查、最小采用、执行根公共Release和实际dist验证，生成363正式收据与恢复点，再刷新覆盖台账。

实际运行不能支持的特殊值或系统环境单独列明，不把GDI+支持扩写为D2D也应过滤。

## 正式验收 · 2026-12-07

三个入口已通过根公共Release 130/130步骤、195/195 CTest及实际包验收。正式363行为/418导出/55待行为/341参考实现对照；[完整证据与环境边界](../../VERIFICATION-363.md)。T1裁剪后续绘制覆盖已由可见检查图闭合，参考实现与候选均保持360×260完整RGB零容差。
