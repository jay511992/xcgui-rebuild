# 图片旋转与变换恢复 Implementation Plan

> **For agentic workers:** 沿现有单一实现者工作流，使用executing-plans完成本批；主负责整合与公共验收。步骤使用复选框记录。

**目标：** 完成`float WINAPI XImage_SetRotateAngle(HIMAGE hImage, float fAngle)@983`，返回旧角度，并按两后端各实际调用路径的参考实现行为绘制。

**实现方向：** 角度属于frame，通过`ImageDrawState`传给已有renderer；保留source像素、共享引用及既有坐标/裁剪。自然尺寸以frame有效尺寸为旋转中心，目标矩形绘制以目标中心为旋转中心。绘制结束恢复调用者变换和裁剪。

**技术：** Windows x64/C++17、现有GDI+/硬件D2D、MSVC、Windows SDK、VS内置CMake和Python3.14。不增加依赖。

**依据：** [全库契约](../specs/2026-12-02-full-function-repair-design.md)、[旋转静态合同](../../../.scratch/repair-20261204/image-size-split-contract/rotate-contract.md)。前置为ExtractIcon、ScaleSize/SplitEqual；前置均接受后359，本批正式接受后才360行为/415导出/55待行为，剩余1646行为。

2026-12-07参考实现输入及独立审查已核定：installed type63的D2D模式1/4走`074C80→074930→06AD00`，不消费frame角度；mode3走tile→natural并实际旋转。显式源/目标矩形入口`06A7D0`消费角度，不能将其泛化为installed stretch的合同。GDI模式1/2的360°与0°仍分别有4/20像素差异，保留参考float并交原生绘制，不按数学等价归一化。证据见[同次输入审查](../../../.scratch/repair-20261204/review-image-rotation/input-review-r3.md)。最终候选已由同次独立审查接受，根正式验收见文末。

## 全局约束

- 目标为参考实现`<reference-version>`；保留SDK签名、原ordinal983及独立实现，不加载或转发参考实现。参考实现仅经既有固定完整性gate的隔离探针使用。
- 原动态库/导入库、SDK、整个recovered和两份temp旧测试只读；无Git、联网、安装、秘密读取或全局配置改动。
- 单一owner只写`.scratch/repair-20261204/image-rotation/`，从届时正式根建base/candidate；不与尺寸/等分批次并发改frame或renderer。GUI/DBWIN须主明确释放，无嵌套代理，qiandao cyber错误硬停。
- 比较完整360×260客户区RGB，容差0，无排除区，包含picture外背景和真实父clip。installed type63本身启用picture clip；范围覆盖外部不等同于已观察到可见外扩，不能为满足外扩措辞解除参考实现裁剪。

## 审查重点

- 旧float返回必须经真实调用确认，不能沿用伪代码误识别的整数return。
- 共享source的两个frame保持独立角度；不旋转或重写源像素来模拟frame状态。
- ScaleSize/SplitEqual与mode切换改变有效尺寸，旋转中心不能总用参考source中心。
- 相邻控件和后续绘图不能继承当前图片的世界变换；父clip外像素不变。
- 负角、非整数、360度及非有限值不能未经参考实现证据自行取模、钳制或拒绝。

## Task 1：冻结返回值和真实旋转合同

**文件：** 本批`tests/image_rotation_cases.h`、`tests/image_rotation_public_probe.cpp`、`tests/image_rotation_test.cpp`、`tests/fixtures/image_rotation_expected.json`及本批隔离探针/证据。

- [x] 核SDK和原ordinal，以当前实际dist缺失983入口建立RED。复用现有无静态导入参考实现gate，不另造加载路径。
- [x] 用真实调用验证`0→90→-45→360→0`每步返回前值，增加`22.5f`、两frame共源、mode切换及源ModifyData；源/native像素与尺寸不变。NaN/Inf先仅检查存储/返回并恢复有限角，实际绘制仅运行已由隔离参考实现证明安全的组合。
- [x] 固定非对称彩色/alpha图，在两后端、96/144DPI、奇偶原点覆盖自然/拉伸/adaptive/tile及scale/split组合；重点区分自然有效尺寸中心与目标中心。参考实现结果定义后续精确RGB，不由候选生成期望。
- [x] 每后端各保留真实旋转越过父viewport、紧邻不旋转图片及下一次绘图；检查完整背景、clip外不变和变换恢复。保存参考调用/OBS/完整BMP/真卸载，不将setter往返当成绘制完成。

## Task 2：实现状态、消费者及交付包

**修改：** `src/images/image_model.cpp`、`src/images/natural_renderer.h/.cpp`及必要的`src/element_model.cpp`直接消费者；现有导出/catalog/ordinal、CMake/build接线。

**新增：** `tools/compare_image_rotation.py`及拒错测试、公开包消费者、`docs/EVIDENCE-XIMAGE-ROTATION.md`。

- [x] 添加真实失败回归：旧值链、frame独立、两种中心、相邻控件恢复、两后端参考实现RGB。先证明缺失实现失败，再沿现有frame快照和两后端原生矩阵实现；零角路径保持原合同。
- [x] 修复中新增的临时矩阵或画布资源须正确清理；如果引入失败分支，使用能命中该分支的现有系统/API失败测试方式，核引用、clip和变换恢复，不用其他路径的故障证据代替。
- [x] 比较器拒绝缺调用/场景、灰阶与单通道错误、遗漏旋转外扩区域、残留句柄及缺卸载。运行受影响自然尺寸、六模式、adaptive、尺寸/等分、输入寿命回归，复用同版有效结果。
- [x] 以实际candidate包的公开头/LIB新编dynamic和linked消费者，两后端验证真实窗口、两种DPI和真卸载；consumer构建目录使用短名`rotate-public-build`。CMake目标`xcgui_image_rotation_test`及对应包目标在公共build接入。
- [x] 冻结report.md/json、changed-files.json、可读diff、执行命令/退出码及证据，归还GUI/DBWIN。主完成同一次独立合同审查、最小采用、根公共Release及实际dist验证后，更新360正式计数与恢复点。

透明色三个入口仍为后继独立批次；本批不改变GDI+/D2D颜色匹配行为。

## 正式验收 · 2026-12-07

本入口已通过根公共Release 129/129步骤、181/181 CTest及实际包验收。正式360行为/415导出/55待行为/338参考实现对照；[完整证据与环境边界](../../VERIFICATION-360.md)。失败恢复结论覆盖实际GDI画布及D2D拥有分配点；GDI+变换API自身故障分支的清理由代码审查支持，未执行API故障注入。
