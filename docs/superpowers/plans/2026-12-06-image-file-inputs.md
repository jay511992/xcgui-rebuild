# 文件图片、搜索路径与延迟加载 Implementation Plan

> **For agentic workers:** 沿已授权全库续作和单一实现者工作流，使用executing-plans完成本批。主负责独立审查、根采用和公共验收；本计划接在尺寸/等分、旋转、透明色之后，不与其并发修改图片模型。

**目标：** 完成七个文件输入及控制入口，并让已有图片getter、绘制、ModifyData与两个模板文件入口真正消费共享路径和延迟状态。

**实现方向：** 一个独立于图形设备的资源文件模块管理搜索目录、delay标志及callback；图片source保存参考实现要求的路径和加载状态，native层使用GDI+/WIC各自文件解码路径。共享source的首次消费与后续重试统一在source边界，不在每个getter或renderer另造缓存。保留FileRect两后端的解析差异。

**技术：** Windows x64/C++17、现有GDI+/WIC、Windows本地文件API、MSVC、Windows SDK、VS内置CMake和Python3.14。不增加外部依赖。

**依据：** [全库契约](../specs/2026-12-02-full-function-repair-design.md)、[文件输入研究](../../../.scratch/repair-20261204/image-input-next/triage.md)及该目录`lifecycle-static-evidence.json`。实施前以届时正式收据为基线，不预填尚未完成的计数。

## 七个入口及直接消费者

| 原ordinal | 权威SDK签名 |
|---|---|
| 312 | `void WINAPI XC_AddFileSearchPath(const wchar_t* pPath)` |
| 1457 | `void WINAPI XRes_EnableDelayLoad(BOOL bEnable)` |
| 1464 | `void WINAPI XRes_SetLoadFileCallback(funLoadFile pFun)` |
| 997 | `HIMAGE WINAPI XImgSrc_LoadFile(const wchar_t* pFileName)` |
| 998 | `HIMAGE WINAPI XImgSrc_LoadFileRect(const wchar_t* pFileName, int x, int y, int cx, int cy)` |
| 956 | `HIMAGE WINAPI XImage_LoadFileAdaptive(const wchar_t* pFileName, int leftSize, int topSize, int rightSize, int bottomSize)` |
| 957 | `HIMAGE WINAPI XImage_LoadFileRect(const wchar_t* pFileName, int x, int y, int cx, int cy)` |

`funLoadFile`为`BOOL (CALLBACK*)(const wchar_t*)`。签名在现有公头与SDK中已存在，不新增替代ABI。当前已存在的`XTemp_Load@1711`、`XTemp_LoadEx@1712`、source/frame宽高与native读取、`PaintPicture`及两ModifyData入口属于本批直接消费者；修复它们不额外增加完成数。

普通`XImage_LoadFile@955`有SVG分支，仍由后续SVG批次完成；不能仅让位图分支成功就晋升该入口。本批也不实现ZIP、网络下载或私有字体。

## 约束与审查重点

- 目标版本`<reference-version>`；原动态库/导入库、SDK、整个recovered及两份旧temp测试只读。参考实现只经现有固定完整性gate隔离运行，正常包不得链接、加载或转发参考实现。
- owner唯一写`.scratch/repair-20261204/image-file-inputs/**`，base取届时实际根。无Git、网络、安装、秘密读取或全局配置。callback只生成本批scratch中的本地fixture文件。
- GUI/DBWIN获主明确释放后才能运行native/参考实现/窗口。无嵌套代理，qiandao cyber硬停；PowerShell UTF-8、literal路径和显式退出码，长日志入证据。
- Init静态顺序是追加模块目录、当时CWD；Exit未显示清空路径/delay/callback，真正全局析构属于atexit。先运行区分这几个生命周期，再决定状态reset位置。
- GDI普通文件source可能延迟发布，WIC当前静态路径为立即解码；getters与首次绘制可能触发callback。不能让隐藏的fixture读取提前加载，掩盖真正首次消费。
- FileRect的GDI路径走搜索目录，WIC直接用输入路径；标签也不同于普通文件source。不得把所有入口包成内存解码而忽略路径、文件锁和native寿命。
- 新路径状态不能给已有本地模板调用增加图形初始化前提；继续保留模板本地路径限制、max_xml_bytes、失败输出归零、普通/Ex解析合同。测试写新文件，不改两份受保护旧测试。

## Task 1：用可区分的本地输入冻结路径与加载时序

**新增：** 本批`tests/image_file_inputs_cases.h`、`tests/image_file_inputs_public_probe.cpp`、`tests/image_file_inputs_expected.json`、`tests/image_file_inputs_fixtures/`及本批探针/证据。

- [x] 核七SDK签名与原ordinal，从正式dist记录缺入口RED。准备同名不同像素的opaque/alpha PNG/BMP及同名不同内容XML；EXE目录、Init时CWD、后改CWD、两个新增搜索目录互不相同。
- [x] 固定gate逐进程测默认搜索顺序、添加顺序、重复目录、前后斜杠/大小写差异、绝对路径、缺文件和坏文件。记录实际选中像素、GetFileName、callback参数与调用次数；不能只记录返回非空。
- [x] 两后端区分delay关闭/开启、callback为空/失败/创建文件/更换/清除、先调用getter或先绘制、失败后重复访问。每种首次消费者使用独立source，防止一次native读取改变后续实验前提。
- [x] 用同动态库的Exit→Init及真正卸载→重载区分路径、旧CWD、delay和callback是否保留。使用已证明安全的正常销毁顺序，不以存活对象跨Exit猜合同。
- [x] 分别冻结普通source、adaptive frame和两个FileRect的路径选择、crop范围、signed参数、完整native像素、文件名标签、删除/重命名/替换文件的时机及句柄释放。文件锁实验只操作本批fixture副本。
- [x] 两个模板入口用相同目录和callback序列读出可区分模板内容，保留初始化前绝对本地路径用法；核失败时空句柄或两个输出归零。

## Task 2：实现共享路径状态及source首次消费

**新增：** `src/resource_file.h/.cpp`管理共享路径及callback状态；本批状态/故障测试。

**修改：** `src/init_core.cpp`、`src/temp_api_load.cpp`、`src/images/image_model.cpp`、`src/images/native_pixels.h/.cpp`，必要的`src/element_model.cpp`直接消费者；导出/catalog/ordinal与CMake。

- [x] 将参考实现路径/时序记录写为失败断言，确认缺符号或错误选图导致真实RED；共享模块的具体内部接口由同一owner按最终实测合同定义，图片和模板调用者一并改好。
- [x] 实现目录注册、BOOL原值和callback保存、已核生命周期；路径解析保持入口差异。已有调用的非图形使用条件不变，内存/资源/native图像不需要文件状态。
- [x] source保存参考实现路径/标签与native状态；让宽高、native读取和PaintPicture共用正确的首次加载/失败重试入口。两frame共享source不得重复解码或污染独立scale/split/rotation/透明色；两ModifyData之后旧文件延迟状态按参考实现生效或失效。
- [x] GDI+/WIC分别使用原生文件解码及裁剪机制，按实测文件锁时机管理句柄/COM/bitmap。新增发布、分配、解码和callback失败分支须恢复source/frame refs、文件句柄及后续成功使用。
- [x] 接两个模板文件入口的共享路径/回调，同时保持本地安全条件、大小限制和解析结果。新增回归文件覆盖新路径；受保护旧测试原样复用。

## Task 3：真实绘制、包消费者及正式采用

**新增：** `tools/compare_image_file_inputs.py`、拒错测试、`tools/verify_image_file_inputs_package.py`、`docs/EVIDENCE-XIMAGE-FILE-INPUTS.md`；接公共`build.ps1`。

- [x] 从未被getter提前加载的文件source和frame走真实type63首次绘制；两后端、96/144DPI、odd/even原点、非对称crop、adaptive边角/中心和跨父viewport使用固定完整RGB零容差。再测试文件替换或ModifyData后的刷新、共享frame与既有绘制属性。
- [x] 比较器拒绝错误选图、漏callback、错误callback顺序、源未真正延迟、缺调用/场景、缩picture、单通道/灰阶差异、未回收文件句柄及漏动态卸载。运行受影响图片输入/属性/所有权与模板回归，复用同候选仍有效证据。
- [x] 实际candidate包公开头/LIB新编dynamic和linked消费者，两后端、两DPI、真实窗口、模板读取、文件锁释放和动态真卸载通过。构建目录用短名`file-public-build`，按实际阶段分清已有测试与真实包证据。
- [x] 冻结report.md/json、manifest、可读diff、执行收据、逐API证据与FROZEN，归还GUI/DBWIN。主在同一次独立审查后最小采用，运行新根公共Release、实际dist验证和严格全库门禁，再更新七项正式计数及恢复点。

部署验收记录本机OS、图形后端、DPI及实际测试路径。其他OS、远程文件系统与未运行的长路径范围按实证边界说明，不把本地scratch成功推广为网络加载支持。

## 正式验收 · 2026-12-07

七个入口及直接消费者已通过根公共Release 132/132步骤、369/369 CTest及实际包验收。正式370行为/425导出/55待行为/348参考实现对照；[完整证据与环境边界](../../VERIFICATION-370.md)。
