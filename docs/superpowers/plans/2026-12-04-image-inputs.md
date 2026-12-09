# 图片内存、资源与原生句柄输入实现计划

> 沿用全库计划的subagent-driven-development分工：一个owner负责本批完整实现和scoped验证，主会话负责公共整合与正式验收。

**Goal:** 在已实现的图片源/帧生命周期上补齐9个SDK入口，提供真实编码图片与Win32句柄输入。

**Architecture:** 扩展现有Source/Frame与NativePixels，保持参考数据24接口的生命周期和像素合同。使用已安装GDI+/WIC解码，输入、COM对象、Win32句柄和来源文本由正确所有者管理。

**Tech Stack:** Windows x64、C++17、MSVC、GDI+、WIC、Win32资源、CMake、Python。

**Spec:** [全库修复契约](../specs/2026-12-02-full-function-repair-design.md)；已接受接口依据[图片基础计划](2026-12-04-image-foundation.md)，新研究见[编码来源实测](../../../.scratch/repair-20261204/image-encoded-contract/REPORT.md)。

## Global Constraints

- 参考实现版本<reference-version>、2006命名导出及原ordinal合同不变。原动态库/导入库/SDK、恢复目录和旧测试只读。
- 每个新接口须独立实现、有参考签名、逐项实际调用、可观察结果、隔离参考实现对照、真实包调用和销毁/卸载；不转发，不以固定成功或仅有声明计数。
- 不联网安装；参考实现只在绝对路径与固定SHA256门禁后由独立进程载入。正常包不得导入参考实现。
- 一个owner单写图片业务及其测试；若公共构建正在进行，只能写该owner的scratch候选。公共CMake、exports/catalog、coverage由主会话整合。
- 未公开ABI不能猜测，已有Kind9/10不变。保留现有24图片、38数据适配器及窗口行为。

## Review Focus

- 输入编码内存释放后，延迟解码及像素读取仍有效；不能只验证创建成功。
- HBITMAP/HICON调用方所有权：装载后调用方可继续使用，删除调用方对象后图片仍有独立内容。
- NULL模块、显式资源动态库、自定义字符串类型和整数资源类型的选择及错误路径。
- PNG透明像素、BMP不同位深及真实GDI+/WIC指针；PBGRA转换不被双重预乘。
- 创建失败和反复替换/销毁不能泄漏注册表、原生资源、流或输入存储；原24接口旧路径保持可用。

## Task 1：9个来源入口及完整验证

**Files:** 修改`src/images/image_model.cpp`、`native_pixels.cpp/.h`；新增`tests/image_inputs_test.cpp`与必要原生helper、RC夹具、`tools/compare_image_inputs_oracle.py`和拒错测试、`docs/EVIDENCE-XIMAGE-INPUTS.md`。公共接入输出增量片段。

**Interfaces:** 使用既有Source/Frame、RegisterObject及NativePixels所有权；对外按参考SDK准确提供：

```cpp
HIMAGE WINAPI XImgSrc_LoadMemory(const void* pBuffer, int nSize);
HIMAGE WINAPI XImage_LoadMemory(const void* pBuffer, int nSize);
HIMAGE WINAPI XImgSrc_LoadRes(int id, const wchar_t* pType, HMODULE hModule);
HIMAGE WINAPI XImage_LoadRes(int id, const wchar_t* pType, HMODULE hModule);
HIMAGE WINAPI XImgSrc_LoadFromHBITMAP(HBITMAP hBitmap);
HIMAGE WINAPI XImage_LoadFromHBITMAP(HBITMAP hBitmap);
HIMAGE WINAPI XImgSrc_LoadFromHICON(HICON hIcon);
HIMAGE WINAPI XImage_LoadFromHICON(HICON hIcon);
const wchar_t* WINAPI XImgSrc_GetFile(HIMAGE hImage);
```

- [x] **Step 1：核对逐项原ordinal与SDK/恢复调用链。** 建立api-selection.json。复用已有Memory/Res参考实现59检查/后端，进一步确认HBITMAP/HICON及GetFile各来源标签。局部伪代码中GDI+ LoadRes似返回0，与实测成功不符；以完整调用链和实际结果为准。
- [x] **Step 2：建立RED与来源合同测试。** 当前正式包缺9入口须失败；3×2非对称透明PNG复用既有像素，补BMP、截断/损坏数据、零长度、缺失资源、显式资源动态库、调用方句柄释放。GetFile覆盖raw-data/Memory/Res/native来源和成功ModifyData后的文本寿命。参考实现内存标签GDI+为“从内存加载”、D2D为“从内存加载:”，不得统一改写。复用91检查/后端的原生句柄研究：HBITMAP两后端输出不透明；HICON的GDI+输出不透明、D2D保留alpha，不能统一转换。HBITMAP/GDI+真实格式32bppRGB，不沿用raw-data的强制ARGB断言；两类原生来源GetFile均NULL。
- [x] **Step 3：实现真实来源与所有权。** 在已有模型中构造独立Source和Frame；失败原子回收，保留source refs0/frame持源+1。不把编码数据误当参考BGRA；原生对象及所需存储活到正确释放点，公开Native指针真实可读。
- [x] **Step 4：scoped验收。** 每个接口有正CALL，固定OBS与原ordinal完整；比较器拒绝零checks/零、负、缺失、重复、未知CALL与缺OBS。参考实现/候选像素、标签、引用和失败输出一致；反复销毁/卸载，新包头/LIB消费者重编译通过。运行必要24图片旧回归，保存初始失败和修正证据。
- [x] **Step 5：独立审查及公共正式包验收。** 交付report.md/json、最小changes.patch和整合片段。主会话接受独立审查，公共Release/PE/ABI/coverage、实际dist消费者与卸载通过后计数，再推进后续资源入口。

文件来源单独闭合：XImage_LoadFile同时支持SVG分流；XImgSrc_LoadFile依赖资源搜索路径及延迟加载回调。本批不授予这两个完整入口。ZIP、裁剪/自适应、SVG和控件绘制按总清单继续。

2026-12-04完成：正式299→308；公共76要求/78CTest、新编实际dist消费者、独立审查通过。[正式报告](../../VERIFICATION-308.md)。
