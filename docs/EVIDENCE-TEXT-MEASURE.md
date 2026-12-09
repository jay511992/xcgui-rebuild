# 文本测量与默认字体：六项增量的证据及边界

本批在已验证的普通原生字体后端上新增六个真实导出，累计 **118 / 2006**，未实现 **1888**。六项属于阶段 3；没有新增私有字体加载、GUI 初始化或 D2D 覆盖。机器关联见 [六行覆盖表](<.\docs\text-measure-coverage.csv>)，完整本批记录见 [118 项验收](<.\docs\VERIFICATION-118.md>)。

## ABI → 参考实现证据 → 独立实现

SDK 为只读 `..\module_xcgui.h`。下列行号均按 **字节解码后仅以 LF 分割**提取；生成头中的裸 CR 不另计行。不能用通用换行转换后的行号替代。

| 导出 | 原序号 | SDK LF 行 | 公共头 LF 行 | 原静态入口 | 独立实现 |
|---|---:|---:|---|---|---|
| `XC_GetDefaultFont` | 331 | 12856 | [12865](<.\include\xcgui_rebuild.h:12865>) | [1a390](<.\xcgui_recovered\decompiled\0001\000000018001a390.cpp:8>) | [font_model](<.\src\font_model.cpp:170>) |
| `XC_SetDefaultFont` | 393 | 12861 | [12870](<.\include\xcgui_rebuild.h:12870>) | [1a3a0](<.\xcgui_recovered\decompiled\0001\000000018001a3a0.cpp:8>) | [font_model](<.\src\font_model.cpp:173>) |
| `XC_GetTextSize` | 344 | 12830 | [12839](<.\include\xcgui_rebuild.h:12839>) | [19650](<.\xcgui_recovered\decompiled\0001\0000000180019650.cpp:8>) | [text_measure](<.\src\text_measure.cpp:85>) |
| `XC_GetTextShowSize` | 342 | 12837 | [12846](<.\include\xcgui_rebuild.h:12846>) | [19b70](<.\xcgui_recovered\decompiled\0001\0000000180019b70.cpp:8>) | [text_measure](<.\src\text_measure.cpp:88>) |
| `XC_GetTextShowSizeEx` | 343 | 12844 | [12853](<.\include\xcgui_rebuild.h:12853>) | [19e00](<.\xcgui_recovered\decompiled\0001\0000000180019e00.cpp:8>) | [text_measure](<.\src\text_measure.cpp:91>) |
| `XC_GetTextShowRect` | 341 | 12852 | [12861](<.\include\xcgui_rebuild.h:12861>) | [1a0b0](<.\xcgui_recovered\decompiled\0001\000000018001a0b0.cpp:8>) | [text_measure](<.\src\text_measure.cpp:94>) |

六项参考签名如下；setter 是 **void**，不能采信反编译推测的整数返回值。原序号只作为证据，当前压缩 `.def` 尚未保留它们。

```cpp
XC_API HFONTX WINAPI XC_GetDefaultFont();
XC_API void WINAPI XC_SetDefaultFont(HFONTX hFontX);
XC_API void WINAPI XC_GetTextSize(const wchar_t* pString, int length, HFONTX hFontX, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowSize(const wchar_t* pString, int length, HFONTX hFontX, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowSizeEx(const wchar_t* pString, int length, HFONTX hFontX, int nTextAlign, SIZE* pOutSize);
XC_API void WINAPI XC_GetTextShowRect(const wchar_t* pString, int length, HFONTX hFontX, int nTextAlign, int width, SIZE* pOutSize);
```

## 实际测量，不是手算或固定尺寸

[共享测量路径](<.\src\text_measure.cpp:45>) 获取本工程真实的借用 `Gdiplus::Font*`，创建屏幕 HDC／Graphics／StringFormat，调用系统 `MeasureString`，释放 HDC 和临时对象。没有执行、加载或转发参考实现；也没有按字符串长度伪造宽度。

原 PE RVA `0x2e7090` 的四个 float 实测为 `{0,0,10000,10000}`。普通三接口使用该布局，Rect 使用调用方宽度及高度 10000。TAB 偏移 **0**、间隔 **20** 另经哈希一致的 构建产物 复制体反汇编确认，不能把伪代码中未恢复的寄存器参数当作已初始化非零值。只读分析会话已关闭，没有在参考实现旁生成 IDB。

### 长度与输出规则

`length` 是 Windows UTF-16 代码单元数，不是 UTF-8 字节数。正长度走显式跨度，不额外要求末尾 NUL。

| 接口 | 非正长度 | 格式与取整（GDI+ 分支） |
|---|---|---|
| Plain／`GetTextSize` | 不推断长度；小于 1 返回零 SIZE | GenericTypographic；宽加 0.5（原生 Font 大小 ≥9）或 1；高直接截断 |
| Show／`GetTextShowSize` | 小于 1 均用 wcslen；空串返回零 | 普通 StringFormat、TAB 0/20；宽／高各加 1 后截断 |
| Ex／`GetTextShowSizeEx` | 小于 1 均用 wcslen；空串返回零 | 对齐／格式／截断标志按证据转换；宽／高各加 1 后截断 |
| Rect／`GetTextShowRect` | 仅 -1 用 wcslen；其他小于 1 返回零 | 按 width 包装、TAB 0/20；本分支忽略 nTextAlign；宽／高各加 1 后截断 |

阈值比较的是 [实际原生 Font 大小](<.\xcgui_recovered\decompiled\0002\0000000180021840.cpp:8>)，不是公共创建参数整数。测量前清零输出；原生 MeasureString 失败时保留零 bounds，再应用该接口的加量规则，并非所有失败都被改成零 SIZE。

NULL 输出直接返回、NULL 输入返回零、无法获得有效字体时返回零，属于明确的新库安全路径。调用者仍须提供有效可读跨度／NUL 终止字符串及可写 SIZE；不保证悬空指针、任意地址或错误缓冲区长度可恢复。

### Ex 标志的优先级不是 OR

依据 [格式辅助函数 8bd30](<.\xcgui_recovered\decompiled\0008\000000018008bd30.cpp:23>) 与 [独立转换](<.\src\text_measure.cpp:21>)：水平位 1（Center）优先于位 2（Far），垂直位 4（Center）优先于位 8（Far）。格式和 trimming 在下列顺序中**后命中覆盖前值**。

```text
format:  0x10→1, 0x40→2, 0x80→4, 0x100→32, 0x200→1024,
         0x400→2048, 0x20→4096, 0x800→8192, 0x1000→16384
trimming: 0x40000→1, 0x80000→2, 0x8000→3, 0x10000→4, 0x20000→5
```

输入含 `0x100` 时另设置 TAB 0/20，即使最后 format 被其他位覆盖也仍设置 TAB；例如 `0x1F0` 最终 format 为 4096 而非按位合并。Rect 的 GDI+ 分支不调用此转换，32 种对齐／格式输入均与该原分支对照；不据此推断 D2D Rect 同样忽略对齐。

## 默认字体：显式前提与真实引用

[默认槽及 setter](<.\src\font_model.cpp:159>) 存储本工程创建的字体句柄，而非从参考实现复制的内部对象。

- 原 getter 在初始化前返回 NULL。参考实现隔离进程随后用 `XInitXCGUI(FALSE)` 初始化；它创建的五个内置对象不作为等价比较对象。
- **本工程没有实现 XInitXCGUI**，默认初始 NULL，须调用方创建真实普通字体并显式设置。没有假造内置字体或固定成功的初始化。
- 设置持有一份引用；重复设置同一句柄不额外 AddRef；切换会 Release 旧引用。Getter 不新增引用，返回借用句柄；要跨默认切换持有它，调用方应另持引用。
- 测量传 NULL 字体时使用当前默认。缺少默认前提时安全返回零；清空 NULL 及忽略非法字体句柄是新库安全扩展，不宣称参考实现所有无效输入等价。
- 默认槽在 Runtime 前销毁，释放其拥有的字体；不允许参考实现／新库之间交换句柄或原生对象。

## 真实调用与对照数据

[文本测试](<.\tests\text_measure_test.cpp:109>) 同一观察源码分别编译为新库调用程序和专用参考实现 oracle。参考实现进程在加载前检查绝对路径与固定 SHA-256，加载后核对实际映像路径；两侧首尾均枚举模块并确认对方映像 不在进程中。

| 覆盖面 | 实际输入及断言 |
|---|---|
| 字体 | Arial 公共字号 4/7/12/18 × 样式 0/3，共 8 组；每次真实创建、查询 native Font、设置默认、切换／释放并恢复相对句柄基线 |
| 文字与长度 | 8 个普通字符串 + 嵌入 NUL；中文、代理对、组合字符、TAB、空串、换行、尾随空格；每个普通串测试完整长度、4、-1、0、-5 |
| 默认／显式字体 | 每个 basic 用例同时调用四接口的显式字体与 NULL 默认字体，两组结果都断言等于原生参考；不是只检查非空 |
| 标志／包装 | 32 标志 × 2 字符串 × 8 字体，含冲突优先级；width 为 -1/0/1/8/32/80/10000 |
| 边界 | SIZE 前后 canary；输入缓冲逐字节不变；[四字符非 NUL 跨度紧邻 PAGE_NOACCESS](<.\tests\text_measure_test.cpp:173>)，四接口实际调用并产生高度 |
| 捕获基线 | Arial 公共字号 12、样式 0、ABCD：Plain=44×17，Show=52×20，Rect(width32)=30×39；并非只依赖与实现同构的参考规则 |

两进程分别完成 **新库 10429／参考实现 10441 检查，零失败、退出 0**。检查数差异来自各自的加载／哈希／初始化与新库安全检查；[比较器](<.\tools\compare_oracle.py:50>) 要求两者均 PASS，对 RESULT 之外的**全部每行**按顺序比较。

**906 条观测** = 初始化前默认 1 + 字体默认引用 8 + basic 328 + 标志 512 + 宽度 56 + 保护页跨度 1。显式 SIZE 记录为 **2396 对／19168 字节**，由 [独立字节检查器](<.\tools\check_text_records.py>) 完整比较，零差异。两份流的 SHA-256 都是 `cbd646c2fdeb5ed1c9f60f95247003a87f264ace8af64fba4f6cb50de2d72a4d`；二进制数据与报告仅在会话 scratch。

## 卸载缺陷：实际发现、修复并重测

[独立动态测试](<.\tests\default_font_unload_test.cpp:6>) **不静态导入实现动态库**。每轮先 getter，再真实创建字体，保留仅默认槽的一份引用，FreeLibrary 后确认模块消失；九轮还检查 GDI 对象数不累积。

初版实际卡在 FreeLibrary，scratch `unload-before-fix.log` 保留停止位置。没有把超时当成功或跳过清理。[Runtime 修复](<.\src\font_model.cpp:18>) 使用 `SuppressBackgroundThread=TRUE`，显式 NotificationHook；先销毁默认字体，再 NotificationUnhook 与真实 GdiplusShutdown。没有 pin 模块、遗漏 Shutdown 或只靠进程退出回收。

修复后直接测试及完整验收均退出 0：**九轮、165 检查、每轮真实卸载，GDI 计数稳定**。成功日志为 scratch `unload-after-fix-direct.log`；该测试也注册进 CTest。

本轮只做一次只读复核。唯一具体建议是保存二进制数据时先 close 再检查流状态，已在 [测试保存位置](<.\tests\text_measure_test.cpp:204>) 修正，随后重跑整条干净验收。

## 未覆盖与保留失败

- 支持的是本机已测普通 GDI+ 字体／屏幕测量路径；不承诺跨系统字体、DPI、locale 或完整 D2D 结果恒同。
- 私有字体 File/Mem 清理失败及最小系统集合析构 `0xC0000002` 仍未解决；RC 成功测试未到达，ZIP 未实现。五个字体加载入口仍不导出、不计完成。普通 Runtime 卸载修复不证明私有集合故障已修复，见 [保留的字体历史证据](<.\docs\EVIDENCE-FONT-NATIVE.md>)。
- 未测试的极端长度／宽度、所有标志组合、内存失败、并发、外部不可枚举私有 Font 或任意坏指针，不扩展为完成承诺。
- XInitXCGUI、窗口／控件／事件／布局、完整资源／图像／SVG／ZIP／RC 和 1888 个未实现导出仍属后续工作；本批文本尺寸通过不是完整 GUI 验收。
