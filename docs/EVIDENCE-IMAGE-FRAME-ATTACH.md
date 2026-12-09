# ImgFrame_Attach：图片槽替换与引用寿命

`void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image)` 使用原 ordinal22。调用者提供可读写的8字节 `HIMAGE` 存储；成功存入的有效 frame 持有一份引用。

```cpp
HIMAGE slot = nullptr;
ImgFrame_Attach(&slot, image);  // image 是已存在的 frame；slot 新持有一份引用
ImgFrame_Attach(&slot, nullptr); // 释放 slot 的引用并清槽
```

完整 raw64 相等时直接返回，包括相同的失效值和非 frame 值。不同值按顺序执行：查找并 Release 旧 frame、清槽、查找新 frame、保存完整 raw64、AddRef。注册表使用 low32 查找。raw64 不同但 low32 相同的最后一份引用会先销毁对象，因此新查找失败、槽归零。`refs0` 与关闭 auto-destroy 时的负引用、失效旧值、共享 source 和外持 native 均按参考实现实测。已有 adapter `ImageCell::Set` 保持其原顺序。

## 名称、序号和实际调用

31 项输入各覆盖 GDI+ 和 WIC。每个进程按名称附加图片，按序号 22 清空槽，并检查槽的完整 64 位值、缓冲区边界、图片与来源的类型和引用、完整 3×2 像素及资源清理。

| 验收实物 | 进程 | 检查 | 行为观测 | 公共调用 | 真正动态卸载 |
|---|---:|---:|---:|---:|---:|
| 对照 | 62 | 372 | 2642 | 3400 | 62 |
| 送验构建 | 62 | 372 | 2642 | 3400 | 62 |
| 实际包的动态加载与链接消费者 | 124 | 744 | 5284 | 6800 | 62 |

每组名称与 ordinal22 调用数分别为62、62、124。全部最终248个矩阵进程通过；比较器逐字段核对实际参考实现。实际包用包内公头/LIB新编两个消费者，在两个后端各执行31项；linked 进程保留映射直到进程结束，dynamic 进程确认 `FreeLibrary` 后模块消失。包内 ABI 消费者及426项名称/原 ordinal/地址归属 smoke 另行通过。

受影响回归27/27 CTest通过，含图片数据、source/frame寿命、资源循环、实际卸载、注册表扩容、复制、publication恢复及 adapter持有/销毁。真实清单与JUnit结果分别保存，收据不将CTest数冒充任意内部子进程数。426项声明/PE导出与原ordinal零差异、52项相邻工具测试、15项比较器拒错测试通过。

## 资源基线使用测试拥有的同步通知 runtime

初版 candidate-r1 在 `empty-null/gdi` 的 `cleanup.user-delta=1`，source预热版 candidate-r2 为2，进程级禁IME版小场景为1。其他行为观测相同，失败原记录和两版旧期望均保留。

阶段诊断 `resource-stage-baseline-r4` 记录默认GDI+ worker在case基线后建立 Hook窗口，并发生GDI/USER计数变化；`resource-stage-sync-r4` 使用仓库已有publication测试方式后，参考实现和候选三项清理差值均为0，观测相同。过程级禁IME不能单独解决问题；诊断不把全部差值归因于IME。

最终probe复用 `GdiplusStartupInput(nullptr, TRUE, FALSE)` 与 `NotificationHook`：由测试持有独立startup/hook token，在 `XInitXCGUI` 之前同步完成通知初始化。每个case继续精确要求 registry/GDI/USER差值为0。库退出与动态卸载后，测试对称执行 `NotificationUnhook`、`GdiplusShutdown`，随后关闭自己的COM。所有最终矩阵receipt均记录 `fixture_runtime`、完整 `resource_stages` 和剩余Hook窗口0；没有固定等待或计数容差。

普通默认runtime仍覆盖在已通过的10项数据/资源/卸载/包/registry-growth回归中；相关测试和 `src/init_core.cpp` 与base逐字节相同。同步fixture只改变本探针的测量前提。比较器另有缺清理和Hook窗口泄漏的拒错RED→GREEN。

## 适用范围

空指针或不可写的槽不在支持范围。2026-12-07 的实际包通过 134 个 Release 步骤、433 项 CTest 和 124 个新编消费者进程。当时共验收 371 项行为、导出 426 项，55 项已导出待补行为。见[正式报告与环境边界](VERIFICATION-371.md)。
