# Map/Table 图片单元实现计划

> 使用subagent-driven-development推进，一个owner负责完整行为、直接调用方与scoped验收；主会话负责公共整合。

**目标：** 在已正式验收的308基础上完成Map/Table图片单元。当前11项中，7项可独立闭合；4个新增/插入图片行入口必须连同真实List/ListBox同步实现后才能正式计数。

**设计：** 扩展既有Cell类型，保留int/float/wstring的索引和生命周期，新增图片持有类型。Table的单元替换/删行/删列正常释放；Map删除项的图片引用行为单独按参考实现实现。图片源/帧业务继续由图片owner单写，本批只用现有公开XImage生命周期接口。

**技术：** Windows x64，C++17，MSVC，真实GDI+/WIC图片，CMake及Python比较器。

**契约：** [全库契约](../specs/2026-12-02-full-function-repair-design.md)；[参考实现合同](../../../.scratch/repair-20261204/adapter-image-contract/REPORT.md)。原动态库/导入库/SDK/recovered及旧测试只读，不联网安装，不转发参考实现或固定成功充数。当前正式308，分组24仍仅scoped。

已确认行图片入口调用0x1800512f0/0x180051420，依赖ListBox（类型28）或List（类型27）的选择、缓存行和重绘同步。ListView为另一控件，不能代替此合同。本批先交Map三项及Table图片Get/GetEx/Set/SetEx七项；四个行入口的数据实现保留为候选。旧Table行增删、清空和SetColumn的同源同步义务由本owner一并核查、提供公开反例与准确清单，主会话据证据确定补偿和验收状态。

## 重点风险

- 同图赋值须在默认autoDestroy下保持存活和引用；新图获取失败不能先消耗旧图。
- Map跨类型Add/Set的返回值不同，Set不能悄悄转换原类型；Table允许转换。
- Map删项参考实现遗留图片持有，与仍在Map中的图片项销毁不同；不得套用统一RAII改变可观察引用，也不必泄漏C++单元内存。
- 多行/多表共享图片、删除列/重设列/销毁适配器时，保留其他持有和源像素。
- 新Cell替代项不能改变既有38API的数值/文本类型或短字符串指针寿命；不引入参考实现绑定控件欠项。

## Task 1：11入口及直接生命周期消费者

**文件：** `src/adapters/adapter_model.h/.cpp`、`xadmap.cpp`、`xadtable.cpp`；新`tests/adapter_image_test.cpp`、对应包消费者/比较工具/真实日志拒错测试、`docs/EVIDENCE-ADAPTER-IMAGES.md`。允许独立scratch候选，真实公共文件由主整合。分组candidate对共享adapter_model的未采用hunk不得覆盖本批。

**接口：**

```cpp
BOOL WINAPI XAdMap_AddItemImage(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage);
HIMAGE WINAPI XAdMap_GetItemImage(HXCGUI hAdapter, const wchar_t* pName);
BOOL WINAPI XAdMap_SetItemImage(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage);
int WINAPI XAdTable_AddRowImage(HXCGUI hAdapter, HIMAGE hImage);
int WINAPI XAdTable_AddRowImageEx(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage);
int WINAPI XAdTable_InsertRowImage(HXCGUI hAdapter, int iRow, HIMAGE hImage);
int WINAPI XAdTable_InsertRowImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, HIMAGE hImage);
BOOL WINAPI XAdTable_SetItemImage(HXCGUI hAdapter, int iRow, int iColumn, HIMAGE hImage);
BOOL WINAPI XAdTable_SetItemImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName, HIMAGE hImage);
HIMAGE WINAPI XAdTable_GetItemImage(HXCGUI hAdapter, int iRow, int iColumn);
HIMAGE WINAPI XAdTable_GetItemImageEx(HXCGUI hAdapter, int iRow, const wchar_t* pName);
```

- [ ] 核对11SDK/原ordinal/内部实现链，逐项保存证据；检查参考实现合法绑定条件是否新增本批必须闭合的行为。
- [ ] 当前正式308缺11名RED；复用两后端63检查，补默认autoDestroy同图/共享源/NULL/替换/类型/列/失败测试，保存完整OBS和每入口正CALL。
- [ ] 扩展真实Cell图片持有和全部直接清理路径。Map SetItemText跨类型现有入口按参考实现返回TRUE且不更改；Map删项保留图片引用语义并释放本地单元存储；Table图片单元替换/销毁正确释放。
- [ ] 参考实现/候选双端观察一致，旧38数据与24图片回归通过，至少9次真实卸载、重复多行共享/清理、实际包公共头/LIB消费者；比较器拒绝失败、缺/零/重复CALL和缺OBS。
- [ ] 交完整report.md/json、可重放最小补丁、集成片段及有效同版证据。独立审查、公共Release和实际dist验收后才能增正式计数。

七项完整入口与四项待控件入口分别记录证据；只有真实行为及受影响旧入口共同通过才能授予对应完成状态。未公开Item别名、Sort和分组绑定不据此自动完成。

## 2026-12-04 公共验收状态

Map三项与Table图片单元四项共7个入口已进入332行为核定集合；公共Release 104 CTest及实际dist双后端动态/链接调用、九轮卸载均通过。四个新增/插入行图片入口仍需真实List/ListBox同步，不能因ListView绑定通过而计入完成。受影响旧Table绑定/销毁的11项API仍列pending。详见[332验收报告](../../VERIFICATION-332.md)。
