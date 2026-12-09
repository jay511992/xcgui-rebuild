# XC 消息三项：真实窗口与队列证据

`XC_SendMessage`、`XC_PostMessage`、`XC_PostQuitMessage` 已完成独立Win32实现、参考实现对照、独立审查和正式公共包验收。正式交付218→221，参考实现对照196→199；[正式报告](VERIFICATION-221.md)记录实际dist和完整回归。

| API | 导出序号 | 参考实现RVA | 真实共用场景调用数 |
|---|---:|---|---:|
| XC_SendMessage | 388 | 0x17b80 | 6 |
| XC_PostMessage | 383 | 0x17bc0 | 4 |
| XC_PostQuitMessage | 384 | 0x22580 | 4 |

证据目录为 `.scratch/repair-20261203/task7-messages/`。`original-instructions.json` 保存实际入口字节及IAT解析：Send/Post均先call `0x20ac40`，其命名导出确认为 `XWnd_GetHWND`；随后跳至 `USER32.dll!SendMessageW` 的IAT `0x26e858` 和 `USER32.dll!PostMessageW` 的 `0x26e860`。Quit的7字节 `48 ff 25 f1 c1 24 00` 跳至 `USER32.dll!PostQuitMessage` 的IAT `0x26e778`。指令采集和独立加载均核对固定原动态库 SHA256。

## 真实窗口验证的行为

共用 `tests/core_messages_test.cpp` 使用公开SDK、`XWnd_Create(...,0)` 真实窗口和测试自有 Win32 子类；非测试消息仍传给原 WndProc。正常目标静态链接 rebuilt LIB，参考实现目标绝对路径、只读文件固定及SHA256门禁后加载，两个进程不共存两份库。

- 同步发送在返回前完成回调，完整保留 `WPARAM=fedcba9876543210`、`LPARAM=87654321abcdef01`；返回 `f123456789abcdef` 及 `12345678fedcba98` 的64位结果。
- 同线程及跨线程各两次 post 返回TRUE，UI泵启动前无回调；不同payload按入队顺序交付一次，handler均在窗口owner线程执行。
- 工作线程 send 在owner泵执行后返回高位64结果；测试使用event及消息等待，无sleep竞态。
- 嵌套send保留内外返回值；handler调用 `XWnd_DestroyWindow` 后外层send正常返回，HWND已失效。产品入口无跨回调对象锁，也不在回调后解引用窗口对象。测试只在原HWND有效时撤销子类。
- 当前线程quit分别使用0、37、-123456789；`WM_QUIT`、`GetMessage=0`及低32位退出码符合字面量。工作线程-1的quit只影响自己的队列；预期quit均消费，避免污染后续清理。

首次参考实现观察在实现前保存于 `original-observations.stdout.log`，32个检查通过。`red-accepted218-link.stdout.log` 保存同一公开测试链接旧LIB的三个新导入LNK2019。实现后的 `comparison/comparison.json` 中20条OBS完全一致，正常侧39个检查（含7个安全差异检查）通过。

## 无效句柄是有意保留的差异

沿用 `src/window_core.cpp` 已有安全约定：NULL、伪造和本测试销毁后的句柄，send返回0、post返回FALSE且不会形成线程消息。参考实现默认无效窗口路径进入fatal debug；本轮没有把这一参考实现路径纳入等价范围。正常侧3次无效send和3次无效post单独测试，`CALL`计数只记录双方共有的有效场景，`SAFETY`记录明确分离此差异。

## 包与公共接入

`package-comparison/comparison.json` 已验证scratch包消费者：用复制后的公开header/LIB重新编译，共用测试在包目录加载复制构建产物，20条OBS仍完全一致。复制的正常测试程序也通过smoke。包PE检查为221命名导出、1935个当前子集EAT槽、1714零空槽，导出序号无偏差且无转发和参考实现导入；正常exe导入built library。全库2006槽位和36共享地址组仍属于最终合同。

`CMakeLists.txt` 已增加正常及独立参考实现目标；正常测试加入CTest，参考实现按现有较新probe惯例经显式比较器运行。`build.ps1` 已加入包清单、正常消息smoke及参考实现/实现/包对照。比较器拒绝空输出、缺项/重复观察、缺API/零调用、错误序号、失败退出、错误payload或记录顺序；47项直接导出/比较器测试通过。

实机接受清单：

- [x] Windows x64真实会话的参考实现/实现20条观察、回调线程、重入与销毁。
- [x] scratch包header+LIB消费者重编译、复制测试smoke、221个ordinal/name一致。
- [x] 5/5聚焦CTest、47/47直接工具测试、ABI、公共build语法。
- [x] 主控正式公共Release48/48步骤、完整CTest42/42及正式dist smoke，receipt/checkpoint已保存。
- [x] R1六项故障注入均带具体诊断在5.03秒内主动非零退出；修正测试的20OBS、6/4/4、包消费者及针对性CTest通过。
- [x] 修正EXE已更新到正式dist，直接smoke及三方20OBS对照通过；[补充验收与最终检查点](../.scratch/repair-20261203/release-221-messages-r1/receipt.json)已保存。

## R1：失败的工作线程必须有界结束测试进程

证据位于 `.scratch/repair-20261203/task7-messages/r1/`。修改前故障注入证明：Post误变同步send、工作线程quit丢失均超过8秒未退出；sender启动/执行超时、UI泵异常和quit就绪超时均以CRT退出码3结束且丢失具体诊断。

修正后的共用 `run_worker` 捕获观察过程及工作线程异常，先写出并flush `RESULT=FAIL worker=...`；无法安全join时以退出码1结束独立测试进程，跳过持有阻塞工作线程的栈及动态库清理。正常路径等待真实线程句柄至多5000ms，确认线程退出后才join。工作线程GetMessage前确认其队列存在WM_QUIT。直接运行公共测试EXE即可获得这些失败保护。

`r1/green-fault-results.json` 的六项修正后实测为0.019–5.022秒、全部exit1、有明确诊断且未触发外层8秒超时；`r1/red-fault-results.json` 保留修改前结果。全部故障改写仅在scratch测试副本。`r1/comparison/comparison.json` 确认正常20OBS和6/4/4与已接受公共证据逐项相同；实现及包消费者使用已接受公共动态库，针对性CTest1/1通过。可替换EXE和剩余正式dist接受步骤见 `r1/result.json`。

此批未覆盖其他线程同时销毁窗口的竞态、非style0创建策略、XC_RunXCGUI完整循环及其他事件注册分派；这些不计入本次等价结论。
