# 窗口最大化、查询与置顶设计

目标是补齐 SDK 的 `void XWnd_MaxWindow(HWINDOW, BOOL)` @1926、`BOOL XWnd_IsMaxWindow(HWINDOW)` @1923、`void XWnd_SetTop(HWINDOW, BOOL=TRUE)` @1961，并在隔离参考实现和真实窗口中比较调用者可见行为。正式基线223/oracle201；三项全部验收才形成候选226/oracle204。

## 方案

选择 `src/window_state.cpp` 通过已有 `XWnd_GetHWND` 取得 HWND，直接调用 Win32。MaxWindow 非零对应 SW_MAXIMIZE，零对应 SW_RESTORE；查询返回未经规范化的 IsZoomed；SetTop 非零为 HWND_TOPMOST，零为 HWND_NOTOPMOST，flags=0x13。无需共享状态或缓存。另一方案把状态存入 WindowObject，会漏掉调用者直接 ShowWindow 的变化，也不能解决真实窗口布局依赖，因此不用。

参考实现指令、IAT、SDK与隔离探针共同固定合同。NULL/伪造/已销毁句柄沿用现有实现侧安全差异，void无操作、查询FALSE；参考实现fatal不参与等价比较。

## 已发现的窗口核心依赖

本机 Win10 19045 的参考实现 style0 窗口初始 style=0x860b0000/exstyle=0x200，实现为0x84000000/0。最初参考实现最大化客户区1920×1040，实现原生 ShowWindow 为1920×1080；参考实现 WM_GETMINMAXINFO 返回工作区和手工DPI96/120/144下100/125/150最小跟踪尺寸，实现为全屏与2。主控随后明确授权补齐实际WndProc/window_core最小依赖，保留CreateEx与现有客户区合同，不重做XCStyle。

最终方案在 `src/window_core.h` 提供内部 `ApplyWindowMinMax(HWND, MINMAXINFO*)` 与 `UsesBorderlessWindowClient(HWND)`，由 `src/init_core.cpp` 注册的真实窗口过程调用。通过现有对象枚举查找HWND，保留参考实现最近有效HMONITOR缓存，不增加第二份注册表。构造默认minTrack100，参考实现32位IMUL先回绕，再有符号转double/96并向零截断；用uint32乘法和memcpy保留这些位，不引入signed overflow。直接消息测试覆盖96/120/144/0/-96/0x40000000/INT_MAX。

参考实现WndProc RVA0x220f0在默认非layered、无子窗口路径对WM_NCCALCSIZE返回WVR_REDRAW，不裁客户区。遗漏此分支使最小化WM_SIZE变为0×0；加入后与参考实现160×28一致。该分支只应用普通XWnd_Create，CreateEx保持原来的DefWindowProc客户区策略，用WS_OVERLAPPEDWINDOW/WS_EX_CLIENTEDGE与真实STATIC窗口比较回归。创建样式差异仍作为明确环境事实记录，状态操作必须保留全部无关位；不宣称完整XCStyle或非客户区实现。

资源验收线程调用ImmDisableIME(0)：最小纯原生对照证明本机输入法每个可见窗口保留一个WeaselNamedPipe句柄；关闭仅测试线程IME后参考实现和实现均严格回基线。产品代码不改变IME。原环境负结果独立保存，不用归一化资源计数。

## 测试与交付

同一公共头消费者分别链接实现LIB、按SHA门禁动态载入参考实现、从临时包重编译。真实消息队列、owner线程、BOOL0/1/2/-1、重复操作、手工DPI96/120/144、直接ShowWindow最大/最小/还原、窗口独立、置顶不改变可见性/尺寸/焦点、兄弟层级、同步重入/销毁、资源归零均进入断言或完整OBS比较。只操作自有窗口，消息循环有限deadline。

公共集成增加CMake测试、dist smoke和三方比较步骤、原ordinal、catalog与coverage生成规则；不运行全公共Release、不写正式coverage。参考实现布局差异不能通过删断言或忽略字段通过。主控负责独立review、公共验收及主文档。交付patch、文件清单、日志、结构化summary/delivery及live_writes_finished。

专项结果：参考实现324checks，实现/公共头LIB重编译消费者329checks，66OBS逐项相同；7项旧关联与新增CTest通过。候选226/oracle204，正式仍223/oracle201。多显示器切换、offscreen cache分支、其他OS及自动系统DPI变更未实测。
