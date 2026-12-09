# 六个图片绘图模式入口实施计划

**已正式验收：** 353行为/408导出/55待行为；105公共步骤、132CTest及实际dist消费者通过。两项独立审查发现已修复并确认，详见[正式报告](../../VERIFICATION-353.md)。

> 沿既定全库计划继续，执行采用 subagent-driven-development；单一实现者拥有六项完整行为及直接调用者，主会话负责正式整合和包验收。

**Goal:** 完成六个公开模式入口，使真实type63图片模板按default/stretch/adaptive/tile/fixed_ratio/adaptive_border绘制，并保留参考实现后端差异。

**Architecture:** 复用已经实现的native GDI+/硬件D2D采样与资源生命周期。Frame拥有模式和四边距，私有renderer接口由实现者统一扩展并完成直接调用者；自然尺寸路径保留原合同。六项一起接受，不能只交字段读写。

**Tech Stack:** Windows x64、C++17、MSVC、GDI+、D3D11/DXGI/D2D、CMake/Python。

**Spec:** [全库合同](../specs/2026-12-02-full-function-repair-design.md)、[六模式合同与原地址](../../../.scratch/repair-20261204/image-draw-next/contract.md)、[参考实现观察](../../../.scratch/repair-20261204/image-draw-contract/report.md)、[平铺native](../../../.scratch/repair-20261204/image-tile-formula/report.md)、[GDI+adaptive native](../../../.scratch/repair-20261204/image-adaptive-formula/report.md)。

## 约束

- 参考实现<reference-version>、SDK/recovered和旧temp测试只读；参考实现只在固定完整性gate后的隔离进程使用。无Git、联网、安装、全局配置改动。
- 实现者仅写 `.scratch/repair-20261204/image-draw-modes/`，以当前根src/include/tests/tools/CMake/build为base/candidate，不复制旧dist。主独占根整合。
- 当前根renderer公共Release运行期间，不运行GUI/DBWIN探针；先离线源码、证据、测试。主释放GUI后继续。
- 继承主模型，无嵌套子代理；cyber错误硬停不重试。长输出进证据文件，只回摘要。状态写progress.md。
- 当前347行为/402导出/55待行为；新增六项若全部接受才变353/408/55。XDraw_ImageSuper、scale/rotate/split/透明色不计本批。
- 不容差、不裁小区域、不以candidate像素替代参考实现；D2D失败可诊断，不以软件fallback伪通过。

## Review Focus

1. 无效枚举(-1、2、6、INT_MIN/INT_MAX)保持原状态；四个有符号边距的零、负、超源尺寸及小目标消费不擅自钳制。
2. default/fixed_ratio整数居中、只缩小的float取整；144DPI的参考实现GDI+二次tile clip和原图步长。
3. GDI+和D2D不同九宫格源/目标矩形；完整picture内外RGB与透明、外层clip。
4. 重绘、刷新、滚动复用、换图、换绑与同source新frame独立；状态切换不改native像素和引用。
5. 失败分配/硬件创建、资源缓存释放、真实动态库卸载和原347回归；公共ABI及原ordinal准确。

## Task 1：完整六项候选

**Files:** candidate `src/images/image_model.cpp`、`src/images/natural_renderer.*`、必要私有头及`src/element_model.cpp`；`src/exports.def`、`tools/api_catalog.py`、`tools/generate_coverage.py`；新增`tests/image_draw_modes_test.cpp`、oracle fixture/comparator/拒错回归及新编package消费者；CMake/build直接接线；逐API证据文档。

**Inputs:** 当前根natural_renderer接口已稳定，参考实现完整state/RGB与native推导路径见Spec。缺少的D2D adaptive和非法参数合同仅做必要判别，不重复已有151张参考实现研究。

**Outputs:** SDK六项：`BOOL XImage_SetDrawType(HIMAGE,image_draw_type_)@981`、`image_draw_type_ XImage_GetDrawType(HIMAGE)@943`、`BOOL XImage_IsStretch(HIMAGE)@953`、`BOOL XImage_IsAdaptive(HIMAGE)@951`、`BOOL XImage_IsTile(HIMAGE)@954`、`BOOL XImage_SetDrawTypeAdaptive(HIMAGE,int,int,int,int)@982`，均WINAPI。私有状态/renderer共享接口同一owner定义。

- [x] 实际当前包确认六名称缺失RED；固定参考实现记录setter拒绝边界、边距负/超尺寸/小目标。比较frame/source状态、refs、native像素和真实消费。
- [x] 实现六入口及完整消费者。通用setter接受0/1/3/4/5、拒绝2或unsigned>5；adaptive专用保存四个int并设2，三个predicate只对1/2/3返回真。center独立。
- [x] 两后端六模式96/144DPI完整区域及picture外绘制与参考实现RGB一致。复用既有tile、GDI+adaptive公式；D2D从其原函数/硬件native确定，不复制GDI+九宫格。加入真实半透明与外层clip。
- [x] 保留自然尺寸38/后端及ListView旧基线；运行受影响CTest及实际candidate包新编公开头/LIB消费者、重复绘制资源检查和真实卸载。
- [x] 返回完整report.md/json、changed-files.json、diff、命令/退出码/证据、verified/unverified和根接线说明，candidate状态353/408/55；不生成根正式coverage。

## Task 2：正式交付

- [x] 主检查实际增量/关键BMP，独立审完整候选；对具体问题一次修复并复验。
- [x] 顺序整合，运行一次新根公共Release及实际包消费者，核对408名称及原ordinal、353行为、55pending、1653剩余。
- [x] 保存恢复检查点，更新逐函数台账、报告和唯一进度入口。

Pre-flight：renderer公共包和六模式候选使用不同写目录；根冻结期间仅主读记录。私有Frame/renderer接口由六模式唯一owner生产，主整合前不另写其直接消费者。
