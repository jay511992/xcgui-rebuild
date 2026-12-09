# 134 项验收：`XAnima` 动画六家族闭合

本批把动画家族剩余 **16 个导出**由本工程源码独立实现，使 `XAnima_`、`XAnimaItem_`、`XAnimaGroup_`、`XAnimaMove_`、`XAnimaRotate_`、`XAnimaScale_` 六个家族在台账中全部闭合（`not_implemented = 0`），累计实现 **118 → 134 / 2006**，未实现 **1872**。全库 2006 项目标仍未完成，本报告不是完整替代声明。

## 一、16 项逐项证据

原始序号与 VA 取自 [只读 PE 导出表](<.\xcgui_recovered\exports.json>) 与 [ABI 清单](<.\docs\abi-inventory.csv>)；全部 16 项在官方 `module_xcgui.h` 中有 `XC_API ... WINAPI` 声明，公共头逐字一致，因此没有新增未公开 ABI 条目。

| 导出 | 原序号 | VA | 反编译证据 | 独立实现 | 测试 |
|---|---:|---|---|---|---|
| `XAnima_Start` | 239 | `0x1800176b0` | `decompiled/0001/00000001800176b0.cpp`（131→`+164=0`，132→`+156=0`） | `src/anima_engine.cpp` | `xcgui_anima_lifecycle_test.cpp`、`xcgui_anima_state_test.cpp` |
| `XAnima_Stop` | 240 | `0x180017630` | `.../0000000180017630.cpp`（`+164=1`、`+80=-1`；132→`+156=1`） | 同上 | 同上 |
| `XAnima_Pause` | 228 | `0x180017730` | `.../0000000180017730.cpp`（仅校验 131/132） | 同上 | 同上 |
| `XAnima_Run` | 233 | `0x180015a60` | `.../0000000180015a60.cpp`（写 `+72` 重绘目标、挂入全局运行列表） | 同上 | 同上 |
| `XAnima_SetCallback` | 236 | `0x1800174d0` | `.../00000001800174d0.cpp`（131→`+168`；132→`+160`） | 同上 | 同上 |
| `XAnima_ReleaseEx` | 230 | `0x180015c80` | `.../0000000180015c80.cpp`（按运行列表与 `+144` 匹配、计数返回） | 同上 | 同上 |
| `XAnimaGroup_Create` | 203 | `0x1800171f0` | `.../00000001800171f0.cpp`（type 132、base `-1`） | 同上 | 同上 |
| `XAnimaGroup_AddItem` | 202 | `0x1800172d0` | `.../00000001800172d0.cpp`（要求 132，成员 131/132） | 同上 | 同上 |
| `XAnimaItem_EnableAutoDestroy` | 204 | `0x180017790` | `.../0000000180017790.cpp`（`+112`） | 同上 | 同上 |
| `XAnimaItem_EnableCompleteRelease` | 205 | `0x1800177f0` | `.../00000001800177f0.cpp`（`+108`） | 同上 | 同上 |
| `XAnimaItem_SetCallback` | 207 | `0x180017850` | `.../0000000180017850.cpp`（`+128`） | 同上 | 同上 |
| `XAnimaItem_SetUserData` | 208 | `0x1800178b0` | `.../00000001800178b0.cpp`（`+136`） | 同上 | 同上 |
| `XAnimaItem_GetUserData` | 206 | `0x180017910` | `.../0000000180017910.cpp`（读 `+136`） | 同上 | 同上 |
| `XAnimaMove_SetFlag` | 209 | `0x180017a70` | `.../0000000180017a70.cpp`（type 133 且 `+64==1` → `+164`） | 同上 | 同上 |
| `XAnimaRotate_SetCenter` | 210 | `0x180017980` | `.../0000000180017980.cpp`（`+64==2` → `+144/+148/+152`） | 同上 | 同上 |
| `XAnimaScale_SetPosition` | 211 | `0x180017a00` | `.../0000000180017a00.cpp`（`+64==3` → `+164`） | 同上 | 同上 |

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

## 三、隔离原库对照

`tests/anima_state_test.cpp` 编译两次：一次链接新导入库，一次只 `LoadLibraryW` 经绝对路径与 SHA-256 门禁的原库；两侧都先确认对方映像不存在。**10 条观测逐行一致**：

| 观测 | 结果 |
|---|---|
| 序列/组/项类型与基类型 | 131/132/133，base `-1` |
| `XAnima_GetObjectUI` 回显 | 一致 |
| item user data 初值／往返／清零 | `0` / `0x12345678` / `0` |
| 三个配置接口在匹配类别上接受调用 | 4 个 type 133 保持不变 |
| `XAnima_ReleaseEx` 空闲计数 | `0` |
| Run 后 `ReleaseEx` 两次计数 | `1,1`（原库同样重复报告） |
| Stop + Pause 后 `ReleaseEx` | `1` |
| 组：未运行 / 运行后 / 无关对象 | `0,1,0` |
| `XAnima_Release` 后句柄存活 | 仍为 131 |
| `XC_GetHandleCount` | `12` |

**明确未对照**（写入边界，不隐藏）：

1. 无效／越界句柄与类别不匹配调用：原库经 `XC_DebugPrintf` 在非交互宿主中终止进程，两侧无法逐值比较；本工程改为安全空操作并由 `xcgui_anima_lifecycle_test` 覆盖。
2. 时序与插值：原库只在窗口消息泵驱动 UI 定时器时推进（`sub_18012DA60`），没有窗口就无法观察；本工程用自带时钟线程，只在 rebuilt 测试中验证。
3. `XAnima_Start` 后 `ReleaseEx`：本工程 `Start` 会主动接入调度器，原库依赖先行的 `XAnima_Run` 挂接，该组合已从对照中排除。

## 四、命令与退出码

在 `.` 执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release
```

**退出 0**；`$env:PI_SCRATCH_DIR\xcgui-acceptance-steps.json` 记录 **25 个子命令全部退出 0**：

| 子命令 | 退出码 | 关键输出 |
|---|---:|---|
| 受保护输入基线 | 0 | 3 个原件哈希、恢复树、旧 265 测试源码 |
| 旧恢复校验器（前 / 后） | 0 / 0 | `functions=6435 decompiled=6433 exports=2006/2006` |
| ABI 与精确 `.def` | 0 | `134 = 126 SDK + 8 documented-by-static-evidence` |
| 干净 MSVC x64 配置 / 编译 | 0 / 0 | `/W4 /permissive- /EHsc /utf-8` |
| 离线 PE 检查 | 0 | `PASS exports 134, slots=134, no forwarders`；11 个测试导入新 DLL，1 个动态卸载测试无静态导入 |
| 旧 265 项回归 | 0 | `PASS` |
| XML 2786 项回归 | 0 | `PASS XML: 2786 checks, 0 failures` |
| 九轮真实卸载 | 0 | `RESULT=PASS checks=165 failures=0` |
| 真实时钟动画回归（交付件） | 0 | `RESULT=PASS checks=49 failures=0` |
| 工具 / 缓动 / 加载 / 句柄 / 字体 / 文本对照 | 0 | 50 / 624 / 22 / 24 / 10 / 14 / 906 条一致 |
| 动画 16 项对照（本批新增） | 0 | `PASS XAnima_* lifecycle/group/item 16 exports: 10 identical observations` |
| 字体画布 / 文本字节记录 | 0 / 0 | 25 张画布 819200 字节、2396 对 SIZE 19168 字节，零差异 |
| CTest | 0 | **20/20 passed**（含本批 3 个新测试） |
| 台账生成 / 独立核对 | 0 / 0 | `implemented=134; not_implemented=1872; remaining XTemp_*=7` |

全库门禁（预期失败）：

```powershell
python -B .\xcgui_rebuild\tools\check_full_exports.py --dll .\xcgui_rebuild\dist\x64\XCGUI_rebuilt.dll
# 退出 1：names=134/2006; slots=134/2006; missing=1872; extra=0; original-ordinal mismatches=134
```

## 五、交付哈希（`xcgui_rebuild/dist/x64/`，21 件）

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 154624 | `97a1b195177de9f05aec61a97f4c5aff18659cccf931249bfba91f0517ed3cd4` |
| `XCGUI_rebuilt.lib` | 29206 | `ad2069c647e17fb15c578e1d43bbd7a6b8573ac1a13543455074cb198e4abf30` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 1516 | `fcbef71705bdcf6dae29e93c73ded4b18fd47c884a086a2e42753f67b7f4a5b8` |
| `xcgui_temp_test.exe` | 45056 | `24242e1fa15153d1db6b9b9c51a80f7ab3a7fd0b044447f84e26cdd48de50d4e` |
| `xcgui_xml_test.exe` | 115712 | `419e295535ea4db2528602816e865d078383915f82aab23f3e294f24e9fbe0c6` |
| `xcgui_utility_test.exe` | 20480 | `fefb2293f5caf9859efb38d46fcc53636fcfb2656c539f3318ee142aaf64725f` |
| `xcgui_ease_test.exe` | 16896 | `ca96eaec4774cecbda9846307f39aa17f94de32ca913b09751e2e247c55a285a` |
| `xcgui_loader_path_test.exe` | 16896 | `bcac81addd211aa62cc35f8eb92aeccd13d2d2e03e687397e06c6639c3517cb5` |
| `xcgui_object_model_test.exe` | 22016 | `cc6bb0788c962fde7c503f0a6b5118048ce01ecca7bc294d12252f91a587e9a8` |
| `xcgui_font_test.exe` | 16896 | `3774613662967dbb8ea1c74e468a046e96c8ee87f30cf0a5c75888dfef9855e6` |
| `xcgui_font_sources_test.exe` | 72192 | `c76d975fc25b6d7d38c40d1666328bc567fba3f5c2cebcc109436dc606a2a07b` |
| `xcgui_text_measure_test.exe` | 59392 | `51a01830ef70fec8f7e24170d0babdc7d5d1146725bd7967442309315fb9bf6b` |
| `xcgui_default_font_unload_test.exe` | 36864 | `3b3b3531c5865733b12a02f334e9b4209bd45c0483bfbffd666283c7d47e18aa` |
| `xcgui_anima_lifecycle_test.exe` | 25600 | `cdc7467669de0f33b557566d0ab18a5b15b99dc6b3e80dd75c0d85915a6293a4` |
| `xcgui_anima_state_test.exe` | 18944 | `7d3375963d50b8126b64eb561c2a91588f8ac2fd2739c0d0a36932d69d7e5631` |

另含 `fixtures/tree.xml`、`listbox.xml`、`list.xml`、`listview.xml` 四个固定样本。每个交付件都由 `Copy-Verified` 与构建输出逐字节校验。

## 六、原件与历史保护

| 保护对象 | SHA-256（执行前后一致） |
|---|---|
| `XCGUI.dll` | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |
| `XCGUI.lib` | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |
| `module_xcgui.h` | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |

`xcgui_recovered/` 全树哈希在构建前后一致，旧恢复校验器两次退出 0；旧 265／2786 测试源码未改写（构建脚本对 2786 源码另做前后哈希比对）。`VERIFICATION-118.md`、`VERIFICATION-112.md`、`VERIFICATION-110.md`、`VERIFICATION.md`、`EVIDENCE*.md` 保持当时记录，本批未改写。

## 七、本批未满足的合同条目

1. **全量导出／原序号**：仍是 134 个临时压缩序号，`missing=1872`、`original-ordinal mismatches=134`；门禁如实退出 1。
2. **全量真实行为**：`implemented=134`、`not_implemented=1872`，不满足 2006/0。
3. **窗口／控件／事件／布局**：未实现；动画无法作用到真实控件几何，逐帧 `pos` 是本工程定义的可观测标量。
4. **资源／格式／绘图后端**：ZIP／RC、内置模板、图像／SVG／D2D 仍缺失；私有字体集合清理故障未解决。
5. **未对照项**：无效句柄路径（原库终止进程）、时序插值、`Start` 后 `ReleaseEx` 组合，见第三节。
6. **边界**：不承诺原库全部未公开行为、任意无效指针可恢复、极端输入／并发、内部 C++ 布局或完整 GUI 等价。
