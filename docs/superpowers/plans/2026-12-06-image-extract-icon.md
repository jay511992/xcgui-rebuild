# 从文件提取图标的两个图片入口

沿全库续作合同执行。先接受六个绘制模式及两个自适应输入入口，再由单一实现者完成本批；主会话负责根整合和公共包验收。

**目标：** 实现 `XImgSrc_LoadFromExtractIcon(const wchar_t*)@1000` 与 `XImage_LoadFromExtractIcon(const wchar_t*)@959`。两项均返回HIMAGE、使用WINAPI，保留参考实现对图标选择、后端像素、资源寿命和失败清理的行为。

**基线：** 两个自适应输入已正式接受，当前包为355行为/410导出/55待行为，收据为`.scratch/repair-20261204/release-355-image-adaptive-inputs-r2/receipt.json`。本批两个入口全部接受后才为357/412/55，行为剩余1649。候选和静态研究不提前计数。

## 已核定的实现方向

参考实现 `sub_1800EE640` 调用 `ExtractIconW(nullptr, pFileName, 0)`，随后转为GDI+ Bitmap或WIC转换器，并销毁临时HICON。GDI+辅助函数调用 `GdipCreateBitmapFromHICON`。现有 `NativePixels::FromIcon` 已提供相同的原生转换路径，`PublishSource` 和 `LoadFrame` 已处理source/frame登记与失败回收。沿用这些路径，临时HICON须覆盖成功、native失败、C++异常和登记失败的清理。

此处仅核定静态调用链。图标选择尺寸、透明/AND mask、文件名标签、空路径/无图标结果和文件寿命须由固定参考实现与Win32探针确认。`ExtractIconW` 非零失败哨兵不能直接算加载成功。

## 参考材料与现有范例

- SDK：`../../../../../module_xcgui.h` 中两项声明；工程公开头已含声明。
- 原导出表：`../../../../xcgui_recovered/exports.json`。
- 参考实现wrapper：`../../../../xcgui_recovered/decompiled/000e/00000001800ef900.cpp`、`../../../../xcgui_recovered/decompiled/000f/00000001800f4170.cpp`。
- 提取与转换：`../../../../xcgui_recovered/decompiled/000e/00000001800ee640.cpp`、`../../../../xcgui_recovered/decompiled/000f/00000001800f1110.cpp`。
- 生产源码：`src/images/image_model.cpp` 的 `PublishSource`、`LoadFrame`、`XImgSrc_LoadFromHICON`、`XImage_LoadFromHICON`；`src/images/native_pixels.cpp` 的 `NativePixels::FromIcon`。现有CMake已链接shell32。
- 测试范例：`tests/image_inputs_test.cpp`、`tests/image_inputs_publication_test.cpp`、`tests/image_native_test.*`、`tests/oracle_support.h`。复用既有固定参考实现gate、真实native像素读取、引用及卸载检查。
- 参考实现输入依赖分类：[triage.md](../../../.scratch/repair-20261204/image-input-next/triage.md)。普通File/FileRect/SVG由各自后继批次完成。

## 实施与验收

实现者唯一写入 `.scratch/repair-20261204/image-extract-icon/`。从届时已接受的根源码建立base/candidate，不复制旧dist。完整拥有两入口、直接调用者、导出/catalog/ordinal、测试、CMake/build包接线和逐API证据。主会话顺序采用增量。无Git、联网、安装、全局配置改动；参考实现/SDK/recovered与两份temp旧测试只读。参考实现仅在现有固定gate后的隔离进程使用。GUI/DBWIN须等当前owner或主公共验收明确释放；无嵌套子代理，cyber错误立即停下报告。

- [x] 对当前实际包确认两个入口缺失；记录SDK签名、原ordinal和参考实现调用链。
- [x] 自建可重复的ICO、带两个不同图标组的EXE/动态库、无图标模块及无效文件。用本批编译产物验证第一个图标组和多尺寸选择，不依赖任意系统EXE。
- [x] 双后端参考实现探针确认完整native像素/尺寸/来源标签、source初始refs0、frame持有source、默认绘图状态，以及空/不存在/非图标路径失败的句柄回收。输入文件在成功后改名/删除，再读取和绘制，确定持有关系。保留两后端实际alpha与AND mask差异。
- [x] 实现两项及直接接线；临时HICON按参考实现语义释放。通过分配/登记失败验证每阶段回收，且不改变caller拥有的旧图片和既有FromHICON合同。
- [x] 真实type63模板在96/144 DPI下消费源加载后构成的frame及直接frame入口，比较完整固定几何区域RGB。两个入口各覆盖透明、重绘、绑定替换、真实跨父viewport裁剪和卸载；跨界场景保留完整picture比较，包含滚动条重叠部分。使用已修复的固定几何比较器原则，不按候选颜色选区域。
- [x] 运行受影响输入/生命周期/渲染回归。以candidate实际包公开头/LIB新编动态和链接消费者，检查真实卸载和资源稳定；拒绝缺调用、零检查、错误像素及残留句柄的假通过。
- [x] 交付report.md/json、changed-files.json、可读diff、命令退出码与证据、已验证/未验证行为和真实环境清单，明确释放GUI/DBWIN。
- [x] 主检查候选及关键图像、必要的独立合同审查、根公共Release及实际dist消费者；保存恢复检查点、刷新覆盖台账和当前进度，再增加两个正式完成数。

审查重点是提取后HICON所有权、两后端像素差异、第一图标选择、来源文件释放与失败回收。包装API不能仅因转调已有HICON函数就视为完成。
