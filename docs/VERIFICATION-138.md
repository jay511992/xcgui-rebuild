# 138 项验收：`XDebug_*` 调试输出家族（4 项，未公开 ABI）

本批把 `XDebug_*` 四个**没有官方声明**的导出补齐 x64 静态证据并独立实现，累计实现 **134 → 138 / 2006**，未实现 **1868**。全库 2006 项目标仍未完成。

## 一、4 项逐项证据

| 导出 | 原序号 | VA | 反编译证据 | 独立实现 | 测试 |
|---|---:|---|---|---|---|
| `XDebug_OutputDebugStringA` | 482 | `0x18005FA00` | `decompiled/0005/000000018005fa00.cpp` | `src/debug_output.cpp` | `tests/debug_output_test.cpp` |
| `XDebug_OutputDebugStringW` | 483 | `0x18005FA80` | `.../000000018005fa80.cpp` | 同上 | 同上 |
| `XDebug_Print` | 484 | `0x18005F400` | `.../000000018005f400.cpp` | 同上 | 同上 |
| `XDebug_Set_OutputDebugString_UTF8` | 485 | `0x18005FBE0` | `.../000000018005fbe0.cpp` | 同上 | 同上 |

四项均无 `module_xcgui.h` 声明，本批在 [未公开 ABI 证据](<.\docs\undocumented-abi.csv>) 增加 4 行（返回类型、参数、x64 传递方式、静态位置），并在 [xcgui_undocumented.h](<.\include\xcgui_undocumented.h>) 增加 4 条 `XCGUI_UNDOCUMENTED_API` 声明；`tools/check_abi.py` 逐条比对该证据与声明，输出 `138 = 126 SDK + 12 documented-by-static-evidence`。

## 二、实测语义（DBWIN 字节级）

测试创建 `DBWIN_BUFFER` 共享内存与两个事件，读取本进程（按 PID 过滤）实际到达调试缓冲的字节串：

| 观测 | 抓取字节 | 含义 |
|---|---|---|
| `a-off` | `6462672d612d6f6666` | `dbg-a-off`，开关关闭直接 `OutputDebugStringA` |
| `w-off` | `6462672d772d6f6666` | 同上，宽字符路径转 ACP |
| `a-on` | （空） | 开关开启时原库**不输出**：反编译可见 CP_ACP→UTF-16 之后没有输出调用，转换结果是死代码；本工程复现该行为 |
| `w-on` | `6462672d772d6f6e` | 手写 UTF-8 编码器 |
| `w-on-cjk` | `6462672de4b8ad2dc3a9` | `中`=E4 B8 AD，`é`=C3 A9 |
| `w-off-cjk` | `6462672dd6d0` | 开关关闭时按 ACP（本机 936/GBK）转换 |
| `print-0` / `print-1` | `dbg-print-0` / `dbg-print-1` | `XDebug_Print` 先经 A 路径输出 |

另有 rebuilt-only 检查：`XDebug_Print(0, NULL)` 返回 0 不崩溃、A/W 的 NULL 输入安全返回、负值开关仍按“开启”处理且不输出；`level >= 2` 在**子进程**中执行并断言退出码 0（致命分支 `exit(0)`，与反编译默认标志一致）。

## 三、隔离原库对照

`tests/debug_output_test.cpp` 双编译：一侧链接新导入库，一侧仅 `LoadLibraryW` 经哈希门禁的原库。两侧都先确认对方映像不存在，且**8 条非 RESULT 观测逐字节相同**（`PASS XDebug_* 4 exports...`）。

明确未对照：

1. NULL 输入与负值开关：原库对 NULL 解引用，本工程改为安全返回；
2. `level >= 2` 致命分支：原库会终止进程，只在 rebuilt 子进程中断言退出码；
3. `xcgui_debug.txt` 追加与错误消息框：由未实现的初始化标志控制，默认不可达；
4. `XDebug_Print` 的 DWORD 返回值：原库返回的是 `OutputDebugStringA`（`void`）遗留值，本工程固定返回 0，不作为行为承诺。

## 四、命令与退出码

在工作区根目录执行 `powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；`xcgui-acceptance-steps.json` 记录 **27 个子命令全部退出 0**，其中：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `138 = 126 SDK + 12 documented-by-static-evidence` |
| 离线 PE | `exports 138, slots=138, no forwarders`；12 个测试导入新 DLL |
| 旧 265 / XML 2786 | 零失败 |
| 九轮卸载 / 动画时钟 / 调试输出 | `165` / `49` / `4` 项检查全通过 |
| 调试输出对照（本批新增） | `8 identical observations` |
| CTest | **22/22 passed** |
| 台账 | `implemented=138; not_implemented=1868; remaining XTemp_*=7` |

全库门禁如实退出 **1**：`names=138/2006; slots=138/2006; missing=1868; extra=0; original-ordinal mismatches=138`。

## 五、交付哈希（`dist/x64/`，22 件）

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 155136 | `0134cf2bd2e9d272886e6627d16a7617ba63671ed5d9cd8d679bc4cf3977e9ae` |
| `XCGUI_rebuilt.lib` | 30206 | `75626b6d9f35d6b7f8ed95bee514cf87a335b9e2e41f2b84bfd33846649910da` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 2318 | `9949466c97ca15b9d0f1e70db069de0b636506ec669ad2a3d49365dfb82e0bc9` |
| `xcgui_temp_test.exe` | 45056 | `d913160f62116988666354696d4eadcaa9d35512c64296d258e21381673439e9` |
| `xcgui_xml_test.exe` | 115712 | `0e986ea3e1e211d7730c751a46435c857bfd707d91b60cc3bcf19a4436ef2b88` |
| `xcgui_utility_test.exe` | 20480 | `4b2eaea6907dfaceaace71a17c6e0bda4adfe09bf63d7b477f423cbf740cdc4c` |
| `xcgui_ease_test.exe` | 16896 | `0412a6d6fce7f111e51da457c044a4cd1f64afe0da3757f36faab54eb65b055a` |
| `xcgui_loader_path_test.exe` | 16896 | `8d586cb3602b4029bbd0bfca311935c2fbf4d831148f1f288b238afc6c04ef4c` |
| `xcgui_object_model_test.exe` | 22016 | `22a85ceb932aee3338cdf9855f92a07fada618ae3789c8ed91015356a6a30659` |
| `xcgui_font_test.exe` | 16896 | `2cc0f681d0b1b90e52cb35e8149de95cfed697416163918090724edf108cef13` |
| `xcgui_font_sources_test.exe` | 72192 | `8f8ab46af2502d9068c5aa7fb7d0aeab0c575aa9c1ae9be76e9818b84086a739` |
| `xcgui_text_measure_test.exe` | 59392 | `fd36f5a1119e49380729b0665ff3579a134582d8130370f9c9b64ccb3f16b159` |
| `xcgui_default_font_unload_test.exe` | 36864 | `576cf154ef23dd86f55ece5b9f4ce7fa3ab6fdd9f9df4b86c204f7168f084915` |
| `xcgui_anima_lifecycle_test.exe` | 25600 | `0ae6bd2032a372ce6381f9e73c41d2917963c21b84d54d4a1abb05a4616f12d0` |
| `xcgui_anima_state_test.exe` | 18944 | `958bddd60d9bf1701c99b615e67ead02f2bae1d7e2711d1ad84103ea81582879` |
| `xcgui_debug_test.exe` | 24064 | `8b9ac5cb6fc70110a1e1be2b77cfa9361244a08855cc81a42655c158ab1e3c73` |

另含 `fixtures/tree.xml`、`listbox.xml`、`list.xml`、`listview.xml`；每个交付件都由 `Copy-Verified` 与构建输出逐字节校验。

## 六、原件与历史保护

`XCGUI.dll`=`fd3e5d32…880d`、`XCGUI.lib`=`332f408a…8ca`、`module_xcgui.h`=`08a1e357…882e` 前后一致；`xcgui_recovered/` 全树不变、旧校验器两次退出 0；`VERIFICATION-*.md` 与 `EVIDENCE*.md` 历史报告未被改写（本批只新增 `VERIFICATION-138.md`）。

## 七、本批未满足的合同条目

1. 仍是 138 个临时压缩序号，`missing=1868`、`original-ordinal mismatches=138`，全库门禁退出 1；
2. `implemented=138`、`not_implemented=1868`，未达到 2006/0；
3. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现；
4. 见第三节的 4 项未对照边界。
