# 透明色过滤按源ARGB匹配，仅GDI+生效

本批新增三个公开入口。调用setter只改变frame的匹配颜色；还需调用`XImage_EnableTranColor(image, TRUE)`启用过滤。匹配像素经GDI+ remap替换为透明色，原source/native像素保持不变，共享source的其他frame独立配置。

| 入口 | 原ordinal与签名 | 实际行为 |
| --- | --- | --- |
| `XImage_EnableTranColor` | 942，`void WINAPI(HIMAGE, BOOL)` | 默认0；保存BOOL，绘制按非零启用。0禁用，1与2效果相同；恢复禁用即可显示原图。 |
| `XImage_SetTranColor` | 986，`void WINAPI(HIMAGE, COLORREF)` | 仅取COLORREF低三字节转ARGB，匹配alpha固定255；不自动启用。`0xaa563412`对应`0xff123456`。 |
| `XImage_SetTranColorEx` | 987，`void WINAPI(HIMAGE, COLORREF, BYTE)` | BYTE是**源匹配alpha**。同一COLORREF加128匹配`0x80123456`，不是全图或输出alpha；不自动启用。 |

GDI+自然、拉伸、adaptive九块、tile、fixed-ratio和非零边距的border六模式均消费过滤。未设边距的border保留参考实现空白控制。WIC/硬件D2D在同样调用下不做颜色过滤，符合SDK限制及参考实现实测。类型、center、scale/split、rotation和两个ModifyData入口继续沿已接受合同；本批未改变旋转模式边界。

## 验收输入

三个入口在 Release 和实际包消费者中通过验收。该批合计 **363 项已验收、418 项导出、55 项待补行为、341 项经过对照**，详见[验收报告](VERIFICATION-363.md)。

两种非对称 BGRA 输入为 33×21 与 34×23；各九宫格块包含 RGB 相同、alpha 分别为 0、128、255 的样本及单通道差异样本，用来区分精确 ARGB 匹配和近似匹配。

最终参考实现覆盖：78场景×GDI/WIC，六模式、96/144DPI、原点16/17、65×49 type63、旋转/等分/尺寸组合。每后端372图，总744BMP、69,638,400完整client RGB像素，由600张旧非clip和144张新clip组成。新clip实际采集2进程144图，另单scene补采3图仅替换一张缓存hover baseline，逐stage来源保留。比较固定360×260全部像素，零容差、无排除；包括picture、外部背景、相邻绘制和滚动条。保留参考实现picture与父clip，外部覆盖范围不作可见外扩承诺。

T1修复仅调整clip：item150×100纵向排main101→peer102→guard103，cut父viewport48×140，main仍65×49；guard局部[0,76,19,99)，位于main下方且完整可见，不遮主图右裁见证区。11×9 guard全opaque，前3列27像素匹配`0xff123456`。24组full/cut在baseline/filtered分别至少14/13个真实主图像素被裁；main过滤和父clip均不改变后绘制guard。新增guard-filter-positive阶段显式启用guard，GDI在96/144DPI改变27/52个像素，WIC为0，区域外不变。`audit_clip_guards`同时核几何、可见像素、源key和正对照，正式完整RGB比较仍不使用mask。

48组旧toggle guard不变继续有效，但其证据不能关闭旧横排cut中guard不可见的缺口。GDI tile144半透明peer会透出主图变化，不能要求整个矩形RGB不变；完整native像素、身份、引用、几何与参考实现RGB均严格核对。

默认直接启用保持原显示，随后设opaque黑色产生可见过滤；plain高/低COLORREF一致，Ex0/128/255、setter顺序、禁用重启、BOOL2、不同frame颜色和两个ModifyData后的真实绘制均已判别。

参考实现专用`XDraw_DrawImageExAlpha`辅助实验为12张80×64完整DIB：源alpha128在key128/call-alpha128下被滤除，源alpha255保留；key255得到相反结果。它支持“先按源ARGB匹配，再做独立调用alpha缩放”的结论。该XDraw入口尚未交付，本批不新增第四公开API。

## 实现和失败恢复

`ImageDrawState`保存独立enable与ARGB；`GetImageDrawState → PaintPicture → DrawImageModes`直接消费。GDI各绘制分支共用局部RAII `ImageAttributes`，设置原生remap到`0x00ffffff`，保留原WrapMode与坐标/取整/clip次序。私有`DrawNaturalImage`也接入同一属性，旧调用默认禁用。D2D不创建或使用remap。没有源像素预处理或软件fallback。

测试程序在链接时拦截 GDI+ 属性 API。直接自然绘制和六种模式在两种 DPI 下的创建或颜色映射故障共 28 个场景，全部命中：失败前后像素不变，裁剪和坐标映射恢复，后续绘制的 RGB 与正常过滤一致，65 次创建与 65 次销毁配对。故意保留一个属性对象的对照被检出，释放后计数恢复。发布库不含测试拦截器。

独立state-only负对照动态库保留三个setter、ABI和所有权，仅关闭native remap。它通过1,277项状态检查，却在35/67张adaptive截图、34,883像素上被完整RGB比较拒绝。真实过滤是接受条件。

## 验收结果

- [正式 Release](VERIFICATION-363.md)：130 个步骤、195 项 CTest 均通过；24 个完整实包进程产生 1,488 张 BMP，139,276,800 个 RGB 像素无差异，确认 12 次动态卸载。418 个接口的签名和序号通过核验，相关工具测试共 56 项通过。
- 裁剪与相邻绘制检查通过 24 组。定向绘制验证共 4 个进程、277 张 BMP、25,927,200 个像素无差异、4 次卸载；实包裁剪补验共 2 个新编消费者、4 个进程、288 张 BMP、26,956,800 个像素无差异、2 次卸载。汇总的 1,200 张未裁剪画布和 288 张裁剪画布不另计为完整实包进程。
- 六模式实包回归通过 20 个进程、388 张 BMP、32,984,500 个像素无差异、10 次卸载。居中与自然绘制回归通过 6 个进程、212 张 BMP、4 次卸载，固定采样点无差异。

参考实现初版WIC头部悬停5712像素、T1 r3 GDI单张缓存hover的参考图和修正收据均保留，当前probe移出鼠标后清窗口hover。T1 full-suite期望聚合曾写入10个缺席API的零调用项，导致合法运行被拒；修正为缺席，原RGB/OBS/checks未改，已保存进程离线复核，无需重跑。

**已知边界：** ListView 项为 150×110、视口为 48×140 时，24 张裁剪对照图暴露了垂直滑块尺寸差。GDI+ 在 96 DPI 和 144 DPI 下每张分别有 840 和 1,890 个像素从对照的 `bebebe` 变为 `e6e6e6`。将项高改为 100 的验收场景仍验证真实右侧裁剪和相邻绘制，但不需要垂直滚动；它没有修复滑块问题。该行为仍在 55 项待补行为之内。48×60 视口的底部裁剪及裁剪状态恢复另有覆盖。

## 适用环境

验收使用 Windows 10 19045 x64、MSVC 19.44、SDK 10.0.26100.0、GDI+ 与硬件 Direct2D，覆盖手动 96/144 DPI。其他显卡、驱动或 DPI 未验证；调用级 alpha 结论限于辅助实验，未交付的绘图入口不计入本批。[公开构建](../README.md#构建并试用)只验证实包装载和链接。
