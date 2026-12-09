# 359项正式验收：尺寸、等分及22个像素差异修复

当前公共包验收 **359/2006 个行为入口，剩余1647项行为未完成**。PE导出414项，其中55项仍待补完整行为，另有1592项尚未导出。公共Release 126/126步骤、165/165 CTest通过；实际dist 34场景及尺寸/等分新编消费者通过，原ordinal零差异。

`XImage_SetScaleSize@984`、`XImage_SetSplitEqual@985` 已纳入正式交付，两个入口沿公开SDK的 `void WINAPI` 签名及原ordinal。交付位于 [dist/x64](../dist/x64/)，包含 [DLL](../dist/x64/XCGUI_rebuilt.dll)、[LIB](../dist/x64/XCGUI_rebuilt.lib)与配套公共头。完整2006项重建仍在继续。

## 22个差异场景已在正式包闭合

原完整矩阵中20个GDI、2个WIC失败case，现在均通过根包dynamic与linked两类消费者。修复包括：

- GDI自然尺寸图片在局部画布保留浮点坐标及picture裁剪，再按整数坐标传送，消除144DPI奇数原点的边缘丢失。
- stretch/fixed-ratio的near-size条件成立时，目标宽高采用完整native图片尺寸。
- GDI ListView content背景二次传送分别取整源inset与目标位置，使透明图片下的父裁剪底边与原件一致。

比较继续使用固定几何范围，包含完整picture及其与滚动条重叠部分，RGB容差为0。早期失败记录保留，逐case闭合映射位于[正式收据](../.scratch/repair-20261204/release-359-image-size-split-r1/receipt.json)的 `closed_cases`。

## 已验证行为与实际包

| 验收项 | 正式结果 |
|---|---|
| 公共Release | 126/126步骤退出0；256项构建输入在运行期间不变 |
| 完整CTest | 165/165通过 |
| 本批根包新编消费者 | dynamic/linked × GDI+/WIC，共1028个隔离进程 |
| 图片对照 | 1804张BMP，154,992,152个固定范围RGB像素，0差异 |
| 生命周期 | 514次真实动态卸载；state/empty均通过 |
| 父裁剪 | 16组可见tile/非零边距mode5的full/clip配对，图像像素确实越过父viewport并被裁去 |
| ModifyData | 48组count2重算，main尺寸4×5→5×7→4×5；两个修改入口后均绘制main/peer，peer保持13×11 |
| 原ordinal与行为台账 | 414导出、359行为、55已导出待行为、337原件对照；ordinal差异0 |

ScaleSize保存signed原值，有source、type非0且两个尺寸均正时覆盖frame有效尺寸。SplitEqual只接受 `0 <= index < count`，无效组合保留旧值。source完整尺寸、分片源矩形和frame有效尺寸独立；共享source更新后getter及renderer重新消费。详见[逐API证据](EVIDENCE-XIMAGE-SIZE-SPLIT.md)。

根实际包的旧六模式回归完成20进程/388BMP/32,984,500像素，adaptive完成16/440/37,508,176，ExtractIcon完成12/144/12,288,456，均零差异；center/natural六进程及原有34场景smoke通过。

GDI natural真实 `CreateCompatibleBitmap` 失败返回 `E_OUTOFMEMORY`，96/144DPI下caller像素、复杂clip、完整映射及source恢复，随后正常绘制成功，clip外改变0。资源计数在同步GDI+通知及一次纯native相同clip/map画布初始化之后逐调用精确相等，保留HBITMAP的拒错控制有效。首次系统初始化增长和中间失败记录保留于[候选报告](../.scratch/repair-20261204/image-size-split/report.md)。

## 真实环境验收清单

- [x] Windows 10 Pro x64，10.0.19045，GUI session1。
- [x] MSVC19.44.35227.0、Windows SDK10.0.26100.0、Release/C++17/W4/WX，VS内置CMake及Python3.14。
- [x] GDI+与WIC/D3D11硬件设备/D2D；手动96/144DPI，原点16/17。
- [x] 实际DLL、LIB、公共头及fixture来自根公共构建；消费者使用该包重新编译并执行。

## 未验证行为与剩余项

其它Windows/显示驱动、自动跨屏DPI切换与signed极值的窗口绘制未验证。INT_MIN/MAX只完成状态/getter验收。系统枚举包含RTX3060Ti驱动32.0.16.1047，未单独查询D3D实际选中adapter身份。原生故障检查覆盖真实bitmap拒绝及既有D2D失败恢复，未逐一注入所有Win32/GDI+内部分配点。

默认模板折叠按钮背景仍保留GDI 761/WIC 24个历史灰阶差异像素；44个ListView支撑入口及11个Table绑定/销毁入口仍待完整行为。严格全库门禁退出1：1592项尚未导出、1647项行为待完成，extra=0、original-ordinal mismatches=0。

## 收据与恢复位置

- [公共步骤及退出码](../.scratch/repair-20261204/release-359-image-size-split-r1/xcgui-acceptance-steps.json)、[公共运行摘要](../.scratch/repair-20261204/release-359-image-size-split-r1/summary.json)。
- [实际根包1028进程收据](../.scratch/repair-20261204/release-359-image-size-split-r1/image-size-split-public-evidence/package-receipt.json)、[正式验收收据](../.scratch/repair-20261204/release-359-image-size-split-r1/receipt.json)。
- [独立审查](../.scratch/repair-20261204/review-image-size-split/report.md)、[采用记录](../.scratch/repair-20261204/image-size-split-integration/adopted.json)。
- [正式源码与实际包恢复点](../.scratch/repair-20261204/release-359-image-size-split-r1/accepted-checkpoint/)、[采用前文件备份](../.scratch/repair-20261204/image-size-split-integration/root-before/)。
- [剩余函数清单](../.scratch/repair-20261204/pending-functions.csv)、[本批已完成计划](superpowers/plans/2026-12-06-image-size-split.md)。
