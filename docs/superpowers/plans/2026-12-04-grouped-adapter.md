# 分组适配器文本实现计划

**目标：** 在现有AdapterObject/Cell上补齐XAdListView有SDK的分组及子项文本数据入口，以支持后续可视ListView。参考[参考实现实测](../../../.scratch/repair-20261204/group-contract/REPORT.md)。Tree节点新增依赖真实控件，留在W08/W11共同处理。

一个owner负责src/adapters/xadlistview.cpp、adapter_model.h/cpp新增类型处理、object_model.h追加Kind，以及独立测试/比较器/文档。若图片owner占用object_model.h，仅在分组scratch候选修改并输出最小补丁。不得变更已有Kind数值或假造图片持有行为。

- [ ] 从剩余CSV选择XAdListView_下非Image且abi_source=official_sdk的24入口（Group_GetTextEx已有SDK声明，最初扫描遗漏；未纳入本批24项，另批实现）。保存逐API签名、原ordinal和源依赖。
- [ ] 当前正式包缺入口RED；参考实现实际校准独立分组/子项的列名、插入位置、Unicode、失败输出、组/列删除、清空层级、引用计数及指针寿命。未填Group单元格崩溃作为参考实现边界独立记录。
- [ ] 复用真实AdapterObject生命周期实现组数据模型，保持调用方持有文本稳定；保留参考实现数据级行为，控件通知待真实ListView接入，不能宣称UI已验证。
- [ ] 完整scoped构建、逐API双端比较、重复销毁/卸载和独立公共头/LIB消费者通过。
- [ ] 独立审查和公共Release，实际dist smoke、原ordinal/ABI/coverage通过后更新计数；继续图片数据、控件绑定和其余工作流。

主会话单写公共整合CMake/exports/catalog/build；所有生产文件在公共验收执行时保持冻结。小批完成不替代全库2006目标。

## 2026-12-04 独立审查裁定

24项独立数据证据已接受；10项参考实现绑定分支及两项删除返回仍未实现。本批保留完整候选，不进入当前299正式包或implemented集合。补丁换行修复由原实现者闭合；后继W09/W11以真实ListView完成绑定和同步。当前ABI分类以`docs/abi-inventory.csv`及本轮pending-functions.csv为准。

## 2026-12-04续作公共验收

24个分组数据入口计入332行为核定集合。现有ListView同步通过9个回调增删/销毁场景、1105控件增长及12轮实际包卸载检查；相关实际dist消费者和104项CTest通过。44个控件支撑入口仍保持pending，界面焦点/箭头/滚动条等外观差异不以数据或回调安全测试替代。参考实现对部分回调内销毁输入会访问冲突，这些不作为参考实现成功返回的等价观察。详见[332验收报告](../../VERIFICATION-332.md)。
