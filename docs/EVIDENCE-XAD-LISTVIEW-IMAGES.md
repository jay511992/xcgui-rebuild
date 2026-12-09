# ListView 分组/子项图片与命名文本

本批补全 `XAdListView_Group_GetTextEx` 及12个 Group/Item 图片入口。13项真实调用、213条数据观察和引用寿命与固定参考实现一致；真实图片模板、独立审查、公共89步骤/113CTest和实际dist验收通过，正式覆盖332→345项。

## 接口和原序号

| Group 接口 | 原 ordinal | Item 接口 | 原 ordinal |
|---|---:|---|---:|
| `XAdListView_Group_AddItemImage` | 90 | `XAdListView_Item_AddItemImage` | 106 |
| `XAdListView_Group_AddItemImageEx` | 91 | `XAdListView_Item_AddItemImageEx` | 107 |
| `XAdListView_Group_GetImage` | 97 | `XAdListView_Item_GetImage` | 112 |
| `XAdListView_Group_GetImageEx` | 98 | `XAdListView_Item_GetImageEx` | 113 |
| `XAdListView_Group_SetImage` | 101 | `XAdListView_Item_SetImage` | 116 |
| `XAdListView_Group_SetImageEx` | 102 | `XAdListView_Item_SetImageEx` | 117 |
| `XAdListView_Group_GetTextEx` | 100 | — | — |

`Group_GetTextEx` 按参考声明省略 `WINAPI`；x64声明、参数和返回值由公共 ABI 检查核验。Group 与 Item 的列空间各自独立，名称区分大小写，允许重名和空名；按名称访问取第一个匹配列。

## 数据与寿命合同

分组和子项的图片使用现有 typed `Cell`/`ImageCell`，保留源/帧身份和各自引用数。插入顺序、命名/索引读写、NULL清空、重复列、共享源、列/行/组删除、DeleteAll、adapter Destroy/Release、默认自动销毁、强制销毁以及保留WIC原生数据均包含在213条实际观察中。

同一图片自赋值有一个实测差异：Group 替换先持有新图片，再释放旧cell；Item 替换先释放旧cell。如果 Item 是默认自动销毁图片的唯一持有者，再赋同一图片会使该帧失效，读取图片为NULL。候选仅在 ListView Item 替换路径保留这一参考实现语义；通用 `ImageCell` 仍使用先取得新引用的既有合同。Group 与 Item 共享同一替换顺序会改变参考实现可观察行为。

新图片插入在行/组/cell和实际绑定控制器所需分配完成后才取得调用方图片引用；失败时保留原数据、控制器计数、现有引用和调用方零引用图片。实际分配失败测试涵盖16种绑定/未绑定插入及替换情形：938项检查、36次真实失败注入通过。

参考实现 Group 插入位置99会崩溃，已由旧调试寄存器与插入路径确认；此输入没有可比较的有效参考实现返回。候选检查越界并返回-1，将其单独列为候选边界检查。重复列和追加位置-1均在完整有效序列中保留。

## 已取得的证据

- [数据fixture及三侧验证](../.scratch/repair-20261204/listview-images/data/fixture-freeze.json)：参考实现350检查、候选动态354检查、链接消费者364检查；13项均有正调用，213条观察一致，两个动态进程均真实卸载。
- [固定参考实现日志](../tests/fixtures/listview_images_original.log)与[完整预期](../tests/listview_image_expected.json)。
- [比较器测试](../.scratch/repair-20261204/listview-images/integration/comparator-green-02/process.json)：10项通过，逐项拒绝缺失/重复/错误OBS或CALL、错误ordinal、非正检查、进程失败、伪PASS和未卸载。
- [根构建数据消费者](../.scratch/repair-20261204/listview-images/integration/root-data-consumers-01/receipt.json)：动态354项、链接364项、213条观察一致；分配失败938项检查通过。
- [工具回归](../.scratch/repair-20261204/listview-images/integration/python-tools-01/process.json)：180项通过；最终图片绑定fixture及新增八项拒错测试已通过。
- [上一正式包真实smoke](../.scratch/repair-20261204/listview-images/integration/baseline-dist-live-smoke/process.json)：1036检查、12轮清理和12次真实动态库卸载通过。

## 模板验收中的几何修正

自定义与默认模板已在GDI+/WIC的真实窗口中观察到图片，替换、清空、复用、换绑以及九种旧绑定场景均有运行证据。分组行右边界曾为参考实现467、实现465，原因是候选给垂直滚动条预留14而非参考实现12个逻辑像素。共享布局和track绘制已统一为12。参考实现在96、120、144、192及回到96 DPI的有/无滚动条十种状态测量支持这一修正。最终fixture恢复全部原有完整矩形及原值，并新增两个滚动条状态观察。

[最终模板对照](../.scratch/repair-20261204/listview-images/binding/acceptance-r3-comparison.json)八个参考实现/候选进程均通过：自定义GDI 324检查/254观察、WIC 326检查/256观察；默认GDI 88检查/68观察、WIC 90检查/70观察。每进程均有13项正调用、零句柄增量和真实卸载。主会话按当前严格比较器复读完整日志，并核对最终源码快照及152张BMP存在，见[采用记录](../.scratch/repair-20261204/listview-images/integration/final-binding-adoption.json)。

图片中心颜色与其他图片颜色为零参与精确观察；边缘插值计数、采样区域和参考实现shape内部几何保留在每个进程的`receipt.json`诊断中。BMP保存实际绘制结果，不将边缘栅格差异声明为完整像素缓冲一致。

144 DPI时参考实现目标纯色区为529像素（WIC子项为552），候选为576；中心12×12均为144个目标色像素且位置一致。该插值差异属于仍待完成的渲染支撑范围。默认/自定义模板的完整根矩形、文字、索引、图片身份、引用及清理仍须精确一致。新增[八项拒错测试](../.scratch/repair-20261204/listview-images/integration/binding-geometry-green-01/process.json)通过；其中明确拒绝删除矩形后仅用origin或diagnostics替代公开观察。

## 真实环境验收清单

- [x] Windows x64数据动态/链接消费者与固定参考实现完整对照。
- [x] 13项源码ABI与原ordinal接线；候选导出集合400项。
- [x] 自定义及默认Group/Item模板在GDI+/WIC中真实显示图片，替换、清空、复用、换绑、完整矩形和144 DPI中心观察一致。
- [x] 独立整合审查、公共MSVC Release、全套CTest及实际dist消费者通过。
- [x] 按公共接受结果更新正式覆盖345项和剩余1661项函数清单。

唯一续作状态见[当前检查点](../.scratch/repair-20261204/progress.md)。
