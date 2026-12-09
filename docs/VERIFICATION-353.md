# 六个图片绘制模式入口已正式验收

当前公共包验收 **353/2006 个行为入口，剩余1653项行为未完成**。PE导出408项，其中55项仍待补完整行为，另有1598项尚未导出。公共Release 105/105步骤、132/132 CTest通过；实际dist 34场景及绘图模式两种新编消费者20进程通过，原ordinal零差异。

正式包位于 `dist/x64/`，本批新增以下SDK接口，均使用WINAPI签名：

| 接口 | 原ordinal |
|---|---:|
| `XImage_SetDrawType` | 981 |
| `XImage_GetDrawType` | 943 |
| `XImage_IsStretch` | 953 |
| `XImage_IsAdaptive` | 951 |
| `XImage_IsTile` | 954 |
| `XImage_SetDrawTypeAdaptive` | 982 |

## 已验证

通用setter接受0/1/3/4/5，在各旧模式下拒绝-1/2/6/INT_MIN/INT_MAX并保留状态。adaptive专用setter保存四个有符号边距并切为2；三个predicate分别只认1/2/3。center原样BOOL、同source新frame的独立状态保持。

真实type63模板消费自然尺寸、拉伸、九宫格、平铺、固定比例和仅画九宫格外围六种模式。GDI+与硬件D2D各97个场景，覆盖96/144 DPI、奇数画布原点、不对称/零/负/超源边距、4×3与65×49目标、半透明、外层裁剪、刷新、复用、换图和换绑。GDI+二次tile clip及目标外绘制、两后端不同九宫格规则均保持各自参考实现行为。

实际dist公开头/LIB新编dynamic与linked消费者20进程、388张BMP、32,984,500个RGB像素零差异，10次动态真卸载。完整client固定mask逐像素RGB零容差比较；只按冻结参考实现geometry排除group header和活动scrollbar，与参考实现/候选颜色无关；完整picture最后强制纳入。覆盖ListView内容、外层clip及picture外绘制。。

独立审查发现的144 DPI奇数原点坐标错误及灰阶越界漏判均已修复。比较范围由固定几何及有来源的UI排除范围决定，不依赖候选像素颜色；黑、灰、白越界及原有颜色、单通道、几何缩小反例均被拒绝。

128次模式切换的GDI/USER/process handle增量均为0。每次检查完整native像素与frame/source引用；WIC原生对象保留引用后跨动态库卸载仍可读，最后Release返回0。六模式各两个C++分配失败点返回错误并恢复caller clip/map；真实硬件纹理失败后正常绘制恢复。旧自然尺寸每后端38场景及ListView、图片输入/裁剪/复制等回归继续通过。

根公共Release **105/105**步骤、CTest **132/132**通过，211项构建输入未变；实际dist旧34场景通过。408个名称和原ordinal、ABI、无参考实现依赖、无转发检查通过。覆盖台账为353个已核定行为入口，其中331项具有隔离参考实现对照。

## 未完成与使用边界

仍有1653项行为待完成：55项已导出待补行为，1598项未导出。默认模板折叠按钮背景保留GDI761/WIC24个历史灰阶差异，44个ListView支撑和11个Table绑定/销毁入口继续待补。严格全库门禁退出1：`missing=1598; extra=0; export-ordinal mismatches=0`。当前包为已验收子集。

本机验证环境为Windows10专业版10.0.19045 x64、MSVC19.44.35227、Windows SDK10.0.26100.0、当前硬件D3D11/D2D路径，手动DPI96/144。其他GPU/驱动、系统自动DPI与真人前台交互未验证。硬件D2D不可用时返回失败。缩放、旋转、分片、透明色、`XDraw_ImageSuper`及组合行为由各自后继批次负责。

## 真实环境验收清单

- [x] 本机真实HWND/type63，GDI+与硬件D2D，96/144 DPI严格RGB。
- [x] 六模式、边界输入、透明/clip、刷新复用及引用寿命。
- [x] 根公共Release、实际dist、新编头/LIB消费者、真卸载及恢复检查点。
- [ ] 目标部署机器的显卡、系统缩放与真人前台使用。
- [ ] 其余1653项行为及完整2006导出最终门禁。

[正式收据](../.scratch/repair-20261204/release-353-image-draw-modes-r1/receipt.json) · [公共日志](../.scratch/repair-20261204/release-353-image-draw-modes-r1/public-release.stdout.log) · [包消费者](../.scratch/repair-20261204/release-353-image-draw-modes-r1/image-draw-modes-public-smoke/package-receipt.json) · [逐API证据](EVIDENCE-XIMAGE-DRAW-MODES.md) · [独立审查](../.scratch/repair-20261204/review-image-draw-modes/report.md) · [两项修复确认](../.scratch/repair-20261204/image-draw-modes-integration/review-closure.json) · [续作检查点](../.scratch/repair-20261204/progress.md)
