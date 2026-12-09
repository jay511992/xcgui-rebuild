# 本轮验收：112 / 2006 个导出，完整合同未通过

本轮新增 `XFont_GetFont`、`XFont_CreateFromFont`，并修正原生字体所有权、HDC 查询、类型链和自动释放。**只交付已验证的普通字体路径**；私有字体加载没有通过清理，不计覆盖。

- 当前台账：**2006 个唯一名称，implemented=112，not_implemented=1894**；字体 15/20，剩余模板 7 项。
- 分组：16 模板／节点 + 6 XML + 26 工具 + 4 加载／路径 + 12 缓动 + 10 句柄／类型 + 23 动画 + 15 字体。
- 90 项隔离对照、**744 条观测一致**；正常／原库进程不混用句柄或 C++ 对象。
- 全库门禁实际 **退出 1**：仅 112 个名称／槽位，缺 1894 个，112 个原序号不符。不能二进制替换原库。
- [110 项历史报告](<.\docs\VERIFICATION-110.md>)、[22 项历史报告](<.\docs\VERIFICATION.md>) 与模板历史证据均保留，不改写当时结论。

## 真实命令与日志

从工作区根 `.` 实际执行：

```powershell
pwsh -NoProfile -File .\xcgui_rebuild\build.ps1 -Configuration Release
# 实测退出 0：仅当前子集验收
python -B .\xcgui_rebuild\tools\check_full_exports.py --dll .\xcgui_rebuild\dist\x64\XCGUI_rebuilt.dll
# 实测退出 1：全库门禁未满足
python -B .\xcgui_rebuild\tools\check_preservation.py --check "$env:PI_SCRATCH_DIR\font-sources-before.json"
# 实测退出 0：本轮初始保护基线未变
```

最终原始日志位于本会话 scratch：`acceptance-native112-final.log`、`full-contract-native112-final.log`、`xcgui-acceptance-steps.json`（20 个实际 executable/arguments/exitCode 记录）、`xcgui-rebuild-build/cmake-release/Testing/Temporary/LastTest.log`。像素记录为 `font-native-pixel-report.json`，交付哈希记录为 `native112-delivery-hashes.json`。

下表列出构建入口的全部 20 个子命令及实际退出码。`T=xcgui_rebuild/tools`、`D=xcgui_rebuild/dist/x64`、`B=$PI_SCRATCH_DIR/xcgui-rebuild-build/cmake-release`、`O=B/Release`、`S=$PI_SCRATCH_DIR/xcgui-rebuild-release-preservation-before.json`；均为本次实际参数的路径缩写。对照命令保留对应测试名，完整 label 参数和绝对路径在 JSON 中。

| # | 实际子命令（路径缩写） | 实测结果 | 退出 |
|---:|---|---|---:|
| 1 | `python -B T/check_preservation.py --capture S` | 原件、恢复树及旧源码基线捕获 | 0 |
| 2 | `python -B xcgui_recovered/verify_recovery.py` | 既有恢复校验通过 | 0 |
| 3 | `python -B T/check_abi.py` | 112 声明 = **104 SDK + 8 静态 ABI 证据**；精确子集 `.def` | 0 |
| 4 | `cmake -S xcgui_rebuild -B B -G "Visual Studio 17 2022" -A x64` | 清空构建目录后重新配置 | 0 |
| 5 | `cmake --build B --config Release --parallel` | 新 DLL、导入库和所有测试生成 | 0 |
| 6 | `python -B T/check_binary.py --dll D/XCGUI_rebuilt.dll --test ...`（8 个交付 EXE） | PE32+/0x8664，112 导出／112 槽，无转发、延迟或原库导入；8 EXE 导入新 DLL | 0 |
| 7 | `D/xcgui_temp_test.exe` | **265 检查，0 失败** | 0 |
| 8 | `D/xcgui_xml_test.exe` | **2786 检查，0 失败**，六 API 成功／失败计数均非零 | 0 |
| 9 | `python -B T/compare_oracle.py --oracle O/xcgui_utility_original_probe.exe --rebuilt D/xcgui_utility_test.exe` | 26 API，50 条观测一致 | 0 |
| 10 | `python -B T/compare_oracle.py --oracle O/xcgui_ease_original_probe.exe --rebuilt D/xcgui_ease_test.exe` | 12 API，624 条浮点位级观测一致 | 0 |
| 11 | `ctest --test-dir B -C Release --output-on-failure` | **14/14 通过** | 0 |
| 12 | `python -B T/compare_oracle.py --oracle O/xcgui_loader_path_original_probe.exe --rebuilt D/xcgui_loader_path_test.exe` | 4 API，22 条观测一致 | 0 |
| 13 | `python -B T/compare_oracle.py --oracle O/xcgui_object_model_original_probe.exe --rebuilt D/xcgui_object_model_test.exe` | 33 API，24 条观测一致 | 0 |
| 14 | `python -B T/compare_oracle.py --oracle O/xcgui_font_original_probe.exe --rebuilt D/xcgui_font_test.exe` | 原有 13 字体 API，10 条观测一致 | 0 |
| 15 | `python -B T/compare_oracle.py --oracle O/xcgui_font_sources_original_probe.exe --rebuilt D/xcgui_font_sources_test.exe` | 新原生桥接 14 条观测一致；**新库 340／原库 274 检查，0 失败** | 0 |
| 16 | `python -B T/check_font_pixels.py` | **25 张 128×64 BGRA，819200 字节相等，0 差异** | 0 |
| 17 | `python -B xcgui_recovered/verify_recovery.py` | 执行后既有恢复校验仍通过 | 0 |
| 18 | `python -B T/check_preservation.py --check S` | 原件／恢复树／265 项源码不变；脚本另断言 XML 源码不变 | 0 |
| 19 | `python -B T/generate_coverage.py` | 仅上述当前子集检查成功后生成台账 | 0 |
| 20 | `python -B T/check_coverage.py` | 2006 唯一名称；112 实现、1894 未实现，阶段规模未改 | 0 |

复制 DLL／LIB／三份公共头／8 EXE／4 XML 样本逐文件验证字节一致。原库 SHA-256 在隔离调用前由构建入口门禁检查，新原生 oracle 还在进程内校验绝对路径和哈希。每侧首尾检查没有加载对方 DLL。

## 内容、所有权与复核

详见 [本轮字体证据](<.\docs\EVIDENCE-FONT-NATIVE.md>) 和 [逐 API 机器关联](<.\docs\font-native-coverage.csv>)。

实际验证 Arial 的 6 种样式 × 像素／点两种单位；大小 20.5、公共整数信息 20；GetFont 返回可调用的真实原生 Font，克隆是独立对象，绘制全部像素相等。新库额外验证删除源对象后仍可绘制；HFONT 输入由调用方成功删除后仍能查询／绘制。引用负数、默认自动销毁、零引用释放和重复销毁有实际断言。

本轮仅做**一次**只读复核：未发现支持路径的实现缺陷；指出测试未断言调用方 HFONT 删除成功，以及两个清理测试可能因创建 NULL 假通过。三处断言已补强，随后重跑本报告的整条干净验收，未删弱旧测试，未追加广泛复核。

对照不比较原库初始化的 5 个内置对象或绝对句柄序号；比较字段、像素和各自基线的存活增量。原库 274 与新库 340 的计数差来自新库额外独立所有权／安全检查及各自初始化验证，不忽略输出字段或像素差异。

## 真实阻碍与未满足导出

- `XFont_CreateFromFile/Mem` 在受控有效 TTF 下确实解码并画出私有家族，但原库清理时以 **0xC0000002** 终止；最小系统 GDI+ 集合试验也在字体销毁后、集合析构时同样终止。
- 独立私有集合草案的清理也未通过；保持 family、复用集合、顺序装卸及 GDI 内存字体替代路线未形成可验证交付。原始失败输入／输出／代码保留在 scratch，未当作通过结果。
- `XFont_CreateFromRes` 静态路径依赖内存私有字体加载，成功测试尚未到达；`CreateFromZip/ZipMem` 未实现。五入口都不导出、不计完成。
- `XFont_CreateFromFont` 当前仅支持所测普通可枚举字体；外部不可枚举私有集合与完整 D2D 行为不承诺。普通字体测试不能消除已知格式／后端阻碍。
- 全库仍缺 **1894** 个导出及相应成功／失败／GUI／资源测试；248 个未公开导出仅 **8** 个已建立并使用静态 ABI 证据，其余 **240** 个未完成。完整别名目标关系尚未验收。

这是本机所测系统／后端路线的实际验收阻碍，不声称其他未来实现路线绝无可能。未联网、下载字体／符号／依赖、安装软件或永久更改系统配置。

## 八项合同状态

| 合同项 | 状态 | 当前证据与缺口 |
|---|---|---|
| 1 全量导出与 ABI | **未满足** | 112/2006 名称、槽位；缺 1894、原序号不符 112；8/248 未公开 ABI 有证据，不是完整 2006 定义 |
| 2 全量真实行为 | **未满足** | 112 项在记录输入下有实现／调用；1894 未实现，私有字体和未测格式不计完成 |
| 3 旧成果与全量回归 | **部分满足，完整条件未满足** | 265/2786 源码不变且零失败、14 CTest、20 命令退出 0；但全库 GUI／资源／格式测试并未完成，失败私有试验不能并入全绿 |
| 4 窗口／控件／事件／布局 | **未满足** | 未实现完整端到端窗口／控件及交互消息循环，字体画布不是 GUI 验收 |
| 5 格式／资源／绘图／系统 | **未满足** | 普通原生字体像素验证通过；私有集合清理阻碍、ZIP/RC/图像/SVG/D2D 等仍缺 |
| 6 隔离对照与独立性 | **满足本轮所测运行路径** | 90 API／744 条对照、像素零差异、双向映像隔离；新 DLL 无原库导入／转发／加载依赖，不混用对象 |
| 7 完整交付／证据一致 | **部分满足，完整条件未满足** | 当前 112 子集、头／库／8 测试和证据同步；仍有 1894 及家族阻碍；历史报告保留 |
| 8 原件和无关成果不变 | **满足本轮检查** | 原 DLL/LIB/SDK、6449 个恢复文件和两份旧源码哈希不变；恢复校验前后与最终复查退出 0 |

## 本次交付哈希

链接时间戳／PDB 标识会使下一次构建哈希变化；下表来自本报告最后一次实际构建，不声称跨构建恒定。

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 133632 | `364fd699b7fbb15a3f39ecd72e6acb43310e0f4a8c69d2b8235804a83aae873b` |
| `XCGUI_rebuilt.lib` | 24262 | `ea83475efbe1e7aed279bd0233f749a6c797fbb0cd46205e9abb441ff70f8839` |
| `xcgui_rebuild.h` | 617435 | `d9e7686b63f26e7b42cdf6f6d561556d012e091389df6364d7e3a296ce4e4dc5` |
| `xcgui_temp.h` | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| `xcgui_undocumented.h` | 1516 | `fcbef71705bdcf6dae29e93c73ded4b18fd47c884a086a2e42753f67b7f4a5b8` |
| `xcgui_temp_test.exe` | 45056 | `1a2c9dd71d37aefcb3ecc99b92210b0a4d9ee0dde3775755c198a572cbe8634b` |
| `xcgui_xml_test.exe` | 115712 | `2a66d9dc60c0cf96baa9a0f88c0d735ee6ff649f29a4b7af1182f2c578b42962` |
| `xcgui_utility_test.exe` | 20480 | `cd8ca064b3a878bfabffffe1c52e28e539b4dc89faad8333e0e8c4ce3bbb44f1` |
| `xcgui_ease_test.exe` | 16896 | `a076c664e6537e1166a6219364787657a9b2ba2131e8275795eb25265807a314` |
| `xcgui_loader_path_test.exe` | 16896 | `ee2519c894e805ebe655af4bc3ae4f34e96da6524c574d3b5a3f7e7983729420` |
| `xcgui_object_model_test.exe` | 22016 | `6bf9ed0092d674a9ce0a6112abe8274b3767c0e18df4d6ecf714e3f3c6ca6815` |
| `xcgui_font_test.exe` | 16896 | `21a2db4c3bbd8a237d60648b117d4af931bb3f3e07c2b2305c70a5ba851aaaec` |
| `xcgui_font_sources_test.exe` | 72192 | `57fe8bd1558301b1239eac0859e81b8f1d6bce2e0977bab0a39771947719b94c` |
| `fixtures/tree.xml` | 657 | `95676c8a2b271c06a585141f4c16c1d5ef0eec9c8271fcb5d7c738e7956aff9c` |
| `fixtures/listbox.xml` | 364 | `41449effadd1e8358a575d3fcd53d3d0250dd0f4a06a8c5d617d3e228ae75e6a` |
| `fixtures/list.xml` | 857 | `d66035b11663ac1487bafddc67d164d745a0ddb5831458dafcc2d30976838a85` |
| `fixtures/listview.xml` | 533 | `e49b64a9b54d9f7880696462e4db06ffe1dcc21013a2bd52a97ff5e707e529ac` |

## 原件／旧成果保护

| 项目 | SHA-256（执行前后相同） |
|---|---|
| 原 `XCGUI.dll` | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |
| 原 `XCGUI.lib` | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |
| 官方 `module_xcgui.h` | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |
| 恢复树（6449 文件） | `45fa721da9e6354609c6f243da8e3b248305e545758b87dd1947d0c5b4cb1d95` |
| 265 项测试源码 | `e51ea2a4203fbaadbe9db4db8cc7f816334b04a9956040f1c9267c1dca12425d` |
| 2786 项测试源码 | `def239c03ea421e802b5721b09a6c1ad496c1351da522fb3c9ca43bad97a5f2e` |

**结论：本轮原生桥接及当前子集通过；2006 项完整合同未通过，缺失与系统清理阻碍仍明确保留。**
