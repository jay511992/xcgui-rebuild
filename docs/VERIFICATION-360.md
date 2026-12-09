# 360项正式验收：图片旋转与绘图状态恢复

当前公共包验收 **360/2006 个行为入口，剩余1646项行为未完成**。PE导出415项，其中55项仍待补完整行为，另有1591项尚未导出。公共Release 129/129步骤、181/181 CTest通过；实际dist 34场景及旋转新编消费者通过，原ordinal零差异。

`float WINAPI XImage_SetRotateAngle(HIMAGE, float)@983` 已纳入 [dist/x64](../dist/x64/) 的动态库、LIB和公共头。它返回先前角度，保存frame独立状态，真实绘制遵循各后端参考实现路径。完整2006项实现继续进行。

## 旋转行为按实际调用路径保留

GDI六种图片模式均消费旋转角。type63的D2D模式0、2、3、5消费角度；模式1、4的installed stretch/fixed-ratio路径按参考实现保持不旋转。显式源/目标矩形绘制是另一调用路径，不能据此扩大mode1/4的结论。机器分支与参考实现完整像素依据见[独立输入审查](../.scratch/repair-20261204/review-image-rotation/input-review-r3.md)。

角度不取模或归一化。参考实现GDI模式1/2的360°与0°仍分别有4/20个像素差异。自然绘制的中心使用frame有效尺寸，adaptive中心保留各后端取整规则；ScaleSize、SplitEqual及两个ModifyData后的绘制均纳入固定场景。

type63参考实现自身启用picture clip。验收检查完整客户区，包括picture外背景、相邻图、表头和滚动条；这覆盖错误外扩的检测范围，参考实现所选场景的picture外没有可见旋转差异。

## 已验证行为与实际包

| 验收项 | 正式结果 |
|---|---|
| 公共Release | 129/129步骤退出0；268项构建输入在运行期间不变 |
| 完整CTest | 181/181通过 |
| 新编公开消费者 | dynamic/linked × GDI+/WIC，28个隔离进程 |
| 图片对照 | 560张360×260 BMP，52,416,000个完整客户区RGB像素，0差异、无排除区 |
| 生命周期 | 14次真实动态卸载；frame/source引用和registry恢复 |
| 父裁剪 | 两后端、两DPI、六模式共24组full/cut，实际图像像素被父viewport裁去 |
| 后续绘图 | 两张相邻未旋转图片同时存在，24个负角/复位区域对照保持不变 |
| 原ordinal与台账 | 415导出、360行为、55已导出待行为、338参考实现对照；ordinal差异0 |

旧值返回按float位模式检查，包括正负0、90、−45、360、22.5、正负Inf、qNaN payload与FLT_MAX。非有限值只用于状态检查，进入窗口绘制前恢复有限角。source/native像素、两frame独立状态及有效尺寸继续保持各自含义。

此前22个像素反例的尺寸/等分矩阵继续通过根实际包回归：1028进程、1804BMP、154,992,152个固定范围RGB像素零差异、514次动态卸载。旧六模式、adaptive、ExtractIcon、center/natural及原34场景smoke一并通过；详细收据由[本次正式验收记录](../.scratch/repair-20261204/release-360-image-rotation-r1/receipt.json)绑定。

## 采样与共享控件修正

旋转暴露的两个GDI单通道反例来自裁剪时机：候选先在局部画布保留picture clip并采样，再由Present通过父HDC裁剪回传，与参考实现一致。两个反例点为`(43,57)=142ef8`及`(65,78)=2761f8`，各整张客户区也完全相同。ListView表头/选中项边框采用设备像素宽度及正确的局部画布传送相位，消除144DPI的背景边界差异。

参考实现fixture中的一处hover状态已由独立重取修正：13份进程记录复用，WIC mode3重取23张图，仅一张表头的12,024像素变化，全部图像像素和OBS/calls不变。旧失败与参考实现历史输入保留。最终共享renderer、clip/map恢复与资源失败证据见[逐API说明](EVIDENCE-XIMAGE-ROTATION.md)。

## 真实环境验收清单

- [x] Windows 10 Pro x64，10.0.19045。
- [x] MSVC19.44、Windows SDK10.0.26100.0、Release/C++17/W4/WX、VS内置CMake及Python3.14。
- [x] GDI+与WIC/D3D11硬件D2D，手动96/144DPI，原点16/17。
- [x] 根公共构建生成实际动态库/导入库/公头，公开消费者重新编译并真实执行。

## 未验证行为与剩余项

非有限/FLT_MAX角度的窗口绘制、任意外部非单位world transform、GDI+变换API自身故障注入、其它Windows/显示驱动和自动跨屏DPI切换未验证；状态位模式及installed相邻图片证据分别只证明状态保存和本调用链恢复。实际分配失败已覆盖GDI画布与D2D两个C++分配点的回收和后续成功绘制。

44个ListView支撑入口与11个Table绑定/销毁入口仍待完整行为。严格全库门禁退出1：1591项尚未导出、1646项行为待完成，extra=0、export-ordinal mismatches=0。

## 收据与恢复位置

- [公共步骤及退出码](../.scratch/repair-20261204/release-360-image-rotation-r1/xcgui-acceptance-steps.json)、[公共运行摘要](../.scratch/repair-20261204/release-360-image-rotation-r1/summary.json)、[正式验收收据](../.scratch/repair-20261204/release-360-image-rotation-r1/receipt.json)。
- [独立最终审查](../.scratch/repair-20261204/review-image-rotation/report.md)、[采用记录](../.scratch/repair-20261204/image-rotation-integration/adopted.json)。
- [正式源码与实际包恢复点](../.scratch/repair-20261204/release-360-image-rotation-r1/accepted-checkpoint/)、[采用前备份](../.scratch/repair-20261204/image-rotation-integration/root-before/)。
- [剩余函数](../.scratch/repair-20261204/pending-functions.csv)、[本批计划](superpowers/plans/2026-12-06-image-rotation.md)。下一批为三个透明色入口。
