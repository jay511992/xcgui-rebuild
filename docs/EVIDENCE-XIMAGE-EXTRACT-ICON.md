# ExtractIcon 两入口的原生图像与所有权证据

`XImgSrc_LoadFromExtractIcon(const wchar_t*)@1000` 返回type82 source，`XImage_LoadFromExtractIcon(const wchar_t*)@959` 返回type88 frame。两项均为 `HIMAGE WINAPI`。两项已通过根公共Release及实际包验收，当前正式357行为/412导出/55待行为/335原件对照。正式收据和恢复点见[357验收报告](VERIFICATION-357.md)。

## 提取、转换和所有权

实现沿原件 `sub_1800EE640` 使用 `ExtractIconW(nullptr, path, 0)`。GDI+经现有 `NativePixels::FromIcon` 调用原生 `Bitmap::FromHICON`；WIC经原生 `CreateBitmapFromHICON` 与格式转换。临时HICON由局部RAII销毁，涵盖成功、native转换失败、C++分配异常和登记失败；值0及非零失败哨兵1不发布为图片。`XImgSrc_LoadFromHICON` 继续借用调用者句柄。

source初始refs0，frame初始refs0并持有source一次。默认draw type0、center TRUE，来源标签NULL。输入成功加载后立即改名、删除，再读取完整native像素及在type63中绘制；两个入口均通过。WIC两入口各保留一个native引用，图片、核心和动态DLL销毁后仍可读取原像素，最后Release返回0。

## 自建资源与固定原件

测试自建4份ICO，每份尺寸顺序为48、16、32，分别覆盖32位mixed alpha（0/96/255）及AND mask、不同颜色的第二组、24位颜色加AND mask、32位全零alpha加AND mask。有图标EXE/DLL以20、5顺序声明两组，PE资源目录排序为5、20；无图标EXE/DLL仅有RCDATA。离线逐字节检查ICO和每个RT_ICON/RT_GROUP_ICON资源，无任意系统EXE依赖。

固定原件SHA-256 gate为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`，仅隔离进程加载。6个有效原件进程冻结在 `tests/image_extract_icon_expected.json`，包含完整native像素、状态、引用、调用计数和72张完整client RGB。Win32 color/AND数据及两后端完整像素共同证明模块选择资源ID5、32×32图标；GDI+/WIC保留各自真实alpha/mask结果，不相互归一化。

null、空字符串、不存在路径、坏ICO、文本、目录、无图标EXE及DLL在两入口均返回NULL，registry恢复。本机受控输入没有产生Win32哨兵1；拒绝1的代码分支有静态依据，未宣称有该分支的原件运行反例。

## type63与完整RGB

每后端正常窗口32张图：两入口各6种成功输入在96/144 DPI绘制，再覆盖两入口刷新和替换。父clip另4张图：真实ListView由 `XEle_SetRect` 调整为 `{16,16,64,71}`，64×48 picture同时越过右、下父viewport；两个入口分别在两DPI消费。

比较器 `tools/compare_image_extract_icon.py` 比较完整360×260 client。仅沿已接受 `comparison_mask` 的固定几何排除默认group-header和active scrollbar；完整picture始终重新纳入，包括滚动条重叠与父viewport外部分。范围独立于两份图的颜色，RGB零容差。原件与候选72张BMP共6,144,228个included RGB像素零差异。

8项比较器测试拒绝缺/重/错ordinal、零调用、错误check/PASS、漏卸载、native/refs/file寿命篡改、receipt不一致、缺/多BMP、缩picture，以及黑/灰/白/有色/单通道越界像素。测试使用真实冻结原件图构造判别输入，不生成替代oracle。

## 失败与包验收

`image_extract_icon_failure_test.cpp` 使用真实产品subject，只在测试中替换C++分配及登记入口。最终1550checks通过：14个逐分配故障、384次登记返回0/throw、640次坏输入、128次native转换失败；每条路径精确比较registry、进程handles、GDI及USER。故意保留一个真实HICON的正对照使同一资源等值谓词拒绝，再释放回到基线。旧caller source像素和caller HICON仍可用。

native转换失败用真实后端关闭后仍能成功提取的HICON触发：GDI+未启动、WIC工厂为空。它验证失败清理，不把after-exit调用定义为原件公开使用合同。通常原生实现及应用生命周期的证明来自已初始化的原件、候选和包进程。

候选实际包由本轮build产物复制，含匹配DLL/LIB、公头、4模块及fixture。直接包6进程和按实际包公头/LIB新编dynamic/linked消费者12进程全部通过：合计18进程、216张BMP、18,432,684个RGB像素零差异，12次动态真卸载。linked消费者核对实际模块路径，静态导入保持映射。PE检查412原ordinal、稀疏空槽及无forwarder；dynamic无静态rebuilt导入，所有消费者无原DLL导入。实际包ordinal程序412项通过。

受影响47项CTest全部通过，包含新8项、旧native输入、source/frame数据/引用/registry、两后端卸载、publication/copy rollback及adaptive输入。根公共Release 123/123步骤及完整150/150项CTest通过；原有六模式实际包回归通过，未重跑未变的原件矩阵。

## 接线与证据位置

- `CMakeLists.txt`：4个资源模块、完整probe及failure target，新8项CTest。
- `build.ps1`：复制新probe/模块/fixture，运行failure、6套直接包对照、新编public消费者；消费者build目录为短名 `extract-public-build`。
- `tools/api_catalog.py`、`generate_coverage.py`：两入口、原件集合及证据分类。根coverage已在公共Release生成并独立核对。
- 候选报告根：`.scratch/repair-20261204/image-extract-icon/`。
- 原件：`evidence/original-freeze.json`、`original-{gdi,wic}-{contract,window,clip}-*/`；gdi window有效版本r2，其余r1。
- RGB：`evidence/saved-validation.json`；包总收据 `evidence/package-receipt.json`，fresh消费者收据 `evidence/package-public-r1/package-receipt.json`。
- 故障：`evidence/failure-r2.*`；回归 `evidence/targeted-ctest-r1.*`；ABI/覆盖 `evidence/metadata.json`、`coverage-green-r1.*`；所有命令与退出码见同目录 `*.run.json`。

## 真实环境和边界

Windows 10 Pro 10.0.19045 x64，Intel i7-12700，NVIDIA RTX 3060 Ti驱动32.0.16.1047；另装有Oray、GameViewer、AskLink虚拟显示适配器，明细在 `evidence/environment.json`。MSVC 2022 x64 Release、GDI+与硬件D2D、手动窗口96/144 DPI均已实际执行。其它Windows/显卡、自动跨监视器DPI与Win32哨兵1的真实产生条件未验证。

保留两次工具/测试修正记录：首次原件gdi/window错误预期已销毁对象type0，实际公开枚举为XC_ERROR=-1；比较器首版误调用旧probe专用bounds统计校验，新probe不输出该指标，移除该不适用步骤，完整RGB和固定几何检查保留。原始失败日志均保留，只有修正后的通过结果进入冻结oracle。
