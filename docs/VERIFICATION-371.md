# 371项正式验收：图片槽替换与引用寿命

当前公共包验收 **371/2006 个行为入口，剩余1635项行为未完成**。PE导出426项，其中55项仍待补完整行为，另有1580项尚未导出。公共Release 134/134步骤、433/433 CTest聚合通过（429项复用、4项修复补验）；实际dist 34场景及ImgFrame_Attach新编消费者通过，原ordinal零差异。

`ImgFrame_Attach@22`已加入[实际动态库/导入库和公共头](../dist/x64/)，声明为：

```cpp
void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image);
```

调用者提供可读写的8字节图片槽。完整64位句柄值相同时直接返回；值不同时，先释放旧的有效frame并清空槽，再验证新frame、保存完整句柄并增加引用。注册表查找使用低32位，因此高位不同但指向同一对象的别名仍受先释放再查找的顺序影响。

## 已验证行为

- GDI+/WIC各31个输入、共62个参考实现进程：空槽、同值、失效值、错误类型、refs0、auto-destroy关闭和高位别名。
- 独立与共享source的两frame替换；外部持有native时，frame释放后的对象身份和全部3×2像素保持正确。
- 名称和ordinal22调用、公头/LIB链接调用、槽前后护栏、完整64位存储及引用计数。
- 参考实现固定版本<reference-version>；未公开ABI门禁核定本入口，完整入口指令与SDK void尾调用者保存在[ABI证据](abi-evidence/image-frame-attach/)。

初版探针的资源比较失败：候选USER计数先后增加1和2。分阶段的零Attach与最小对照显示，GDI+默认后台线程会在基线记录后创建通知窗口和临时资源，单次预热或关闭IME均不足以稳定基线。本批沿用既有资源回归的调用者同步通知环境，参考实现、候选与实际包使用同一前提；每场景registry/GDI/USER增量保持零，测试自己的NotificationUnhook/Shutdown及零残留Hook窗口也由比较器核验。[诊断与初始失败](../.scratch/repair-20261204/image-frame-attach/evidence/)保留，生产入口没有为此引入等待或资源容差。

## 实际包与回归

| 验收项 | 结果 |
|---|---|
| 公共Release | 134/134逻辑步骤；四项已审查构建输入增量，补验期间327项输入保持不变 |
| 完整CTest | 433/433聚合通过：429项参考通过证据＋4项修复后补验 |
| 新编公开消费者 | dynamic/linked × GDI+/WIC，124个隔离进程 |
| 逐阶段观测 | 5284项，slot、类型、引用、native身份及完整像素与参考实现一致 |
| 动态卸载 | 62次真实卸载 |
| ABI与台账 | 426导出、371行为、55已导出待行为、349参考实现对照；原ordinal零差异 |

既有图片对象、adapter持有/销毁、文件输入与绘制套件纳入公共验收。原34场景smoke通过；历史图片包继续按各自已接受的比较范围验证。

根Release初次CTest为431/433：完整Python工具套在60.03秒超时，WIC renderer的128次paint后process-handle增量为6（GDI/USER均0）。115个此前公共步骤及全部实际包通过，327项构建输入未变化。[初始失败和全部CTest记录](../.scratch/repair-20261204/release-371-image-frame-attach-r1/root-failure-r1/)已保留。

修复仅涉及测试与接线：完整331项工具套的独立超时改为180秒，ordinal仍为60秒；renderer使用固定128次预热、128次稳定性检查，再保留原128次测量。两段GDI、USER、进程句柄均严格零增量，两个真实Event泄漏负例分别被拒绝。native renderer的两个完整创建/绘制/释放周期，以及实现库三个完整加载/初始化/绘制/退出/卸载周期，资源计数均精确恢复。38画面完整RGB和全部旧观测保持原值。

正式根重新编译两个受影响测试，更新dist probe与fixture，并完成四项受影响CTest、两后端delivery以及三个新编公头/LIB消费者的六进程验收。其余429项使用同版未受影响的参考通过证据，全部433项逐项列在[聚合收据](../.scratch/repair-20261204/release-371-image-frame-attach-r1/ctest-acceptance.json)。随后完成18个此前未执行的公共步骤；初次失败记录保持原样。

资源结论限定于上述初始化前提和释放周期。旧失败中+6句柄的具体身份无法追溯。参考实现重复卸载后的总句柄仍有214→217反例：新增两项Theme Section及一项EtwRegistration，均在第二次LoadLibraryW返回时出现，早于初始化和绘制；内部持有归属未核定。因此保留参考实现完整进程生命周期的负结果，不把它写成通过；实现库的精确恢复要求保持不变。[修复与反例证据](../.scratch/repair-20261204/attach-root-repair/report.md)及[独立增量审查](../.scratch/repair-20261204/review-attach-root-repair/report.md)。

## 真实环境验收清单

- [x] Windows 10 x64，10.0.19045，AMD64；MSVC/C++17与Python3.14.8。
- [x] 真实GDI+和WIC后端，各31个参考实现输入；完整3×2 native像素及共享source/外持native寿命。
- [x] 实际`dist/x64`公头/LIB新编dynamic与linked消费者，名称和原ordinal22调用、槽护栏及完整64位句柄。
- [x] 场景资源回归零、测试同步通知的完整清理、正常销毁与动态真卸载。
- [x] 完整CTest逐项聚合、旧图片及文件输入包、原34场景smoke、覆盖台账及严格全库剩余项检查。正式运行目录为`.scratch/repair-20261204/release-371-image-frame-attach-r1/`。

## 未验证行为与剩余项

NULL或不可写slot不属于本入口的调用前提。其他OS及本批输入之外的使用方式未验证；上述结论限定于记录中的真实环境。

`XDraw_GetOffsetWnd`的返回类型和完整ABI仍未核定。私有字体File/Mem/Res为下一批；普通`XImage_LoadFile@955`的SVG分支及ZIP来源仍待完成。44个ListView支撑入口与11个Table绑定/销毁入口仍待完整行为，既有ListView滚动条长度反例保留在[363报告](VERIFICATION-363.md)。

严格全库门禁退出1：1580项尚未导出、1635项行为待完成，extra=0、export-ordinal mismatches=0。

## 收据与恢复位置

- [正式收据](../.scratch/repair-20261204/release-371-image-frame-attach-r1/receipt.json)、[公共步骤](../.scratch/repair-20261204/release-371-image-frame-attach-r1/xcgui-acceptance-steps.json)、[运行摘要](../.scratch/repair-20261204/release-371-image-frame-attach-r1/summary.json)。
- [同次独立审查](../.scratch/repair-20261204/review-image-frame-attach/report.md)、[候选报告](../.scratch/repair-20261204/image-frame-attach/report.md)、[逐入口证据](EVIDENCE-IMAGE-FRAME-ATTACH.md)。
- [采用记录](../.scratch/repair-20261204/image-frame-attach-integration/adopted.json)、[采用前备份](../.scratch/repair-20261204/image-frame-attach-integration/root-before/)、[正式源码、ABI证据与实际包恢复点](../.scratch/repair-20261204/release-371-image-frame-attach-r1/accepted-checkpoint/)。
- [剩余函数清单](../.scratch/repair-20261204/pending-functions.csv)。
