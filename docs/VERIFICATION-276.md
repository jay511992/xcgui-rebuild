# 276项公共包验收 · 2026-12-04

此276项包通过公共验收，但随后独立审查发现CreateEx外部窗口类销毁回归，当前待修复。另将XAdTable_Sort完整入口延期至W11控件绑定/同步闭合，修正后的正式目标为275项、剩余1731。以下保留276候选的实际运行证据，不作为最终稳定交付结论。

公共Release 56/56步骤、49/49 CTest通过，106个构建输入在执行期间未变。276个名称及其原ordinal均正确，无转发和原动态库依赖；PE base36、1935个槽位，其中1659个零洞。严格全库门禁仍退出1，缺1730项；原序号差异0。[公共验收记录](../.scratch/repair-20261204/release-276-foundation/receipt.json)

新增适配器包含XAd生命周期5项、Map文本6项、Table列/行/文本/整数/浮点/类型/排序28项。参考实现和正式包299条数据观察、40组排序向量一致；实际调用全部39项并校验原ordinal，完成对象销毁和真实动态库卸载。参考实现排序参考使用真实ListBox绑定；实现的UI绑定/通知与显示同步仍由W11实现。[逐项合同](EVIDENCE-XAD-DATA.md)

新增窗口包含Center、CenterEx、AdjustInScreen、GetCursorPos、CloseWindow、SetMinimumSize、EnableLimitWindowSize、GetCursor、SetCursor、SetCursorSys、EnableDragFiles。103条参考实现/实现/正式包观察一致，验证可见窗口和父子窗口定位、工作区/整屏、手动DPI、最小尺寸、光标消费与所有权、HDROP和关闭销毁。此前状态66条与DPI854条对照继续通过。[逐项合同](EVIDENCE-XWND-OPS.md)

在公共验收之外，从实际 `dist/x64` 的公开头与LIB重新编译两个消费者，复制同一正式动态库运行通过。适配器消费者含固定1500次对象创建/销毁，当前1701项检查；附加模块枚举数量随本机模块加载变化。窗口消费者调用全部11项，创建可见窗口并关闭回收。[独立包消费者](../.scratch/repair-20261204/package-consumer/receipt.json)

本批还修复公共PE测试夹具的容量和旧数量常量：完整2006项原导出表曾使名称/序号表覆盖，修复后48项工具测试通过。业务集合继续按参考导出表逐项验证，零洞不会计入完成数。

未完成行为与继续条件：

- `XWnd_EnableMaxWindow`需要标题命中、创建样式和元素事件消费者；`XWnd_SetWindowPos`需要脏区登记后的内部定时器、消息和绘制链。两项继续留在待办。
- 适配器图片项待真实图片生命周期，12个未公开Table别名待ABI门禁；真实控件绑定和UI同步待W11。退出时仍活对象、并发适配器访问、非有限浮点排序、超长SetColumn token未验证。
- 窗口自动DPI、多屏、其他XCStyle/阴影/元素命中、模态/跨线程、自定义外部WNDPROC原生销毁及人工Explorer跨完整性拖放未验证。
- Task6的GetOffsetWnd仍缺权威返回ABI/实际调用方，保持4/5；全库236项未公开ABI尚未获准。其他SDK工作流继续。

真实环境验收清单：

- [x] Windows x64干净Release、56项公共步骤、49项CTest、既有回归。
- [x] 新增50项逐API实际调用、隔离参考实现对照、原ordinal/ABI/PE和覆盖检查。
- [x] 实际dist加载/调用/销毁/卸载，以及公开头/LIB重新编译消费者。
- [ ] 独立审查结论接收和发现的问题闭环。
- [ ] 剩余1730项、全库2006槽位与36组地址别名关系。

源码与包检查点在[accepted-checkpoint](../.scratch/repair-20261204/release-276-foundation/accepted-checkpoint/)。下一组24个图片源/图片帧候选按[图片基础计划](superpowers/plans/2026-12-04-image-foundation.md)在独立目录实现。
