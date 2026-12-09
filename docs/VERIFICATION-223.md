# 223 项正式公共包验收 · 2026-12-03

当前正式交付 **223/2006（11.12%），剩余1783**。本批完成W03的 `XWnd_SetTimer`、`XWnd_KillTimer`，公共Release 50/50步骤、CTest 43/43通过，参考实现对照集合201。223项原序号全部匹配；严格全库门禁仍退出1，缺少1783项。

正式覆盖221→223，剩余1785→1783，参考实现对照199→201。交付为 `dist/x64/` 的动态库、匹配LIB、公共头和测试程序。Task6保持4/5步骤，GetOffsetWnd待核定，未公开ABI获准0/236；本批两项均有SDK声明。Task7已验收W02消息三项和W03原生计时器两项；W02规划余46项、W03规划余107项，其他小批及Task8仍待推进。

两个入口使用已有SDK签名和原序号：`XWnd_SetTimer=1958`、`XWnd_KillTimer=1924`。实现复用 `XWnd_GetHWND` 后调用 Win32 `SetTimer`／`KillTimer`，Set返回按SDK保留UINT的32位值。

已验证：style0真实窗口实际消费 `WM_TIMER`，参考实现、实现及包中13条稳定观察一致；每侧Set调用13次、Kill调用12次。ID42、0、0x80000001、0xffffffff均收到所属窗口和线程的消息；本机ID0返回1、消息ID仍为0。相同ID长周期替换为短周期有效；不同窗口相同ID以及同窗口不同ID相互独立。

取消后已生成的消息仍能取出并交付，随后不再产生新消息；不存在或二次取消返回FALSE。回调内取消、回调内销毁窗口均通过，窗口销毁后另一个尚未到期的计时器不再交付。XC、USER对象和进程句柄计数恢复至预热后的基线。

测试通过公共头和匹配LIB调用，包内头/LIB另行重编译消费者并实际运行。四项故障注入证明无交付、替换失败、销毁回调缺失和消息风暴均能在1.013–4.357秒内给出具体诊断并退出1。正常52项、参考实现45项是一次运行的检查数；真实tick数变化可使检查数变化，比较采用13条稳定语义。

行为差异：NULL、伪造和测试中刚销毁的XCGUI窗口句柄沿用安全返回0/FALSE，并确认不会创建线程计时器；参考实现无效句柄进入致命错误路径，这部分不计参考实现等价。

未验证：跨线程并发销毁竞争、非style0窗口策略、完整 `XC_RunXCGUI`／事件注册分派、极端周期、精确计时、长时压力和其他Windows版本；后续按各自生命周期及系统支持范围验收。GetOffsetWnd仍需匹配<reference-version>的权威类型或真实getter调用方，Task6保持4/5、未公开ABI获准0/236。

| 公共验收 | 结果 |
|---|---:|
| Release步骤 | 50/50 |
| CTest | 43/43 |
| 已交付名称／原ordinal差异 | 223／0 |
| 导出base／槽位／零洞 | 36／1935／1712 |
| 严格全库门禁 | exit1，缺1783 |

实机验收清单：

- [x] Windows x64公共干净Release、完整CTest和既有回归通过。
- [x] 两项SDK入口在隔离参考实现与实现进程中真实调用，消息队列行为与返回结果对照通过。
- [x] 实际dist计时器测试运行，公共头/LIB消费者和正式包对照通过。
- [x] 原ordinal、名称、正式覆盖台账和保护门禁通过。
- [ ] GetOffsetWnd类型核定、其他Task7子批和全库2006项／36组地址别名验收。

[参考实现合同与实现](../.scratch/repair-20261203/task7-timers/report.md) · [独立审查](../.scratch/repair-20261203/task7-timers-review/review.md) · [审查接收](../.scratch/repair-20261203/task7-timers-review-acceptance.json) · [正式包验收](../.scratch/repair-20261203/release-223-timers/receipt.json) · [公共命令](../.scratch/repair-20261203/release-223-timers/xcgui-acceptance-steps.json) · [产物清单](../.scratch/repair-20261203/release-223-timers/artifacts.json)。

前一正式包见[221项报告](VERIFICATION-221.md)。
