# 363项正式验收：透明色匹配与真实绘制

当前公共包验收 **363/2006 个行为入口，剩余1643项行为未完成**。PE导出418项，其中55项仍待补完整行为，另有1588项尚未导出。公共Release 130/130步骤、195/195 CTest通过；实际dist 34场景及透明色新编消费者通过，原ordinal零差异。

`XImage_EnableTranColor@942`、`XImage_SetTranColor@986`及`XImage_SetTranColorEx@987`已纳入[实际动态库/导入库和公共头](../dist/x64/)。三个入口连同六种已交付图片模式和direct natural消费路径完成验收。

## 透明色按源ARGB匹配

普通setter仅取COLORREF低三字节，转换为ARGB并固定匹配alpha255；Ex第三个BYTE指定匹配源alpha。两setter均不自动启用过滤。启用参数按BOOL非零使用，禁用后恢复显示；共享source的frame分别保存设置，source/native像素不改写。

GDI+六模式使用原生ImageAttributes remap。WIC/硬件D2D按参考实现保持不滤色。匹配alpha128的颜色与同RGB、alpha255的颜色有不同结果，完整RGB验证包含相邻单通道颜色和九宫格各块。参考实现调用级alpha辅助实验支持先匹配源ARGB、再缩放调用alpha；`XDraw_DrawImageExAlpha`的候选实现仍由后续图片绘制批次负责。

## 已验证行为与正式包

| 验收项 | 结果 |
|---|---|
| 公共Release | 130/130步骤退出0，281项构建输入在运行期间不变 |
| 完整CTest | 195/195通过 |
| 新编公开消费者 | dynamic/linked × GDI+/WIC，24个隔离进程 |
| 完整客户区RGB | 1488张360×260 BMP，139,276,800像素，零差异、零容差、无排除区 |
| 动态卸载 | 12次实际卸载，frame/source及registry恢复 |
| 绘制状态 | 两后端、96/144DPI、奇偶原点、六mode、scale/split/rotation、两个ModifyData |
| 裁剪及后续图片 | 主图实际越过父viewport；裁剪场景保留后于主图绘制的可见未过滤检查图 |
| 属性失败恢复 | 28组真实create/remap失败注入，65次创建/65次销毁，clip/map恢复及后续RGB一致 |
| ABI与台账 | 418导出、363行为、55已导出待行为、341参考实现对照；原ordinal零差异 |

state-only负对照保留三个setter、导出和frame状态，通过1,277项状态/所有权检查，却被完整RGB比较拒绝：35/67张图、34,883像素存在差异。真实保留一个GDI+属性对象的泄漏正对照也被检测。资源计数结论限新属性对象；卸载回归沿已接受的live heap 4MiB指标。

此前22个像素差异场景继续通过尺寸/等分实际包回归：1028进程、1804BMP、154,992,152个固定范围RGB像素零差异、514次真实动态卸载。六模式、adaptive、ExtractIcon、旋转、center/natural及原34场景smoke均通过，旧套件保留各自已接受的比较范围。

## 输入修正与证据边界

T1指出初版clip-cut中的peer和guard完全处于父viewport外，不能证明裁剪后的后续绘图。最终输入已补可见后续检查图，同时保持main真实被裁及360×260完整RGB零容差。参考实现几何、可见像素、比较器拒错及实际包在[逐API证据](EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md)和[同次独立审查](../.scratch/repair-20261204/review-image-transparent-color/report.md)中绑定。

补验中另发现既有ListView滚动条的滑块长度反例：140高viewport配110高条目时，96/144DPI分别有840/1890像素由参考实现`bebebe`变为候选`e6e6e6`。该算法未由透明色修改；问题归仍待完整行为的ListView/滚动条后继项，尚未修复。最终透明色裁剪输入使用100高条目，保留主图右裁和后续检查图而无需垂直滚动。原反例见[诊断记录](../.scratch/repair-20261204/image-transparent-color/evidence/t1-candidate-r1-diagnose.json)。

早期一张WIC mode4参考实现图的表头受鼠标悬停影响，参考实现控制实验复现5712像素差异；探针改为每次capture前移出鼠标，只补采受影响输入。GDI tile144半透明peer会透出主图变化，因此不再要求该整个区域RGB不变，完整参考实现比较仍严格保留。

受影响CTest首轮125/126通过；旧adaptive比较器因运行环境缺少`PI_SCRATCH_DIR`失败，补齐环境后单项通过。本次根公共Release运行完整注册清单。原错误日志、参考实现输入和补验记录保留在[候选报告](../.scratch/repair-20261204/image-transparent-color/report.md)。

## 真实环境验收清单

- [x] Windows10专业版x64，10.0.19045。
- [x] MSVC19.44.35227.0、Windows SDK10.0.26100.0、Release/C++17/W4/WX、VS内置CMake、Python3.14。
- [x] GDI+及WIC/D3D11硬件D2D，手动96/144DPI、原点16/17。
- [x] 实际包公头/LIB重新编译dynamic/linked消费者，真实窗口和卸载验证。

## 未验证行为与剩余项

其他GPU、驱动、DPI及自动跨屏DPI切换未验证。调用级alpha只由参考实现辅助实验核定，未交付XDraw图片入口的候选行为尚待后续批次。44个ListView支撑入口与11个Table绑定/销毁入口仍待完整行为。

严格全库门禁退出1：1588项尚未导出、1643项行为待完成，extra=0、export-ordinal mismatches=0。

## 收据与恢复位置

- [正式收据](../.scratch/repair-20261204/release-363-image-transparent-color-r1/receipt.json)、[公共步骤](../.scratch/repair-20261204/release-363-image-transparent-color-r1/xcgui-acceptance-steps.json)、[运行摘要](../.scratch/repair-20261204/release-363-image-transparent-color-r1/summary.json)。
- [采用记录](../.scratch/repair-20261204/image-transparent-color-integration/adopted.json)、[采用前备份](../.scratch/repair-20261204/image-transparent-color-integration/root-before/)、[正式源码及实际包恢复点](../.scratch/repair-20261204/release-363-image-transparent-color-r1/accepted-checkpoint/)。
- [剩余函数](../.scratch/repair-20261204/pending-functions.csv)。下一批为[文件输入七入口及直接消费者](superpowers/plans/2026-12-06-image-file-inputs.md)。
