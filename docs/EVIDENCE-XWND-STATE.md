# XWnd_MaxWindow / XWnd_IsMaxWindow / XWnd_SetTop

三项入口通过专项验证和正式验收，覆盖从 223 增至 226，对照从 201 增至 204。见[实机报告](VERIFICATION-226.md)。

## 参考实现合同与最小核心依赖

| 接口 | 序号 | 系统行为 |
|---|---:|---|
| `void WINAPI XWnd_MaxWindow(HWINDOW, BOOL)` | 1926 | 非零调用 `ShowWindow(3)`，零调用 `ShowWindow(9)`。 |
| `BOOL WINAPI XWnd_IsMaxWindow(HWINDOW)` | 1923 | 原样返回 `IsZoomed`。 |
| `void WINAPI XWnd_SetTop(HWINDOW, BOOL=TRUE)` | 1961 | 使用 `HWND_TOPMOST` 或 `HWND_NOTOPMOST`，不改变位置、尺寸或焦点。 |

`WM_GETMINMAXINFO` 的初始最小尺寸为 100，DPI 为 96。查询显示器成功后更新缓存，失败时保留缓存。最大化位置是工作区相对显示器左上的偏移；最大尺寸和最大跟踪尺寸取工作区尺寸。最小尺寸先以 32 位整数乘 DPI，再除以 96 并向零截断。极端 DPI 只查询，不实际最大化：

| DPI | 96 | 120 | 144 | 0 | -96 | 1073741824 | 2147483647 |
|---|---|---|---|---|---|---|---|
| minTrack | 100 | 125 | 150 | 0 | -100 | 0 | -1 |

实现通过已有对象表按HWND查找窗口；每窗口保存lastMonitor。`uint32`乘法与`memcpy`恢复有符号结果，double/96后转换范围安全。没有新导出。

`XWnd_Create` 的普通窗口保留整个客户区。修正前最小化报告 0×0，对照为 160×28；修正后完整消息序列一致。`XWnd_CreateEx` 保留原生非客户区行为，经带 `WS_OVERLAPPEDWINDOW` 和 `WS_EX_CLIENTEDGE` 的系统窗口对照。

## 实机行为与RED/GREEN

实际环境Windows10 19045、MSVC19.44 x64、单显示器1920×1080/工作区1920×1040。程序读取真实MonitorInfo与SM_CXMINIMIZED/SM_CYMINIMIZED，比较器只对这些原生环境值参数化；normal位置80,80,400,280、状态、参考BOOL、消息顺序及minTrack都是固定断言。未删除早期失败的最大化或最小化消息几何。

- 更新前的导入库缺三个入口，链接报 `LNK2019`；误用双精度先乘的实现也被大 DPI 场景拒绝。
- 对照通过 324 项检查，常规消费者和用包内头文件、导入库新编的消费者各通过 329 项，66 条观察完全一致。
- 每进程名称调用Max23/Query33/Top17；另原ordinal实际调用Max2/Query1/Top2。覆盖BOOL0/1/2/-1、重复max/restore/top、初始隐藏/显示、直接原生最大/最小/恢复、两窗口独立、工作区/placement/客户区、全部WM_SIZE与owner线程、置顶不移动/缩放/改变可见性/夺焦点、兄弟层级、组合状态、同步恢复及销毁回调。
- 7 项 CTest、47 项导出工具测试、7 项窗口状态比较器测试均通过。该批 226 项名称和序号一致，普通包不依赖对照模块。
- 从实际包执行冒烟程序，并用随包头文件和导入库新编、运行消费者，均通过。

在应用中复核最大化、恢复和置顶时，请使用目标 Windows 版本和显示器配置。当前[公开构建](../README.md#构建并试用)只执行装载和链接冒烟。

## 资源负结果与验收条件

早期运行中，两侧及纯 Win32 控制都观察到每激活一个可见窗口，进程多一个输入法管道句柄。普通输入法环境的增长确实存在，不归为库自身泄漏。

测试入口仅对自身线程执行ImmDisableIME(0)。纯Win32同样处理后连续三轮句柄89/89/89、USER1/1/1；参考实现和实现各自XC/USER/进程句柄严格恢复，无容差和过滤。普通输入法环境的负结果仍保留。产品构建产物不调用ImmDisableIME，未改变用户输入法或全局环境。CreateEx对照首次加载一个native frame主题资源，测试在基线前只初始化一次相同窗口类别。

## 边界、未测与实机验收清单

参考实现创建样式0x860b0000/ex0x200与实现0x84000000/ex0仍不同，完整记录在ENV；本批比较操作前后所有style位变化与客户区/消息，不宣称完整XCStyle。NULL/伪造/刚销毁句柄在实现侧为void no-op/查询FALSE，参考实现fatal是既有明确差异。

- [x] 同一主机参考实现/实现/公共包真实可见窗口与完整66OBS。
- [x] 工作区与恢复几何、手工DPI96/120/144、极端DPI直接MMI。
- [x] 置顶保焦点、owner消息、重入/销毁、各自严格资源恢复。
- [x] copied exe及独立公共头/LIB消费者。
- [x] 旧window/DPI/message/timer及CreateEx原生客户区边界。
- [x] 独立审查和公共Release／实际dist验收完成。

未实测其他OS、多显示器切换/offscreen缓存、自动系统DPI切换、透明shadow/layered/子窗口布局及非0 XCStyle；本批实机结论限于上述style0窗口与显式CreateEx保留边界。完整参考实现初始化样式差异不计作已修复。
