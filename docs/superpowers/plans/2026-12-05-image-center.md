# 图片居中状态与真实模板消费实施计划

**Goal:** 完成 `XImage_EnableCenter@941` 和 `XImage_IsCenter@952`，使现有图片模板在居中与左上显示之间真实切换，接受后从345项行为推进到347项。

**Architecture:** 在私有 `Frame` 内保存默认TRUE的原样BOOL；`src/element_model.cpp::PaintPicture` 消费同一状态。保持source/native像素、引用与DPI合同。两个公开声明已存在，不新增内部状态导出。

**Tech Stack:** Windows x64、C++17、MSVC、Win32、GDI+/WIC、既有CMake/Python验收入口。

**Spec:** [全库合同](../specs/2026-12-02-full-function-repair-design.md)、[参考实现绘图合同](../../../.scratch/repair-20261204/image-draw-contract/report.md)、[345正式验收](../../VERIFICATION-345.md)。本批是已授权全库实施的依赖闭合小批。

## 选择与边界

先完成居中两项和现有消费者：参考实现证据充分，能形成实际可用能力。六种draw type还同时涉及九宫格、平铺、DPI和后端采样。144DPI GDI平铺的目标外着色已由[独立native公式](../../../.scratch/repair-20261204/image-tile-formula/report.md)复现，其余组合仍须与renderer一起验收。仅添加getter/setter缺少真实消费，不满足合同。

保持当前55项已导出待行为集合。144DPI已知插值差异继续保留，记录新增位置切换是否受影响。本批不等于完整renderer或所有控件支撑完成。

## Global Constraints

- 固定参考实现<reference-version>及原ordinal；原动态库/导入库、参考SDK、recovered及历史证据只读，不联网安装或修改全局环境。
- 正常库/消费者不加载参考实现；参考实现探针仅在既有固定完整性门禁后运行。
- TDD先在真实345包观察两导出缺失；实现后验证真实窗口、公开头/LIB消费者、清理和卸载。
- 实现者独占 `.scratch/repair-20261204/image-center/` 候选；主会话拥有根整合、公共发布和台账。子代理继承主模型，不嵌套。
- 不重复345公共构建；347候选改变了生产和构建输入，执行一次新的公共验收。

## Review Focus

- BOOL 2须原值返回、按非零消费；切换不改变refs/native像素。
- 同source不同frame状态独立；新frame恢复TRUE。
- 小图、大图、奇数目标、96/144DPI的完整矩形、位置及裁剪保持合同。
- 已实例化、刷新、滚动复用、换图和换绑后消费当前frame状态。
- 两source后端的引用、adapter/window销毁及native跨卸载路径继续有效。

## Task 1: 完整居中候选

**Files:** 候选 `src/images/image_model.cpp`、`src/element_model.cpp`；新 `tests/image_center_test.cpp`、`tests/image_center_expected.json`、`tools/compare_image_center.py`及必要测试；候选CMake/DEF/catalog片段；`docs/EVIDENCE-XIMAGE-CENTER.md`。

**Interfaces:** 消费 `Frame`、`RequireFrame`、`PaintPicture`和既有source/frame/ListView API。生产参考 `void WINAPI XImage_EnableCenter(HIMAGE, BOOL)` 与 `BOOL WINAPI XImage_IsCenter(HIMAGE)`，ordinal941/952。唯一实现者定义并记录测试程序及比较器接口。

- [x] 实际345包两名称缺失RED；复用参考实现记录，对大图/奇数尺寸等缺口做最小补充。
- [x] 实现每frame原样BOOL及自然尺寸消费，不加入未经验证的draw type或新公共API。
- [x] 对照两后端数据、完整几何、位置与真实渲染；记录完整像素和既有边缘差异，不降低矩形断言。
- [x] 验证状态切换、同源独立、默认值、绑定后变更/刷新/复用、清理和真实卸载。
- [x] 新编候选公开头/LIB消费者；比较器拒绝失败进程、伪PASS、缺失/重复调用观察、错误BOOL和位置；运行受影响图片/ListView回归。
- [x] 返回结构化report、changed_files、commands/evidence、verified/unverified、integration和可读diff，暂不改正式计数。

## Task 2: 根整合、审查与347实际包

**Files:** 根CMake/build/DEF/catalog/coverage与已接受文件、发布文档和唯一续作检查点。

- [x] 审查实际diff、图像和契约，采用最小改动；一次独立审查覆盖完整候选，修复归原owner。
- [x] 接入两后端比较、动态/链接及实际dist路径，冻结输入后运行唯一新公共Release。
- [x] 核对402导出、347已验证、55已导出待行为、1659行为剩余、1604未导出及精确原ordinal。
- [x] 实际dist新编消费者smoke，保存收据，更新覆盖、剩余清单、正式报告和进度；继续renderer后继。

2026-12-05完成：两入口经根公共92步骤、118 CTest、实际dist四路新编消费者及独立审查接受。正式347行为/402导出/55待行为；144DPI采样差异由[renderer计划](2026-12-05-image-renderer-parity.md)继续处理。
