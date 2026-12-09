# 152 项校正：初始化保真度与双端全量对照（不新增导出）

本批**不新增导出**（仍 **147 / 2006**，未实现 **1859**），内容是**纠正实现缺陷**并把此前被错误排除的对照补回来。三条缺陷都是通过"让原库与重建库跑同一段可观测流程"发现的，而不是靠阅读代码猜测。

## 一、撤回一条错误结论

142 批报告记录："原件 `XInitXCGUI` 在本无头主机挂起 >120 s，无法在隔离进程中执行"。**该结论是测量错误**。带看门狗线程的复测（`PI_SCRATCH_DIR` 内的一次性探针）显示：

| 调用 | 结果 | 耗时 |
|---|---|---|
| `XInitXCGUI(FALSE)` | 返回 1，`XC_IsInit=1`，`XC_IsEnableD2D=0` | < 1 s |
| `XInitXCGUI(TRUE)` | 返回 1，`XC_IsEnableD2D=1`，三个工厂非空 | < 1 s |
| `XExitXCGUI()` | 清初始化标志，工厂释放 | < 1 s |

因此 142/146 两批中"初始化链不做对照、只做 rebuilt 侧断言"的处置不再成立，本批改为**双端逐行对照**。历史报告按项目约定不改写；当前状态口径以本报告与 README/PLAN 为准。

## 二、三条真实缺陷与修复

### 1. WIC 类 ID 用错（导致 D2D 后端被静默放弃）

`src/init_core.cpp` 的 D2D 分支把 `IID_IWICImagingFactory` 当作 CLSID 传给 `CoCreateInstance`。两者是不同 GUID：

- `CLSID_WICImagingFactory` = `{cacaf262-9370-4615-a13b-9f5539da4c0a}`
- `IID_IWICImagingFactory` = `{ec5ec8a9-c395-4314-9c77-54d7a935ff70}`

实测返回 `REGDB_E_CLASSNOTREG (0x80040154)`，于是 `InitializeDirect2D()` 判定失败、释放已建工厂、回落 GDI+。症状是 `XInitXCGUI(TRUE)` 后 `XC_IsEnableD2D()==0`、三个工厂为 `NULL`，而**原库同一流程为 `1` 且三个工厂非空**。改用 `CLSID_WICImagingFactory` 后两侧一致。

### 2. `XExitXCGUI` 不应清零后端标志

原库后端标志是全局状态 `+704`（`dword_18033A6E0`），只由 `sub_180028CA0` 在初始化时写入。实测原库退出后：`XC_IsInit()=0`、三个工厂为 `NULL`，但 **`XC_IsEnableD2D()` 仍为 1**。本工程原先在 `ReleaseBackend()` 里清零，已改为"只释放对象与模块、不动标志"，与原库一致。

### 3. 重复调用的终止语义

原库反编译与实测一致：

- 第二次 `XInitXCGUI` → `XC_DebugPrintf(2, …)` → `XDebug_Print(2, …)` → 默认标志下 `exit(0)`，**调用者不会返回**；
- 未初始化时调用 `XExitXCGUI` → 同样走 `XC_DebugPrintf(2, …)` → `exit(0)`。

本工程原先分别返回 `0` 与静默返回。现已改为调用自身的 `XDebug_Print(2, …)`（同一 level-2 终止路径）。

## 三、测试改造

- `tests/init_core_test.cpp`：整段状态机（首次初始化、类注册与查询、退出注销、D2D 周期、再次初始化）现在**两个进程都执行**；两个"会终止进程"的行为改为**子进程观测**——父进程用 `CreateProcessW` 拉起自己（`--reinit-child` / `--repeat-exit-child`），断言子进程退出码为 0（= 被 level-2 分支终止）而 9（= 意外返回）不出现。
- `tests/d2d_factory_test.cpp`：删除了 `#ifndef XCGUI_ORIGINAL_ORACLE` 的 rebuilt-only 段落，初始化前、初始化后、退出后的工厂与标志状态全部打印并对照。
- 两个探针进程都保留"不得加载对方镜像"的自检。

## 四、对照结果

| 对照 | 观测数 | 结果 |
|---|---:|---|
| `XInitXCGUI` 核心 4 项（全状态机） | **10** | 逐行一致，双方 `RESULT=PASS` |
| D2D 后端查询 + `XC_LoadDll` 5 项 | **14** | 逐行一致，双方 `RESULT=PASS` |

两个"会终止进程"的行为在对照输出中**不打印**：原库侧若在 ctest 下再拉起孙进程会挂起（独立运行时正常），因此子进程断言只在重建侧执行；原库的同一行为由独立探针实测为退出码 **0**，并在重建侧以相同方式断言。

累计对照项 **125 个**，观测总数 **1,692 条**（原 1,681 + 11）。

## 五、命令与退出码

`powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；31 个子命令全部退出 0，其中：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `147 = 135 SDK + 12 documented-by-static-evidence`（未变） |
| 离线 PE | `exports 147, slots=147, no forwarders`；14 个 EXE 导入新 DLL |
| CTest | **26/26 passed** |
| 初始化对照（本批扩展） | `12 identical observations` |
| D2D/插件对照（本批扩展） | `14 identical observations` |
| 台账 | `implemented=147; not_implemented=1859` |

全库门禁仍如实退出 **1**：`names=147/2006; missing=1859; original-ordinal mismatches=147`。

## 六、交付变化

`dist/x64/` 仍为 21 个文件 + 4 个 fixtures，其中三个文件因本批修复而改变：

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 161280 | `efbdb3d30c9b5d3225294f9252fc34e3cf12c5958e8a3e62f0c7c16f34b99dfc` |
| `xcgui_init_test.exe` | 20992 | `a23cc5b84bd03535caddc8d83cf8e5918654dc82792fd43abc982211e0d8c21e` |
| `xcgui_factory_test.exe` | 16896 | `4cb1e6dd6f12d6a33b99b99c6ef5734c61e744f1a73033b38b965a05966d2bfa` |`n| `xcgui_anima_state_test.exe` | 18944 | `5577a9ab5871a5fb995cb1cf14374714c1b8d64e1166ff97b221cae898854164` |

PE 文件每次重新链接都会带上新的时间戳，因此重跑构建后哈希会变化；上表是本轮最后一次全链构建的实测值。`XCGUI_rebuilt.lib` 为 `618cf11e…27d1`。其余交付件哈希见 [146 项报告](<.\docs\VERIFICATION-146.md>)。

## 七、本批未满足的合同条目

1. 未新增任何导出，`implemented` 仍为 147，全库 2006 目标远未达成；
2. `XInitXCGUI` 退出路径中依赖真实窗口/控件与动画列表的部分（关闭内部窗口、停止动画、自定义退出回调）仍无对应模型，未实现；
3. 初始化时的六个内置模板与五个内置字体对象（原库 `sub_180028CA0` 内）仍未复现；
4. `XDraw_*`、窗口/控件族等大块家族仍全部未实现——本批只是**解除了它们的对照前提**；
5. 序号仍是临时压缩序号。


