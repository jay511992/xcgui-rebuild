# 332个行为入口公共验收

当前公共包验收 **332/2006 个行为入口，剩余1674项行为未完成**。PE保留387个候选导出，其中55个仍明确待补完整行为；另有1619项尚未导出。公共Release 87/87步骤、104/104 CTest通过；实际dist 30场景包验收、原ordinal及ABI通过。覆盖台账按行为核定集合记录332项。

## 本轮结果

- Windows x64 MSVC Release：公共验收87/87步骤通过；全套104/104 CTest通过。`release-332-grouped-imagecopy-r1/` 保存步骤、构建日志、输入快照和产物清单，184项构建输入在验收期间未变化。
- 新正式 `dist/x64/` 有55个文件。PE导出候选387/2006，base36、1935个序号槽、1548个空槽；所有已有导出保持原ordinal，ABI/导出/导入校验通过。
- 实际dist包消费者30/30场景通过：分组数据24入口含177条预期观察、4825检查和9次卸载；图片Map/Table七入口两后端动态/链接消费者和实际卸载通过；ListView九个回调变更场景各127检查且清理为0并实卸载，1105控件增长6724检查；失败状态的空GDI+ Bitmap在GDI+/D2D链接包边界各11检查通过；12轮ListView包消费者1036检查且12次真实卸载。
- 图片裁剪/复制参考实现与实际包对照、无效原生Bitmap边界对照通过。参考实现对照覆盖310个已核定入口。严格图片资源计数不使用容差或重试：通知线程由测试专用GDI+ token同步，正负原生DC控制能检出计数增减；发布失败路径3366检查、1536次故障注入通过。
- 旧的正式308基线中，9个Table绑定同步入口和`XAd_Destroy`/`XAd_Release`两个适配器销毁路径经真实绑定反例确认尚未闭合，因此保持导出但退回待完成行为集合。本次净增行为完成数24：新增已核定35项、退回待补11项。

## 两种剩余数的含义

`docs/coverage.csv`有2006个唯一参考实现导出，332项标为implemented、1674项标为not_implemented。387个当前候选导出中，332项行为已核定，55项导出状态存在但仍待补完整行为（44个ListView控件支撑入口+11个Table绑定/销毁入口）。因此PE导出门禁报告缺1619个未导出的函数；行为门禁报告剩余1674项。所有已存在导出均无额外项且ordinal零差异。

## 已验证与待验证

**已验证**：本轮列出的构建、104项测试、PE/ABI/ordinal、实际dist图片与分组消费者、回调清理和真实卸载、资源严格计数、两个无效Bitmap后端边界。

**仍待验证/完成**：剩余1674项完整行为及最终2006导出门禁；44项ListView支撑入口的逐项行为；11项Table绑定/销毁义务；尚未实现的13个ListView分组文本/图片入口。参考实现在创建/结束/绘制回调里执行部分销毁或清空会访问冲突，这类无有效参考实现返回的路径不作为行为等价观察；本轮对应候选侧以可清理、可卸载的安全性门禁验收。此前截图显示的焦点边框、箭头与滚动条外观差异仍属于控件支撑未完成范围。

## 真实环境复验清单

- [x] Windows x64 MSVC Release，87公共步骤及104项CTest。
- [x] 实际dist目录的30场景图片/分组/控件消费者和动态卸载。
- [x] PE机器、精确候选导出、ABI与原ordinal检查。
- [x] `coverage.csv`/`COVERAGE.md`与332行为核定集合一致。
- [ ] 剩余1674项逐函数门禁与2006导出最终验收。
- [ ] ListView 44个支撑入口及13个剩余分组文本/图片入口全部完成。

严格全库门禁按合同返回1：`names=387/2006; missing=1619; extra=0; export-ordinal mismatches=0; behavior remaining=1674`。这表示目标仍未完成，不改变本轮子集验收结果。

分组24个数据入口、7个Map/Table图片入口和4个图片裁剪/复制入口已通过本轮公共包核验。ListView回调删除/延迟销毁与1105控件增长已在实际包验证；44个控件支撑入口仍待完整行为验收，旧Table绑定相关11个入口也保留待补。下一批处理 `XAdListView_Group_GetTextEx`（ordinal 100）及12个Group/Item图片入口（ordinals 90、91、97、98、101、102、106、107、112、113、116、117）。

**证据入口：** [本轮收据](../.scratch/repair-20261204/release-332-grouped-imagecopy-r1/receipt.json) · [公共Release日志](../.scratch/repair-20261204/release-332-grouped-imagecopy-r1/public-release.stdout.log) · [CTest与公共步骤](../.scratch/repair-20261204/release-332-grouped-imagecopy-r1/xcgui-acceptance-steps.json) · [实际dist 30场景收据](../.scratch/repair-20261204/release-332-grouped-imagecopy-r1/post-release-package-smoke/receipt.json) · [检查点](../.scratch/repair-20261204/progress.md)。
