# XImage_SetRotateAngle：旧角度返回与真实绘制

`float WINAPI XImage_SetRotateAngle(HIMAGE hImage, float fAngle)`（原ordinal **983**）保存frame角度，返回该frame先前的float角度。新frame初值为`+0.0f`；共享source的frame分别保存角度，旋转不改写source/native像素。

本入口已通过根公共Release与实际动态库/导入库消费者验收，纳入正式**360行为/415导出/55待行为/338参考实现对照**。公共运行、实际包与恢复点见[正式360报告](VERIFICATION-360.md)。

## type63按各后端参考实现路径消费角度

| mode | GDI+ | WIC/硬件D2D的type63路径 |
|---|---|---|
| 0 natural | 围绕有效frame尺寸中心旋转 | 围绕有效frame尺寸中心旋转 |
| 1 stretch | 围绕实际目标中心旋转 | 保存角度，绘制不消费角度 |
| 2 adaptive | 转换后整数目标跨度先折半，九块共同旋转 | 浮点目标中心，九块共同旋转 |
| 3 tile | 各块旋转，按完整native source尺寸步进 | 各块按natural路径旋转并恢复变换 |
| 4 fixed-ratio | 按既有等比目标几何旋转 | 保存角度，绘制不消费角度 |
| 5 adaptive-border | 与adaptive共用中心和变换，跳过中间格 | 与adaptive共用中心和变换，跳过中间格 |

WIC模式1/4走`074C80→074930→06AD00`，末端不读取角度。会旋转的显式源/目标矩形入口`06A7D0`属于另一调用路径；WIC模式3经`074B40→06C220→06A120`消费角度。机器分支和参考实现负角/复位对照见[独立输入审查](../.scratch/repair-20261204/review-image-rotation/input-review-r3.md)。

角度不取模、不钳制。参考实现GDI模式1/2的360°与0°仍分别有4/20个RGB像素差异。旧值返回逐位覆盖`+0`、`-0`、90、−45、360、22.5、±Inf、带payload的qNaN和FLT_MAX；非有限值及极值只验证状态，绘制前恢复有限角度。两个frame、mode切换、ScaleSize/SplitEqual及两个ModifyData入口保持各自状态与source引用。

## 固定完整客户区RGB验收

输入包含33×21、34×23非对称opaque/alpha图片，两后端、96/144DPI、原点16/17、65×49 picture、六模式、尺寸/等分、center、两张同时存在的零角邻图和两个ModifyData。每后端116个绘制场景展开为140张BMP；固定参考实现共14份进程记录、280张BMP、26,208,000个RGB像素。

每张360×260客户区逐像素比较，容差0，无排除区。24组full/cut确实由父viewport裁去图像像素，24个相邻零角区域在负角/复位对照中不变。type63保留参考实现picture clip；完整比较范围包含picture外背景及潜在错误外扩，但所选参考实现场景没有picture外可见旋转差异。

实际公开头/LIB新编dynamic与linked消费者共28个隔离进程、560张BMP、52,416,000个完整客户区RGB像素零差异，14次真实动态卸载。13项比较器拒错测试覆盖缺调用/场景、旧float或source变化、缩小geometry、缺失/截断BMP、单通道及灰阶污染、残留句柄与漏卸载；独立审查另以20项离线变异确认固定输入的判别力。

参考实现fixture最终版本只重取WIC mode3的23张图，排除鼠标hover；22张不变，另一张仅表头12,024像素改变，OBS/calls与receipt不变。其余13份参考实现记录复用，期望来自参考实现。记录见[参考实现r3冻结](../.scratch/repair-20261204/image-rotation/evidence/original-matrix-r3-freeze.json)。

## 裁剪、后续绘图与失败恢复

GDI局部画布绘制时保留picture clip，父HDC clip在`GdiCanvas::Present`回传时生效。提前施加父clip会改变旋转插值舍入；两个单通道反例`(43,57)`和`(65,78)`已由完整矩阵关闭。ListView group/选中项边框改用一个设备像素，并保留GDI奇数原点局部画布的截断相位。

84组direct native回归覆盖direct natural与六模式、两后端、两DPI和90/22.5/−45°：复杂clip外像素不变、实际裁去图像像素、map/clip恢复、后续零角图与独立对照相同、source不变。初版3个GDI tile144断言的后续区域与原有二次DPI clip重叠；独立后续图移至逻辑x120后通过，生产图像范围与RGB规则未改。

GDI画布真实分配失败与D2D两个C++分配点同时覆盖0°和22.5°，检查资源回收、DC/clip恢复与后续成功。GDI故障发生在画布分配阶段，不代表Translate/Rotate API故障已注入；最终实现没有独立Matrix分配。卸载沿用已接受的live heap 4MiB测量合同。

根公共验收继续覆盖旧六模式、adaptive、ExtractIcon、尺寸/等分、center/natural、ListView、adapter、publication及所有权。旧套件保留各自固定比较范围；center/natural的`raster_differences={}`仅证明既定完整sample一致。44个ListView支撑入口及11个Table绑定/销毁入口仍待完整行为。

## 接线、环境与未验证范围

`ImageDrawState::angle`沿既有`GetImageDrawState→PaintPicture→DrawImageModes`传递；直接`DrawNaturalImage`的角度参数默认为0，旧调用继续可用。GDI局部Graphics销毁或tile内reset恢复状态，D2D scope保存并恢复缓存target的变换。

真实环境为Windows10专业版x64 10.0.19045、MSVC19.44、Windows SDK26100、VS内置CMake、Python3.14和PowerShell7.6.9，使用GDI+与D3D11硬件D2D。已运行手动96/144DPI。环境枚举含NVIDIA RTX3060Ti（驱动32.0.16.1047）及虚拟显示适配器，未单独采集实际DXGI设备LUID。

未验证非有限/FLT_MAX角度绘制、任意外部非单位world transform、GDI+变换API本身的失败注入、其它GPU/驱动/DPI和自动跨屏DPI切换。状态保存及本调用链恢复证据不扩大到这些条件。

完整实现、失败历史、命令及候选包收据见[实现报告](../.scratch/repair-20261204/image-rotation/report.md)，冻结候选接受依据见[独立最终审查](../.scratch/repair-20261204/review-image-rotation/report.md)。
