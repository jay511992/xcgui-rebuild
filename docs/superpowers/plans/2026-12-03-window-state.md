# Window state Implementation Plan

> 执行：唯一实现者采用 executing-plans；不派子代理。用户已授权直接实施。

**Goal:** 完成三项原生窗口状态接口及必要窗口消息修复，通过参考实现对照和正式包验收。
**Architecture:** XWnd_GetHWND + Win32；共享C++真实窗口fixture、独立参考实现进程、严格OBS比较器。
**Tech Stack:** MSVC x64 / CMake / Python314 / Win32。
**Spec:** docs/superpowers/specs/2026-12-03-window-state-design.md。

## 约束与复核重点

参考实现/SDK/recovered只读；修改已有文件先baseline备份；禁止全公共build与正式coverage生成；现正式223/oracle201。

1. IsMaxWindow raw BOOL必须等于真实IsZoomed，包括外部ShowWindow与最小化。
2. 最大化与还原的style/placement/客户区/外框/WM_SIZE不得掩盖参考实现依赖差异。
3. SetTop的0/1/2/-1、隐藏/可见、NOACTIVATE及兄弟层级。
4. 同步窗口消息重入/销毁后不再访问失效对象，资源回基线。
5. 原ordinal逐项调用、无参考实现普通包、缺OBS/缺调用/非零退出必须拒绝。

## Interfaces

- Consumes: `HWND WINAPI XWnd_GetHWND(HWINDOW)` 与现有对象表，普通窗口的手工DPI字段和原生MonitorInfo。
- Produces: `void WINAPI XWnd_MaxWindow(HWINDOW, BOOL)`、`BOOL WINAPI XWnd_IsMaxWindow(HWINDOW)`、`void WINAPI XWnd_SetTop(HWINDOW, BOOL)`，原ordinal1926/1923/1961。
- Internal: `bool xcgui::ApplyWindowMinMax(HWND, MINMAXINFO*)` 与 `bool xcgui::UsesBorderlessWindowClient(HWND)`；由实际XCGUI窗口过程调用，声明在 `src/window_core.h`，实现由窗口对象核心拥有。
- Verification: 公共头/LIB消费者 `xcgui_window_state_test` 与隔离参考实现probe；比较器参数 `--oracle`、`--rebuilt`、`--reference-binary`、`--evidence-dir`、`--package-smoke`，要求完整66OBS及逐项调用记录。

## 实施

- [x] Create `.scratch/repair-20261203/task7-window-state/selected.json`、参考实现指令与隔离早期探针；登记真实窗口核心依赖。
- [x] Create `tests/window_state_test.cpp`、`tools/compare_window_state_oracle.py`、`tests/test_window_state_comparator.py`、字面参考实现fixture：66OBS完整比较，7项比较器故障测试。
- [x] RED：`python -B .scratch/repair-20261203/task7-window-state/initial_checks.py`。隔离参考实现PASS，正式223 LIB因三项LNK2019失败；另保存minmax-wrap-red实际数值断言失败与原IME资源负结果。
- [x] Create `src/window_state.cpp`：上述精确签名与Win32参数。Modify `src/exports.def`、`CMakeLists.txt`。
- [x] 主控授权扩展：Create `src/window_core.h`，Modify `src/window_core.cpp` / `src/init_core.cpp`。补齐参考实现WM_GETMINMAXINFO与普通Create的WM_NCCALCSIZE；测试signed32 minTrack、真实工作区、完整WM_SIZE，以及CreateEx原生客户区边界。
- [x] Modify `build.ps1`（copied dist smoke+三方比较）、`tools/api_catalog.py`、`tools/generate_coverage.py`、`tests/ordinal_load_test.cpp`、`tests/test_export_contract.py`。计数明确为候选。
- [x] GREEN：`python -B .scratch/repair-20261203/task7-window-state/build_stage.py` 专项构建；`python -B .scratch/repair-20261203/task7-window-state/verify.py` 完成工具、7项关联CTest、copied smoke、公共头LIB重编译及三方比较。参考实现324、实现/包329checks，66OBS相同。限定线程IME禁用，原负结果和纯原生归因保留。
- [x] Create `docs/EVIDENCE-XWND-STATE.md`、本目录report/changes.patch/changed-files.json/delivery.json；冻结写入。
- [x] 主控接收独立审查。
- [x] 主控全公共Release、实际dist及正式进度已验收。

## 正式验收

正式223→226、参考实现对照201→204。52项公共验收要求完成（含覆盖台账补验）、CTest 44/44通过，实际dist三方66OBS一致。[正式报告](../../VERIFICATION-226.md) · [验收与检查点](../../../.scratch/repair-20261203/release-226-window-state-r1/receipt.json)。
