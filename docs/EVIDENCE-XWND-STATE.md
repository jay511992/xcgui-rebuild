# XWnd_MaxWindow / XWnd_IsMaxWindow / XWnd_SetTop

Task7本批已通过独立审查和正式公共验收，正式223→226、参考实现对照201→204。[实机报告](VERIFICATION-226.md)记录完整回归和实际dist结果。证据目录：`.scratch/repair-20261203/task7-window-state/`。

## 参考实现合同与最小核心依赖

| SDK接口 | 原ordinal / RVA | 实际指令与IAT |
|---|---|---|
| void WINAPI XWnd_MaxWindow(HWINDOW, BOOL) | 1926 / 0x20ffc0 | 非零ShowWindow(3)，零ShowWindow(9)，IAT0x26e630 |
| BOOL WINAPI XWnd_IsMaxWindow(HWINDOW) | 1923 / 0x20b940 | 原样返回IsZoomed，IAT0x26e828 |
| void WINAPI XWnd_SetTop(HWINDOW, BOOL=TRUE) | 1961 / 0x20feb0 | HWND_TOPMOST(-1)/HWND_NOTOPMOST(-2)，其余坐标0，flags0x13，IAT0x26e7b8 |

`selected.json`保留三行完整CSV身份，`original-instructions.json`核对PE目标/ordinal/IAT，`original-*-disassembly.txt`保存真实机器码。参考返回void的两项不按反编译返回值改签名。

参考实现 `sub_180209590` 在 `sub_1801f8050` 注册为消息36（OnGetMinMaxInfo）；构造函数 `sub_1801f7100` 初始化minTrack100、DPI96、lastMonitor0。MonitorFromWindow(DEFAULTTONULL)成功时更新缓存，否则沿用已有缓存；GetMonitorInfo得到工作区，最大位置为work-monitor左上差值，最大尺寸与maxTrack为工作区尺寸。

`original-minmax-disassembly.txt`显示0x209651/0x209675为32位IMUL，随后CVTDQ2PD、DIVSD、CVTTSD2SI。直接WM_GETMINMAXINFO的每轴预期如下；极端值只查询，不实际最大化：

| DPI | 96 | 120 | 144 | 0 | -96 | 1073741824 | 2147483647 |
|---|---|---|---|---|---|---|---|
| minTrack | 100 | 125 | 150 | 0 | -100 | 0 | -1 |

实现通过已有对象表按HWND查找窗口；每窗口保存lastMonitor。`uint32`乘法与`memcpy`恢复有符号结果，double/96后转换范围安全。没有新导出。

参考实现窗口过程 `sub_1800220F0` 默认WM_NCCALCSIZE分支返回768（WVR_REDRAW），保留整个客户区。早期仅补minmax时最小化WM_SIZE仍为0×0，对照参考实现160×28失败；加入普通Create的该分支后完整消息序列相同。CreateEx保持已有原生非客户区行为，单独以WS_OVERLAPPEDWINDOW/WS_EX_CLIENTEDGE与真实STATIC窗口比较outer/client/NCCALCSIZE通过。

## 实机行为与RED/GREEN

实际环境Windows10 19045、MSVC19.44 x64、单显示器1920×1080/工作区1920×1040。程序读取真实MonitorInfo与SM_CXMINIMIZED/SM_CYMINIMIZED，比较器只对这些原生环境值参数化；normal位置80,80,400,280、状态、参考BOOL、消息顺序及minTrack都是固定断言。未删除早期失败的最大化或最小化消息几何。

- `red-accepted223-link.stdout.log`：正式223 LIB三项LNK2019。`minmax-wrap-red.*`：double先乘的错误实现被大DPI用例捕获，进程exit1。
- `package-comparison/comparison.json`：参考实现324checks、实现329checks、包内公共头/LIB重编译消费者329checks，66OBS严格一致，退出0且stderr空。
- 每进程名称调用Max23/Query33/Top17；另原ordinal实际调用Max2/Query1/Top2。覆盖BOOL0/1/2/-1、重复max/restore/top、初始隐藏/显示、直接原生最大/最小/恢复、两窗口独立、工作区/placement/客户区、全部WM_SIZE与owner线程、置顶不移动/缩放/改变可见性/夺焦点、兄弟层级、组合状态、同步恢复及销毁回调。
- `green-ctest.*`：window、DPI、core_messages、window_timers、ABI header、ordinal load、window_state共7项通过。export工具47项、state比较器7项通过；ABI/PE通过，候选导出226、原ordinal一致、普通包不加载参考实现。
- `package-smoke.*`：copied exe真实执行通过。`package-build.*`：公共头和LIB从临时包独立重新编译后执行通过。

复现先运行`build_stage.py`构建本批及关联目标，再运行`verify.py`完成包验收；公共`build.ps1`已接入独立dist smoke和参考实现/构建/包三方比较，由主控运行。

## 资源负结果与验收条件

最初参考实现、实现和纯Win32控制都出现每个激活可见窗口增加一个进程File句柄。`native-resource-objects.log`将新增对象定位为`\Device\NamedPipe\xiaosile\WeaselNamedPipe`；`diag-original-repeated.log`保留参考实现重复三轮增长，`original-resource-red.*`保存参考实现资源失败。不能解释成一次预热或参考实现库自身泄漏。

测试入口仅对自身线程执行ImmDisableIME(0)。纯Win32同样处理后连续三轮句柄89/89/89、USER1/1/1；参考实现和实现各自XC/USER/进程句柄严格恢复，无容差和过滤。普通输入法环境的负结果仍保留。产品构建产物不调用ImmDisableIME，未改变用户输入法或全局环境。CreateEx对照首次加载一个native frame主题资源，测试在基线前只初始化一次相同窗口类别。

## 边界、未测与实机验收清单

参考实现创建样式0x860b0000/ex0x200与实现0x84000000/ex0仍不同，完整记录在ENV；本批比较操作前后所有style位变化与客户区/消息，不宣称完整XCStyle。NULL/伪造/刚销毁句柄在实现侧为void no-op/查询FALSE，参考实现fatal是既有明确差异。

- [x] 同一主机参考实现/实现/公共包真实可见窗口与完整66OBS。
- [x] 工作区与恢复几何、手工DPI96/120/144、极端DPI直接MMI。
- [x] 置顶保焦点、owner消息、重入/销毁、各自严格资源恢复。
- [x] copied exe及独立公共头/LIB消费者。
- [x] 旧window/DPI/message/timer及CreateEx原生客户区边界。
- [x] [独立审查](../.scratch/repair-20261203/task7-window-state-review/review.md)和[公共Release／实际dist验收](../.scratch/repair-20261203/release-226-window-state-r1/receipt.json)完成。

未实测其他OS、多显示器切换/offscreen缓存、自动系统DPI切换、透明shadow/layered/子窗口布局及非0 XCStyle；本批实机结论限于上述style0窗口与显式CreateEx保留边界。完整参考实现初始化样式差异不计作已修复。
