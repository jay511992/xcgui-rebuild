# W09 Map / Table 数据基础证据

本批提供 38 个 SDK 数据和生命周期入口：5 个 `XAd_*` 生命周期、6 个 Map 文本入口、27 个 Table 列/行/文本/整数/浮点/类型入口。完整名称、原 ordinal、SDK 精确签名与行号、底层源码证据路径见 [R1 API 清单](../.scratch/repair-20261204/adapters/r1/api-evidence-r1.csv)。62 行覆盖本次三个家族的全部导出；Sort、11 个公开图片入口及 12 个未公开别名列入后续批次。

独立审查确认 38 项数据与生命周期行为。主会话按原合同将完整 `XAdTable_Sort` 递延到 W11：参考实现有效路径需要真实绑定控件及其状态/界面同步。本次 R1 已移除生产实现和正式消费者的 Sort 依赖，保留研究源码与 40 组顺序向量，详见 [report-r1.md](../.scratch/repair-20261204/adapters/report-r1.md)。

验证环境是 Windows 10.0.19045 x64、MSVC 19.44.35227、VS CMake 3.31.6-msvc6、Python 3.14。参考实现版本 <reference-version>；独立进程使用 `tests/oracle_support.h` 的 SHA256 门禁，并以只读文件句柄固定绝对路径后加载。新库运行时枚举模块检查参考实现未加载，PE 检查确认无参考实现导入、延迟导入和转发。

## 已验证的行为

Map 类型为 106，Table 为 103，二者 base type 为 102，type-ex 初始为 0，类型链包含 102 和具体家族。初始引用为 0，自动销毁开启。关闭自动销毁时 Release 可返回负数；重新开启不立即销毁，下一次 Release 在计数不大于 0 时注销并释放对象。Destroy 忽略正引用计数，真实删除对象和数据。测试同时检查句柄数、失效后的类型查询和 1500 次槽位复用。

Map 键区分大小写，允许空字符串键；重复 Add 覆盖现有字符串并返回 TRUE，Set 缺失键返回 FALSE。文本复制调用者缓冲区，空值保存为空串，缺失文本也返回非空的空串指针。插入其他键不改变已有文本指针。

Table 的 AddColumn 对空、null 或重名列返回 -1，大小写不同的列可以共存；新列补空单元格。SetColumn 清空行及原列，按逗号拆分，返回包含空项和重名项的参考 token 数，实际列省略空项和重名。它仅在去掉首尾 ASCII 空格后仍有至少两个字符时裁剪，因此 `" a "` 与全空格 token 保留。null SetColumn 返回 0 并保留数据，空字符串返回 1 并清空数据。

单元格分别存储 int、float、UTF-16 字符串；空单元格类型为 -1。数值 getter 不自动转换类型；失败不写输出，测试检查前后护栏。索引和命名的 setter 均替换整个单元格类型。AddRowTextEx 的 null 值返回 -1；普通 AddRowText、两种 InsertRowText 和 SetItemText 的 null 值保存为空串。插入允许位置等于行数，拒绝负数及越界；DeleteRowEx 拒绝非正数量，正常过长范围裁到末尾。DeleteRowAll 保留列；DeleteColumnAll 同时清行。文本指针在其他单元格更新、插入行及增加列时保持有效，持有该单元格的行删除、类型替换或销毁后失效。

## 底层实现链

创建/引用/销毁链为 `050500` → `026510` 注册、`050590`/`050A30`/`0596F0` 析构 → `026AB0` 注销。Table 行容器链覆盖 `0512F0`、`051420`、`051580`、`0517F0`、`051AD0`、`051D90`，列定位为 `051E10`/`051EC0`。SetColumn 分词为 `004170` → `0039C0`；Map 查找/更新链为 `059840`、`059D40`、`05A0A0`、`05A3E0`。CSV 列出各 API 的完整路径；[source-chain-evidence.txt](../.scratch/repair-20261204/adapters/source-chain-evidence.txt) 保留前期采集的 70 个源码证据文件，包含供 W11 使用的排序研究。

公共内部接口在 `src/adapters/adapter_model.h`。所有家族通过 `AdapterObject` 复用注册、引用、自动销毁和 dispose 回调；MapObject/TableObject 从它派生。Cell 使用分别分配的 variant，Row 保存 unique_ptr，以保持文本地址在结构变化时稳定。新增 Kind 为 adapter_map=7、adapter_table=8，原有 0..6 保持原值。后续 Tree/ListView 家族需追加自己的 Kind、类型链，并扩展 LookupAdapter 的家族判断；图片需先接入真实图片所有权模型。

## R1 RED / GREEN / 包路径证据

- [comparator-red.log](../.scratch/repair-20261204/adapters/r1/comparator-red.log)：新增测试在旧比较器上产生 4 个失败子例，参考实现/实现记录的零 checks、负调用次数均被错误接受。
- [comparator-green.log](../.scratch/repair-20261204/adapters/r1/comparator-green.log)：13 项测试通过。当前唯一数据模式要求 checks 为正整数，38 个必需 API 各有且仅有一条正整数 CALL；拒绝零/负数、缺失、重复、未知名称和仅 PASS 的记录。
- [真实记录变异结果](../.scratch/repair-20261204/adapters/r1/comparator-negative-results-r1.json)：22 个负例全部拒绝；旧排序模式的零调用/零检查记录现在因模式已退出正式验收而拒绝。
- [acceptance.log](../.scratch/repair-20261204/adapters/r1/acceptance.log)：3/3 适配器定向 CTest 通过；新消费者仅从暂存包头文件/import LIB 编译，按插入顺序检查 12×3 文本、整数和浮点，完成 1500 次创建/销毁。本次 1701 检查通过，模块枚举部分会随系统模块数量变化。
- [候选双端报告](../.scratch/repair-20261204/adapters/r1/candidate-build/adapter-oracle/comparison.json) 与 [暂存包双端报告](../.scratch/repair-20261204/adapters/r1/package-comparison/comparison.json)：299 条数据观察逐条一致，38 API 均有真实正调用，所有非 Sort 调用次数与审查前一致；参考实现/实现独立加载、销毁、实际卸载。
- [binary-evidence-r1.json](../.scratch/repair-20261204/adapters/r1/binary-evidence-r1.json)：本次 scoped 快照为 275 导出，其中 38 项是本批适配器；Sort 名称不存在，ordinal 176 为零洞。原 ordinal、其他空槽及无参考实现依赖检查通过。
- [sdk-signature-validation.json](../.scratch/repair-20261204/adapters/sdk-signature-validation.json)：保留此前 50 个公开原型的核对结果，本批 38 项 ABI 未变。历史 39 项/265 候选报告和初始 226 包 RED 记录保留为修订前证据。

## W11 排序研究

归档 [xadtable.cpp](../.scratch/repair-20261204/adapters/r1/research-before-r1/src/adapters/xadtable.cpp)、[原探针](../.scratch/repair-20261204/adapters/r1/research-before-r1/tests/adapter_data_test.cpp) 和 [40 向量 fixture](../.scratch/repair-20261204/adapters/r1/research-before-r1/tests/fixtures/adapter_data_expected.json) 保留完整研究。0/1/12/40/99 行的整数、浮点、UTF-16、混合空值升降序中，独立数据排列与真实参考实现 ListBox 绑定后的数据顺序相同；大表相等值顺序不保证稳定。

参考实现排序链 `050F40` → `050B00`/`050CA0` → `05D950`/`05DEC0` 最后通过 `0FF850`/`112AD0` 同步控件。该研究尚缺同条件的真实实现控件绑定、选择状态及界面同步，完整公开入口由 W11 实现后验收。

## 待集成和未验证范围

参考实现未绑定控件的非空 Table Sort 在前期独立探针中访问异常，exit -1073741819，证据为 [sort.log](../.scratch/repair-20261204/adapters/sort.log)。本批生产库不提供该入口。实现后的 List/ListBox/ComboBox 绑定、行事件及界面同步由 W11 接入。

本批不实现图片入口和 12 个未公开 Item 别名；11 个公开图片入口依赖真实图片生命周期，别名需 x64 ABI 和共享地址门禁。退出时仍有活对象、并发访问同一适配器、无效指针、超长 SetColumn token 及其他 OS/MSVC 版本未验证。有效调用按 UI 线程使用，退出前显式释放适配器。

主会话使用 [R1 接入说明](../.scratch/repair-20261204/adapters/r1/integration.md) 和新片段完成公共整合。比较器 CLI 参数保持不变，结果集合只含 `oracle-data`、`rebuilt-data`。275 是本批 scoped 快照；主会话计划合并图片增量一次发布到 299，正式包结果待公共验收。

## 真实环境验收清单

- [x] R1 比较器缺陷 RED/GREEN，所有当前入口要求正调用、正 checks。
- [x] 独立参考实现进程的 SHA gate、精确路径加载、数据与引用/销毁校准。
- [x] 全源码候选 动态库 构建，原 ordinal 与依赖检查。
- [x] 暂存 动态库/导入库/公开头文件的新消费者编译和调用。
- [x] 暂存包动态消费者加载、38 API 数据对照、销毁、FreeLibrary 后实际卸载。
- [x] 正式生产/消费者无 Sort 依赖，scoped 动态库 的 ordinal 176 为零洞。
- [ ] 主会话 R1 复审、299 公共 Release、正式 dist 消费者验收。
- [ ] W11 真实实现控件的绑定/排序/删除界面同步验收。
