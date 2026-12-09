# 图片居中两项正式验收：347 / 2006

当前公共包验收 **347/2006 个行为入口，剩余1659项行为未完成**。PE导出402项，其中55项仍待补完整行为，另有1604项尚未导出。公共Release 92/92步骤、118/118 CTest通过；实际dist 34场景包验收及居中功能四路新编消费者、原ordinal和ABI通过。覆盖台账按行为核定集合记录347项。

`dist/x64/XCGUI`已包含 `XImage_EnableCenter@941` 和 `XImage_IsCenter@952`。本批使图片模板能够在居中与左上显示之间切换；frame默认TRUE，BOOL 2/-7原值保存，同source的不同frame各自独立。

## 已验证的行为

真实HWND与type63图片模板覆盖小图、128×32大图、13×9奇数图片、64×48和65×49目标，显式96/144 DPI。状态变更后重绘、刷新、滚动复用、换图、换模板与换绑均消费当前frame状态，完整root/picture/list/sample矩形、裁剪、引用与native像素保留参考实现合同。

两后端各34个场景。96 DPI每后端22个场景的完整图片区域RGB与固定参考实现精确一致。实际dist的公开头/LIB新编动态与链接消费者，四进程分别118、120、118、120检查通过；动态两进程真实卸载。WIC原生对象在库对象销毁和动态库卸载后仍可读取，最后原生Release返回0。

公共Windows x64 MSVC Release通过92个步骤、118项CTest；199项构建输入未变。既有实际包34场景验证通过。PE包含402个名称，base=36、1935个序号槽、1533个空槽，402项原ordinal零差异；ABI、无参考实现import和无forwarder检查通过。

覆盖台账为347 implemented、1659 not_implemented；325项已核定入口具有隔离参考实现对照。完整候选独立审查为ACCEPTED，findings为空。

## 尚未完成的行为

144 DPI完整RGB仍有确定的渲染差异：每后端12场景、84,540像素，GDI有3,890个不同RGB像素，WIC有4,652个，WIC部分场景还包含一行/列边缘差异。居中位置和完整几何验证通过，像素差异由原55项支撑pending保留；本批没有宣称144 DPI渲染完全相同。[后继修复计划](superpowers/plans/2026-12-05-image-renderer-parity.md)将替换当前AlphaBlend采样，采用对应GDI+/硬件D2D路径。

全库还剩1659项行为，其中55项已导出但行为待补，1604项尚未导出。严格全库门禁按预期退出1：`names=402/2006; missing=1604; extra=0; export-ordinal mismatches=0`。当前包是已验收子集，不能作为完整参考实现替换。

新两入口的NULL/错类型输入没有独立终止进程参考实现试验；沿用RequireFrame边界。其他机器/显卡、系统缩放与真人交互未在本批验证。

## 真实环境验收清单

- [x] 固定参考实现隔离探针与GDI/WIC真实窗口，完整几何与96 DPI精确RGB。
- [x] 原样BOOL、默认与独立frame状态、大图/奇数目标裁剪、刷新/复用/换绑。
- [x] 根公共Release 92/92、CTest 118/118及ABI/PE/原ordinal。
- [x] 实际dist 34场景及公开头/LIB新编四进程，动态卸载与native寿命。
- [x] 347/402/55覆盖分层、1659项剩余清单与源码/交付恢复检查点。
- [ ] 对应后端的144 DPI精确渲染及其余绘图模式。
- [ ] 目标部署机器的系统缩放、显卡和真人交互。
- [ ] 全部2006项行为与严格全库门禁。

[正式收据](../.scratch/repair-20261204/release-347-image-center-r1/receipt.json) · [公共日志](../.scratch/repair-20261204/release-347-image-center-r1/public-release.stdout.log) · [实际居中包消费者](../.scratch/repair-20261204/release-347-image-center-r1/image-center-public-smoke/package-receipt.json) · [34场景包验收](../.scratch/repair-20261204/release-347-image-center-r1/completion-package/receipt.json) · [逐接口证据](EVIDENCE-XIMAGE-CENTER.md) · [独立审查](../.scratch/repair-20261204/review-image-center/report.md) · [唯一续作检查点](../.scratch/repair-20261204/progress.md)
