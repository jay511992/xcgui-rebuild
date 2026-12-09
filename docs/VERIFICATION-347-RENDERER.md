# 自然图片96/144 DPI渲染已验收

当前公共包验收 **347/2006 个行为入口，剩余1659项行为未完成**。PE导出402项，其中55项仍待补完整行为，另有1604项尚未导出。公共Release 94/94步骤、121/121 CTest通过；实际dist 34场景和三种新编消费者六进程通过，原ordinal零差异。

`dist/x64/XCGUI_rebuilt.dll` 已采用原件对应的GDI+与硬件D3D11/DXGI/D2D路径，替换统一AlphaBlend采样。当前仍为347个已核定行为入口；本批修复已有图片渲染，不新增公开接口。

## 已验证

- 两后端各34个居中场景完整RGB一致：96/144 DPI、小图、128×32大图、13×9奇数图、64×48/65×49目标、center原值2/-7、刷新、复用和换绑。原GDI 3890、WIC 4652个144DPI差异像素归零。
- 每后端额外四个透明/外层裁剪场景，合计每后端38场景精确RGB一致，无容差。128次重复重绘的GDI、USER和进程句柄增量为零。
- 两处C++分配故障返回E_OUTOFMEMORY，映射与调用者裁剪恢复；真实超限D3D11纹理创建失败后能正常绘制，资源清理通过。
- ListView四种模板/后端76张截图全部保留完整sample；其中74个完整picture矩形逐RGB核验。缺RGB、缺几何、截短区域、改动非palette像素均被拒绝。
- 根公共Release 94/94步骤，CTest 121/121；205项构建输入未变。实际dist旧34场景通过。公开头/LIB新编动态、链接和renderer三消费者，六进程通过，其中四次真实卸载；WIC原生对象跨DLL卸载后仍可读。
- 402个名称及原ordinal、ABI、无原件导入、无转发检查通过。coverage保持347 implemented、1659 not_implemented。

## 未完成与使用边界

默认图片shape `[57,58,127,123)` 延伸到下一组折叠按钮。默认模板的旧按钮背景仍有GDI 761/WIC 24个灰阶差异像素，当前未修复。比较器检查完整矩形：原件按原件RGB，新库在这两个场景按修改前已接受截图的精确背景基线；图片采样仍要求原件一致。该缺口继续归入44个控件支撑待办。

硬件D2D不可用时返回可诊断失败，不降级到像素不同的软件采样。其他显卡/驱动、设备移除恢复、系统自动DPI和真人交互未验证。六种绘图模式入口尚未实现，后继按 `image-draw-next/contract.md` 的已有合同接续。

全库严格门禁退出1：missing=1604、extra=0、original-ordinal mismatches=0，剩余1659项行为。当前包不能替换完整原库。

## 真实环境验收清单

- [x] 本机真实HWND、GDI+/硬件D2D、显式96/144 DPI完整RGB。
- [x] 透明、裁剪、重绘、故障恢复、引用清理与实际卸载。
- [x] 根公共Release、实际dist、新编公开头/LIB消费者及恢复检查点。
- [ ] 默认模板完整外观、其余绘图模式及其余全库函数。
- [ ] 目标部署机器显卡、系统缩放与真人交互。

[收据](../.scratch/repair-20261204/release-347-image-renderer-r1/receipt.json) · [公共日志](../.scratch/repair-20261204/release-347-image-renderer-r1/public-release.stdout.log) · [新编消费者](../.scratch/repair-20261204/release-347-image-renderer-r1/image-center-public-smoke/package-receipt.json) · [独立审查](../.scratch/repair-20261204/review-image-renderer-final/report.md) · [实现证据](EVIDENCE-XIMAGE-RENDERER.md)
