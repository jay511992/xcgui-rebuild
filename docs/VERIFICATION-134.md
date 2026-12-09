# 134 项验收：`XAnima` 动画六家族闭合

本批把动画家族剩余 **16 个导出**由本工程源码独立实现，使 `XAnima_`、`XAnimaItem_`、`XAnimaGroup_`、`XAnimaMove_`、`XAnimaRotate_`、`XAnimaScale_` 六个家族在台账中全部闭合（`not_implemented = 0`），累计实现 **118 → 134 / 2006**，未实现 **1872**。全库 2006 项目标仍未完成，本报告不是完整替代声明。

## 一、16 项逐项证据

16 项 `XC_API ... WINAPI` 签名与公共头一致，导出序号见[接口清单](../tools/api_coverage.csv)。

| 导出 | 原序号 | 独立实现 | 测试 |
|---|---:|---|---|
| `XAnima_Start` | 239 | `src/anima_engine.cpp` | `xcgui_anima_lifecycle_test.cpp`、`xcgui_anima_state_test.cpp` |
| `XAnima_Stop` | 240 | 同上 | 同上 |
| `XAnima_Pause` | 228 | 同上 | 同上 |
| `XAnima_Run` | 233 | 同上 | 同上 |
| `XAnima_SetCallback` | 236 | 同上 | 同上 |
| `XAnima_ReleaseEx` | 230 | 同上 | 同上 |
| `XAnimaGroup_Create` | 203 | 同上 | 同上 |
| `XAnimaGroup_AddItem` | 202 | 同上 | 同上 |
| `XAnimaItem_EnableAutoDestroy` | 204 | 同上 | 同上 |
| `XAnimaItem_EnableCompleteRelease` | 205 | 同上 | 同上 |
| `XAnimaItem_SetCallback` | 207 | 同上 | 同上 |
| `XAnimaItem_SetUserData` | 208 | 同上 | 同上 |
| `XAnimaItem_GetUserData` | 206 | 同上 | 同上 |
| `XAnimaMove_SetFlag` | 209 | 同上 | 同上 |
| `XAnimaRotate_SetCenter` | 210 | 同上 | 同上 |
| `XAnimaScale_SetPosition` | 211 | 同上 | 同上 |

## 二、真实时钟语义与容差

调度器是真实线程，按 `steady_clock` **4 ms** 节拍推进，`dt` 上限 250 ms；所有断言依靠轮询真实状态，不使用固定 sleep 猜测结果。

- **推进**：同一 α 动画在 80 ms 间隔的两点取值严格增大；末值等于目标（`±0.01`）。
- **暂停**：`XAnima_Pause` 后 100 ms 内帧数与插值值均不变；`XAnima_Start` 恢复后继续推进并完成。
- **停止**：`XAnima_Stop` 后 400 ms 内不再产生帧，也不触发完成回调；再次 `Start` 从 0 重新运行到完成。
- **完成回调**：恰好一次，`flag = 1`；等待 200 ms 后计数仍为 1。
- **生命周期**：`auto_destroy` 项在自身完成时撤回首句；`complete_release` 项在序列完成时撤回首句；序列 `auto_destroy` 在完成时撤回序列句柄（`XObj_GetType == -1`）。
- **组**：两个成员按插入顺序完成，组完成回调一次，`flag = 1`；未启动或成员不匹配的组不被 `XAnima_ReleaseEx` 计数。
- **配置项可观测**：`XAnimaMove_SetFlag`（两轴 140 → 仅 x 100 / 仅 y 40）、`XAnimaRotate_SetCenter`（90° → 带 `(0,10)` 枢轴相位 180°）、`XAnimaScale_SetPosition`（left 2.0 vs top 3.0）。数值来自逐帧 `funAnimationItem(hItem, pos)`，`pos` 的定义写在 `src/anima_engine.cpp` 顶部注释。
- **失败路径**：0／越界句柄、序列与项错族、move 项上的 rotate/scale 写入、NULL 回调均为安全空操作；被拒绝的写入不影响后续插值（实测 move 末值仍为 30）。

测试计 **49 项检查**，全通过（`RESULT=PASS checks=49 failures=0`）。

## 三、隔离参考实现对照

`tests/anima_state_test.cpp` 分别编译为本库导入库消费者和独立对照程序，**10 条观测逐行一致**：

| 观测 | 结果 |
|---|---|
| 序列/组/项类型与基类型 | 131/132/133，base `-1` |
| `XAnima_GetObjectUI` 回显 | 一致 |
| item user data 初值／往返／清零 | `0` / `0x12345678` / `0` |
| 三个配置接口在匹配类别上接受调用 | 4 个 type 133 保持不变 |
| `XAnima_ReleaseEx` 空闲计数 | `0` |
| Run 后 `ReleaseEx` 两次计数 | `1,1`（参考实现同样重复报告） |
| Stop + Pause 后 `ReleaseEx` | `1` |
| 组：未运行 / 运行后 / 无关对象 | `0,1,0` |
| `XAnima_Release` 后句柄存活 | 仍为 131 |
| `XC_GetHandleCount` | `12` |

**明确未对照**（写入边界，不隐藏）：

1. 无效／越界句柄与类别不匹配调用：参考实现经 `XC_DebugPrintf` 在非交互宿主中终止进程，两侧无法逐值比较；本工程改为安全空操作并由 `xcgui_anima_lifecycle_test` 覆盖。
2. 时序与插值：对照的动画由窗口消息泵驱动。该版的时钟线程仅在本库一侧测试。
3. `XAnima_Start` 后 `ReleaseEx`：本工程 `Start` 会主动接入调度器，参考实现依赖先行的 `XAnima_Run` 挂接，该组合已从对照中排除。

## 七、本批未满足的合同条目

1. **全量导出／原序号**：仍是 134 个临时压缩序号，`missing=1872`、`export-ordinal mismatches=134`；门禁如实退出 1。
2. **全量真实行为**：`implemented=134`、`not_implemented=1872`，不满足 2006/0。
3. **窗口／控件／事件／布局**：未实现；动画无法作用到真实控件几何，逐帧 `pos` 是本工程定义的可观测标量。
4. **资源／格式／绘图后端**：ZIP／RC、内置模板、图像／SVG／D2D 仍缺失；私有字体集合清理故障未解决。
5. **未对照项**：无效句柄路径（参考实现终止进程）、时序插值、`Start` 后 `ReleaseEx` 组合，见第三节。
6. **边界**：不承诺参考实现全部未公开行为、任意无效指针可恢复、极端输入／并发、内部 C++ 布局或完整 GUI 等价。
