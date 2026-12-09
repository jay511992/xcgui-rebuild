# 当前验收索引：193 / 2006 导出

最新正式结果见 [VERIFICATION-193.md](VERIFICATION-193.md)：**193 已实现／1813 未实现；171 个唯一导出隔离对照、2659 条一致记录；37/37 子命令、32/32 CTest、28 件交付**。本批新增 20 项原生 GDI，正式 dist smoke 6732 检查通过、隔离原件 6798 检查通过、937 条观测一致。`XDraw_*` 当前 28/134，剩余 106；七个 XTemp 仍未实现。

全库门禁仍退出 1：193/2006 名称与槽位、1813 缺失、0 多余、193 原序号不匹配。最新入口要求绝对 PI_SCRATCH_DIR，并使用本机已安装 VS CMake 的进程 PATH 路由；完整命令、保护／产物哈希、已验证／未验证边界与真实环境清单均在最新报告。OOM／其他 OS／任意 caller-HDC 并发、GDI+ 17 项与不透明矩阵、全部剩余导出仍未通过完整验收。

下面是 **22 项 XML 批次历史报告原文**，其中时间、数量、哈希和“本次”均指当时批次，不代表当前状态。后续各批独立报告保持原文；旧画布 paint 因果推断的撤回见 [EVIDENCE-XDRAW-CORE.md](EVIDENCE-XDRAW-CORE.md)。

---

# 六个 XML 加载 API：Release 交付与八项验收

## 结论

**八项验收全部满足，当前无阻碍。** 六个新加载导出已独立实现，原有 16 项保持可调用；最终 DLL 恰好 **22** 个命名导出。覆盖为 **2006 个唯一导出 / implemented=22 / not_implemented=1984**，剩余 `XTemp_*` **7** 项。

这是模板／节点／属性及 UTF-8 XML 加载的可用子集，**不是完整 XCGUI 替代物，不是整个阶段 2 完成，也不是原库全部行为等价证明**。本次没有执行、加载、链接、调用、转发或修改原始 DLL／LIB。

工作区：`.`。正式变更及交付均在 `xcgui_rebuild/`；构建中间文件、测试输入、保护快照和日志仅在本会话 `PI_SCRATCH_DIR`。

## 已实际执行的干净验收入口

从工作区根目录执行的最终命令：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release
```

- **最终退出码：0**。
- 最终执行时间：**2026-11-07 04:56:49–04:57:18 UTC**。
- 干净构建目录：`%PI_SCRATCH_DIR%\xcgui-rebuild-build\cmake-release`；本配置原目录先删除再配置。
- 实测工具链：MSVC **19.44.35227.0**、Visual Studio 2022 BuildTools、Windows SDK **10.0.26100.0**；使用已有 CMake／Python，不下载或安装。
- 配置、编译、链接成功；最终完整日志中未发现 `warning/error/警告/错误`。
- 完整成功日志：`%PI_SCRATCH_DIR%\xcgui-release-acceptance-final.log`。原始日志不复制进项目。

[构建入口](<.\build.ps1>) 依次执行原件快照、旧恢复校验、ABI、干净 x64 构建、交付字节核验、二进制检查、两个交付 EXE、两个 CTest、旧成果再次校验，全部通过后才生成并核对覆盖台账。

首轮完整入口曾在**覆盖检查器**退出 1：前导下划线的 `_XC_AddType` 被检查器错误分族。源码构建及行为测试当时已通过；修正检查器遵守旧分类后，重跑上述同一命令，最终干净验收退出 0。首轮日志保留在会话 scratch，没有将其计作成功。

## 逐条验收

| # | 判定 | 实际观察的证据 |
|---|---|---|
| 1 独立实现与接口一致 | **满足** | 六个源适配器实际读取文件／字符串／字节跨度，经独立解析器生成真实模板、属性及有序节点。公共头、`.def` 和最终 DLL 名称集合恰好 22 项；官方返回类型、参数和 `WINAPI` 核验 **22/22，退出 0**。原有 16 项均实际调用，旧测试 265 项零失败。 |
| 2 XML 内容得到验证 | **满足** | 四个样本的外壳、章节及选择规则关联静态 dispatcher／node-copy 证据；覆盖并列前置 `head`、注释、嵌套、中文、实体及未知后代标签。实测断言模板类型、根／列顺序、父子结构、`itemID`、属性文本及资源引用；加载对象参与查询、修改、模板／节点深克隆与销毁，克隆互不影响。资源仅作为文本，不宣称解析。 |
| 3 类型与 Ex 双输出正确 | **满足** | 三种来源均覆盖普通 `{1,2,4,8,16,32}` 和 Ex `{12,48}`。实测 12 输出 **项8／头4**，48 输出 **项32／组16**；失败时有效输出清空。文件普通列表允许零／一列，内存／字符串要求至少两列；Ex12 允许空列且项章节可选，均有测试和静态说明。 |
| 4 实际调用与回归通过 | **满足** | 通过新公共头和生成导入库的实际测试：**旧 265 项、新增 2786 项，全部零失败，两个 EXE 退出 0**。六个新 API 各自成功／失败计数均非零。UTF-8 两种 BOM、坏 XML／类型／路径、NULL、无效／截断长度、Ex NULL／别名输出、零／一／多列、更新／克隆／释放均覆盖；保护页验证显式无 NUL 字节跨度和输入不变。有效缓冲区前提下的这些非法参数不崩溃。 |
| 5 干净构建与交付成功 | **满足** | 工作区根目录实际执行约定 Release 命令，最终退出 **0**；scratch 中重新干净配置／构建。DLL、匹配 LIB、公共头、两个 EXE、四个样本均交付；9 个交付文件与本次构建／源输入的 SHA-256 一致。CTest **2/2** 通过，无编译或链接错误。 |
| 6 二进制独立性 | **满足** | 离线检查 DLL 为 **PE32+ / machine 0x8664**，恰好 **22 名称／22 个不同导出槽位**，无 NULL／转发导出。三个映像不导入原始 `XCGUI.dll`，延迟导入目录均为 0；两个 EXE 确实导入 `XCGUI_rebuilt.dll`。两套测试开始和结束的原 DLL 未加载断言通过。离线检查退出 **0**。 |
| 7 证据、文档及覆盖一致 | **满足** | 每个新 API 已关联官方声明位置、原件 VA、F/M/D/P/N 内部函数、独立定义和公共调用测试；另有支持格式／安全扩展／未确认边界。CSV／Markdown 与原始导出顺序、序号及 VA 一致，**2006 唯一、22 已实现、1984 未实现、XTemp 剩余7**。阶段 2 仍为 **57 总数、6 完成、51 未实现**，包括 13 XTemp、29 XC_Load、7 XLayout、8 XRes，并非 57 个剩余 XTemp。 |
| 8 原件与旧成果不变 | **满足** | 三个原件执行前后 SHA-256 一致；最终还对比了**任务开始前的初始快照**，不只是最后一次构建的新快照。恢复目录 **6449 个文件**的名称／字节哈希全一致；旧恢复校验器前后及最终复查均退出 **0**。旧 265 项测试源码 SHA-256 保持不变。 |

实现与逐 API 静态证据见 [EVIDENCE.md](<.\docs\EVIDENCE.md>)；使用说明见 [README.md](<.\README.md>)；阶段分类见 [PLAN.md](<.\docs\PLAN.md>)。

## 实测行为计数

[XML 测试](<.\tests\temp_xml_test.cpp>) 的最终实测：

| 新 API | 成功调用 | 失败调用 |
|---|---:|---:|
| `XTemp_Load` | 26 | 46 |
| `XTemp_LoadEx` | 14 | 52 |
| `XTemp_LoadFromString` | 26 | 48 |
| `XTemp_LoadFromStringEx` | 14 | 51 |
| `XTemp_LoadFromMem` | 25 | 52 |
| `XTemp_LoadFromMemEx` | 15 | 54 |

| XML 检查分组 | 实际检查数 |
|---|---:|
| 全六 API／全部类型／BOM／真实内容／克隆 | 1874 |
| 文件与内存列差异／列表变更 | 180 |
| 损坏／不支持格式／类型／文件／规模 | 394 |
| Ex 输出清空／NULL／别名 | 27 |
| 属性／大小写／实体／Ex 元数据 | 152 |
| 只读跨度／保护页／截断 | 143 |
| 额外模块独立性和每 API 成败计数断言 | 16 |
| **新增合计** | **2786** |

[旧回归源码](<.\tests\temp_api_test.cpp>) 未修改，原有 **265** 项全通过。两套程序一次直接运行共 **3051** 次行为检查；CTest 另从构建目录重复运行两套程序，**100% tests passed, 0 tests failed out of 2**。

只读观察器仅检查本工程公共 ABI 返回对象的实际内部字段，未增加任何检查用导出，不直接调用私有加载函数，也不宣称原内部 ABI 兼容。

## 最终交付文件及本次 SHA-256

交付目录为 `xcgui_rebuild/dist/x64/`。下列文件均与本次 Release 构建或对应源码／样本字节一致：

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| [XCGUI_rebuilt.dll](<.\dist\x64\XCGUI_rebuilt.dll>) | 80384 | `30580d020053f0c1d005ffe1ab013f7162e9724bbc9acc8f725cd0e3e7746c8e` |
| [XCGUI_rebuilt.lib](<.\dist\x64\XCGUI_rebuilt.lib>) | 6416 | `20009e14296f2838466e7596c8111f16f7fc5fa981444195faae07d7ce9b53a6` |
| [xcgui_temp.h](<.\dist\x64\xcgui_temp.h>) | 3539 | `915eaef5c17d8b6efbecb070c5d2e97fbc438d073e6e6c61a2defb41cda9adf8` |
| [xcgui_temp_test.exe](<.\dist\x64\xcgui_temp_test.exe>) | 45056 | `c3f909248b24f0ba44d9ed495f133b8b63eb022e716b400f40f2a3d31c10274c` |
| [xcgui_xml_test.exe](<.\dist\x64\xcgui_xml_test.exe>) | 115712 | `c5084cdd6fb26d9441fe4f234c81bdac2bb8b6eb1d4ff2749af8a48946518770` |
| [tree.xml](<.\dist\x64\fixtures\tree.xml>) | 657 | `95676c8a2b271c06a585141f4c16c1d5ef0eec9c8271fcb5d7c738e7956aff9c` |
| [listbox.xml](<.\dist\x64\fixtures\listbox.xml>) | 364 | `41449effadd1e8358a575d3fcd53d3d0250dd0f4a06a8c5d617d3e228ae75e6a` |
| [list.xml](<.\dist\x64\fixtures\list.xml>) | 857 | `d66035b11663ac1487bafddc67d164d745a0ddb5831458dafcc2d30976838a85` |
| [listview.xml](<.\dist\x64\fixtures\listview.xml>) | 533 | `e49b64a9b54d9f7880696462e4db06ffe1dcc21013a2bd52a97ff5e707e529ac` |

这些哈希标识本次交付，不是跨次构建逐字节可复现性的承诺。

## 原件与旧成果保护证据

任务初始快照：`%PI_SCRATCH_DIR%\xcgui-xml-preservation-before.json`；本次构建也单独采集并校验了 `xcgui-rebuild-release-preservation-before.json`。最终 [保护核验](<.\tools\check_preservation.py>) 对初始快照再次退出 **0**。

| 保护项 | 执行前后相同的 SHA-256 |
|---|---|
| 原 [XCGUI.dll](<.\XCGUI.dll>) | `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d` |
| 原 [XCGUI.lib](<.\XCGUI.lib>) | `332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca` |
| 官方 `module_xcgui.h`（工作区父目录） | `08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e` |
| `xcgui_recovered/` 全部 6449 个文件的有序名称／内容哈希映射摘要 | `45fa721da9e6354609c6f243da8e3b248305e545758b87dd1947d0c5b4cb1d95` |
| 不变的旧 `temp_api_test.cpp` | `e51ea2a4203fbaadbe9db4db8cc7f816334b04a9956040f1c9267c1dca12425d` |

[旧恢复校验器](<.\xcgui_recovered\verify_recovery.py>) 在任务开始、本次构建前／后和最终复查均退出 **0**：**6435 函数、6433 反编译、2 个汇编回退、2006/2006 导出**。这项校验只证明旧成果完整性；新 DLL 的可调用性由上述实际测试单独验证。

## 离线与一致性复查

以下工具在最终交付上实际执行并退出 **0**：

- [check_abi.py](<.\tools\check_abi.py>)：官方 22 项声明及 `.def`；
- [check_binary.py](<.\tools\check_binary.py>)：最终 DLL 与两个 EXE，PE32+ x64、精确 22 导出、槽位及非转发、普通／延迟导入独立性；
- [check_coverage.py](<.\tools\check_coverage.py>)：[coverage.csv](<.\docs\coverage.csv>)／[COVERAGE.md](<.\docs\COVERAGE.md>) 与原始 2006 导出身份、状态、阶段及七个剩余模板名称；
- 原件／旧成果对比和旧恢复校验器；
- 会话 scratch 的临时交付审计：9 文件复制哈希、六项官方行号／原件 VA／实现／测试映射、源码公共头与导出／覆盖集合、本地文档引用和 UTF-8 格式。临时审计曾将台账行号误判为旧统计，已限定到统计语境并重跑通过。

二进制仅依赖正常 Windows API 和 MSVC／CRT 运行库；这里没有声称对系统所有传递依赖做逐文件哈希验证或监控后台网络流量。

## 支持边界与真实未覆盖范围

- 支持合法 UTF-8（有／无 BOM）的模板片段、节点和属性；限额为 **16 MiB、128 层、100000 元素、每元素 4096 属性**。字符串以首个 NUL 结束；内存使用显式字节跨度，可无 NUL，可接受一个末尾 NUL，内嵌 NUL 拒绝。
- 资源引用保持文本；不解析 ZIP／RC／资源、不会创建或渲染窗口／控件、不执行布局。
- DTD、外部实体、其他编码、CDATA 和显著文本不支持；原静态路径的 PCDATA／CDATA 空标签孩子未复现。XML 解析器不访问 URI 或展开外部实体。
- 本地中文／空格路径支持；UNC／设备／网络盘拒绝。原全局搜索目录／回调未实现，当前目录相对解析不宣称原库等价。
- NULL／别名输出守卫、非法长度、严格 UTF-8 和规模限制是明确安全扩展。仍要求输入跨度／NUL 字符串和输出位置有效；不承诺悬空指针、无效地址或不足缓冲区可恢复。
- Ex12 只存有证据的 start/count，不发明第三 DWORD；极端数值／locale、并发／分配失败、更多原库 XML 容忍路径和内部 C++ ABI 均未确认。
- 剩余模板导出准确为 `XTemp_Get`、`XTemp_LoadZip`、`XTemp_LoadZipEx`、`XTemp_LoadZipMem`、`XTemp_LoadZipMemEx`、`XTemp_LoadZipRes`、`XTemp_LoadZipResEx`，没有用占位导出增加覆盖。
- 阶段 2 **57** 项中仅 **6** 项已交付，仍余 **51**；全库仍余 **1984** 项。测试通过不解释为完整原库、所有未公开行为、内部布局或像素级 UI 等价。
