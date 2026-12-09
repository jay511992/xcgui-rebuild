# 146 项验收：Direct2D 后端查询与插件 动态库 加载器（5 项）

本批实现 **4 个 Direct2D/WIC/DWrite 工厂与后端状态查询** 和 **1 个插件 动态库 加载器**，累计由 **142 → 147 / 2006**，未实现 **1859**。同时按反编译修正了 142 批的一处偏差：**GDI+ 只在非 D2D 路径启动**。

## 一、5 项逐项证据

| 导出 | 原序号 | VA | 反编译证据 | 独立实现 | 测试 |
|---|---:|---|---|---|---|
| `XC_GetD2dFactory` | 329 | `0x180021420` | `decompiled/0002/0000000180021420.cpp`（`return qword_18033A378`） | `src/init_core.cpp` | `tests/d2d_factory_test.cpp` |
| `XC_GetDWriteFactory` | 330 | `0x180021440` | `.../0000000180021440.cpp`（`return qword_18033A380`） | 同上 | 同上 |
| `XC_GetWicFactory` | 345 | `0x180021430` | `.../0000000180021430.cpp`（`return ppv`） | 同上 | 同上 |
| `XC_IsEnableD2D` | 347 | `0x180019640` | `.../0000000180019640.cpp`（`return dword_18033A6E0`） | 同上 | 同上 |
| `XC_LoadModule` | 354 | `0x18001a700` | `decompiled/0001/000000018001a700.cpp` | `src/core_loader.cpp` | 同上 |

五项在 `module_xcgui.h` 中都有参考声明（`vint WINAPI XC_GetD2dFactory()` 等；`vint` = `__int64`；`XC_LoadModule(const wchar_t*)` 返回 `HMODULE`），`tools/check_abi.py` 输出 `147 = 135 SDK + 12 documented-by-static-evidence`。

## 二、实现语义

**工厂/状态查询**：三个工厂指针就是 `XInitXCGUI` 写入的全局（参考实现 `qword_18033A378`／`ppv`／`qword_18033A380`），后端标志位是全局状态 `+704`（参考实现由 `sub_180028CA0` 写入 `dword_18033A6E0`）。本工程直接返回 `src/init_core.cpp` 中的同一批工厂对象与 `g_d2d_backend`，不复制、不伪造；参考声明把工厂类型写成 `vint`，因此按 `intptr_t` 原样透传指针值。与参考实现一致，这些 getter **不加锁**。

**`XC_LoadModule`**：`LoadLibraryW(pDllFileName)`；成功后 `GetProcAddress(module, "LoadModule")`，存在则以 `void(void)` 调用，最后返回模块句柄；失败返回 `NULL`。函数本身不登记、不释放模块，句柄归调用方。

**142 批偏差修正（GDI+ 启动顺序）**：反编译显示 `sub_180021900` 在 `bD2D` 为假或任一 D2D 步骤失败时才走 `LABEL_37` 并 `GdiplusStartup`；D2D 全链成功时**不启动 GDI+**。本批改为同一顺序：仅当 `d2d_ready == false` 时启动 GDI+。同时把 D3D11 探测参数对齐参考实现（6 档 feature level `11.1/11.0/10.1/10.0/9.2/9.1`、flags `0x20`、SDK 7）。

## 三、rebuilt 侧断言（22 项检查）

`xcgui_factory_test.exe`（`RESULT=PASS checks=22 failures=0`）覆盖：

- 未初始化时三个工厂为 `NULL`、`XC_IsEnableD2D() == 0`；
- `XInitXCGUI(FALSE)` 后标志仍为 0、三个工厂仍为 `NULL`（GDI+ 路径不创建 D2D 对象）；
- 退出后工厂与标志保持清零；
- `XInitXCGUI(TRUE)` 后**标志与三个工厂严格一致**：要么全部非空且标志为 1，要么全部为空且标志为 0（本机为后者，D3D11 硬件设备不可用 → 回落 GDI+），不存在"部分初始化"；
- `XExitXCGUI()` 释放全部工厂并清标志；
- 插件加载：夹具 动态库 的 `LoadModule` 计数从 0 → 1 → 2（每次 `XC_LoadModule` 都调用一次），同一模块重复加载返回同一句柄，缺失模块返回 `NULL` 且 `GetLastError` 非 0，`nullptr` 返回 `NULL`（错误 87），无 `LoadModule` 导出的 `version.dll` 可加载且不触发回调。

## 四、隔离参考实现对照（10 条观测完全一致）

`tests/d2d_factory_test.cpp` 双编译；两侧都先自证对方镜像不存在。`PASS D2D backend queries + XC_LoadModule 5 exports: 10 identical observations`：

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

`XC_LoadModule` 的对照是**真实行为对照**：参考实现加载同一个夹具 动态库 后，夹具自己的计数器同样变成 1 和 2，说明两侧都执行了插件入口点，而不是只比较返回值。

**明确未对照**：三个工厂与 `XC_IsEnableD2D` 的**初始化后**取值无法与参考实现比较——参考实现 `XInitXCGUI` 在本无头主机挂起（>120 s），因此只比较未初始化状态（全 0），初始化后一致性由 rebuilt 侧断言。`tools/api_catalog.py` 把这 5 项计入 `ORACLE_COMPARED_APIS`（123 项），并在代码注释与本报告中标明比较范围。

## 五、命令与退出码

在工作区根目录执行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；`xcgui-acceptance-steps.json` 记录 **31 个子命令全部退出 0**：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `147 = 135 SDK + 12 documented-by-static-evidence` |
| 离线 PE | `exports 147, slots=147, no forwarders`；14 个 EXE 导入新 动态库，1 个动态卸载 EXE 无静态导入 |
| 旧 265 / XML 2786 / 九轮卸载 / 动画时钟 / 调试输出 / 核心初始化 | 全部通过 |
| D2D 查询 + 插件加载（本批新增） | `22` 项检查（`RESULT=PASS`） |
| 本批隔离对照（新增） | `10 identical observations` |
| CTest | **26/26 passed** |
| 台账 | `implemented=147; not_implemented=1859; remaining XTemp_*=7` |

阶段分类随之调整：`XC_LoadModule` 与已归入阶段 3 的 `XC_LoadLibrary` 同属 动态库 加载器，本批显式分类到阶段 3，因此阶段 2 由 **56 → 55**（`XC_Load*` 由 28 → 27，未实现 49 项），阶段 3 由 **1184 → 1185**（已实现 55 项）。

全库门禁如实退出 **1**：`names=147/2006; slots=147/2006; missing=1859; extra=0; export-ordinal mismatches=147`。

## 六、交付哈希（`dist/x64/`，21 个文件 + 4 个 fixtures）

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI` | 161280 | `ec393784e537ee8b238bee1d48b4df3a11da9a1982373a8c9bb5823787287fdd` |
| `XCGUI` | 32042 | `618cf11e732488f649fe445da46df085009a1f71b153999067d18d04d23927d1` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 2318 | `9949466c97ca15b9d0f1e70db069de0b636506ec669ad2a3d49365dfb82e0bc9` |
| `xcgui_load-module-fixture.bin` | 9728 | `f6b05f7e2f90a9e225b23d437c500e31100b47ab4890a7829373411ab828e90e` |
| `xcgui_temp_test.exe` | 45056 | `b3c2cc7c1fa7346c389c1d090107264b5d51d63c8241ab04824bc989972261d7` |
| `xcgui_xml_test.exe` | 115712 | `0d9254979e0674daf39aa5b254c4a2f4ef7bf84f17f9f85944d0cfe9c8803ff2` |
| `xcgui_utility_test.exe` | 20480 | `0867b91a032ca551317ab1563abc668c17dade822d03217f544337ffd8814dbd` |
| `xcgui_ease_test.exe` | 16896 | `f3e53bdd9a74b419fe9cb407f1a739e108faec805c4c27c4d1d67e9080665590` |
| `xcgui_loader_path_test.exe` | 16896 | `43100276f57aace9cd0308f9115acd1b215b9e2b41ca78aef2ba3207a056d54b` |
| `xcgui_object_model_test.exe` | 22016 | `f00dab364e50064f7b584afef7a575c8e1a75db25bce3b693c00d350d01174bb` |
| `xcgui_font_test.exe` | 16896 | `e3dcf9ab0bda3ca426170bdc0a358b409b86af668889b9be000e8a1c1dc4f8be` |
| `xcgui_font_sources_test.exe` | 72192 | `a5a52738965a92a4c10da9a933752d98ca58ef60e036c8fb32b5401a62af6db6` |
| `xcgui_text_measure_test.exe` | 59392 | `3f6c46f0183071d8e4b944196e9aeca42d47f61c638842b9bd9d759c75492729` |
| `xcgui_default_font_unload_test.exe` | 36864 | `cde43add85a29d0999f1968c20ba8fd7450d13c031f87c1f751d572b2ecda1df` |
| `xcgui_anima_lifecycle_test.exe` | 25600 | `75bfd001d38689c6fc76e401ca597d0cec9c2c28841a526793e7ca5cfe146ef9` |
| `xcgui_anima_state_test.exe` | 18944 | `5a80e9071e9ed489404dd5c30c82ca954f2e01cf39d08f914c1683ace1b227ac` |
| `xcgui_debug_test.exe` | 24064 | `4613768055e7889908cec2c43ebc3cfa9c1b5ec2e46149931a473320c1d03f33` |
| `xcgui_init_test.exe` | 14336 | `e980c7187c2ebb30d7d557fedcc547e4f81c9d7af82415e57b7dda3115c83609` |
| `xcgui_factory_test.exe` | 16896 | `8e1d97ae4aba0296710df47ba227ed255a662a83a6a16e403a6771cbc2fbf2ee` |

另含 `fixtures/tree.xml`、`listbox.xml`、`list.xml`、`listview.xml`；每个交付件都由 `Copy-Verified` 与构建输出逐字节校验。`xcgui_load-module-fixture.bin` 是本工程自建的插件夹具（导出 `LoadModule` 与 `GetLoadModuleCallCount`），不依赖参考实现。

## 七、参考实现与历史保护

`XCGUI`=`fd3e5d32…880d`、`XCGUI`=`332f408a…8ca`、`module_xcgui.h`=`08a1e357…882e` 前后一致；`xcgui_recovered/` 全树不变、旧校验器两次退出 0；`VERIFICATION-*.md` 与 `EVIDENCE*.md` 历史报告未被改写（本批只新增 `VERIFICATION-146.md`）。

## 八、本批未满足的合同条目

1. 仍是 147 个临时压缩序号，`missing=1859`、`export-ordinal mismatches=147`，全库门禁退出 1；
2. `implemented=147`、`not_implemented=1859`，未达到 2006/0；
3. 工厂与后端标志的**初始化后**取值未与参考实现对照（参考实现 init 挂起），只对照未初始化状态；
4. 只读探测本机 D3D11 硬件设备不可用，`XInitXCGUI(TRUE)` 实际走的是 D2D 失败回落路径；D2D 全链成功的分支未被本机运行时覆盖（代码已实现且逻辑与反编译一致）；
5. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现。
