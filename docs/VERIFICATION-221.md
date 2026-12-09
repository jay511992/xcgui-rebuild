# 221 项正式公共包验收 · 2026-12-03

当前正式交付 **221/2006（11.02%），剩余1785**。本批完成W02的 `XC_SendMessage`、`XC_PostMessage`、`XC_PostQuitMessage`，公共Release 48/48步骤、CTest 42/42通过，参考实现对照集合199。221项原序号全部匹配；严格全库门禁仍退出1，缺少1785项。

正式覆盖218→221，剩余1788→1785，参考实现对照196→199。交付为 `dist/x64/` 的动态库、匹配LIB、公共头和与当前源码对应的测试程序。Task6保持4/5步骤，GetOffsetWnd待核定，未公开ABI获准0/236；本批三项均有SDK声明。Task7首个消息小批已完成设计、参考实现合同、实现、独立审查与公共包验收；其他小批及Task8仍待推进。

三个入口采用SDK签名，原序号分别为 `XC_SendMessage=388`、`XC_PostMessage=383`、`XC_PostQuitMessage=384`。Send/Post复用现有 `XWnd_GetHWND`，调用实际Win32窗口；Quit向调用线程投递 `WM_QUIT`。

参考实现与实现的20条公共行为观测一致，三个入口分别执行6、4、4次。测试核验完整64位 `WPARAM/LPARAM/LRESULT`：负返回位模式 `f123456789abcdef` 和正返回 `12345678fedcba98` 不截断。Post在消息泵消费前不执行回调，同一线程和跨线程的两条消息按FIFO顺序各处理一次；跨线程Send阻塞至窗口所属线程处理结束。嵌套Send和回调中销毁窗口均返回预期值，消息入口在回调后不访问已销毁对象。

退出消息覆盖0、37、-123456789及工作线程-1，`GetMessage`返回0，退出码的32位模式准确。工作线程退出不产生UI线程退出消息。正常调用侧通过公共头和匹配LIB链接；临时包另完成基于包内头/LIB重新编译消费者并实际执行，正式dist再由公共入口运行。

已验证：真实窗口消息发送和入队、64位参数/返回、UI线程归属、异步顺序、回调重入与销毁、线程局部退出码、三个名称及原序号、同候选包消费者和正式包运行。

行为差异：NULL、伪造或已销毁的XCGUI句柄沿用现有安全策略，Send返回0，Post返回FALSE且不产生线程消息；参考实现默认走致命错误路径。这部分只在实现侧验证，不属于参考实现等价结论。

未验证：并发销毁与发送之间的任意竞争、其他Windows版本，以及完整 `XC_RunXCGUI`、`XC_CallUiThread`、自动退出、动画/事件回调注册体系。后续W02子批分别补齐这些接口与生命周期合同；本批不改变GetOffsetWnd待核定状态。

| 公共验收 | 结果 |
|---|---:|
| Release步骤 | 48/48 |
| CTest | 42/42 |
| 已交付名称／原ordinal差异 | 221／0 |
| 导出base／槽位／零洞 | 36／1935／1714 |
| 严格全库门禁 | exit1，缺1785 |

既有GDI/GDI+、字体、DPI、动画、坐标与颜色填充、真实动态库卸载和模板/XML回归均由同一公共入口检查。审查后仅修正消息测试的有界失败退出；最终测试重新构建进入dist，并通过针对性CTest及参考实现／实现／包对照。完整42项结果适用于未变产品；最终源码与包保存于补充验收的 `accepted-checkpoint/`。

证据：[参考实现合同与实现](../.scratch/repair-20261203/task7-messages/task-7-report.md) · [独立审查](../.scratch/repair-20261203/task7-messages-review/review.md) · [审查问题接收](../.scratch/repair-20261203/task7-messages-review-acceptance.json) · [最终包验收记录](../.scratch/repair-20261203/release-221-messages-r1/receipt.json) · [公共命令](../.scratch/repair-20261203/release-221-messages/xcgui-acceptance-steps.json) · [最终包清单](../.scratch/repair-20261203/release-221-messages-r1/artifacts.json)。

实机验收清单：

- [x] Windows x64干净Release构建、完整CTest、源码ABI与参考实现保护通过。
- [x] 三项SDK接口在隔离参考实现和实现进程实际调用，对照行为及返回结果一致。
- [x] 正式dist的消息测试经匹配公共头/LIB加载实现动态库，完成真实窗口/消息队列检查。
- [x] 原序号、名称、正式覆盖台账及旧回归通过。
- [x] 消息测试失败路径经故障注入证明有界、带诊断退出，修正后的实际dist路径验证通过。
- [ ] GetOffsetWnd类型资料、W02其余接口、其他波次和完整2006项／36组地址别名验收。

前一正式包见[218项报告](VERIFICATION-218.md)，本批具体已验证及未验证范围见上文与[消息接口证据](EVIDENCE-XC-MESSAGES.md)。
