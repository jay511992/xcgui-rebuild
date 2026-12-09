# W02 三项消息入口设计

本轮按 `task7-messages/task-7-brief.md` 已授权范围实现 `XC_SendMessage`、`XC_PostMessage`、`XC_PostQuitMessage`，让现有真实窗口可通过公开 SDK 同步发送、异步入队及退出调用线程队列。

## 参考实现证据先于实现

独立 SHA256 门禁进程在真实 `XWnd_Create(..., style=0)` 窗口上完成全部共用测试，`original-observations.stdout.log` 为参考记录。Send/Post 的 RVA `0x17b80/0x17bc0` 先调用 `XWnd_GetHWND`，再跳到 USER32 的 `SendMessageW/PostMessageW`；Quit 的 `0x22580` 直接跳转 `PostQuitMessage`。逐字节证据及 IAT 解析见 `original-instructions.json`。

## 方案与接口

采用 `src/core_messages.cpp` 中三个薄入口。复用 `HWND WINAPI XWnd_GetHWND(HWINDOW)`，有效窗口直接调用 Win32。消息分派、队列顺序及 UI 线程归属由真实 HWND 决定；发送前后均不持有产品对象锁，回调后不再读取对象。不增加内部 dispatcher、共享状态或消息循环。

- `LRESULT WINAPI XC_SendMessage(HWINDOW, UINT, WPARAM, LPARAM)`：返回完整指针宽度的 Win32 结果。
- `BOOL WINAPI XC_PostMessage(HWINDOW, UINT, WPARAM, LPARAM)`：返回实际入队 BOOL。
- `void WINAPI XC_PostQuitMessage(int)`：调用当前线程 `PostQuitMessage`。

另一种自建消息队列方案会改变线程、回调重入和系统队列行为，且参考实现没有该结构，因此不采用。仅添加函数指针桩不能满足公开 LIB、真实窗口和生命周期合同。

## 明确差异与边界

复用已存在的无效窗口安全策略：NULL、伪造及销毁后句柄的 send 返回0、post 返回FALSE且不入队。参考实现默认无效句柄走 fatal debug 路径；本轮保留现有差异，仅在实现侧测试，不纳入参考实现等价。GetOffsetWnd、自动 DPI、XC_RunXCGUI、动画生命周期及其他注册事件机制不属于此批。

## 接受条件

真实 HWND 子类化只消费专用 WM_APP 范围，其他消息交给原 WndProc。同步、正负高位64返回值、完整 WPARAM/LPARAM、异步不立即回调及顺序/仅一次、跨线程 owner 回调、嵌套发送、handler销毁均通过字面量断言。Quit 验证0、37、-123456789及工作线程-1的32位 exit bits与 GetMessage=0；工作线程退出不能污染 UI 队列。子类清理只在原 HWND 仍有效时进行。

比较器拒绝缺少任何 API、观察、序号或成功判定的输出。三个名字/导出序号同时核验。主控负责最终干净公共 build、全 CTest、dist smoke和正式台账；本轮提供候选221/oracle199及聚焦 evidence。
