# 透明色过滤按源ARGB匹配，仅GDI+生效

本批新增三个公开入口。调用setter只改变frame的匹配颜色；还需调用`XImage_EnableTranColor(image, TRUE)`启用过滤。匹配像素经GDI+ remap替换为透明色，原source/native像素保持不变，共享source的其他frame独立配置。

| 入口 | 原ordinal与签名 | 实际行为 |
| --- | --- | --- |
| `XImage_EnableTranColor` | 942，`void WINAPI(HIMAGE, BOOL)` | 默认0；保存BOOL，绘制按非零启用。0禁用，1与2效果相同；恢复禁用即可显示原图。 |
| `XImage_SetTranColor` | 986，`void WINAPI(HIMAGE, COLORREF)` | 仅取COLORREF低三字节转ARGB，匹配alpha固定255；不自动启用。`0xaa563412`对应`0xff123456`。 |
| `XImage_SetTranColorEx` | 987，`void WINAPI(HIMAGE, COLORREF, BYTE)` | BYTE是**源匹配alpha**。同一COLORREF加128匹配`0x80123456`，不是全图或输出alpha；不自动启用。 |

GDI+自然、拉伸、adaptive九块、tile、fixed-ratio和非零边距的border六模式均消费过滤。未设边距的border保留参考实现空白控制。WIC/硬件D2D在同样调用下不做颜色过滤，符合SDK限制及参考实现实测。类型、center、scale/split、rotation和两个ModifyData入口继续沿已接受合同；本批未改变旋转模式边界。

## 固定参考实现与可判别输入

三个入口已通过根公共Release和实际动态库/导入库消费者验收，纳入正式**363行为/418导出/55待行为/341参考实现对照**。公共运行、实际包与恢复点见[正式363报告](VERIFICATION-363.md)。实现基线为`release-360-image-rotation-r1/receipt.json`的360/415/55/338及268构建输入。

参考实现<reference-version>仅经既有SHA-256 gate隔离加载。静态依据为`image-size-split-contract/transparent-color-contract.md`及参考实现wrapper/natural/stretch/adaptive实现。真实输入是33×21、34×23非对称BGRA，每个九宫格源块都有同RGB的alpha0/128/255和单通道邻色；另有全opaque的11×9后续guard。

最终参考实现覆盖：78场景×GDI/WIC，六模式、96/144DPI、原点16/17、65×49 type63、旋转/等分/尺寸组合。每后端372图，总744BMP、69,638,400完整client RGB像素，由600张旧非clip和144张新clip组成。新clip实际采集2进程144图，另单scene补采3图仅替换一张缓存hover baseline，逐stage来源保留。比较固定360×260全部像素，零容差、无排除；包括picture、外部背景、相邻绘制和滚动条。保留参考实现picture与父clip，外部覆盖范围不作可见外扩承诺。

T1修复仅调整clip：item150×100纵向排main101→peer102→guard103，cut父viewport48×140，main仍65×49；guard局部[0,76,19,99)，位于main下方且完整可见，不遮主图右裁见证区。11×9 guard全opaque，前3列27像素匹配`0xff123456`。24组full/cut在baseline/filtered分别至少14/13个真实主图像素被裁；main过滤和父clip均不改变后绘制guard。新增guard-filter-positive阶段显式启用guard，GDI在96/144DPI改变27/52个像素，WIC为0，区域外不变。`audit_clip_guards`同时核几何、可见像素、源key和正对照，正式完整RGB比较仍不使用mask。

48组旧toggle guard不变继续有效，但其证据不能关闭旧横排cut中guard不可见的缺口。GDI tile144半透明peer会透出主图变化，不能要求整个矩形RGB不变；完整native像素、身份、引用、几何与参考实现RGB均严格核对。

默认直接启用保持原显示，随后设opaque黑色产生可见过滤；plain高/低COLORREF一致，Ex0/128/255、setter顺序、禁用重启、BOOL2、不同frame颜色和两个ModifyData后的真实绘制均已判别。

参考实现专用`XDraw_DrawImageExAlpha`辅助实验为12张80×64完整DIB：源alpha128在key128/call-alpha128下被滤除，源alpha255保留；key255得到相反结果。它支持“先按源ARGB匹配，再做独立调用alpha缩放”的结论。该XDraw入口尚未交付，本批不新增第四公开API。

## 实现和失败恢复

`ImageDrawState`保存独立enable与ARGB；`GetImageDrawState → PaintPicture → DrawImageModes`直接消费。GDI各绘制分支共用局部RAII `ImageAttributes`，设置原生remap到`0x00ffffff`，保留原WrapMode与坐标/取整/clip次序。私有`DrawNaturalImage`也接入同一属性，旧调用默认禁用。D2D不创建或使用remap。没有源像素预处理或软件fallback。

测试EXE仅在链接时拦截真实GDI+属性API，正常调用仍转到系统gdiplus.dll。direct natural及六mode×两DPI×create/remap共28故障case全部命中：失败前后像素不变，clip/map恢复，后续成功绘制与正常filtered逐RGB一致，65次属性创建/65次销毁。实际保留一个属性对象的泄漏正对照被检测，释放后计数恢复。生产动态库不含故障hook。

独立state-only负对照动态库保留三个setter、ABI和所有权，仅关闭native remap。它通过1,277项状态检查，却在35/67张adaptive截图、34,883像素上被完整RGB比较拒绝。真实过滤是接受条件。

## 可复核证据

以下路径均相对本批`.scratch/repair-20261204/image-transparent-color/`：

| 内容 | 证据 |
| --- | --- |
| 正式根公共Release | [正式报告](VERIFICATION-363.md)：130/130步骤、195/195CTest；24个完整新suite进程、1488BMP、139,276,800完整RGB像素零差异、12次动态卸载 |
| 最终参考实现覆盖/逐stage来源 | `evidence/t1-final-original-freeze.json`、`evidence/t1-final-original-provenance.json` |
| 最终输入源码/真实右裁与guard | `evidence/t1-final-source/`、`evidence/t1-final-input-audit.json`：24组通过 |
| 当前候选定向验证 | `evidence/t1-candidate-final.json`：4进程、277BMP、25,927,200像素零差异、4卸载；含两clip及GDI mode2/WIC mode5完整suite |
| 实际包clip增量 | `evidence/t1-package-r1/package-receipt.json`：2新编消费者、4进程、288BMP、26,956,800像素零差异、2动态卸载 |
| 透明色最终包覆盖集 | `evidence/t1-package-coverage.json`：1,200旧非clip+288新clip=1,488BMP、139,276,800像素零差异；逐stage RGB/OBS与来源，不作为24个新完整suite进程 |
| 当前消费者/包直接字节绑定 | `evidence/t1-final-bindings.json`、`changed-files.json` |
| 六模式实际包回归 | `evidence/package-modes-r1/package-receipt.json`：20进程、388BMP、32,984,500像素零差异、10卸载 |
| center/natural实际包回归 | `evidence/package-center-r1/package-receipt.json`：6进程、212BMP、4卸载，既有固定sample的`raster_differences={}` |
| 新属性故障/正对照 | `evidence/native-failure-r1.stdout.log`、`evidence/state-only-negative-control.json` |
| 回归与运行器修正 | `evidence/affected-ctest-r1.LastTest.log`、`evidence/adaptive-comparator-environment-r2.LastTest.log` |
| ABI/台账/导出检查 | `evidence/offline-abi-coverage.json`，418签名和原ordinal、56测试通过 |
| 环境/全部命令 | `evidence/environment.json`、`evidence/validation-index.json` |

受影响126项CTest以125首轮通过加1补验闭合；唯一首轮失败是运行器漏设`PI_SCRATCH_DIR`，修正运行环境后旧adaptive比较器通过。T1当前比较器24方法通过，保留原16项并增加旧横排guard、不可见像素、无真实裁剪、无匹配色/无正对照、后绘制guard黑灰白污染等拒错。旧12模式与16方法证据是修复前结果，当前变动由新clip、两完整suite和24方法补验。

参考实现初版WIC头部悬停5712像素、T1 r3 GDI单张缓存hover的参考图和修正收据均保留，当前probe移出鼠标后清窗口hover。T1 full-suite期望聚合曾写入10个缺席API的零调用项，导致合法运行被拒；修正为缺席，原RGB/OBS/checks未改，已保存进程离线复核，无需重跑。

**已知未修复边界：** T1 r2的item150×110/cut48×140暴露既有ListView垂直滑块尺寸差，GDI cut96每图840、cut144每图1890像素由原`bebebe`变为候`e6e6e6`。诊断`evidence/t1-candidate-r1-diagnose.json`保留24张cut反例。r3仅将item高改为100以取消垂直滚动需求，同时保持真实右裁和可见guard；生产及动态库未改。该反例归主跟进的ListView/滚动条后继项，仍在55项支撑行为待完整范围。旧48×60下裁/native clip恢复证据保留，不能据此宣称r2已修复。

## 接线与验收边界

`src/exports.def`及`tests/ordinal_load_test.cpp`接942/986/987。CMake新增公开dynamic/linked消费者、native故障测试及12模式oracle+native+comparator共14测试，注册总数195。`build.ps1`打包期望JSON/BGRA并默认运行新编公开头/LIB的24个完整suite，构建目录短名`trancolor-build`。T1验证器新增显式`--clip-only`供定向修复，默认行为不变；本次短构建目录`t1pub`。主根Release已对最终fixture运行24个完整新suite，RGB/OBS/calls/ordinal全部通过。候选包在`candidate/dist/x64/`。

实测环境为Windows10.0.19045 x64、MSVC19.44.35227.0、SDK10.0.26100.0、Python3.14、RTX3060Ti驱动32.0.16.1047，使用GDI+与硬件D3D11/D2D，96/144DPI。其他GPU/驱动/DPI未验；调用级alpha结论限参考实现辅助实验，未交付的XDraw图片API不计入本批。完整195项CTest及根公共Release均通过，正式363已接受。
