# XDraw GDI+ 状态与图元证据

本批实现 17 个公共导出，使用真实 GDI+ Graphics 和 SolidBrush 绘制到调用方 HDC。验证于 Windows x64 的交互会话 1，使用有效 XCGUI 窗口和 `XInitXCGUI(FALSE)`。缓冲为 64×64、top-down、32bpp BGRA，每份 16,384 字节。完整需求、逐接口原件地址和源文件 SHA256 位于本批证据目录。[task-1-brief.md](../.scratch/sdd-20261201-gdiplus/task-1-brief.md) [api-evidence.json](../.scratch/sdd-20261201-gdiplus/api-evidence.json)

公共头和新 LIB 组成正常测试入口。原件进程通过绝对路径和固定 SHA256 动态加载官方 DLL，加载前用只读句柄禁止替换，并验证实际模块路径。重建进程检查原件模块缺席，oracle 检查重建模块缺席，独立原生进程检查两者缺席。对照工具还审计 PE 导入和每个导出的实际调用计数。[draw_gdiplus_test.cpp](../tests/draw_gdiplus_test.cpp) [compare_draw_gdiplus_oracle.py](../tools/compare_draw_gdiplus_oracle.py)

固定原件 SHA256 为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。本机实际 GDI+ 模块来自 Windows WinSxS，SHA256 为 `adcad7db421778d7a410c7a7e67e7d23ec5cd03e9ef886a12944ff4d94674d54`。逐进程 PID、模块路径、模块哈希、命令、退出码、stdout/stderr 和所有 BGRA 文件均写入比较结果引用的独立运行目录。[comparison.json](../.scratch/sdd-20261201-gdiplus/implementation/tom-acceptance/public-build/draw-gdiplus-comparison/comparison.json)

## 数值和资源契约

- SDK 的 RGBA 为 `0xAABBGGRR`，提交给 GDI+ 前转为 ARGB。初始 brush 为透明黑，线宽为 `1.0f`，page unit 为 Pixel，smoothing 初始值为 0。透明开关仅影响随后设色的 alpha255→254，现有 brush 保持当前颜色。alpha0、128 和 255 都有完整缓冲断言。
- 几何运算先用 double 判断边序和减整数 offset，再独立转换浮点坐标及宽高。填充矩形的起点减 `0.5f`。填充椭圆的宽高减 `1.0f`。矩形轮廓采用 inset pen，线宽恰为 1 时宽高大于 1 的分量减 1。椭圆轮廓起点加半线宽，宽高按 `(extent - 1) - line_width` 计算。
- 整数与浮点线宽按输入保存，含 0 和负值。正向水平或垂直线的终点减 1。斜线临时设 smoothing 2，绘制后写回 0。轴线保留当前 smoothing。
- clip 先拒绝反向边序，再减 offset 并以整数 GDI+ replace clip 提交。连续 clip 的第二个矩形替换第一个，ClearClip 调用 reset。输入 RECT/RECTF 内容和保护字节均有断言。
- 每个画布独占 Graphics 和 SolidBrush，轮廓用临时 Pen。正常顺序为销毁画布、销毁窗口、`XExitXCGUI`、FreeLibrary。调用方 HDC、DIB 和外部 GDI 对象借用，原有 20 个 GDI 操作继续按其已有所有权规则工作。

上述契约来自已保存并校验的内部函数及缺失浮点参数的指令证据。构造、状态和图元涉及 `0x18006FA80`、`0x1800826F0`、`0x1800827F0`、`0x18006FF60`、`0x180070E10`、`0x180072660`、`0x180072B70` 和 `0x18006FB70`。实现位置集中于 draw_core.cpp。[static-evidence-validated.json](../.scratch/sdd-20261201-gdiplus/implementation/static-evidence-validated.json) [static-evidence.txt](../.scratch/sdd-20261201-gdiplus/implementation/static-evidence.txt) [draw_core.cpp](../src/draw_core.cpp)

## 实际调用与逐接口检查

下表计数来自一次主矩阵中原件和重建的公共调用。native 列表示独立控制操作次数。画布生命周期压力造成 SetBrushColor 的额外调用，GDI 混合行也造成少数原件与原生计数差异。安全扩展调用和额外 D2D 子进程单独记录。每行列出的检查点前缀对应保存的完整缓冲，机器可读逐接口证据列出具体文件名。[comparison.json](../.scratch/sdd-20261201-gdiplus/implementation/tom-acceptance/public-build/draw-gdiplus-comparison/comparison.json)

| 导出 | 原件 ordinal / RVA | 原件调用 | 重建调用 | native | 检查点和分支 |
|---|---|---:|---:|---:|---|
| XDraw_SetBrushColor | 603 / 0x79430 | 489 | 489 | 200 | basic、initial、transparent，颜色通道、alpha 和延迟透明修正 |
| XDraw_SetLineWidth | 607 / 0x79950 | 30 | 30 | 30 | integer-width2、width0、width-negative |
| XDraw_SetLineWidthF | 608 / 0x79a50 | 26 | 26 | 25 | float-width2p5、float-width-negative、fractional-smooth |
| XDraw_SetClipRect | 604 / 0x79b50 | 12 | 12 | 12 | clip-offset、replace、反序保留、空 clip |
| XDraw_ClearClip | 486 / 0x79c20 | 1 | 1 | 1 | clip-replace-clear-sequence 的 reset 后像素 |
| XDraw_EnableSmoothingMode | 528 / 0x79d20 | 30 | 30 | 30 | smooth-on/off、斜线重置、轴线保留 |
| XDraw_EnableWndTransparent | 529 / 0x79e20 | 3 | 3 | 3 | transparent-toggle-recolor-sequence |
| XDraw_FillRect | 538 / 0x79f20 | 35 | 35 | 35 | 五行基础、fill-rect、clip、transparent |
| XDraw_FillRectF | 541 / 0x7a030 | 21 | 21 | 20 | fill-rect-f、分数坐标、mixed |
| XDraw_DrawRect | 511 / 0x7b700 | 19 | 19 | 19 | draw-rect、inset 和各线宽、initial |
| XDraw_DrawRectF | 512 / 0x7b810 | 20 | 20 | 20 | draw-rect-f、分数坐标和线宽 |
| XDraw_DrawLine | 506 / 0x7b920 | 16 | 16 | 16 | line 正反轴线、正反斜线、零长和 offset |
| XDraw_DrawLineF | 507 / 0x7ba30 | 20 | 20 | 20 | line-f、亚像素短轴线、smoothing-line-f |
| XDraw_FillEllipse | 531 / 0x7a380 | 18 | 18 | 18 | fill-ellipse、边序、零尺寸和 offset |
| XDraw_FillEllipseF | 532 / 0x7a490 | 26 | 26 | 26 | fill-ellipse-f、分数和 smoothing 序列 |
| XDraw_DrawEllipse | 499 / 0x7a5a0 | 18 | 18 | 18 | draw-ellipse、中心 pen 的线宽与退化尺寸 |
| XDraw_DrawEllipseF | 500 / 0x7a6b0 | 21 | 21 | 20 | draw-ellipse-f、分数线宽、mixed |

## 整缓冲矩阵和验收入口

五行基础均使用灰底 `{128,128,128,255}` 和 RECT `{12,16,28,30}`，分别为 alpha0 红、alpha255 红、alpha128 红、alpha255 蓝、alpha255 红 offset `(3,4)`。独立字面量断言覆盖全部 4,096 像素，其中 alpha128 红的内部 BGRA 为 `{64,64,192,255}`。

主矩阵包含默认与半透明颜色、正负 offset、负坐标、反序边界、零宽高、整数 0/负/2 线宽、浮点负/2.5 线宽、smoothing 开关、clip offset、分数/亚像素尺寸及大整数减 offset。每行保存 baseline、draw、GdiFlush、destroy 四阶段完整字节，状态序列另保存中间阶段。比较同时覆盖原件与重建、独立原生控制、每进程原生参考和暂存包，主矩阵合计 5,558 次缓冲比较，91,062,272 字节，差异为零。

D2D 激活且调用方未启动 GDI+ 时，原件返回空 `XDraw_CreateGDI`。本批修正重建构造的 `GdiplusNotInitialized` 分支，使其返回空且保持句柄数。调用方持有独立 GDI+ token 时，两边均可创建同 HDC 画布，基础红矩形为 224 像素。两个子场景均经原件、重建、暂存包三个独立进程执行，另有 16 次四阶段完整缓冲比较。这个范围只覆盖调用方 HDC 的 GDI+ 图形。

新测试覆盖同 HDC 上 GDI/GDI+ 混合、库建 brush/pen/region 回收、外部对象和 caller HDC/DIB 存活、144 次双画布循环及热身后的 128 次精确 GDI 计数。动态测试执行 9 次真实 LoadLibraryExW/FreeLibrary，逐次确认模块消失且调用方 DC 仍可用。公共 build.ps1 的新增两条检查已在暂存目录实际执行。[tom-public-gdiplus.ps1](../.scratch/sdd-20261201-gdiplus/implementation/tom-public-gdiplus.ps1)

在项目根目录，通过已安装 Python 执行本批驱动的 `final-tests` 可复核 scoped 构建、公共新增命令、CTest、暂存 GDI/DPI 和隔离回归。驱动保留每次命令的绝对路径、退出码、日志及哈希。公共 Release 接入覆盖正常 GDI+ EXE、动态卸载 EXE、oracle/native 构建和比较工具。[tom-acceptance.py](../.scratch/sdd-20261201-gdiplus/implementation/tom-acceptance.py) [CMakeLists.txt](../CMakeLists.txt) [build.ps1](../build.ps1)

## 已验证、未验证和真机验收

已验证范围为上述有限输入、当前 Windows/GDI+ 版本、正常销毁顺序和暂存包路径。NULL RECT、NULL/失效/错误类型句柄的安全处理仅在重建侧执行并验证缓冲及句柄数，原件可能终止进程的输入按安全扩展记录。Direct2D render target、`XDraw_Create`、透明窗口的自动类型继承、退出时仍存活的画布、跨线程并发调用及其他 Windows/GDI+ 版本均留待相应任务验证。

- [x] 有效窗口、公共 SDK/new LIB 和 SHA-gated 原件分进程，记录实际模块路径和版本哈希。
- [x] 五行基础及有区分度矩阵保存四阶段完整 BGRA，所有 17 个导出有实际调用及逐接口文件证据。
- [x] 正常资源生命周期、同 HDC 混合、caller ownership、句柄数及真实卸载通过。
- [x] scoped 完整 CTest、暂存 GDI/DPI smoke 和独立原件回归通过。
- [x] API catalogue 为 214、oracle-compared 为 192，scratch 生成预览验证 2006 项身份和新增 17 项 phase4。
- [ ] 指挥独立审查及 Task 2 公共 Release 的完整安装包验收。

完整命令和保护检查以本批最终报告及审计为准。[task-1-report.md](../.scratch/sdd-20261201-gdiplus/task-1-report.md) [final-audit.json](../.scratch/sdd-20261201-gdiplus/implementation/tom-acceptance/final-audit.json)
