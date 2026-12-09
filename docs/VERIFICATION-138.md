# 138 项验收：`XDebug_*` 调试输出家族（4 项，未公开 ABI）

本批把 `XDebug_*` 四个**没有参考声明**的导出补齐 x64 静态证据并独立实现，累计实现 **134 → 138 / 2006**，未实现 **1868**。全库 2006 项目标仍未完成。

## 一、4 项逐项证据

| 导出 | 原序号 | 独立实现 | 测试 |
|---|---:|---|---|
| `XDebug_OutputDebugStringA` | 482 | `src/debug_output.cpp` | `tests/debug_output_test.cpp` |
| `XDebug_OutputDebugStringW` | 483 | 同上 | 同上 |
| `XDebug_Print` | 484 | 同上 | 同上 |
| `XDebug_Set_OutputDebugString_UTF8` | 485 | 同上 | 同上 |

四项均无 SDK 头文件 声明，本批在 未公开 ABI 证据 增加 4 行（返回类型、参数、x64 传递方式、静态位置），并在 xcgui_undocumented.h 增加 4 条 `XCGUI_UNDOCUMENTED_API` 声明；`tools/check_abi.py` 逐条比对该证据与声明，输出 `138 = 126 SDK + 12 documented-by-static-evidence`。

## 二、实测语义（DBWIN 字节级）

测试创建 `DBWIN_BUFFER` 共享内存与两个事件，读取本进程（按 PID 过滤）实际到达调试缓冲的字节串：

| 观测 | 抓取字节 | 含义 |
|---|---|---|
| `a-off` | `6462672d612d6f6666` | `dbg-a-off`，开关关闭直接 `OutputDebugStringA` |
| `w-off` | `6462672d772d6f6666` | 同上，宽字符路径转 ACP |
| `a-on` | （空） | 开关开启时参考实现**不输出**：内部分析可见 CP_ACP→UTF-16 之后没有输出调用，转换结果是死代码；本工程复现该行为 |
| `w-on` | `6462672d772d6f6e` | 手写 UTF-8 编码器 |
| `w-on-cjk` | `6462672de4b8ad2dc3a9` | `中`=E4 B8 AD，`é`=C3 A9 |
| `w-off-cjk` | `6462672dd6d0` | 开关关闭时按 ACP（本机 936/GBK）转换 |
| `print-0` / `print-1` | `dbg-print-0` / `dbg-print-1` | `XDebug_Print` 先经 A 路径输出 |

另有 实现-only 检查：`XDebug_Print(0, NULL)` 返回 0 不崩溃、A/W 的 NULL 输入安全返回、负值开关仍按“开启”处理且不输出；`level >= 2` 在**子进程**中执行并断言退出码 0（致命分支 `exit(0)`，与内部分析默认标志一致）。

## 三、隔离参考实现对照

`tests/debug_output_test.cpp` 双编译：一侧链接新导入库，一侧仅 `LoadLibraryW` 经哈希门禁的参考实现。两侧都先确认对方映像不存在，且**8 条非 RESULT 观测逐字节相同**（`PASS XDebug_* 4 exports...`）。

明确未对照：

1. NULL 输入与负值开关：参考实现对 NULL 解引用，本工程改为安全返回；
2. `level >= 2` 致命分支：参考实现会终止进程，只在 实现 子进程中断言退出码；
3. `xcgui_debug.txt` 追加与错误消息框：由未实现的初始化标志控制，默认不可达；
4. `XDebug_Print` 的 DWORD 返回值：参考实现返回的是 `OutputDebugStringA`（`void`）遗留值，本工程固定返回 0，不作为行为承诺。

## 七、本批未满足的合同条目

1. 仍是 138 个临时压缩序号，`missing=1868`、`export-ordinal mismatches=138`，全库门禁退出 1；
2. `implemented=138`、`not_implemented=1868`，未达到 2006/0；
3. 窗口／控件／事件／布局、资源／格式／渲染后端仍未实现；
4. 见第三节的 4 项未对照边界。
