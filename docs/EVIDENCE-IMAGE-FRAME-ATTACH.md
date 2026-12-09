# ImgFrame_Attach 的槽替换与引用寿命已通过候选验收

`void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image)` 使用原 ordinal22。调用者提供可读写的8字节 `HIMAGE` 存储；成功存入的有效 frame 持有一份引用。

```cpp
HIMAGE slot = nullptr;
ImgFrame_Attach(&slot, image);  // image 是已存在的 frame；slot 新持有一份引用
ImgFrame_Attach(&slot, nullptr); // 释放 slot 的引用并清槽
```

完整 raw64 相等时直接返回，包括相同的失效值和非 frame 值。不同值按顺序执行：查找并 Release 旧 frame、清槽、查找新 frame、保存完整 raw64、AddRef。注册表使用 low32 查找。raw64 不同但 low32 相同的最后一份引用会先销毁对象，因此新查找失败、槽归零。`refs0` 与关闭 auto-destroy 时的负引用、失效旧值、共享 source 和外持 native 均按原件实测。已有 adapter `ImageCell::Set` 保持其原顺序。

## ABI 先于实现通过

固定原件版本 `2026.4.13.0`，SHA256 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`；入口 RVA `0xf6340`、ordinal22。`docs/abi-evidence/image-frame-attach/entry.txt` 保存49条完整指令；`caller-XBkObj_SetImage.txt` 绑定 SDK 返回 void 的调用方及 RVA `0x300bf` 的直接尾跳。

未改动的门禁返回0，`failed=[]`、`passed=["ImgFrame_Attach"]`，绑定完整两参数、调用者可写8字节槽及固定目标 PE。`HIMAGE*` 是项目接口拼写。原 `XDraw_GetOffsetWnd` 未决记录保留。基线425导出的缺入口动态 RED 与 `__imp_ImgFrame_Attach` 链接 RED 均保留。

## 同版原件、候选与实际包

31项输入各覆盖 GDI+/WIC。每个进程通过名称附加一次，通过 ordinal22 清空一次，并记录槽 raw64/护栏、frame/source 类型与引用、native 身份、完整3×2像素及清理。期望文件 `tests/image_frame_attach_expected.json` 逐项等于实际 `original-r4` receipt。

| 验收实物 | 进程 | 检查 | 行为观测 | 公共调用 | 真正动态卸载 |
|---|---:|---:|---:|---:|---:|
| 固定 gate 原件 original-r4 | 62 | 372 | 2642 | 3400 | 62 |
| 候选 candidate-r4 | 62 | 372 | 2642 | 3400 | 62 |
| 新编实际包 dynamic/linked | 124 | 744 | 5284 | 6800 | 62 |

每组名称与 ordinal22 调用数分别为62、62、124。全部最终248个矩阵进程通过；比较器逐字段核对实际原件。实际包用包内公头/LIB新编两个消费者，在两个后端各执行31项；linked 进程保留映射直到进程结束，dynamic 进程确认 `FreeLibrary` 后模块消失。包内 ABI 消费者及426项名称/原 ordinal/地址归属 smoke 另行通过。

受影响回归27/27 CTest通过，含图片数据、source/frame寿命、资源循环、实际卸载、注册表扩容、复制、publication恢复及 adapter持有/销毁。真实清单与JUnit结果分别保存，收据不将CTest数冒充任意内部子进程数。426项声明/PE导出与原ordinal零差异、52项相邻工具测试、15项比较器拒错测试通过。

## 资源基线使用测试拥有的同步通知 runtime

初版 candidate-r1 在 `empty-null/gdi` 的 `cleanup.user-delta=1`，source预热版 candidate-r2 为2，进程级禁IME版小场景为1。其他行为观测相同，失败原记录和两版旧期望均保留。

阶段诊断 `resource-stage-baseline-r4` 记录默认GDI+ worker在case基线后建立 Hook窗口，并发生GDI/USER计数变化；`resource-stage-sync-r4` 使用仓库已有publication测试方式后，原件和候选三项清理差值均为0，观测相同。过程级禁IME不能单独解决问题；诊断不把全部差值归因于IME。

最终probe复用 `GdiplusStartupInput(nullptr, TRUE, FALSE)` 与 `NotificationHook`：由测试持有独立startup/hook token，在 `XInitXCGUI` 之前同步完成通知初始化。每个case继续精确要求 registry/GDI/USER差值为0。库退出与动态卸载后，测试对称执行 `NotificationUnhook`、`GdiplusShutdown`，随后关闭自己的COM。所有最终矩阵receipt均记录 `fixture_runtime`、完整 `resource_stages` 和剩余Hook窗口0；没有固定等待或计数容差。

普通默认runtime仍覆盖在已通过的10项数据/资源/卸载/包/registry-growth回归中；相关测试和 `src/init_core.cpp` 与base逐字节相同。同步fixture只改变本探针的测量前提。比较器另有缺清理和Hook窗口泄漏的拒错RED→GREEN。

## 证据与正式采用

所有owner证据位于 [.scratch/repair-20261204/image-frame-attach](../.scratch/repair-20261204/image-frame-attach/)：

- `evidence/final-acceptance-inventory-r4.json`：逐API调用、逐case原件/候选/包、fixture完整清理、普通默认runtime范围。
- `evidence/package-r4/package-receipt.json`：真实包 `package/x64`，fresh public消费者构建目录 `attach-public-build-r4`。
- `evidence/regressions-r4/ctest-inventory.json`、`ctest-results.xml`、`LastTest.log`：实际27项回归。
- `evidence/abi-gate-pass.json`、`offline-final-checks.json`、`strict-full-contract-r4.run.json`：ABI、426声明/导出、计数与严格全库gate。
- `evidence/resource-baseline-r1/`、`resource-baseline-r2/`、`candidate-r1/`、`candidate-r2/`、`resource-pair-r3/`：旧测量前提、期望与失败。

候选计数为371行为 /426导出 /55已导出待行为 /349原件对照；严格全库gate预期exit1，remaining1635、missing1580，W05余21。正式根仍以主采用及公共Release收据为准；生成 `coverage.csv`/`COVERAGE.md` 由该Release再生成。NULL或不可写slot不属于可调用前提。其他操作系统与未列输入未执行。

## 正式根验收 · 2026-12-07

实际dist已通过公共Release 134/134步骤、433/433 CTest聚合验收及124个新编消费者进程。正式371行为/426导出/55待行为/349原件对照；[正式报告与环境边界](VERIFICATION-371.md)。
