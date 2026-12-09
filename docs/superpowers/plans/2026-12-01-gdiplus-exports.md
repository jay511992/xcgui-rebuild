# GDI+ 导出续作 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use subagent-driven-development to implement this plan task-by-task. Each implementation task has a fresh implementer, a spec/quality gate, and a final whole-change review.

**Goal:** 继续全库路线，将 17 个有可观察像素契约的 GDI+ 状态与图元实现并验收，保留对其余导出的真实待办状态。

**Architecture:** 复用现有 HDRAW 与 GDI 核，按恢复源码建立真实 GDI+ 资源和状态。单写者实现关联的状态/图元和测试；后续单写者完成正式 Release 与覆盖发布。

**Tech Stack:** Windows x64, C++17, MSVC, Win32 GDI/GDI+, PowerShell, Python.

**Spec:** `docs/superpowers/specs/2026-12-01-gdiplus-exports-design.md`

## Global Constraints

- Windows x64、C++17、已安装的 MSVC 与 Windows SDK；使用本机 VS 内置 CMake。工具和运行配置只对任务进程生效。
- 原 `../XCGUI`、`../XCGUI`、参考模块头和整个 `../xcgui_recovered/` 保持只读；旧 `tests/temp_api_test.cpp` 与 `tests/temp_xml_test.cpp` 保持逐字节不变。
- 实现动态库 和正常测试不得加载、链接或转发参考实现；参考实现只由独立的绝对路径、SHA256 校验后的 oracle 进程加载。
- 不用空壳、固定成功值或仅编译来计算 implemented；只有真实实现、精确导出、实际调用和可观察的行为验收通过后才能发布覆盖率。
- 保留 197 个已交付接口及旧回归，新增接口严格匹配参考 WINAPI ABI。原序号差异继续如实报告。
- HDC、DIB 与外部 GDI 对象由调用方管理；Graphics、SolidBrush 和临时 Pen 由画布管理。正常生命周期先释放画布资源，再关闭 GDI+；真实加载、绘制、销毁和卸载必须验收。
- 日志、参考缓冲、快照、审查包与进度只写本批 `.scratch/sdd-20261201-gdiplus/`；不联网安装、不更改全局环境、不发布到外部服务。

## Review Focus

- Clip replace/reset 与正负 offset：后续每个图元的全缓冲应匹配参考实现，输入 RECT 不被修改。
- Alpha 与 EnableWndTransparent 的状态顺序：开关及再次 SetBrushColor 的实际效果分别验收。
- 浮点图元、非正线宽、反向/零边界与斜线：保留源中的 Pen、末端和 smoothing 控制流。
- Graphics 的新增状态不破坏同一个 HDC 上已有 GDI 操作，销毁后调用方资源仍可使用。
- 实际 dist 动态库/导入库/test 的 ABI、像素、退出与卸载必须证明；文档数字与完整导出台账一致。

### Task 1: 实现并 scoped 验收 17 个 GDI+ 导出

**Brief:** `.scratch/sdd-20261201-gdiplus/task-1-brief.md`

**Files:** `src/draw_core.cpp`, `src/exports.def`, 必要的内部 GDI+ 生命周期桥接；新增 `tests/draw_gdiplus_test.cpp` 和聚焦比较工具；`CMakeLists.txt`、`build.ps1`、`tools/api_catalog.py`、`tools/generate_coverage.py` 的必要接入；逐接口 `docs/EVIDENCE-XDRAW-GDIPLUS.md`。

- [ ] 从固定 API evidence 和下游函数核定行为契约；写出行为测试，保留基线缺导出/缺绘制的 RED 证据。
- [ ] 实现真实画布资源、状态与十个图元，并接入 17 个准确名称/ABI。
- [ ] 在本批新 scoped 目录构建，跑聚焦参考实现/实现/native 全字节与状态对照、旧 GDI/DPI smoke、完整旧 CTest 一次。
- [ ] 不更新正式 dist 和生成台账；写结构化报告、测试原文及边界，自审后由指挥生成 diff 并派发任务审查。

### Task 2: 正式 Release、dist 验收与覆盖发布

**Brief:** `.scratch/sdd-20261201-gdiplus/task-2-brief.md`

**Files:** Task 1 审查后才修改 `docs/COVERAGE.md`, `docs/coverage.csv`, 新 `docs/VERIFICATION-214.md`, `README.md`, `docs/PLAN.md`, `docs/HANDOFF.md`, `docs/PROGRESS.md`, 必要的接入纠正；`dist/x64/` 由公共构建生成。

- [ ] 用干净的新目录执行公共 `build.ps1 -Configuration Release`，保留每步退出码、输入及产物哈希；运行新测试与参考实现比较入口、全部 CTest、dist smoke。
- [ ] 检查参考实现/恢复树/旧测试不变，检查 ABI、全部台账身份、实现数、对照集合与严格全库门禁；预期 full gate 仍退出 1，实际缺项和 ordinal 差异必须报告。
- [ ] 只有全链通过才生成/发布覆盖和当前报告。历史批次保留原文；新的当前说明使用实际结果。
- [ ] 写结构化报告和真机验收清单，进行任务审查，再进行全改动审查；审查发现实际问题则修复并 scoped 复核。
