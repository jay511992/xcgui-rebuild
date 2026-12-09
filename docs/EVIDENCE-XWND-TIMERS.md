# 窗口计时器：两项原生 API 的真实消息证据

`XWnd_SetTimer`（1958）与 `XWnd_KillTimer`（1924）已通过专项实测、独立审查和正式公共验收。正式交付221→223，原件对照199→201；[实机报告](VERIFICATION-223.md)记录实际dist及完整回归。

所有本批证据位于 `.scratch/repair-20261203/task7-timers/`，完整计划身份在 `selected.json`。实现为 `src/window_timers.cpp`，共用消费者为 `tests/window_timers_test.cpp`，严格比较入口为 `tools/compare_window_timers_oracle.py`。

## 原件指令与 ABI

`original-disassembly.txt` 来自真实原 DLL 的 MSVC dumpbin 反汇编；`original-instructions.json` 保存入口字节、PE 导出身份及解析后的 IAT。原件固定身份为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。

| API | RVA | 关键指令 | 最终调用 |
|---|---|---|---|
| XWnd_SetTimer | 0x2103e0 | `mov esi,edx` 零扩展ID；`mov edi,r8d`保存UINT周期；`mov r8d,edi`传周期；`xor r9d,r9d`传空回调 | IAT 0x26e6c0 → USER32.dll!SetTimer |
| XWnd_KillTimer | 0x2104d0 | `mov edi,edx` 零扩展ID；`mov rdx,rdi`传ID | IAT 0x26e6c8 → USER32.dll!KillTimer |

两个入口读取原件窗口对象偏移0xd0的 HWND。Set 尾跳本身保留 Win32 UINT_PTR 返回；SDK 明确为 UINT，消费者使用低32位，重建显式转换为 UINT。Kill 保持 BOOL 返回。公共头与官方 SDK 的签名检查、fixture 编译期类型断言均通过。伪代码仅作辅证。

## 原件与重建相同的13条观察

正常 fixture 静态链接公开 rebuilt LIB。原件 fixture 没有重建静态导入，打开原 DLL 的只读固定句柄，经身份门禁后绝对路径加载；进程内从不共存两份库。双方使用 style0 真实 HWND 和测试自有 WndProc 子类，实际消费 WM_TIMER。所有记录逐条检查 owner线程、所属HWND、完整WPARAM ID及空TIMERPROC；不比较原始句柄、线程号、精确时间或不确定tick数量。

- 普通ID42返回42；ID0返回1，实际消息ID仍为0；0x80000001和0xffffffff保持完整UINT值。四个ID均真实交付并成功取消。
- 同一窗口ID77由60000ms改为20ms，在3000ms宽松deadline内交付；一次取消终止后续生成。
- 两个窗口的ID101彼此独立，同窗口ID102并存；取消第一个窗口ID101，另外两个计时器继续交付。
- 使用 `PeekMessage(PM_NOREMOVE)` 促成一个到期WM_TIMER，取消后仍可取出并交付该消息；消费完已有消息后再观察无新消息。没有将 KillTimer 误表述为清空消息队列。
- 不存在ID与二次取消均返回FALSE；WndProc中取消返回TRUE且无新消息。
- WndProc中销毁窗口后HWND失效，另一1000ms计时器到期后也无新消息；所有计时器工作结束，XC、USER对象和进程句柄计数恢复到预热后的基线。

首轮合同证据 `original-observations.stdout.log` 为45检查、13条OBS，真实调用Set13/Kill12。`red-accepted221-link.stdout.log` 保存当前正式221 LIB对同一fixture的两个LNK2019。主控已接受这份合同/RED基线。

`comparison/comparison.json` 及 `package-comparison/comparison.json` 通过：原件、重建、临时包13条OBS逐项一致，2个API均真实调用。包内公开header/LIB重新编译 `package/timer_consumer.exe` 后加载包DLL；复制的正常测试EXE也已smoke通过。正常侧实测52检查，含7个安全差异检查；检查数可随真实tick数变化，比较器只比较稳定语义。

## 有意差异与未测范围

沿用重建窗口API已有安全约定：NULL、伪造和测试中刚销毁的窗口句柄返回0/FALSE，并确认没有形成线程timer。原件无效窗口会进入fatal debug路径，该路径不纳入等价结论，正常侧以独立SAFETY记录呈现。

本批没有验证跨线程同时销毁/重建窗口的竞态、非style0创建策略、完整 `XC_RunXCGUI` 循环、事件注册分派、计时器精度/极端周期或长时压力；它们不在这13条语义等价的结论内。

## 有界失败与公共接入

fixture无需工作线程。所有消息泵/到期等待设定deadline；消息风暴的单次drain最多1000ms。`faults/results.json` 的四项scratch故障注入分别在3.025s（无交付）、3.744s（不替换）、4.357s（无销毁回调）、1.013s（消息风暴）主动exit1并给出具体诊断，均未触发外层10s超时。故障改写只存在于scratch副本。

比较器要求固定完整观察、顺序、两项调用数、名称/原序号、独立原件身份和唯一PASS；拒绝空输出、骨架观察、缺项/重复、错误返回/线程/队列/清理及非零退出。

`CMakeLists.txt` 增加正常与原件目标；正常目标进入CTest。`build.ps1` 接入正常包清单、包smoke及原件/重建/包比较。catalog、coverage生成分类、精确序号表和对应工具测试已同步为候选223/201。正式dist与coverage已由公共验收更新，50/50步骤、43/43 CTest通过。

真实环境接受清单：

- [x] Windows x64真实会话原件/重建/包的13OBS与Set13/Kill12。
- [x] 包内头文件/LIB消费者重编译、复制测试EXE smoke、无原库依赖。
- [x] 定向Release构建、5/5聚焦CTest、47/47导出/既有消息工具测试、7/7计时器比较器测试。
- [x] SDK ABI；223精确命名导出，base36、1935 EAT槽、1712零空槽；公共build语法。
- [x] 四项故障注入主动诊断/非零退出；句柄恢复。
- [x] 主控接收[独立审查](../.scratch/repair-20261203/task7-timers-review/review.md)。
- [x] 公共Release、实际dist smoke、coverage与主文档完成；[正式验收](../.scratch/repair-20261203/release-223-timers/receipt.json)。
