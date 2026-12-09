# W02 Core Messages Implementation Plan

> 执行方式：使用 executing-plans 在当前会话独立实现；brief 明确禁止子代理，主控负责最终公共验收。

**Goal:** 完成三个 SDK 消息入口及真实窗口观察对照。

**Architecture:** 使用现有 XWnd_GetHWND，转发 Win32 SendMessageW/PostMessageW/PostQuitMessage。正常测试链接 rebuilt LIB；参考实现仅在独立进程经绝对路径和 SHA256 门禁加载。

**Tech Stack:** Windows x64、C++17、现有 MSVC/Windows SDK、VS CMake 3.31.6-msvc6、Python314。

**Spec:** `docs/superpowers/specs/2026-12-03-core-runtime-messages-design.md`；精确写入授权为 `.scratch/repair-20261203/task7-messages/baseline-files.json`。

## Global Constraints

- 参考实现版本 `<reference-version>`，最终2006唯一命名导出、2006槽位、36共享地址组目标不变。
- 原 动态库/导入库/SDK、xcgui_recovered以及temp_api_test/temp_xml_test保持不变；参考实现身份门禁见 brief。
- 不运行最终build.ps1、不写dist/coverage或主文档；无Git仓库、不创建提交；保留BASE差异包。
- 当前仅候选218→221，oracle196→199；正式完成须由主控公共验收。
- 日志与构建留在task7-messages；progress.md为本负责人唯一恢复入口。

## Review Focus

本批针对消息回调、UI线程与重入：精确64位值、异步顺序且仅一次、跨线程owner归属、嵌套send和handler销毁、线程局部quit及无效post不产生线程消息。总体计划的其他子系统风险由相关后续子计划覆盖。

### Task 1: 参考实现合同、公开测试与RED

**Files:** `tests/core_messages_test.cpp`；task7-messages下探测脚本和记录。

**Interfaces:** 消费公开SDK及 `XWnd_Create/XWnd_GetHWND/XWnd_DestroyWindow/XInitXCGUI/XExitXCGUI`；输出稳定 `OBS|...`、`CALL|name|count=N`、`ORDINAL|...`、`RESULT=...` 记录，实现专有差异使用 `SAFETY|...`。

- [x] 先写共用真实窗口测试，参考实现门禁运行成功，保存32个检查的首次参考实现结果。
- [x] 保存入口指令字节、IAT目标和XWnd_GetHWND调用地址。
- [x] 同一公开测试链接accepted218 LIB，确认三个 `__imp_XC_*` LNK2019，保存RED。

### Task 2: 三个入口、比较器及公共消费者

**Files:** `src/core_messages.cpp`、`src/exports.def`、`CMakeLists.txt`、`build.ps1`、`tools/api_catalog.py`、`tools/generate_coverage.py`、`tools/compare_core_messages_oracle.py`、`tests/{abi_header_test.cpp,ordinal_load_test.cpp,test_export_contract.py}`。

**Interfaces:** 产生SDK原签名，Send ordinal388、Post383、Quit384；比较器CLI为 `--oracle --rebuilt --reference-binary --evidence-dir [--package-smoke]`。

- [x] 最小独立实现；无效 HWND 短路，Win32调用期间无产品锁且回调后不访问对象。
- [x] 公共正常/参考实现targets、CTest正常target、build比较器及包清单接入；候选集合和直接固定计数更新221/199、1714空槽。
- [x] 比较器验证完整20项OBS、3项CALL正计数、3个序号及退出0；空输出、删记录、改值和缺API必须失败。

### Task 3: 聚焦GREEN与交付

**Files:** `docs/EVIDENCE-XC-MESSAGES.md` 及 task7-messages 内 evidence/report/patch/JSON。

**Interfaces:** 输出 `delivery.json`、`scoped-acceptance.json`、`task-7-report.md`；主控消费 live source candidate。

- [x] 聚焦构建正常/参考实现/序号/ABI/window/init依赖测试，运行参考实现与实现完整对照。
- [x] scratch包复制构建产物/LIB/header/正常测试；用包header+LIB重新编译正常测试并运行smoke；PE检查新入口及无参考实现依赖。
- [x] 运行直接受影响工具测试、比较器负向回归和public build语法检查；不重复全套公共验收。
- [x] 完成BASE diff、验证/未验证项与实机验收清单；冻结live写入，返回结构化摘要和live_writes_finished。

## 正式包验收完成

本批三个接口已通过独立审查和正式公共验收：218→221，参考实现对照196→199，剩余1785。Release 48/48步骤、CTest 42/42通过，实际dist消息对照20条一致、三项原ordinal正确。[正式报告](../../VERIFICATION-221.md) · [最终包验收记录](../../../.scratch/repair-20261203/release-221-messages-r1/receipt.json)。Task6仍4/5，GetOffsetWnd待核定；其他Task7子批分别推进。
