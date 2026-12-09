# 六项XImage绘制模式已由native路径真实消费

Frame保存独立模式和signed边距，经ListView/type63进入GDI+或硬件D2D。六项已正式验收：353行为/408导出/55待行为。根公共Release 105步骤、132项CTest全部通过，211项构建输入未变；实际dist消费者20进程、388BMP、32,984,500 RGB像素零差异及10次真卸载。[正式报告](VERIFICATION-353.md)与[收据](../.scratch/repair-20261204/release-353-image-draw-modes-r1/receipt.json)记录最终结果。本批R1/R2修复证据位于`.scratch/repair-20261204/image-draw-modes/`。

| API | 原ordinal | 十套候选实际调用次数 |
|---|---:|---:|
| `XImage_GetDrawType` | 943 | 814 |
| `XImage_IsAdaptive` | 951 | 752 |
| `XImage_IsStretch` | 953 | 752 |
| `XImage_IsTile` | 954 | 752 |
| `XImage_SetDrawType` | 981 | 416 |
| `XImage_SetDrawTypeAdaptive` | 982 | 106 |

通用setter接受0/1/3/4/5，在六状态下拒绝-1/2/6/INT_MIN/INT_MAX并保原状态、center及refs。专用setter保存四signed int并设2；predicate只对1/2/3为真，type5不是IsAdaptive；同source新frame独立。

六模式覆盖96/144DPI、原点16/17、零/负/混合/源边界/超源/不对称边距、alpha、外层clip、真实4×3与65×49目标、刷新/复用/换绑。default保留DrawNaturalImage，fixed_ratio只缩小；GDI+/D2D各自九宫格和tile差异保留。HDRAW绝对端点round后减rounded画布原点；GDI+独立canvas平移截断与局部clip由奇数原点固定参考实现判别，见review-repairs.md。

最终候选194BMP/16,492,250 RGB像素全0；实际包公开头/LIB新编dynamic/linked两消费者20进程388BMP/32,984,500像素全0、10真卸载。完整client固定mask逐像素RGB零容差比较；只按冻结参考实现geometry排除group header和活动scrollbar，与参考实现/候选颜色无关；完整picture最后强制纳入。覆盖ListView内容、外层clip及picture外绘制。 比较器拒绝黑/灰/白及有色越界、单通道、缩geometry和伪造状态/卸载；审查黑点精确拒绝，八张参考实现反例由每个包消费者分别闭合。

fixture参考实现来自旧174张、审查8张及本修复新controls12张。新参考实现仅两个固定gate隔离进程；其余BMP复用。历史候选174/包348BMP按修正mask离线重读全0。参考实现来源为isolated original；全部fixture保留完整client RGB，不以候选像素回填。

每次capture核native全图与frame/source引用，128次模式切换资源增量0；WIC持有native跨卸载可读、最终Release0。旧119CTest/214工具收据复用；修复后8条受影响回归通过，包括自然尺寸38/后端、center和六模式分配/硬件失败恢复。supplement的small-*实际64×48，4×3/65×49由geometry明确RefreshData并断言。

入口：`report.json`、`review-repairs.json`、`evidence/repair-modes-r3/receipt.json`、`evidence/repair-package-r3/package-receipt.json`、`evidence/repair-counterexamples-closed.json`及`verification-commands.json`。CMake/build.ps1接线两后端五suite：legacy/supplement/geometry/origin/origin-controls；包消费者动态累计真实结果。

本机Windows10 19045 x64、MSVC19.44.35227、SDK10.0.26100.0、GDI+与硬件D2D、96/144手动DPI。跨GPU/驱动/DPI和真人前台使用未验证。signed边距未穷尽int全域；故障实测为分配和surface/texture创建。XDraw_ImageSuper、scale/rotate/split/透明色及组合属后继合同。
