# 内存与资源自适应图像加载已验收

当前公共包验收 **355/2006 个行为入口，剩余1651项行为未完成**。PE导出410项，其中55项仍待补完整行为，另有1596项尚未导出。公共验收已闭合115项；CTest复用139项有效结果、定向补验3项，共142/142项通过；实际dist 34场景及自适应加载新编消费者通过，原ordinal零差异。

正式包为`dist/x64/`。本批完成`XImage_LoadMemoryAdaptive@964`和`XImage_LoadResAdaptive@967`，保留公开SDK的WINAPI签名。成功加载的frame具有type2与四个原样有符号边距，由真实type63模板使用GDI+或硬件D2D绘制。

## 已验证

编码内存及模块资源加载的来源标签、默认状态、四边距、frame/source/native引用通过参考实现对照；分配与登记失败测试验证了私有对象回收。96/144 DPI下的九宫格图片、边距与目标尺寸变化、透明、外层裁剪、刷新和换图均通过固定几何RGB检查。

实现库支持调用者释放输入内存或提前卸载资源模块后继续使用图片。参考实现WIC资源路径借用模块内容，提前卸载后会出现CopyPixels失败；正常参考实现对照保持模块至最后native读取，独立resource-unload套件验证实现库的资源持有保证。具体范围见[逐API证据](EVIDENCE-XIMAGE-ADAPTIVE-INPUTS.md)。

实际dist公开头/LIB新编消费者16进程，440张截图、37,508,176个RGB像素零差异，8次动态真卸载。客户端完整RGB按固定几何比较；仅排除有参考实现依据的group header/scrollbar区域，完整picture强制纳入（含滚动条重叠部分），容差为0。

公共验收已闭合115项；CTest复用139项有效结果、定向补验3项，共142/142项通过。r2参考退出1与两项资源测量失败记录保留；修复只涉及两个资源测试，产品构建产物与原通过包相同。修复后重新编译测试、验证实际dist卸载并执行公共尚未运行尾段，续验期间构建输入未变。旧34个实际包场景通过。410个名称与原ordinal准确，ABI、无参考实现依赖及无转发检查通过。六模式、自然尺寸和既有图片输入回归继续通过。恢复副本位于本次验收目录的`accepted-checkpoint/`。

卸载测试保留18次实际动态库加载/卸载、9次预热及原句柄和WIC引用检查；4MiB增长上限改为约束HeapWalk统计的活跃堆分配，PrivateUsage与空闲堆字节逐轮记录为诊断。纯系统D3D11设备创建/释放也能触发旧的进程总commit超限，因此不再把该数值直接归因为本库泄漏；驱动和非堆内存上限未验证。copy资源检查在fixture同步完成GDI+通知初始化后，对process/GDI/USER句柄保持精确等值。真实DC增减、额外8MiB活跃堆分配及WIC额外引用的拒错证据见[资源测试修复](../.scratch/repair-20261204/image-adaptive-inputs/public-ctest-repair/report.md)。

## 未验证与真实环境验收清单

本机Windows10 19045 x64、MSVC19.44.35227、Windows SDK10.0.26100.0，GDI+和硬件D2D、手动DPI96/144已验证。目标部署机器的其他GPU/驱动、系统自动DPI与真人前台交互待该环境验收。

新GdiCanvas和primitive绘制的系统API失败分支只有静态审查，未逐点进行运行时故障注入；现有D2D图片路径的故障注入不能替代该证据。

- [x] 本机真实HWND/type63、两后端、两种DPI、完整图片及溢出区域比较。
- [x] 两入口、引用寿命、失败恢复、实际包新编消费者及真实卸载。
- [x] 根公共Release、ABI/ordinal、覆盖台账和恢复检查点。
- [ ] 目标部署机器和真人前台使用。
- [ ] 剩余1651项行为：55项已导出待补行为，1596项尚未导出。

默认模板折叠按钮背景仍有GDI761/WIC24个历史灰阶差异，44个ListView支撑及11个Table绑定/销毁入口继续待补。严格全库门禁退出1：`missing=1596; extra=0; export-ordinal mismatches=0`；当前包为已验收子集。

[正式收据](../.scratch/repair-20261204/release-355-image-adaptive-inputs-r2/receipt.json) · [包消费者](../.scratch/repair-20261204/release-355-image-adaptive-inputs-r2/image-adaptive-inputs-public-evidence/package-receipt.json) · [独立审查](../.scratch/repair-20261204/review-image-adaptive-inputs/report.md) · [完整候选证据](../.scratch/repair-20261204/image-adaptive-inputs/report.md) · [续作检查点](../.scratch/repair-20261204/progress.md)
