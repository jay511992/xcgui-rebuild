# 226 项正式公共包验收 · 2026-12-03

当前正式交付 **226/2006（11.27%），剩余1780**。本批完成W03的 `XWnd_MaxWindow`、`XWnd_IsMaxWindow`、`XWnd_SetTop`，52项公共验收要求完成（含覆盖台账补验）、CTest 44/44通过，参考实现对照集合204。226项原序号全部匹配；严格全库门禁仍退出1，缺少1780项。

正式覆盖223→226，剩余1783→1780，参考实现对照201→204。交付位于 `dist/x64/`，包含动态库、匹配LIB、公共头和测试程序。Task6保持4/5步骤，GetOffsetWnd待核定，未公开ABI获准0/236；本批三项均有SDK声明。Task7已验收W02消息三项、W03计时器两项和窗口状态三项；W02规划余46项、W03规划余104项，其他小批及Task8仍待推进。

三项入口采用SDK声明和原序号：`XWnd_MaxWindow=1926`、`XWnd_IsMaxWindow=1923`、`XWnd_SetTop=1961`。最大化／还原调用原生ShowWindow，查询保留IsZoomed参考BOOL，置顶使用TOPMOST／NOTOPMOST且保持位置、大小和激活状态。

已验证：参考实现、实现和公开头/LIB重编译包消费者的66条观察一致；按名称分别调用23、33、17次，按序号另调用2、1、2次。覆盖BOOL 0/1/2/-1、重复操作、最大化／最小化后的还原、调用方直接ShowWindow、outer/client/placement几何、WM_SIZE尺寸与线程、窗口间隔离、置顶焦点与可见性、兄弟窗口层级、同步重入和回调销毁。参考实现324项、实现和包消费者329项检查通过。

本批同时修复实际窗口过程的两个依赖：WM_GETMINMAXINFO按当前显示器工作区最大化，并按窗口DPI计算默认最小跟踪尺寸；WM_NCCALCSIZE保留普通无边框窗口最小化后的客户区。原先实现最大化使用整屏1920×1080，修正后与本机参考实现工作区1920×1040相同。最小尺寸按参考实现先做32位乘法回绕，再除96，DPI96/120/144/0/-96/1073741824/2147483647分别得到100/125/150/0/-100/0/-1。CreateEx的原生非客户区合同另经真实STATIC窗口对照验证。

资源清理的验收条件是测试线程禁用IME：两端XC、USER及进程句柄严格回到各自基线。普通输入法环境下，参考实现每轮新增8个进程句柄；纯Win32对照复现，新增File对象指向本机WeaselNamedPipe。线程内ImmDisableIME(0)后，纯Win32三轮计数89/89/89，参考实现与实现也恢复。产品不修改输入法设置，普通IME环境的负结果保留在本批证据中。

行为差异：普通style0窗口初始style/exstyle仍是参考实现0x860b0000/0x200、实现0x84000000/0；本批完整比较操作导致的位变化和几何，未把这项既有差异计为等价。无效XCGUI窗口句柄沿用安全no-op/FALSE，与参考实现致命错误路径不同。

未验证：其他Windows版本、多显示器切换与离屏缓存分支、自动系统DPI、layered/shadow/子窗口布局、非0 XCStyle及跨线程同时销毁。当前实测环境为Windows10 19045、单显示器1920×1080／工作区1920×1040，实际最大化使用手动库DPI96/120/144；其他DPI值仅直接验证尺寸消息计算。GetOffsetWnd继续待核定，Task6保持4/5、未公开ABI获准0/236。

公共运行先完成51项，末项覆盖检查因新增接口缺少参考实现对照说明而退出1。生成器已补齐说明，台账生成与检查两步补验通过；最终完成52项公共验收要求。初始失败与补验分别保留，产品和实际包未改变，44项CTest及实机证据继续适用。

| 公共验收 | 结果 |
|---|---:|
| 公共验收要求（含两步补验） | 52项完成 |
| CTest | 44/44 |
| 已交付名称／原ordinal差异 | 226／0 |
| 导出base／槽位／零洞 | 36／1935／1709 |
| 严格全库门禁 | exit1，缺1780 |

实机验收清单：

- [x] Windows x64干净Release构建、完整CTest和既有回归通过，覆盖台账补验通过。
- [x] 三项SDK入口在隔离参考实现与实现进程中实际调用，可见窗口状态与消息行为对照通过。
- [x] 实际dist运行、公共头/LIB消费者及三方对照通过。
- [x] 独立审查、原ordinal、名称、覆盖台账与保护门禁通过。
- [ ] GetOffsetWnd类型核定、其他Task7子批及全库2006项／36组地址别名验收。

[实现与参考实现合同](../.scratch/repair-20261203/task7-window-state/report.md) · [独立审查](../.scratch/repair-20261203/task7-window-state-review/review.md) · [审查接收](../.scratch/repair-20261203/task7-window-state-review-acceptance.json) · [正式包验收](../.scratch/repair-20261203/release-226-window-state-r1/receipt.json) · [公共命令](../.scratch/repair-20261203/release-226-window-state/xcgui-acceptance-steps.json) · [补验命令](../.scratch/repair-20261203/release-226-window-state-r1/commands.json) · [产物清单](../.scratch/repair-20261203/release-226-window-state-r1/artifacts.json)。

前一正式包见[223项报告](VERIFICATION-223.md)。
