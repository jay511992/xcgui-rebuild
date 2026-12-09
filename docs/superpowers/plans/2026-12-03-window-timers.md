# Window Timers Implementation Plan

> 执行方式：唯一实现者使用 executing-plans/TDD 直接完成；不派子代理。独立审查与公共验收由主控负责。

**Goal:** 实现窗口 Set/KillTimer 两项原生语义并给出可审查专项证据。

**Architecture:** 公共 SDK → XWnd_GetHWND → USER32；无独立调度器。真实窗口共用 fixture 对照参考实现与实现。

**Tech Stack:** 现有 MSVC x64、VS CMake、Python314 标准库、Win32。

**Spec:** `docs/superpowers/specs/2026-12-03-window-timers-design.md`

## Global Constraints

- 仅1958 XWnd_SetTimer、1924 XWnd_KillTimer；不依赖 GetOffsetWnd。
- 参考实现/SDK/recovered 只读；无网络、安装、Git、子代理；不运行全公共 build 或改正式 dist/coverage/主文档。
- 先 baseline 备份；progress.md 为进度记录；qiandao cyber 硬停。
- 所有等待有限 deadline；禁止 NULL HWND 误建线程 timer。

## Review Focus

1. 已测 ID0 返回1、实际消息ID0；返回值和消息ID分别检查，不能将返回值用作消息ID。
2. 0x80000001 / 0xffffffff 完整 UINT 位模式与 owner/HWND 验证，防止符号扩展。
3. Kill 不移除已生成消息：fixture 区分已排队与后续新消息。
4. 回调取消/销毁后不再访问内部对象；所有泵有上限，失败独立进程非零退出。
5. 公共头/LIB、真实 PE 序号、临时包重编译必须接通；空观察或漏调不得 PASS。

## Task 1：合同与 RED

**Interfaces:**
- Consumes: 公共头既有 `HWND WINAPI XWnd_GetHWND(HWINDOW hWindow)`；style0窗口创建/销毁以及 `XC_GetHandleCount`。
- Produces: `selected.json` 的完整计划身份、`original-instructions.json` 的入口/IAT证据、同一fixture的参考实现13OBS和当前221 LIB的两符号链接RED。

- [x] 完整读取 brief；activity/progress；备份已有文件并保存完整 selected.json。
- [x] 解析参考实现入口指令、IAT 和 SDK UINT/BOOL ABI，保存身份门禁证据。
- [x] 新建 `tests/window_timers_test.cpp`：覆盖上述五项和双窗口/多ID/替换/清理。
- [x] 编译隔离参考实现 probe 并固定观测；当前221 LIB链接同 fixture 得到两个 LNK2019。

基线采集命令（已完成且主控已接受，不重复运行；仅适用于正式包仍为221时）：

```powershell
& 'C:/Program Files/Python314/python.exe' -B '.scratch/repair-20261203/task7-timers/initial_checks.py'; exit $LASTEXITCODE
```

Expected: 参考实现45checks/13OBS，Set13/Kill12；旧包链接非零，含 `__imp_XWnd_SetTimer` / `__imp_XWnd_KillTimer` 两个LNK2019；脚本验证预期RED后返回0。日志为 `original-observations.stdout.log` 和 `red-accepted221-link.stdout.log`。

## Task 2：最小实现与专项 GREEN

**Interfaces:**
- Consumes: `HWND WINAPI XWnd_GetHWND(HWINDOW hWindow)`，SDK的UINT/BOOL/WinAPI类型及Task1的13OBS。
- Produces: `UINT WINAPI XWnd_SetTimer(HWINDOW hWindow, UINT nIDEvent, UINT uElapse)`（原序号1958）。
- Produces: `BOOL WINAPI XWnd_KillTimer(HWINDOW hWindow, UINT nIDEvent)`（原序号1924）。
- Produces: `xcgui_window_timers_test` / `xcgui_window_timers_original_probe` 和 `compare_window_timers_oracle.py`；比较器接收 `--oracle`、`--rebuilt`、`--reference-binary`、`--evidence-dir`、可选 `--package-smoke`。

- [x] 新建 `src/window_timers.cpp`，更新 def/CMake。
- [x] 新建严格 `tools/compare_window_timers_oracle.py` 与工具回归；先记录比较器缺失的RED，再实现并验证拒绝空观察等场景GREEN。
- [x] 更新 catalog、coverage 分类逻辑、序号表/测试及 build.ps1 的正常包/比较入口。
- [x] 独立 scratch Release 构建目标；参考实现/实现对照、ABI、PE、必要工具测试。
- [x] 从临时包公开头/LIB重编译消费者并运行真实三方比较；故障注入验证泵的超时诊断。

专项GREEN完整脚本（只写本批scratch，不发布正式包）：

```powershell
& 'C:/Program Files/Python314/python.exe' -B '.scratch/repair-20261203/task7-timers/verify.py'; exit $LASTEXITCODE
```

Expected: 定向Release成功；13OBS三方一致；5/5 CTest、47/47导出工具、7/7 timer工具；223精确原序号；包消费者重新编译并smoke。完成证据见 `package-comparison/comparison.json`。故障注入脚本为 `.scratch/repair-20261203/task7-timers/fault_checks.py`，4/4已通过；不因文档补齐重跑。

仅运行已有真实产物的三方比较：

```powershell
& 'C:/Program Files/Python314/python.exe' -B 'tools/compare_window_timers_oracle.py' --oracle '.scratch/repair-20261203/task7-timers/build/Release/xcgui_window_timers_original_probe.exe' --rebuilt '.scratch/repair-20261203/task7-timers/build/Release/xcgui_window_timers_test.exe' --reference-binary '../XCGUI' --evidence-dir '.scratch/repair-20261203/task7-timers/package-comparison' --package-smoke '.scratch/repair-20261203/task7-timers/package/timer_consumer.exe'; exit $LASTEXITCODE
```

Expected: `PASS window timers`，`observation_count=13`、`compared_api_count=2`、`package_smoke=true`。

## Task 3：交付与主控接受

**Interfaces:**
- Consumes: 通过专项验收的候选源码、baseline、patch、manifest和机器可读comparison。
- Produces: 主控可独立审查的 `report.md` / `delivery.json`，标明 `live_writes_finished=true`；主控负责正式公共Release。

- [x] `docs/EVIDENCE-XWND-TIMERS.md` 记录已测、未测、有意差异和实机清单。
- [x] 保存 changes.patch、changed-files.json、report.md、delivery.json；更新进度并冻结写入。
- [x] 主控接收独立审查，具体结论见正式报告。
- [x] 主控全公共Release、实际dist和正式coverage/主文档已验收。

公共入口（主控在已有MSVC/CMake/Python环境执行，本实现者未执行）：

```powershell
& './build.ps1' -Configuration Release; exit $LASTEXITCODE
```

该入口包含新timer正常包smoke、显式三方比较、全部CTest及后续正式coverage生成；主控既有发布脚本也可调用此入口。正式发布后消费者smoke入口为 `dist/x64/xcgui_window_timers_test.exe`。

## 正式验收完成

正式221→223、参考实现对照199→201；公共Release 50/50、CTest 43/43通过。参考实现/实现/实际dist的13条观察一致。[正式报告](../../VERIFICATION-223.md) · [验收与检查点](../../../.scratch/repair-20261203/release-223-timers/receipt.json)。
