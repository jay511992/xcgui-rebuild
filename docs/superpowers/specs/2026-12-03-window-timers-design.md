# 窗口计时器：复用真实 HWND 的原生计时器

本批只实现 SDK 的 `UINT WINAPI XWnd_SetTimer(HWINDOW, UINT, UINT)`（1958）和 `BOOL WINAPI XWnd_KillTimer(HWINDOW, UINT)`（1924）。两个 API 属于 W03/SDK_signature，不依赖 GetOffsetWnd。用户已授权设计、实现和专项实测；主控独立审查后负责公共发布。

## 方案与合同

采用 `XWnd_GetHWND` 解析后直接调用 `::SetTimer(hwnd, id, elapse, nullptr)` / `::KillTimer(hwnd, id)`。独立 `src/window_timers.cpp` 避免扩大窗口核心修改。自建调度器会改变 WM_TIMER、ID 替换和窗口销毁行为，因此不采用。

实际参考实现反汇编保存在 `.scratch/repair-20261203/task7-timers/original-disassembly.txt`：Set 的 `mov esi,edx` 和 `mov edi,r8d` 保留 UINT 位模式并零扩展，`xor r9d,r9d` 表示空 TIMERPROC；Kill 的 `mov edi,edx` 零扩展 ID。两者从对象偏移 0xd0 取得 HWND，再尾跳 USER32 IAT；PE 导入表已确认 SetTimer 为0x26e6c0，KillTimer为0x26e6c8。Set 尾跳本身返回 UINT_PTR，公开 SDK 的消费者只读取 UINT/EAX；实现显式转 UINT。Kill 沿用 BOOL/EAX。

参考实现真实进程已固定有效窗口行为：ID0 返回1、交付消息ID0；0x80000001和0xffffffff返回并交付完整UINT位模式；不存在/二次取消返回FALSE。NULL、伪造和销毁后句柄沿用当前实现安全差异：返回 0/FALSE，不允许 NULL HWND 创建线程 timer。实现不持有跨 Win32 调用的内部锁，也不在调用后读取窗口对象。

## 测试与边界

共用 `tests/window_timers_test.cpp` 经公共头编译，正常进程链接 rebuilt LIB；参考实现进程只读固定并核对原 动态库 身份后按绝对路径加载。style0 窗口采用测试自有 WndProc 子类，记录真实 WM_TIMER 的 HWND、完整 WPARAM ID、owner 线程。

验证普通/0/高位 ID；同 ID 从 60 秒替换为短周期并在宽松 deadline 内收到；双窗口同 ID 独立；不同 ID 并存；先保留一个已生成的 WM_TIMER，再取消并消费已有消息，随后证明没有新消息；不存在/二次取消；回调内取消、回调内销毁；XC、USER 和进程句柄恢复。消息泵及等待有有限 deadline，失败明确非零退出。无工作线程，因此无 join 依赖。

比较稳定语义，不比较参考 HWND/线程号、精确时间或不确定 tick 数量。比较器必须验证完整观察、两项真实调用数、原序号、独立参考实现身份和唯一 PASS。临时 package 复制公开头/LIB/动态库，重新编译同一消费者并 smoke。

## 文件与验收

新增实现、fixture、严格比较器及其工具回归、专项证据文档。修改 `CMakeLists.txt`、`build.ps1`、`src/exports.def`、catalog/coverage 生成逻辑及现有序号表/测试；所有已有文件先备份到任务 `baseline/`。不更新正式 dist/coverage 或主文档。RED 必须是当前221包无法链接两个导入；GREEN 只运行专项构建、对应 CTest、ABI、精确 PE、必要工具测试和真实三方比较。

候选目标为223/oracle201。独立审查和全公共 Release 验收由主控执行；本批证据不自动成为正式发布。
