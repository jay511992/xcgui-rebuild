# 窗口手动 DPI 验收

## 行为范围

新增 `XWnd_GetDPI`、`XWnd_SetDPI`、`XWnd_PointToDPI` 和 `XWnd_RectToDPI`。每个窗口独立保存有符号 DPI。96 DPI 保留原整数；其他值按参考实现分步进行浮点换算。`SetDPI` 改变后续几何调用使用的比例，调用当时保持物理窗口尺寸。`GetRect`、`SetRect`、`GetClientRect`、`ClientToScreen` 和 `ScreenToClient` 的非 96 分支已接入；`SetPosition` 接受物理位置。非 96 下 `ClientToScreen` 写回输出后返回 `FALSE`。[逐接口证据与 RVA](EVIDENCE-XWND-DPI.md)

## 独立核对

开发构建通过 89 项本机检查。审查者在不同进程加载已核对的参考实现和开发 动态库，比较 1128 组 Point/Rect 输入、9 组窗口几何场景，输出相同，数据摘要为 `61320e5d07b4ecf64864ea6f668100a2afb054fde6260ad418a69bd1b08d82dc`。该轮审查还发现测试初稿的期望值、编译头文件和公共构建接入问题。[审查参考记录](../.scratch/xcgui-510b546b/evidence/w1-review.json)

## 真实环境验收

- [x] Windows x64 公共 `build.ps1 -Configuration Release` 退出 0。39/39 步成功，33/33 CTest 通过，68 项构建输入前后哈希一致。DPI 参考实现探针在公共对照步骤单独执行。[完整日志](../.scratch/xcgui-510b546b/w1-release-197-published/release.log) · [逐步退出码](../.scratch/xcgui-510b546b/w1-release-197-published/xcgui-acceptance-steps.json)
- [x] 正式 `dist/x64/xcgui_window_dpi_test.exe` 通过 884 项检查，参考实现通过 883 项检查，854 条观测逐行一致。175 个唯一导出已有参考实现对照，按上一批记录的 2659 条加本批 854 条，合计 3513 条。1128 组独立审查输入另计。[两端参考记录与摘要](../.scratch/xcgui-510b546b/w1-release-197-published/window-dpi-comparison/comparison.json)
- [x] 旧模板 265 检查、XML 2786 检查和正式包 GDI 6732 检查通过。复核参考二进制/LIB、参考头、6449 文件恢复树和受保护的旧测试源码。[历史基线复核](../.scratch/xcgui-510b546b/w1-release-197-published/protected-after.log)
- [x] 共 29 件交付，正式 动态库 SHA-256 `b10d7a302861ad3c3b0a50cfb7e179ad1b96c8c3947fbaa82066a927dbbf2cda`。新增 DPI EXE SHA-256 `e61630e2f3056f6944a0b804d15b12a75017f939915ac565a7a146e0b7f55e30`。[交付清单与哈希](../.scratch/xcgui-510b546b/w1-release-197-published/artifacts.json)
- [ ] 全库门禁退出 1。197/2006 名称和槽位，缺 1809 项，多余 0，197 个原序号不匹配。覆盖台账为 197 已实现、1809 待实现。[严格门禁输出](../.scratch/xcgui-510b546b/w1-release-197-published/full-gate.log) · [覆盖台账](COVERAGE.md)

复验该发布批次可使用会话 scratch 的 `w1-release.ps1 -RunId w1-release-<新编号>`。协调器分别保留公共构建和全库门禁的退出码，最终返回严格门禁的退出码。前两次协调器预检分别因带方括号的日志路径和历史快照的 scratch 范围停止，均发生在启动公共构建之前。上述结果来自 `w1-release-197-published` 的完整运行。

## 仍待实现或验证

自动 DPI 开关、创建时继承父窗 DPI、显示器切换和启用自动 DPI 后的 `WM_DPICHANGED` 单独待实现。透明窗口、阴影、可见窗口的自动重绘脏区，以及默认浮点环境以外的异常处理不在本次等价范围。参考实现对无效句柄与实现端的保护行为存在差异。尚未验证强制非 1 成功 BOOL、并发销毁、其他系统版本。

同批五组 GDI+ 绘制实验已在参考实现和系统 native GDI+ 完成。普通窗口的独立 HDC 能绘出不透明像素，半透明与偏移结果均已留存。17 个候选 GDI+ 实现导出的进度单独记录。[实验报告](../.scratch/xcgui-510b546b/gdiplus-matrix/REPORT.md)
