# 文件图标提取的两个入口已验收

当前公共包验收 **357/2006 个行为入口，剩余1649项行为未完成**。PE导出412项，其中55项仍待补完整行为，另有1594项尚未导出。公共Release 123/123步骤、150/150 CTest通过；实际dist 34场景及图标提取新编消费者通过，原ordinal零差异。

正式包为`dist/x64/`。本批完成`XImgSrc_LoadFromExtractIcon@1000`和`XImage_LoadFromExtractIcon@959`，保留`HIMAGE WINAPI(const wchar_t*)`签名，分别创建图片源和持有图片源的frame。

## 已验证

受控ICO及多图标组EXE/动态库与参考实现对照通过。本机多尺寸ICO选出32×32图标，多组模块选出ID5；完整native像素分别按GDI+与WIC实际行为核对，包含混合alpha、AND mask及全零alpha。来源标签为NULL。文件成功加载后改名并删除，图片仍能读取和绘制。

两入口各自在96/144DPI通过真实type63绘制、刷新、替换及跨父viewport裁剪。固定完整client比较保留整个picture及滚动条重叠区，RGB容差为0。实际包直接运行6进程，公开头/LIB新编dynamic和linked消费者运行12进程；合计18进程、216张截图、18,432,684个RGB像素零差异，12次动态真卸载。WIC的caller引用可跨库卸载读取，最终Release为0。

临时HICON由新入口持有并回收，既有FromHICON入口保持调用者所有权。1550项故障检查包含14个C++分配故障点、384次source/frame登记失败、640次无效输入及128次native转换失败；registry、进程句柄、GDI和USER对象精确恢复。native失败通过关闭后端后提取有效HICON触发，只验证清理，不声明after-exit为参考实现公开用法。具体范围见[逐API证据](EVIDENCE-XIMAGE-EXTRACT-ICON.md)。

根公共Release 123/123步骤、150/150 CTest通过，240项构建输入运行期间未变。原有34场景实际包、adaptive及六种绘制模式回归通过，412个名称及原ordinal准确、ABI及无参考实现依赖/转发检查通过。恢复副本位于本次验收目录的`accepted-checkpoint/`。

## 未验证与真实环境验收清单

已验证本机Windows10 19045 x64、MSVC19.44.35227、Windows SDK10.0.26100.0，真实GDI+/硬件D2D及手动96/144DPI。其他GPU/驱动、系统自动DPI和真人前台使用待目标环境验收。

系统非零失败哨兵1已由代码拒绝；本机受控输入未触发该返回值，其分支仅静态核查。既有卸载测试的4MiB上限约束活跃堆分配，驱动和非堆内存上限未验证，说明见[355资源测量合同](VERIFICATION-355.md)。

- [x] 两入口、ICO/多图标组模块、完整native像素及文件删除后的使用。
- [x] 两后端、两DPI、真实父clip与完整RGB，公开包新编消费者和真卸载。
- [x] 根公共Release、ABI/ordinal、覆盖台账和恢复点。
- [ ] 目标部署机器和真人前台使用。
- [ ] 剩余1649项行为：55项已导出待补、1594项尚未导出。

默认模板折叠按钮背景仍有GDI761/WIC24个历史灰阶差异，44个ListView支撑及11个Table绑定/销毁入口继续待补。严格全库门禁退出1：`missing=1594; extra=0; export-ordinal mismatches=0`。

[正式收据](../.scratch/repair-20261204/release-357-image-extract-icon-r1/receipt.json) · [独立审查](../.scratch/repair-20261204/review-image-extract-icon/report.md) · [候选证据](../.scratch/repair-20261204/image-extract-icon/report.md) · [续作检查点](../.scratch/repair-20261204/progress.md)
