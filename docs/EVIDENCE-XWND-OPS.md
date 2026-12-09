# W03 原生窗口操作：11 项 scoped 候选

2026-12-04，本批从 226 包取得 13 个候选入口全部缺失的 RED，完成 11 个 SDK 入口及其实际窗口消息消费者。初始 scoped DLL 为 237 个命名导出；11 项随后通过公共原件/dist 对照。独立审查发现的既有销毁合同回归 R1 已完成下述定向修复，等待公共整合验收。

证据根目录为 `.scratch/repair-20261204/window-ops/`。`report.json` 是交付清单，`comparison/comparison.json` 保存原件、候选和候选包的完整比较结果。原件在独立进程中用绝对路径、只读文件句柄和既有 `oracle_support.h` SHA 门禁加载，SHA256 为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。

| 入口 | 原 ordinal | 实际合同及静态依据 |
|---|---:|---|
| XWnd_Center | 1860 | 原生客户区物理尺寸；调用 `sub_1801FCD00`。有父窗时围绕父窗外框，无父窗时取主屏工作区宽高，原件公式不加工作区原点。 |
| XWnd_CenterEx | 1861 | 传入物理宽高，不随手动 DPI 缩放；负数和极值交给 Win32。子窗仍传原件的屏幕坐标公式。 |
| XWnd_AdjustInScreen | 1856 | `0x2101a0`；先右/下，再左/上；border 只在越界时使用。工作区/全屏选择，最近相交显示器缓存，无相交显示器时使用缓存。返回是否发起调整。 |
| XWnd_GetCursorPos | 1896 | `0x20f4f0`；96 DPI 直接返回屏幕坐标；其他 DPI 围绕窗口外框原点计算，原件 Y 使用已经改写的 X。保留负 DPI 和转换溢出结果。 |
| XWnd_CloseWindow | 1864 | 同步发送 WM_CLOSE；允许调用方拦截；默认路径销毁 HWND 和注册对象；覆盖父窗连带关闭与消息中再次销毁。 |
| XWnd_SetMinimumSize | 1950 | `0x20d540` 写入逻辑最小尺寸；`0x209590` 的 WM_GETMINMAXINFO 消费，只改正值维度，32 位乘法回绕后除以 96 截断。 |
| XWnd_EnableLimitWindowSize | 1879 | `0x20b360` / `0x209590`；关闭时保留收到的 MINMAXINFO，不再写工作区和最小尺寸；非零 BOOL 均启用。 |
| XWnd_GetCursor | 1895 | `0x20ab60`；初始箭头，返回窗口保存的借用句柄。 |
| XWnd_SetCursor | 1942 | `0x20aa60` / `0x207f90`；保存句柄，由 WM_SETCURSOR 消费；setter 不立即改变系统光标；null 隐藏；销毁窗口不销毁调用方光标。 |
| XWnd_SetCursorSys | 1943 | `0x20c150`；即时 Win32 SetCursor，返回旧系统光标，不改变保存的窗口光标。 |
| XWnd_EnableDragFiles | 1874 | `0x20b460`；DragAcceptFiles 改变 WS_EX_ACCEPTFILES，并允许 WM_DROPFILES 消息；关闭接受时原件仍保留消息过滤允许操作。 |

静态地址文件均在只读 `../xcgui_recovered/decompiled/`，按地址高位分目录。共享修复在 `window_core.cpp` 追踪显式销毁期间的分配所有权，由 `init_core.cpp` 的 WM_NCDESTROY 注销原生销毁的对象，避免同步回调持锁或双重释放。业务接口不改变 SDK 类型。

## 已验证

- `red.log`：正式 226 DLL 缺失 13 个入口，探针实际退出 1。
- `comparison/comparison.json`：11 API，103 条有序观察完全一致；原件 138 检查，重建及包各 147 检查，零失败。多出的 9 项是重建库既有的无效句柄安全约定。
- 真实可见窗口、拥有窗和 WS_CHILD；主屏工作区/全屏调整；调用方原生改变几何；手动 DPI 96/120/144、0、负值和 INT_MIN/MAX；输出护栏；窗口独立光标和借用所有权；同步关闭拦截、消息内销毁、父窗连带销毁；真实 HDROP 的路径读取；实际 DLL 卸载。
- `package-link.stdout`：独立公开头文件和 import LIB 消费者实际调用全部 11 项，关闭并检查句柄回收。
- `state-comparison/comparison.json`：既有窗口状态 66 条比较、重建 329 检查；`dpi-comparison/comparison.json`：既有 DPI 884 检查，原件/重建/候选包一致。
- `ctest.log` 与 `ctest-corrected-explicit.stdout`：31 项既有/新 C++ 回归全部取得通过证据；首次 10 项因 PI_SCRATCH_DIR 缺失提前退出，补齐后按精确名称全部通过。
- `comparator-tests.log`：5 项拒错测试通过；`abi-pe.json`：237 导出、11 个 SDK 声明和原 ordinal 匹配；无原件导入、无转发；动态消费者无静态 rebuilt 导入。

## R1：外部窗口类原生销毁后的显式回收

审查复现 `XWnd_CreateEx(..., L"STATIC", ...) → ::DestroyWindow(hwnd) → XWnd_DestroyWindow(h)`：226 包最后句柄增量为 0，276 包仍为 1。外部类没有本库 WM_NCDESTROY 钩子；原生窗口已经消失，第二次 DestroyWindow 返回 FALSE，原早退分支跳过对象注销和 delete。

修复仅调整 `src/window_core.cpp` 的失败分支：DestroyWindow 失败且 IsWindow 仍为 TRUE 时保留对象并清除 destroying；HWND 已失效则继续注销和释放。显式销毁期间的 destroying 所有权与 WM_NCDESTROY 逻辑保持原有协作。

新增 `tests/window_lifetime_test.cpp` 真实动态消费者；证据位于 `.scratch/repair-20261204/window-ops/repair/`：

- `red-public276.stdout` / `.stderr` / `.json`：对正式276包实际exit1，26检查9失败；三次外部类销毁的残留句柄增量依次1/2/3。
- `green-lifetime.stdout`：修复候选包实际exit0，26检查0失败；三次显式/重复销毁后增量均0，XC_IsHWINDOW为FALSE；实际卸载通过。
- 活窗口的真实异线程 DestroyWindow 返回0/ERROR_ACCESS_DENIED(5)，STATIC及XCGUI对象仍保留，所属线程随后能销毁并回到baseline。
- STATIC及XCGUI的WM_DESTROY、WM_NCDESTROY前后递归显式销毁仅各产生一次原生销毁通知，对象回收一次。
- `green-ops.stdout` / `green-state.stdout` / `green-dpi.stdout`：147/329/884检查均通过；`green-ops-link.stdout` 的公开LIB消费者通过。

精确变更见 `repair/changes.patch`；新增目标的集成片段见 `repair/CMake.fragment.txt`。修复 scoped 使用当时共享源码，只构建窗口目标。当前修复包为 `repair/package/x64/`，正式包的更新及复验由主会话执行。

## 两项延期的实际依赖

**XWnd_EnableMaxWindow（1880）**：`0x20b260` 只写 `+440`。实际消费者 `sub_180206ED0` 在 WM_LBUTTONDBLCLK 中经过元素事件处理、存活检查及 `sub_1801FE6A0` 标题区命中才决定最大化/恢复；依赖创建样式、边框/标题区和元素链。当前独立窗口核未实现该链。本批未加入字段或导出。W03/W08 补齐命中与事件消费者后再恢复。

**XWnd_SetWindowPos（1965）**：`sub_180204600` 的尺寸缩放与原生定位已取得 `investigation-12-original.log` / `investigation-12-rebuilt.log` 探索一致证据，但其成功、可见、自动重绘分支还调用 `sub_1801FE8B0` 登记脏区。内部定时器 30016 的 `sub_180022960` 投递 0x7003，`sub_180207880` 消费脏区并调用 `sub_1801FEA20` 绘制。当前库缺少这条调度/绘制链；仅完成 Win32 定位不能算完成该 API。部分原型只留在 scratch 的 `SetWindowPos.partial.cpp.txt`，最终候选不含此导出。W02/W03/W06 实现实际重绘后再接入。

## 未验证与验收边界

当前覆盖正常 style0 窗口、XCGUI 注册类以及 STATIC 外部类原生销毁后的显式回收。R1 额外验证了串行安排的异线程销毁失败和所属线程重试；并发销毁竞争、自定义外部 WNDPROC 的自动回收、自动 DPI、其他 XCStyle 的标题/阴影/元素光标命中、模态关闭、多显示器与其他 OS 未纳入本批。原件无效句柄会进入错误处理；本批沿用重建库 safe no-op 约定，不把它称作原件等价。

拖放验证实际 WS_EX_ACCEPTFILES、消息过滤调用和 HDROP 接收，尚未做 Explorer 人工拖动及跨完整性级别发送端；本机过滤扩展状态返回 0，两端相同。可见窗口用 HWND 状态和消息验证，未留人工视觉截图。

`ctest-environment-corrected.stdout` 是一次无效的补跑选择记录：CTest 在筛选和重新生成后用旧编号选中了其他测试，其中有既有原件探针。该记录不用于本批通过结论；使用精确名称的 `ctest-corrected-explicit.stdout` 才是补跑证据。新增原件路径始终执行上述 SHA 门禁。整合时应避免用旧 CTest 编号补跑。

## 公共整合的真实环境清单

- [x] scratch 候选 DLL/LIB、动态包消费者和静态 LIB 消费者真实运行并回收窗口。
- [x] 独立原件对照、新窗口行为、旧窗口状态/DPI及针对性回归。
- [x] 名称/ordinal/ABI、原件依赖隔离、动态卸载。
- [x] 11 项主路径通过公共原件/dist对照；独立审查发现R1，并由本节记录修复。
- [x] R1 scoped包真实回归、活窗口失败保护及重入检查通过。
- [ ] 主会话审查R1修复并接入新增测试，运行修复后公共Release/实际dist验收。

四类精确片段为 `CMake.fragment.txt`、`exports.fragment.def`、`catalog.fragment.py` 和 `build.fragment.ps1`。动态消费者需要 `--rebuilt <绝对DLL路径>`；其三端比较使用 `tools/compare_window_ops_oracle.py`。
