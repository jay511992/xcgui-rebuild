# 文本测量与默认字体：六项增量的证据及边界

当时新增六个普通原生字体入口，累计 **118 / 2,006**，尚余 **1,888**。六项属于阶段 3；不含私有字体加载、GUI 初始化或 Direct2D。见[本批验收](VERIFICATION-118.md)。

## 签名与导出序号

| 导出 | 序号 | 实现 |
|---|---:|---|
| `XC_GetDefaultFont` | 331 | `font_model` |
| `XC_SetDefaultFont` | 393 | `font_model` |
| `XC_GetTextSize` | 344 | `text_measure` |
| `XC_GetTextShowSize` | 342 | `text_measure` |
| `XC_GetTextShowSizeEx` | 343 | `text_measure` |
| `XC_GetTextShowRect` | 341 | `text_measure` |

六项签名如下；`XC_SetDefaultFont` 返回 `void`。

```cpp
XC_API HFONTX WINAPI XC_GetDefaultFont();
XC_API void WINAPI XC_SetDefaultFont(HFONTX hFontX);
XC_API void WINAPI XC_GetTextSize(const wchar_t* pString, int length, HFONTX hFontX, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowSize(const wchar_t* pString, int length, HFONTX hFontX, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowSizeEx(const wchar_t* pString, int length, HFONTX hFontX, int nTextAlign, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowRect(const wchar_t* pString, int length, HFONTX hFontX, int nTextAlign, int width, SIZE* pOutSize);
```

## 实际测量，不是手算或固定尺寸

共享测量路径 获取本工程真实的借用 `Gdiplus::Font*`，创建屏幕 HDC／Graphics／StringFormat，调用系统 `MeasureString`，释放 HDC 和临时对象。没有执行、加载或转发参考实现；也没有按字符串长度伪造宽度。

普通三个测量入口使用 `{0,0,10000,10000}` 的布局。Rect 入口用调用方宽度，高度为 10000。TAB 偏移为 **0**，间隔为 **20**。

### 长度与输出规则

`length` 是 Windows UTF-16 代码单元数，不是 UTF-8 字节数。正长度走显式跨度，不额外要求末尾 NUL。

| 接口 | 非正长度 | 格式与取整（GDI+ 分支） |
|---|---|---|
| Plain／`GetTextSize` | 不推断长度；小于 1 返回零 SIZE | GenericTypographic；宽加 0.5（原生 Font 大小 ≥9）或 1；高直接截断 |
| Show／`GetTextShowSize` | 小于 1 均用 wcslen；空串返回零 | 普通 StringFormat、TAB 0/20；宽／高各加 1 后截断 |
| Ex／`GetTextShowSizeEx` | 小于 1 均用 wcslen；空串返回零 | 对齐／格式／截断标志按证据转换；宽／高各加 1 后截断 |
| Rect／`GetTextShowRect` | 仅 -1 用 wcslen；其他小于 1 返回零 | 按 width 包装、TAB 0/20；本分支忽略 nTextAlign；宽／高各加 1 后截断 |

阈值比较的是 实际原生 Font 大小，不是公共创建参数整数。测量前清零输出；原生 MeasureString 失败时保留零 bounds，再应用该接口的加量规则，并非所有失败都被改成零 SIZE。

NULL 输出直接返回、NULL 输入返回零、无法获得有效字体时返回零，属于明确的新库安全路径。调用者仍须提供有效可读跨度／NUL 终止字符串及可写 SIZE；不保证悬空指针、任意地址或错误缓冲区长度可恢复。

### Ex 标志的优先级不是 OR

水平位 1（Center）优先于位 2（Far），垂直位 4（Center）优先于位 8（Far）。格式和 trimming 在下列顺序中**后命中覆盖前值**。

```text
format:  0x10→1, 0x40→2, 0x80→4, 0x100→32, 0x200→1024,
         0x400→2048, 0x20→4096, 0x800→8192, 0x1000→16384
trimming: 0x40000→1, 0x80000→2, 0x8000→3, 0x10000→4, 0x20000→5
```

输入含 `0x100` 时另设置 TAB 0/20，即使最后 format 被其他位覆盖也仍设置 TAB；例如 `0x1F0` 最终 format 为 4096 而非按位合并。Rect 的 GDI+ 分支不调用此转换，32 种对齐／格式输入均与该原分支对照；不据此推断 D2D Rect 同样忽略对齐。

## 默认字体：显式前提与真实引用

默认槽及 setter 存储本工程创建的字体句柄，而非从参考实现复制的内部对象。

- 原 getter 在初始化前返回 NULL。参考实现隔离进程随后用 `XInitXCGUI(FALSE)` 初始化；它创建的五个内置对象不作为等价比较对象。
- **本工程没有实现 XInitXCGUI**，默认初始 NULL，须调用方创建真实普通字体并显式设置。没有假造内置字体或固定成功的初始化。
- 设置持有一份引用；重复设置同一句柄不额外 AddRef；切换会 Release 旧引用。Getter 不新增引用，返回借用句柄；要跨默认切换持有它，调用方应另持引用。
- 测量传 NULL 字体时使用当前默认。缺少默认前提时安全返回零；清空 NULL 及忽略非法字体句柄是新库安全扩展，不宣称参考实现所有无效输入等价。
- 默认槽在 Runtime 前销毁，释放其拥有的字体；不允许参考实现／新库之间交换句柄或原生对象。

## 真实调用与对照数据

同一份观察程序分别编译为本库消费者和隔离对照程序。两侧独立运行，不共享字体对象。

| 覆盖面 | 实际输入及断言 |
|---|---|
| 字体 | Arial 公共字号 4/7/12/18 × 样式 0/3，共 8 组；每次真实创建、查询 native Font、设置默认、切换／释放并恢复相对句柄基线 |
| 文字与长度 | 8 个普通字符串 + 嵌入 NUL；中文、代理对、组合字符、TAB、空串、换行、尾随空格；每个普通串测试完整长度、4、-1、0、-5 |
| 默认／显式字体 | 每个 basic 用例同时调用四接口的显式字体与 NULL 默认字体，两组结果都断言等于原生参考；不是只检查非空 |
| 标志／包装 | 32 标志 × 2 字符串 × 8 字体，含冲突优先级；width 为 -1/0/1/8/32/80/10000 |
| 边界 | SIZE 前后 canary；输入缓冲逐字节不变；四字符非 NUL 跨度紧邻 PAGE_NOACCESS，四接口实际调用并产生高度 |
| 捕获基线 | Arial 公共字号 12、样式 0、ABCD：Plain=44×17，Show=52×20，Rect(width32)=30×39；并非只依赖与实现同构的参考规则 |

两进程分别完成 **新库 10429／参考实现 10441 检查，零失败、退出 0**。检查数差异来自各自的加载／哈希／初始化与新库安全检查；比较器 要求两者均 PASS，对 RESULT 之外的**全部每行**按顺序比较。

**906 条观测** = 初始化前默认 1 + 字体默认引用 8 + 基础 328 + 标志 512 + 宽度 56 + 保护页跨度 1。**2396 对 SIZE（19,168 字节）**逐字节比较，零差异。

## 卸载缺陷：实际发现、修复并重测

独立动态测试 **不静态导入实现动态库**。每轮先 getter，再真实创建字体，保留仅默认槽的一份引用，FreeLibrary 后确认模块消失；九轮还检查 GDI 对象数不累积。

早期测试卡在卸载。运行时现在用 `SuppressBackgroundThread=TRUE` 和显式 `NotificationHook`；先销毁默认字体，再解除通知并关闭 GDI+，最后结束 COM。

修正后通过 **九轮真实卸载、165 项检查**，GDI 计数稳定。该测试也注册进 CTest。

本轮只做一次只读复核。唯一具体建议是保存二进制数据时先 close 再检查流状态，已在 测试保存位置 修正，随后重跑整条干净验收。

## 未覆盖与保留失败

- 支持的是本机已测普通 GDI+ 字体／屏幕测量路径；不承诺跨系统字体、DPI、locale 或完整 D2D 结果恒同。
- 私有字体 File/Mem 清理失败及最小系统集合析构 `0xC0000002` 仍未解决；RC 成功测试未到达，ZIP 未实现。五个字体加载入口仍不导出、不计完成。普通 Runtime 卸载修复不证明私有集合故障已修复，见 保留的字体历史证据。
- 未测试的极端长度／宽度、所有标志组合、内存失败、并发、外部不可枚举私有 Font 或任意坏指针，不扩展为完成承诺。
- XInitXCGUI、窗口／控件／事件／布局、完整资源／图像／SVG／ZIP／RC 和 1888 个未实现导出仍属后续工作；本批文本尺寸通过不是完整 GUI 验收。
