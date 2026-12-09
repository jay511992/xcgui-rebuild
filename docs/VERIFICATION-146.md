# 146 项验收：Direct2D 后端查询与插件 动态库 加载器（5 项）

本批实现 **4 个 Direct2D/WIC/DWrite 工厂与后端状态查询** 和 **1 个插件 动态库 加载器**，累计由 **142 → 147 / 2006**，未实现 **1859**。同时按内部分析修正了 142 批的一处偏差：**GDI+ 只在非 D2D 路径启动**。

## 一、5 项逐项证据

| 导出 | 原序号 | 独立实现 | 测试 |
|---|---:|---|---|
| `XC_GetD2dFactory` | 329 | `src/init_core.cpp` | `tests/d2d_factory_test.cpp` |
| `XC_GetDWriteFactory` | 330 | 同上 | 同上 |
| `XC_GetWicFactory` | 345 | 同上 | 同上 |
| `XC_IsEnableD2D` | 347 | 同上 | 同上 |
| `模块加载入口（序号 354）` | 354 | `src/core_loader.cpp` | 同上 |

五项在 SDK 头文件 中都有参考声明（`vint WINAPI XC_GetD2dFactory()` 等；`vint` = `__int64`；`模块加载入口（序号 354）(const wchar_t*)` 返回 `HMODULE`），`tools/check_abi.py` 输出 `147 = 135 SDK + 12 documented-by-static-evidence`。

## 二、实现语义

**工厂与状态查询**：三个工厂 getter 返回 `XInitXCGUI` 设置的进程级对象；后端状态由初始化设置。

**`模块加载入口（序号 354）`**：`LoadLibraryW(p动态库FileName)`；成功后 `GetProcAddress(module, "插件加载回调")`，存在则以 `void(void)` 调用，最后返回模块句柄；失败返回 `NULL`。函数本身不登记、不释放模块，句柄归调用方。

**GDI+ 启动顺序**：仅在未请求 Direct2D 或 Direct2D 启动失败时启动 GDI+；Direct2D 初始化成功时不执行 `GdiplusStartup`。

## 三、实现 侧断言（22 项检查）

`xcgui_factory_test.exe`（`RESULT=PASS checks=22 failures=0`）覆盖：

- 未初始化时三个工厂为 `NULL`、`XC_IsEnableD2D() == 0`；
- `XInitXCGUI(FALSE)` 后标志仍为 0、三个工厂仍为 `NULL`（GDI+ 路径不创建 D2D 对象）；
- 退出后工厂与标志保持清零；
- `XInitXCGUI(TRUE)` 后**标志与三个工厂严格一致**：要么全部非空且标志为 1，要么全部为空且标志为 0（本机为后者，D3D11 硬件设备不可用 → 回落 GDI+），不存在"部分初始化"；
- `XExitXCGUI()` 释放全部工厂并清标志；
- 插件加载：夹具 动态库 的 `插件加载回调` 计数从 0 → 1 → 2（每次 `模块加载入口（序号 354）` 都调用一次），同一模块重复加载返回同一句柄，缺失模块返回 `NULL` 且 `GetLastError` 非 0，`nullptr` 返回 `NULL`（错误 87），无 `插件加载回调` 导出的 `version` 可加载且不触发回调。

## 四、隔离参考实现对照（10 条观测完全一致）

`tests/d2d_factory_test.cpp` 双编译；两侧都先自证对方镜像不存在。`PASS D2D backend queries + 模块加载入口（序号 354） 5 exports: 10 identical observations`：

| 观测 | 双方结果 |
|---|---|
| `FACTORY\|d2d-before` / `wic-before` / `dwrite-before` | `0` / `0` / `0` |
| `FACTORY\|is-enable-d2d-before` | `0` |
| `LOAD动态库\|fixture-calls-before` | `0` |
| `LOAD动态库\|fixture` | `ok=1\|calls=1` |
| `LOAD动态库\|fixture-again` | `ok=1\|calls=2` |
| `LOAD动态库\|missing` | `ok=0\|error_nonzero=1` |
| `LOAD动态库\|null` | `ok=0\|error=87` |
| `LOAD动态库\|no-entry-point` | `ok=1\|fixture_calls=2` |

`模块加载入口（序号 354）` 的对照是**真实行为对照**：参考实现加载同一个夹具 动态库 后，夹具自己的计数器同样变成 1 和 2，说明两侧都执行了插件入口点，而不是只比较返回值。

**明确未对照**：三个工厂与 `XC_IsEnableD2D` 的**初始化后**取值无法与参考实现比较——参考实现 `XInitXCGUI` 在本无头主机挂起（>120 s），因此只比较未初始化状态（全 0），初始化后一致性由 实现 侧断言。`tools/api_catalog.py` 把这 5 项计入 `ORACLE_COMPARED_APIS`（123 项），并在代码注释与本报告中标明比较范围。

## 八、本批未满足的合同条目

1. 仍是 147 个临时压缩序号，`missing=1859`、`export-ordinal mismatches=147`，全库门禁退出 1；
2. `implemented=147`、`not_implemented=1859`，未达到 2006/0；
3. 工厂与后端标志的**初始化后**取值未与参考实现对照（参考实现 init 挂起），只对照未初始化状态；
4. 只读探测本机 D3D11 硬件设备不可用，`XInitXCGUI(TRUE)` 实际走的是 D2D 失败回落路径；D2D 全链成功的分支未被本机运行时覆盖（代码已实现且逻辑与内部分析一致）；
5. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现。
