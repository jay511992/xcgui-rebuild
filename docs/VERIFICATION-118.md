# 本批验收：118 / 2006 个导出，完整合同未通过

新增 `XC_GetDefaultFont`、`XC_SetDefaultFont`、`XC_GetTextSize`、`XC_GetTextShowSize`、`XC_GetTextShowSizeEx`、`XC_GetTextShowRect`；独立实现真实普通 GDI+ 测量及默认引用，并修复真实 DLL 卸载时的 Runtime 清理死锁。

- 台账：**2006 个唯一名称，implemented=118，not_implemented=1888**。
- 组成：16 模板／节点 + 6 XML + 26 工具 + 4 加载／路径 + 12 缓动 + 10 句柄／类型 + 23 动画 + 15 普通字体 + **6 文本／默认字体**。
- **96 项隔离对照、1650 条观测一致**；本批新增 906 条，2396 对 SIZE／19168 字节相等；原有字体 25 张画布／819200 字节仍相等。
- 干净 MSVC x64 构建通过，**17/17 CTest、23 个子命令退出 0**；旧 **265 + 2786** 实际检查零失败。九轮真实装载／卸载、165 检查通过。
- **全库门禁实际退出 1**：118/2006 名称／槽位、缺 1888、额外 0、118 个原序号不符。完整别名关系与全库行为仍未验收，不能二进制替换原库。

现行 [README](<.\README.md>)、[路线](<.\docs\PLAN.md>)、[覆盖台账](<.\docs\COVERAGE.md>) 与本报告一致。[112 项报告](<.\docs\VERIFICATION-112.md>)、[110 项报告](<.\docs\VERIFICATION-110.md>)、[22 项报告](<.\docs\VERIFICATION.md>) 与 [模板历史证据](<.\docs\EVIDENCE.md>) 不改写当时结论。

## 真实命令与退出码

从工作区根 `.` 实际执行：

```powershell
pwsh -NoProfile -File .\xcgui_rebuild\build.ps1 -Configuration Release
# 实测退出 0：只验收当前 118 项子集
python -B .\xcgui_rebuild\tools\check_full_exports.py --dll .\xcgui_rebuild\dist\x64\XCGUI_rebuilt.dll
# 实测退出 1：完整 2006 项门禁未通过
```

原始日志仅在当前 `PI_SCRATCH_DIR`：`acceptance-text118.log`、`full-contract-text118.log`、`xcgui-acceptance-steps.json`（23 个 executable/arguments/exitCode 记录）、`xcgui-rebuild-build/cmake-release/Testing/Temporary/LastTest.log`。字节报告为 `font-native-pixel-report.json`、`text-measure-record-report.json`；当前交付哈希为 `text118-delivery-hashes.json`，采集依据为 `text118-doc-inputs.json`。

下表是构建入口全部 **23** 个实际子命令及退出码。路径缩写：`T=xcgui_rebuild/tools`、`D=xcgui_rebuild/dist/x64`、`B=$PI_SCRATCH_DIR/xcgui-rebuild-build/cmake-release`、`O=B/Release`、`S=$PI_SCRATCH_DIR/xcgui-rebuild-release-preservation-before.json`。完整绝对路径、label 及参数保留在 JSON 中；下列比较命令省略 label，但不省略对应测试名。

| # | 实际子命令（路径缩写） | 实测结果 | 退出 |
|---:|---|---|---:|
| 1 | `python -B T/check_preservation.py --capture S` | 捕获原件、恢复树、旧源码基线 | 0 |
| 2 | `python -B xcgui_recovered/verify_recovery.py` | 既有恢复校验通过，不代表行为重建完成 | 0 |
| 3 | `python -B T/check_abi.py` | 118 = **110 SDK + 8 静态 ABI 证据**；当前精确子集 .def | 0 |
| 4 | `cmake -S xcgui_rebuild -B B -G "Visual Studio 17 2022" -A x64` | 清空配置目录后重新配置 | 0 |
| 5 | `cmake --build B --config Release --parallel` | DLL、匹配导入库及全部测试生成 | 0 |
| 6 | `python -B T/check_binary.py --dll D/XCGUI_rebuilt.dll --test ... --load-test D/xcgui_default_font_unload_test.exe` | 118 非转发名称／槽位；9 静态导入测试 + 1 无静态导入的动态测试；无原库／延迟导入 | 0 |
| 7 | `D/xcgui_temp_test.exe` | **265 检查，0 失败** | 0 |
| 8 | `D/xcgui_xml_test.exe` | **2786 检查，0 失败**；六加载 API 成功／失败真实调用 | 0 |
| 9 | `D/xcgui_default_font_unload_test.exe` | **9 轮真实卸载、165 检查**；仅默认槽持有字体，模块消失、GDI 计数稳定 | 0 |
| 10 | `python -B T/compare_oracle.py --oracle O/xcgui_utility_original_probe.exe --rebuilt D/xcgui_utility_test.exe` | 26 API／50 观测一致 | 0 |
| 11 | `python -B T/compare_oracle.py --oracle O/xcgui_ease_original_probe.exe --rebuilt D/xcgui_ease_test.exe` | 12 API／624 位级观测一致 | 0 |
| 12 | `ctest --test-dir B -C Release --output-on-failure` | **17/17 通过** | 0 |
| 13 | `python -B T/compare_oracle.py --oracle O/xcgui_loader_path_original_probe.exe --rebuilt D/xcgui_loader_path_test.exe` | 4 API／22 观测一致 | 0 |
| 14 | `python -B T/compare_oracle.py --oracle O/xcgui_object_model_original_probe.exe --rebuilt D/xcgui_object_model_test.exe` | 33 API／24 观测一致 | 0 |
| 15 | `python -B T/compare_oracle.py --oracle O/xcgui_font_original_probe.exe --rebuilt D/xcgui_font_test.exe` | 原有 13 字体 API／10 观测一致 | 0 |
| 16 | `python -B T/compare_oracle.py --oracle O/xcgui_font_sources_original_probe.exe --rebuilt D/xcgui_font_sources_test.exe` | 原生桥接 14 观测一致；**新库 340／原库 274 检查，0 失败** | 0 |
| 17 | `python -B T/check_font_pixels.py` | **25 张 128×64 BGRA／819200 字节相等，0 差异** | 0 |
| 18 | `python -B T/compare_oracle.py --oracle O/xcgui_text_measure_original_probe.exe --rebuilt D/xcgui_text_measure_test.exe` | 六新 API／**906 观测**；**新库 10429／原库 10441 检查，0 失败** | 0 |
| 19 | `python -B T/check_text_records.py` | **2396 对 SIZE／19168 字节相等，0 差异** | 0 |
| 20 | `python -B xcgui_recovered/verify_recovery.py` | 执行后旧恢复校验仍通过 | 0 |
| 21 | `python -B T/check_preservation.py --check S` | 原件／恢复树／旧 265 源码不变；入口另断言 2786 源码不变 | 0 |
| 22 | `python -B T/generate_coverage.py` | 仅当前子集实际验收通过后生成台账 | 0 |
| 23 | `python -B T/check_coverage.py` | 2006 唯一名称；118 实现、1888 未实现；CSV／Markdown／分类一致 | 0 |

复制 DLL／LIB／三头／十个测试 EXE／四个 XML 样本，共 **19 件**，每件与已验收构建或源码字节一致。九个普通 EXE 必须静态导入新 DLL；动态卸载 EXE 必须没有该导入。全部检查为 PE32+ x64／0x8664，无原库导入、延迟导入或 PE 转发器。

编译通过但**不是零警告**：专用原库文本 oracle 的局部变量保留一条 C4456 遮蔽警告，原始位置与输出在构建日志中；没有把该警告写成测试失败，也没有在哈希采集后重建。

## 六项行为、隔离与卸载修复

逐项官方行号、原序号、静态入口、实现和测试关联见 [文本证据](<.\docs\EVIDENCE-TEXT-MEASURE.md>) 与 [六行 CSV](<.\docs\text-measure-coverage.csv>)。

- 八组 Arial 字号／样式；中文、代理对、组合字符、嵌入 NUL、尾随空格、TAB、换行；显式／自动长度、32 标志、七种宽度、SIZE canary、输入不变和紧邻保护页的非 NUL 跨度。
- GenericTypographic、原生大小阈值加量、TAB 0/20、格式／trimming 的替换优先级、Rect 的 GDI+ 对齐忽略与不同长度规则均有实测；不是套用直觉规则。
- 默认初始 NULL；**XInitXCGUI 尚未实现**，须调用方显式设置真实字体。设置占一份引用、重复设置不增、切换释放旧引用；NULL 清空和无效输入守卫是安全扩展，不声称与原件全部无效路径等价。
- 原库只在专用隔离进程经固定绝对路径／SHA-256 门禁后执行；新 DLL／正常测试不加载、链接或转发原库，两侧首尾互查映像，不交换句柄／内部 Font。
- 初版动态卸载确实卡在 FreeLibrary，失败日志 `unload-before-fix.log` 保留。修复为显式 GDI+ 通知 Hook／Unhook、SuppressBackgroundThread，以及默认 Font 在 Runtime 前释放后真实 Shutdown。**没有 pin 模块或省略清理**；修复后九轮卸载真实通过。
- 本轮仅一次只读复核；指出保存二进制流应在 close 后检查状态，已修正并重跑整条干净验收，没有追加第二轮广泛复核。

906 新观测加原有 744 = **1650**。两份文本 SIZE 流 SHA-256 为 `cbd646c2fdeb5ed1c9f60f95247003a87f264ace8af64fba4f6cb50de2d72a4d`；检查器比较全部字节，不以摘要相等替代内容检查。

阶段规模保留 **16 / 56 / 1182 / 301 / 451**；当前已实现分别 **16 / 6 / 46 / 15 / 35**。不能把六项文本归到阶段 2 或改变总量口径。

## 真正阻碍与仍未完成的工作

- 私有字体 File/Mem 原库试验真实解码／绘制后，清理以 **0xC0000002** 终止；最小系统 GDI+ 私有集合试验也在 Font 销毁后、集合析构时同样终止。独立草案清理也未通过，保留失败而不计完成。
- `XFont_CreateFromRes` 的静态路线依赖内存加载，成功测试**尚未到达**；Zip/ZipMem 未实现。五个字体加载入口均不导出。没有实际 RC／ZIP 成功或失败验收可宣称。
- 本轮普通 Runtime 卸载修复**没有证明私有集合清理已解决**；外部不可枚举私有 Font、完整 D2D、跨 DPI／系统字体的结果恒同不承诺。见 [字体历史证据](<.\docs\EVIDENCE-FONT-NATIVE.md>)。
- **1888 个导出是尚未实现的后续工作**，不是全部归因于系统环境；窗口／控件／事件／布局、完整图像／SVG／ZIP／RC／资源后端仍未验收。
- 全库 248 个未公开导出仅 **8** 个已建立并使用静态 ABI 证据，其余 **240** 个未完成。全部名称、原序号和别名关系是长期目标，当前头声明和原件恢复覆盖不能充当行为完成数。

未下载、安装、联网获取依赖，未永久修改系统配置。临时脚本、构建、日志、分析复制体和字节流仅在本会话 scratch；持久改动限于批准的重建目录。

## 八项合同状态

| 合同项 | 状态 | 当前证据与缺口 |
|---|---|---|
| 1 全量导出与 ABI | **未满足** | 118/2006 名称／槽位；缺 1888、额外 0、原序号不符 118；8/248 未公开 ABI 已建立证据，不是全量定义 |
| 2 全量真实行为 | **未满足** | 118 项在记录输入下有独立实现与调用；1888 未实现，失败私有字体及未测格式不计完成 |
| 3 旧成果与全量回归 | **部分满足，完整条件未满足** | 265/2786 源码不变且零失败；17 CTest、23 命令退出 0；全库 GUI／资源／格式回归仍缺，失败试验不并入全绿 |
| 4 窗口／控件／事件／布局 | **未满足** | 完整端到端窗口、控件、布局和交互消息循环未实现，文本／字体测试不是 GUI 验收 |
| 5 格式／资源／绘图／系统 | **未满足** | 普通 Font 像素与 GDI+ 文本尺寸通过；私有集合、ZIP/RC、图像/SVG、完整 D2D 等仍未完成 |
| 6 隔离对照与独立性 | **满足本批所测运行路径** | 96 API／1650 观测、819200 像素字节与 19168 文本字节相等；映像隔离、无原库导入／转发／依赖，不混用对象 |
| 7 完整交付／证据一致 | **部分满足，完整条件未满足** | 当前 118 子集、头／库／10 EXE 和证据同步；仍缺 1888 及家族／别名／后端验收；历史报告保留 |
| 8 原件和无关成果不变 | **满足本批检查** | 原 DLL/LIB/SDK、6449 恢复文件、两份旧测试和受保护历史报告哈希不变；恢复校验前后退出 0 |

## 当前已验收构建的交付哈希

链接时间戳／PDB 标识会使未来构建哈希变化；下表取自本报告对应的实际构建，不声称跨构建恒定。采集后只补文档，不重新构建二进制。

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| [XCGUI_rebuilt.dll](<.\dist\x64\XCGUI_rebuilt.dll>) | 137728 | `5eadac5f5350f15be88eee23c29942544fca483f6d6820af69ac74cd36956ea7` |
| [XCGUI_rebuilt.lib](<.\dist\x64\XCGUI_rebuilt.lib>) | 25572 | `b8276f5c22484e9fd3fbb522ca4b336296504b13b95b685a8298628f4e03b12d` |
| [xcgui_rebuild.h](<.\dist\x64\xcgui_rebuild.h>) | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| [xcgui_temp.h](<.\dist\x64\xcgui_temp.h>) | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| [xcgui_undocumented.h](<.\dist\x64\xcgui_undocumented.h>) | 1516 | `fcbef71705bdcf6dae29e93c73ded4b18fd47c884a086a2e42753f67b7f4a5b8` |
| [xcgui_temp_test.exe](<.\dist\x64\xcgui_temp_test.exe>) | 45056 | `119e9738769f0bc66ab97e9f29d0a7ef7f47e66699ea84e4b905d0f200a0b2f7` |
| [xcgui_xml_test.exe](<.\dist\x64\xcgui_xml_test.exe>) | 115712 | `6fdc0421418a491d64743e297662c2845bd5bc78980cbefc35c2bde0043f1ac5` |
| [xcgui_utility_test.exe](<.\dist\x64\xcgui_utility_test.exe>) | 20480 | `278d9caa1d70b6e52cd26647f6a5356878d3befe4330afeb74fd7f04c2c3e6c4` |
| [xcgui_ease_test.exe](<.\dist\x64\xcgui_ease_test.exe>) | 16896 | `b3cd2c6448d3c7203cda61106d1e5c423060cb9cd28c7baccb8836f0b48dd30f` |
| [xcgui_loader_path_test.exe](<.\dist\x64\xcgui_loader_path_test.exe>) | 16896 | `72f9b05dc4af68fc2486d47727e2838511ece6bd3587d03cfc8670db036d7f86` |
| [xcgui_object_model_test.exe](<.\dist\x64\xcgui_object_model_test.exe>) | 22016 | `29156a61eb8837eca5c5820e344c4d41572c3c749aaec7a26184c9aef3c881eb` |
| [xcgui_font_test.exe](<.\dist\x64\xcgui_font_test.exe>) | 16896 | `4be6792d8186d5aa13613c85224fbf685894fa442258013c2feaf716fc7bd257` |
| [xcgui_font_sources_test.exe](<.\dist\x64\xcgui_font_sources_test.exe>) | 72192 | `340e4dc45a98e762eacd71316666e938de5bb76db16d1579f2ef64cc668eeb78` |
| [xcgui_text_measure_test.exe](<.\dist\x64\xcgui_text_measure_test.exe>) | 59392 | `776602c3b1f9bc5bbcce90839d0e0771b76b59d301dd953691c735760afc6f5e` |
| [xcgui_default_font_unload_test.exe](<.\dist\x64\xcgui_default_font_unload_test.exe>) | 36864 | `c9357d07b7324b8d65df97aa6e4bb7a520063d76ac8146d26688d2e9d4a6fd56` |
| [tree.xml](<.\dist\x64\fixtures\tree.xml>) | 657 | `95676c8a2b271c06a585141f4c16c1d5ef0eec9c8271fcb5d7c738e7956aff9c` |
| [listbox.xml](<.\dist\x64\fixtures\listbox.xml>) | 364 | `41449effadd1e8358a575d3fcd53d3d0250dd0f4a06a8c5d617d3e228ae75e6a` |
| [list.xml](<.\dist\x64\fixtures\list.xml>) | 857 | `d66035b11663ac1487bafddc67d164d745a0ddb5831458dafcc2d30976838a85` |
| [listview.xml](<.\dist\x64\fixtures\listview.xml>) | 533 | `e49b64a9b54d9f7880696462e4db06ffe1dcc21013a2bd52a97ff5e707e529ac` |

## 原件／旧成果保护

本批初始基线为 scratch `advance113-before.json`、`advance113-protected-sources.json`（文件名 113 不代表覆盖数）；另有构建链自身的 before/after 保护。执行后原件与恢复树如下，各哈希与初始值相同：

| 项目 | SHA-256（前后相同） |
|---|---|
| [原 XCGUI.dll](<.\XCGUI.dll>) | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |
| [原 XCGUI.lib](<.\XCGUI.lib>) | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |
| 官方 module_xcgui.h | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |
| 恢复树（6449 文件） | `45fa721da9e6354609c6f243da8e3b248305e545758b87dd1947d0c5b4cb1d95` |
| [265 项测试源码](<.\tests\temp_api_test.cpp>) | `e51ea2a4203fbaadbe9db4db8cc7f816334b04a9956040f1c9267c1dca12425d` |
| [2786 项测试源码](<.\tests\temp_xml_test.cpp>) | `def239c03ea421e802b5721b09a6c1ad496c1351da522fb3c9ca43bad97a5f2e` |

两份旧源码、112/110/22 历史验收及模板历史证据在额外保护快照中逐文件比对不变。原生字体旧关联仍使用真实 LF 行号：GetFont 公共头 11729／实现 116，CreateFromFont 公共头 11668／实现 97，没有为新增默认槽移动旧位置。

恢复校验器输出 `functions=6435 decompiled=6433 unrecovered=2 exports=2006/2006`，这是**原件恢复清单／保护证据**，不是新 DLL 的 2006 项实现证明。

**结论：六项文本／默认字体增量与当前 118 项子集通过；完整合同未通过，1888 项未实现、118 个原序号不符及私有字体／GUI／资源／后端缺口继续保留。**

## 最终只读一致性复查

补齐本批文档后，实际执行当前会话 scratch 校验脚本：

```powershell
python -B "$env:PI_SCRATCH_DIR\final-text118-check.py"
# 实测退出 0：文档／产物／证据一致；内部全库门禁仍保留退出 1
```

脚本逐个核对本地文件链接及 LF 行号、六行新增证据／两行旧字体关联、19 件交付哈希及构建复制一致性、八项合同状态、17 个真实 CTest 记录与 23 个零退出记录，并重查 906 行文本观测及全部 19168 字节。它另实际运行以下只读命令：

| 实际复查（项目路径缩写） | 退出 |
|---|---:|
| `python -B xcgui_rebuild/tools/check_abi.py` | 0 |
| `python -B xcgui_rebuild/tools/check_coverage.py` | 0 |
| `python -B xcgui_rebuild/tools/check_preservation.py --check $PI_SCRATCH_DIR/advance113-before.json` | 0 |
| `python -B xcgui_recovered/verify_recovery.py` | 0 |
| `python -B xcgui_rebuild/tools/check_full_exports.py --dll xcgui_rebuild/dist/x64/XCGUI_rebuilt.dll` | **1（未满足）** |

完整实际参数／退出码／输出及哈希保存在 scratch `final-text118-check-report.json`。另经进程枚举确认 scratch／交付目录下本批 xcgui 测试和 probe EXE 无残留；快照为 `text118-owned-processes.json`。原件、6449 恢复文件、两份旧源码和四份受保护历史文档仍与本批初始快照一致。复查没有重建或改变上述 19 件产物，也没有把完整合同的退出 1 改成成功。
