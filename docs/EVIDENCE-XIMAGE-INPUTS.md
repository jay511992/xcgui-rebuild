# 九个图片来源入口的独立实现与 scoped 验证

本批在已接受的 24 个图片接口、Source/Frame 引用和注册失败回滚修复上增加九个入口。独立候选有 308 个命名导出；正式公共计数由主会话在独立审查和公共包验收后更新。

## ABI 与原 ordinal

| 入口 | ordinal | 参考参数 |
|---|---:|---|
| XImgSrc_LoadMemory | 1004 | const void* pBuffer, int nSize |
| XImage_LoadMemory | 963 | const void* pBuffer, int nSize |
| XImgSrc_LoadRes | 1006 | int id, const wchar_t* pType, HMODULE hModule |
| XImage_LoadRes | 966 | int id, const wchar_t* pType, HMODULE hModule=NULL |
| XImgSrc_LoadFromHBITMAP | 1001 | HBITMAP hBitmap |
| XImage_LoadFromHBITMAP | 960 | HBITMAP hBitmap |
| XImgSrc_LoadFromHICON | 1002 | HICON hIcon |
| XImage_LoadFromHICON | 961 | HICON hIcon |
| XImgSrc_GetFile | 991 | HIMAGE hImage |

八个构造器返回 HIMAGE；GetFile 返回 const wchar_t*；全部 WINAPI/x64。逐项 SDK 声明、恢复函数、参考实现和候选的正 CALL 数及 ordinal 证据在 `.scratch/repair-20261204/image-inputs/api-selection.json`。恢复的 `EC520` 局部伪代码对 GDI+ 返回值失真；`F0980` 完整资源加载链及独立参考实现实际调用确认成功路径，未据该局部伪代码删除 GDI+ 资源支持。

## 来源、像素与所有权

`Source` 持有真实 `NativePixels` 和独立的 `std::wstring file`。GetFile 查询 Source 状态；raw-data/HBITMAP/HICON 来源返回 NULL，内存和资源来源返回各自文本。成功或失败 ModifyData 都不改变来源文本和已借用字符串的地址。字符串寿命止于 Source 销毁。Frame 持有 Source 一次引用，构造出的 Source refs0、Frame refs0/持源 refs1；新增构造器复用已接受的发布后加引用机制。

编码输入复制到拥有 HGLOBAL 的 IStream。GDI+ Bitmap 的寿命在流以内；WIC 帧及格式转换器持有所需 COM 引用，支持调用方 AddRef 后跨替换、Source 销毁和 动态库 卸载读取。调用方的编码 buffer 在创建返回后 VirtualFree，再首次读取原生像素；只读页和末尾 guard page 检查借用、回写与越界。

| 输入 | GDI+ 参考实现/候选 | D2D 参考实现/候选 |
|---|---|---|
| 3×2 透明 PNG | 参考 BGRA，32bppARGB | PBGRA，只预乘一次 |
| BMP 8/24/32 bit | 格式 198659/137224/139273，不透明像素 | PBGRA，不透明像素 |
| HBITMAP 24/32 bit | 原生 GDI+ FromHBITMAP，忽略 alpha | WICBitmapIgnoreAlpha |
| HICON | 原生 GDI+ FromHICON，ARGB 格式但像素不透明 | WIC FromHICON，保留并预乘 alpha |
| RT_BITMAP 资源 | FromResource/Clone 成功，24bppRGB | 资源是 DIB 字节，编码解码失败并返回 NULL |

内存 GetFile：GDI+ `从内存加载`，D2D `从内存加载:`。资源 GetFile：`资源ID(id),类型(从资源中加载的图片)`，已核实 PNG、自定义 CUSTOM_IMAGE、RCDATA、整数类型 250 以及 GDI+ RT_BITMAP。NULL 模块读取当前 EXE；显式 动态库 不回退到 EXE，错误 ID/type、NULL type、损坏资源均失败。类型字符串在返回后被改写，来源文本仍稳定。HBITMAP/HICON 始终归调用方；删除输入句柄后再读取库内图片。

**实测参考实现差异：** D2D 参考实现借用显式资源 动态库 内存，卸载该 动态库 后 WIC CopyPixels 失败，初始失败在 `evidence/original-d2d-01.*`。正常参考实现对照保持资源模块有效至 Source 销毁。候选复制资源编码，单独验证提前卸载资源 动态库，以及保留 WIC 后跨 Source/实现动态库 卸载读取。这是候选提供的更强资源寿命保证，不能写成与参考实现提前卸载行为一致。

## 验证结果

全部证据位于 `.scratch/repair-20261204/image-inputs/`。

- 正式旧包 RED：九个入口均缺失，exit3；`evidence/red-01.*`。
- 独立参考实现/候选：GDI+ 603/594 checks，D2D 557/548 checks；严格比较 96+88=184 项固定 OBS。每个 API 正 CALL、名字与原 ordinal 实际指针一致，实际 FreeLibrary。
- scoped CTest 28/28：新增来源、两后端 package 链接、40 轮输入/替换/失败清理、9 轮实际卸载、9 轮保留编码 WIC 跨 动态库 卸载，以及旧 24 图片、注册增长和旧发布回滚。
- 新发布回滚：实际产品实现与实际注册表，仅注入 RegisterObject 返回0或 bad_alloc；1536 次注入，3208 checks；覆盖八构造器、Source/Frame 发布和调用方句柄所有权。
- 独立 staged 包头/LIB 重编译消费者：GDI+ 560、D2D 514 checks；包内动态读取、提前资源卸载、保留 WIC、循环、旧24和旧卸载全部通过。
- 比较器拒错：新增2项 unittest，覆盖每后端23个损坏记录条件；连同旧比较器共11项 unittest 通过。零/负/缺/重复/未知 CALL、错误 ordinal、零 checks、缺 OBS、错误像素/标签/格式/引用及错误进程状态均拒绝。
- scoped 包 PE：x64，308 名称，原 ordinal 差异0，未命名槽位为0，无转发，无参考实现导入，无延迟导入；动态测试没有静态导入候选，确实可卸载。

精确命令见 `evidence/acceptance/commands.json`、`evidence/package/commands.json`，CTest 参考输出和逐测试记录见 `evidence/acceptance/ctest-scoped.stdout.log` 与 `build/Testing/Temporary/LastTest.log`。

## 未验与接入条件

已验环境为本机 Windows 10 x64 19045、MSVC 19.44、Windows SDK 10.0.26100.0。未遍历所有 Windows/codec 版本、JPEG/TIFF/GIF 多帧与色彩元数据、超大图片及所有分配器的实际 OOM。注册发布故障有注入覆盖，不能据此宣称系统级内存耗尽全覆盖。

File/SVG/ZIP、裁剪/自适应和控件绘制继续按各自计划；GetFile 会读取 Source 实际来源，后续来源构造器应将解析所得文本存入同一字段。主会话负责独立审查、公共 CMake/catalog/exports 接入、正式全量 Release、coverage 与正式 dist 消费者/卸载验收。本批 scoped 结果不替代这些公共验收。
