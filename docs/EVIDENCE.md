# 22 项模板 API：行为证据与不确定性

## 方法与证据等级

- **参考 ABI**：`..\module_xcgui.h`（SHA-256 `08A1E357904CFDC0C802776E9781DF1B1C7F62316434E3F8AA81E4B4C844882E`）。函数名、参数、返回类型以此为准。
- **语义证据**：`xcgui_recovered/decompiled/0010/` 中对应地址的 Hex-Rays 伪代码，以及必要的内部函数。反编译不是原源码，只用于推导可观察行为。
- **实现**：`src/` 下的独立 C++17 代码，不包含反编译文件，不链接原 动态库。
- **验证**：旧 `tests/temp_api_test.cpp` 保持字节不变；新增 [XML 实际调用测试](<.\tests\temp_xml_test.cpp>) 通过本工程生成的导入库调用六项加载 API；[离线二进制检查](<.\tools\check_binary.py>) 检查 动态库 和两个 EXE。没有运行参考二进制。

## 原有 16 项逐 API 对照（证据继续保留）

| API | 参考声明 | 反编译证据 | 实现实现 | 已验证行为 | 未确认边界 |
|---|---|---|---|---|---|
| `XTemp_Create` | `module_xcgui.h:13639` | `decompiled/0010/000000018010e110.cpp` | `src/temp_api_template.cpp:13` | 类型 1/2/4/8/16/32 创建成功；0/3/12/48/64/-1 返回空；创建后类型正确 | 参考实现对非法类型会调用 `XC_DebugPrintfW`；实现不输出该调试信息 |
| `XTemp_Destroy` | `module_xcgui.h:13629` | `decompiled/0010/000000018010dea0.cpp` | `src/temp_api_template.cpp:26` | 成功释放模板树；重复销毁和空句柄返回 `FALSE` | 参考实现对伪造指针不校验，实现使用对象注册表校验，属于安全扩展 |
| `XTemp_Clone` | `module_xcgui.h:13634` | `decompiled/0010/000000018010dfb0.cpp` | `src/temp_api_template.cpp:41` | 克隆类型、根数量、节点/属性深拷贝；修改克隆不影响参考实现 | 模板内部两个未公开字符串字段未暴露，无法通过公共 API 逐字比对 |
| `XTemp_GetType` | `module_xcgui.h:13625` | `decompiled/0010/000000018010de90.cpp` | `src/temp_api_template.cpp:54` | 有效句柄返回创建类型；空句柄返回 0 | 原函数直接解引用；空句柄返回 0 是实现的安全扩展 |
| `XTemp_CreateNode` | `module_xcgui.h:13672` | `decompiled/0010/000000018010e4b0.cpp` | `src/temp_api_node.cpp:18` | 创建非空节点，可参与树、属性、克隆 | 参考实现通过 `sub_1800046E0` 取得类型名称；实现只保留类型值并生成内部标签，不承诺名称文本一致 |
| `XTemp_AddNodeRoot` | `module_xcgui.h:13645` | `decompiled/0010/000000018010e230.cpp` | `src/temp_api_node.cpp:27` | 单根模板第二个根被拒绝；列表模板可追加多个；已挂接节点被拒绝 | 参考实现对类型 1/2/16/32 只允许一个根、对 4/8 使用根向量；实现按同一分类实现 |
| `XTemp_AddNode` | `module_xcgui.h:13667` | `decompiled/0010/000000018010e450.cpp` | `src/temp_api_node.cpp:45` | 正确挂接父子；拒绝自挂、重复挂接和环 | 参考实现只做 push_back，不显式设置父指针；实现维护父指针并增加环检查（内部行为更严格） |
| `XTemp_GetNode` | `module_xcgui.h:13706` | `decompiled/0010/000000018010e950.cpp`、内部 `000000018010ea20.cpp` | `src/temp_api_node.cpp:67`、`src/temp_object.cpp:92` 的 `find_by_item_id` | 命中自身、命中后代、未命中返回空；`itemID` 更新后查找结果同步变化 | 参考实现用 `_wtoi` 解析；实现用 `wcstol` 十进制解析，非法文本都视为 0。超范围值的饱和行为未与参考实现逐项比对 |
| `XTemp_CloneNode` | `module_xcgui.h:13711` | 导出 thunk `000000018010eb50.cpp`；内部 `0021/00000001802136c0.cpp` | `src/temp_api_node.cpp:80`、`src/temp_object.cpp:106` 的 `Node::clone` | 深拷贝类型标签、属性、子节点、孙节点；克隆树内查找命中且指针不同；修改克隆不影响参考实现 | 原函数的虚表/容器具体布局未复制；只保证公共可观察语义 |
| `XTemp_SetNodeAttribute` | `module_xcgui.h:13679` | `decompiled/0010/000000018010e540.cpp` | `src/temp_api_node.cpp:93` | 空节点/空名/空值返回 `FALSE`；空名称返回 `TRUE` 且不修改；已有属性更新、新属性追加 | 属性容器的顺序和内存布局未承诺与参考实现一致 |
| `XTemp_SetNodeAttributeEx` | `module_xcgui.h:13687` | `decompiled/0010/000000018010e640.cpp` | `src/temp_api_node.cpp:107` | 按 `itemID` 找到自身或后代后设置；未找到返回 `FALSE`；参数校验 | 同 `itemID` 解析边界；重复 `itemID` 时命中顺序为深度优先第一个 |
| `XTemp_List_InsertNode` | `module_xcgui.h:13651` | `decompiled/0010/000000018010e2c0.cpp` | `src/temp_api_list.cpp:19` | 仅列表类型 4/8；索引 0..count 合法；负索引、超大索引、空节点、已挂接节点、非列表模板均失败 | 参考实现仅接受类型 4/8；实现相同 |
| `XTemp_List_DeleteNode` | `module_xcgui.h:13656` | `decompiled/0010/000000018010e3a0.cpp` | `src/temp_api_list.cpp:37` | 删除首/中/尾根节点；索引越界、负索引、空句柄、非列表模板失败；删除后计数和顺序正确 | 参考实现调用节点析构；实现用 `unique_ptr` 递归释放，释放顺序未逐项比对 |
| `XTemp_List_GetCount` | `module_xcgui.h:13661` | `decompiled/0010/000000018010e420.cpp` | `src/temp_api_list.cpp:55` | 列表返回根数量；空句柄/非列表返回 0 | 参考实现非列表返回 0；实现相同 |
| `XTemp_List_GetNode` | `module_xcgui.h:13693` | `decompiled/0010/000000018010e740.cpp` | `src/temp_api_list.cpp:65` | 有效索引返回对应根；负索引/越界/空句柄/非列表返回空 | 无 |
| `XTemp_List_MoveColumn` | `module_xcgui.h:13700` | `decompiled/0010/000000018010e780.cpp` | `src/temp_api_list.cpp:78`、[Template::move_root](<.\src\temp_object.cpp:188>) | 移动到开头/中间/末尾；`src==dst`、负值、越界、空句柄、非列表返回 `FALSE`；顺序符合原插入/删除次序 | 目标索引按**移动前**序列解释：`src<dst` 时最终位置为 `dst-1`。这是由原 `vector::insert` 后 `memmove` 删除源位置推导的结果，属于本项目最需要后续对照的语义点 |
## 关键推导

### 模板类型

`XTemp_Create` 先测试 `0x100010006` 的位 1、2、16、32（即类型 1、2、16、32，分配 0x50 字节、单根指针）；否则检查 `(type-4)&0xFFFFFFFB == 0`，接受类型 4、8（分配 0x60 字节、根向量）。因此有效类型集合是 `{1,2,4,8,16,32}`；组合值 12、48 不被 `XTemp_Create` 接受。实现在 `src/temp_object.cpp` 的 `is_valid_template_type` / `is_list_template_type` 中实现该分类。

### `itemID` 查找

`XTemp_GetNode` 先检查节点自身属性，再经 `sub_18010EA20` 递归检查每个子节点及其后代；`XTemp_SetNodeAttributeEx` 复用同一查找。实现的 `Node::find_by_item_id` 采用相同的“自身优先、子节点顺序深度优先”。

### 列表移动

原函数在 `src < dst` 时先在目标位置插入，再从源位置删除，因此最终索引是 `dst-1`；`src > dst` 时先删除再插入到 `dst`。实现显式实现为：

```cpp
const std::size_t target = destination > source ? destination - 1 : destination;
```

测试覆盖了 `0→2`、`6→0`、`1→count` 三种路径。

## 明确未验证

- 参考实现的未公开全局状态、线程安全策略、异常/内存失败行为。
- 参考实现对重复 `itemID`、超大整数字符串、非十进制前缀的具体解析细节。
- 参考实现模板/节点内部布局、虚表、分配器、字符串容量策略。
- 除已交付 22 个 API 外的任何参考实现行为；ZIP／RC、内置模板、UI 创建、布局执行及绘图均未交付。
- 与参考二进制 的二进制一致性、像素级 UI 一致性、跨编译器 ABI 一致性。

测试通过只证明本工程 22 个 API 在所列用例下符合实现语义，不证明完整参考实现等价。最终命令、实测结果和参考实现保护哈希见 [验收报告](<.\docs\VERIFICATION.md>)。

## 新增六项 XML 加载 API 的证据链

参考位置仍以同 SDK 的 `module_xcgui.h` 为准。下列 VA **只作为只读证据索引**，实现中不用参考实现地址、偏移、虚表或参考 LIB。

内部函数缩写：

- **F**：文件加载 [0x1802206D0](<.\xcgui_recovered\decompiled\0022\00000001802206d0.cpp:9>) → [0x18000F940](<.\xcgui_recovered\decompiled\0000\000000018000f940.cpp:9>) → [0x18000EF20](<.\xcgui_recovered\decompiled\0000\000000018000ef20.cpp:8>)（UTF-8、完整文件读取及解析状态检查）。
- **M**：[0x180220EB0](<.\xcgui_recovered\decompiled\0022\0000000180220eb0.cpp:9>)（显式字节跨度、UTF-8 转换、BOM、元素及解析成功门槛）。
- **D**：[0x180221240](<.\xcgui_recovered\decompiled\0022\0000000180221240.cpp:8>)（外壳、`head`、章节、单根／列选择）。
- **P**：[0x180221D40](<.\xcgui_recovered\decompiled\0022\0000000180221d40.cpp:8>)（Ex12 配对、头必需／项可选、顶层列元数据）。
- **N**：[0x180222370](<.\xcgui_recovered\decompiled\0022\0000000180222370.cpp:8>) → [0x180005370](<.\xcgui_recovered\decompiled\0000\0000000180005370.cpp:8>)（复制标签、属性和有序子树，不创建 GUI）。

| 新 API | 参考声明 | 导出静态证据 | 相关内部函数 | 独立实现 | 实际调用入口及覆盖 |
|---|---|---|---|---|---|
| `XTemp_Load` | `module_xcgui.h:13518` | [0x180108520](<.\xcgui_recovered\decompiled\0010\0000000180108520.cpp:8>) | F → D → N | [XTemp_Load](<.\src\temp_api_load.cpp:313>) | [from_file](<.\tests\temp_xml_test.cpp:69>)；六普通类型、中文空格路径、BOM／内容、列差异、坏 XML／缺文件／空路径 |
| `XTemp_LoadEx` | `module_xcgui.h:13543` | [0x18010A7D0](<.\xcgui_recovered\decompiled\0010\000000018010a7d0.cpp:8>) | F → P／D → N | [XTemp_LoadEx](<.\src\temp_api_load.cpp:321>) | [ex_file](<.\tests\temp_xml_test.cpp:84>)；12／48 顺序与类型、零／一／多列、元数据、失败清空／缺文件／NULL／别名输出 |
| `XTemp_LoadFromString` | `module_xcgui.h:13590` | [0x18010CC80](<.\xcgui_recovered\decompiled\0010\000000018010cc80.cpp:8>)（字节 strlen 后尾跳 10CCD0） | M → D → N | [XTemp_LoadFromString](<.\src\temp_api_load.cpp:330>) | [from_string](<.\tests\temp_xml_test.cpp:59>)；六普通类型、NUL 终止、中文／实体／嵌套／克隆、空／NULL／坏输入 |
| `XTemp_LoadFromStringEx` | `module_xcgui.h:13598` | [0x18010CCA0](<.\xcgui_recovered\decompiled\0010\000000018010cca0.cpp:8>)（字节 strlen 后尾跳 10D5B0） | M → P／D → N | [XTemp_LoadFromStringEx](<.\src\temp_api_load.cpp:336>) | [ex_string](<.\tests\temp_xml_test.cpp:74>)；12／48、双输出、可选项／空列、克隆和失败清空／输出守卫 |
| `XTemp_LoadFromMem` | `module_xcgui.h:13605` | [0x18010CCD0](<.\xcgui_recovered\decompiled\0010\000000018010ccd0.cpp:8>) | M → D → N | [XTemp_LoadFromMem](<.\src\temp_api_load.cpp:343>) | [from_memory](<.\tests\temp_xml_test.cpp:64>)；六普通类型、显式长度无 NUL、只读／保护页跨度、不修改输入、截断／负值／超限 |
| `XTemp_LoadFromMemEx` | `module_xcgui.h:13614` | [0x18010D5B0](<.\xcgui_recovered\decompiled\0010\000000018010d5b0.cpp:8>) | M → P／D → N | [XTemp_LoadFromMemEx](<.\src\temp_api_load.cpp:349>) | [ex_memory](<.\tests\temp_xml_test.cpp:79>)；12／48、无 NUL／保护页跨度、截断／NULL／负长度及双输出边界 |

所有入口都调用 [独立 XML 解析器](<.\src\temp_xml.cpp>) 和已有模板／节点模型，复制真实输入内容。Ex 只在两侧构建完整后发布句柄；异常路径用 RAII 销毁部分结果。

## XML 外壳与样本的静态出处

以下拼写同时经 D／P 的比较分支和参考实现 UTF-16 常量只读扫描确认，不是根据 IDA 缩写推测：

| 类型／用途 | 精确字符串 | 参考实现常量 VA | 测试样本 |
|---|---|---|---|
| 1 | `xc_template_tree` | `0x1802E6918` | [tree.xml](<.\tests\fixtures\tree.xml>) |
| 2 | `xc_template_listBox` | `0x1802E68F0` | [listbox.xml](<.\tests\fixtures\listbox.xml>) |
| 4／8／12 | `xc_template_list` | `0x1802E6940` | [list.xml](<.\tests\fixtures\list.xml>) |
| 16／32／48 | `xc_template_listView` | `0x1802E68C0` | [listview.xml](<.\tests\fixtures\listview.xml>) |
| 列表章节 | `listHeader_item`／`list_Item` | `0x1802E6980`／`0x1802E6968` | list.xml；列数边界由同一骨架生成 |
| 列表视章节 | `listView_Group`／`listView_item` | `0x1802E69F0`／`0x1802E6A58` | listview.xml |
| 接受的根 | `layoutEleUI`／`layoutObject` | `0x1802CC878`／`0x1802CCBE8` | 两个别名均在成功样本中实际加载 |
| 可选前置兄弟 | `head` | `0x1802CD2F8` | [tree.xml](<.\tests\fixtures\tree.xml>)、[list.xml](<.\tests\fixtures\list.xml>) 中与主体并列 |

模板片段直接位于输入顶层；可跳过**恰好一个**前置 `head`，不会扫描任意包装或多个前导 head。参考解析允许顶层兄弟，因此本工程接受这种模板片段，而不把它当作严格单根通用 XML 文档。

### 普通／Ex、选择与来源差异

| 类型／来源 | 静态成功条件 | 本工程对应测试 |
|---|---|---|
| 普通 1／2，三来源 | 正确外壳，外壳第一个子节点为接受的布局根；不搜索后面的有效根 | 六类型成功矩阵；错误首子节点；未知后代仍保留 |
| 普通 4／8，文件 | 第一个匹配章节存在；复制章节内所有直接布局根，可零／一／多列 | count=0／1／2／4 文件用例全部成功，顺序核验 |
| 普通 4／8，字符串／内存 | 最后按根向量数量判定，要求列数 ≥2 | count=0／1 返回 NULL；2／4 成功 |
| 普通 16／32，三来源 | 第一个匹配章节的第一个子节点为接受布局根；后续根不作为另一个根 | 正常样本和错误首子节点／空章节用例 |
| Ex12，三来源 | `listHeader_item` 必需，`list_Item` 可选；没有非空／两边等数限制；触发元数据时必须有效 | 零／一／多列、缺项但空 holder 合法成功、无头失败、元数据失败清空 |
| Ex48，三来源 | 两章节均必需，各自首子节点为布局根 | 正常双输出、缺项／错误项根失败，部分组结果不发布 |

内存普通列表的列阈值出自 10CCD0 的 `<=1` 分支；文件版本检查 F／D 返回值，D 在找到空章节时仍成功。这种**已解析的合法空 holder**不是固定返回空模板的占位实现。

重复章节只使用第一个匹配章节。列表复制其全部接受的直接布局根并忽略其他直接标签；单根类型不跳过未知的首子节点。被选中根以下则递归保留所有元素，不使用 GUI 控件白名单。

Ex 输出顺序由参考注释 `module_xcgui.h:13594`／`13610` 和 10A7D0／10D5B0 的最终赋值确认：12 的第一个输出是 **8 项**、第二个是 **4 头**；48 的第一个是 **32 项**、第二个是 **16 组**。所有有效失败输出清零，构建成功前不发布部分对象。

## 节点、属性、资源和元数据

- N 复制 XML 标签宽字符串、属性宽 key/value 和有序孩子，不创建控件；标签和属性名称大小写保留。模板外壳、章节及 head 属性不会提升为 holder 的 `name/detail`；加载后这两个字段保持空。
- 属性 key 精确比较：重复同名采用最后值覆盖，保留第一次的 key 位置；大小写不同仍是不同属性。`itemID` 按原文本保留，后续查询复用阶段 1 的自身优先／文档顺序深度优先查找。
- XML 属性制表符／LF／CR 转空格、CRLF 转一个空格（内部 [0x1800101F0](<.\xcgui_recovered\decompiled\0001\00000001800101f0.cpp:8>)）；内置与数值实体在复制前解码（[0x180009680](<.\xcgui_recovered\decompiled\0000\0000000180009680.cpp:8>)）。UTF-8 中文、补充字符及长前导零数值实体有正用例。
- 资源、图片、文件名、`@资源名` 原样作为属性文本；不读取资源、不解析路径、不加载 head，也不渲染。相关属性值有实际断言。
- 原节点加载存储的是标签，不调用 GUI 构造器。新内部 `Node::type()` 仅由 [0x180005630](<.\xcgui_recovered\decompiled\0000\0000000180005630.cpp:8>) 的静态映射派生；精确标签始终保留。未知标签为 125；`floatWindowUI` 虽有构造器反向名称，但此 helper 无该分支，仍为 125。
- P 只在 Ex12 顶层列解释精确、非空 `tempExtend.start`；十进制前缀转换后要求 start ≥0。count 默认 0，要求 0..999；空 start／只有 count／嵌套孩子不触发解释。普通接口和 Ex48 只保留该属性。
- 元数据不扩展列、不约束两边列数相等、不把 start/count 与当前列数作范围比较。原分配的第三个 DWORD 未在该路径初始化，含义不明，本工程只存两个有证据的值，并在模板／节点深克隆时复制。

## 内容验证不是只查返回值

[成功矩阵](<.\tests\temp_xml_test.cpp:289>) 在所有三来源、两种 BOM 情形下实际加载全部普通类型和两个 Ex 类型。断言模板类型、根／列顺序、父子挂接、标签、`itemID`、中文、实体解码、资源文本及 holder 字段；调用已有属性更新、ID 查询、列表插入／移动／删除、节点及模板深克隆和销毁，检查克隆互不影响。

参考接口没有属性 getter／单根 getter，因此 XML 测试用 [本工程内部只读观察器](<.\src\temp_internal.h>) 检查**刚经公共 ABI 返回的实际对象**。这些观察器是同构建的私有 inline const 接口，不增加检查用导出、不直接调用私有加载器，不宣称与原内部 ABI 兼容。

[无效输入](<.\tests\temp_xml_test.cpp:388>)、[Ex 输出边界](<.\tests\temp_xml_test.cpp:451>)、[属性／元数据](<.\tests\temp_xml_test.cpp:479>) 和 [只读跨度／保护页](<.\tests\temp_xml_test.cpp:542>) 覆盖坏 XML、错误类型、缺文件、NULL、长度、截断、零／一／多列、部分失败清空、声明语法及输入不变。每个新 API 的成功和失败调用计数均由测试记录并断言非零。

## 支持格式、安全扩展及未确认边界

1. **支持**：合法 UTF-8，有／无 BOM；可选 XML 1.0 声明，encoding 省略或大小写不敏感 UTF-8；声明伪属性按 version、可选 encoding、可选 standalone 顺序且值为字面值。元素／属性、单／双引号、注释／处理指令、模板顶层兄弟、内置与十进制／十六进制实体、空白节点被支持。
2. **输入范围**：16 MiB 字节（含提供的 BOM／可选末尾 NUL）、128 层元素、100,000 个元素、每元素最多 4,096 个属性；内存按提供长度读取，不要求 NUL；字符串在第一个 NUL 结束。一个末尾 NUL 可接受，显式跨度内嵌 NUL 拒绝。不会修改 UTF-8 调用者缓冲区。
3. **有意不支持**：其他编码、DTD／外部实体／外部声明、CDATA、有意义的 PCDATA、XML namespace 解析与资源语义。解析器不打开 URI、不访问网络。原静态 XML 路径可把保留的 PCDATA／CDATA 拷为无文本载荷的空标签孩子；本工程明确拒绝该格式，不声称复现。
4. **文件范围**：本地磁盘宽字符路径，中文／空格；当前目录相对解析是本工程明确行为。原文件导出使用全局搜索目录与可选回调，本批没有实现它们；不宣称 CWD fallback 等价。UNC／设备／网络盘拒绝。
5. **安全扩展**：NULL 输入守卫、长度与规模限制、有效输出清空、NULL／别名 Ex 输出拒绝、严格 UTF-8／格式检查。原字符串及 Ex 导出直接解引用，未确认其非法参数可恢复；本工程更安全不代表原行为相同。无效地址、悬空输入或不足长度的内存不是承诺范围。
6. **未确认**：极端整数溢出／locale、原搜索目录初始状态／回调副作用、元数据第三 DWORD、分配失败／并发、参考实现更多 malformed XML 容忍路径、内部对象 ABI 及运行时等价。没有执行参考实现基线，也不以当前测试通过消除这些不确定性。

覆盖仍是 **2006 / 22 implemented / 1984 not_implemented**；阶段 2 分类共 57（13 XTemp、29 XC_Load、7 XLayout、8 XRes），仅本批 6 项完成，另 51 项未实现。原有 16 项测试证据与本批六项一起构成可用子集，而不是完整 XCGUI 替代物。
