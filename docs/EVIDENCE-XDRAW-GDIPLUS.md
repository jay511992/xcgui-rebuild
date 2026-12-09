# XDraw GDI+ 状态与图元证据

17 项公开入口使用 GDI+ Graphics 和 SolidBrush 绘制到调用方 HDC。Windows x64 测试使用有效窗口和 `XInitXCGUI(FALSE)`，缓冲为 64×64 自上向下的 32 位 BGRA（16,384 字节）。

测试分别使用本库导入库、隔离对照和系统 GDI+，三者各自运行。比较器还核对程序的静态导入和每个入口的调用数。[测试](../tests/draw_gdiplus_test.cpp) · [比较工具](../tools/compare_draw_gdiplus_oracle.py)

## 数值和资源契约

- SDK 的 RGBA 为 `0xAABBGGRR`，提交给 GDI+ 前转为 ARGB。初始 brush 为透明黑，线宽为 `1.0f`，page unit 为 Pixel，smoothing 初始值为 0。透明开关仅影响随后设色的 alpha255→254，现有 brush 保持当前颜色。alpha0、128 和 255 都有完整缓冲断言。
- 几何运算先用 double 判断边序和减整数 offset，再独立转换浮点坐标及宽高。填充矩形的起点减 `0.5f`。填充椭圆的宽高减 `1.0f`。矩形轮廓采用 inset pen，线宽恰为 1 时宽高大于 1 的分量减 1。椭圆轮廓起点加半线宽，宽高按 `(extent - 1) - line_width` 计算。
- 整数与浮点线宽按输入保存，含 0 和负值。正向水平或垂直线的终点减 1。斜线临时设 smoothing 2，绘制后写回 0。轴线保留当前 smoothing。
- clip 先拒绝反向边序，再减 offset 并以整数 GDI+ replace clip 提交。连续 clip 的第二个矩形替换第一个，ClearClip 调用 reset。输入 RECT/RECTF 内容和保护字节均有断言。
- 每个画布独占 Graphics 和 SolidBrush，轮廓用临时 Pen。正常顺序为销毁画布、销毁窗口、`XExitXCGUI`、FreeLibrary。调用方 HDC、DIB 和外部 GDI 对象借用，原有 20 个 GDI 操作继续按其已有所有权规则工作。

画布、状态和图元实现见 [draw_core.cpp](../src/draw_core.cpp)。

## 实际调用与逐接口检查

下表计数来自一次主矩阵中参考实现和实现的公共调用。native 列表示独立控制操作次数。画布生命周期压力造成 SetBrushColor 的额外调用，GDI 混合行也造成少数参考实现与原生计数差异。安全扩展调用和额外 D2D 子进程单独记录。每行列出的检查点前缀对应保存的完整缓冲，机器可读逐接口证据列出具体文件名。comparison.json

| 导出 | 参考实现 ordinal | 参考实现调用 | 实现调用 | native | 检查点和分支 |
|---|---|---:|---:|---:|---|
| XDraw_SetBrushColor |603 | 489 | 489 | 200 | basic、initial、transparent，颜色通道、alpha 和延迟透明修正 |
| XDraw_SetLineWidth |607 | 30 | 30 | 30 | integer-width2、width0、width-negative |
| XDraw_SetLineWidthF |608 | 26 | 26 | 25 | float-width2p5、float-width-negative、fractional-smooth |
| XDraw_SetClipRect |604 | 12 | 12 | 12 | clip-offset、replace、反序保留、空 clip |
| XDraw_ClearClip |486 | 1 | 1 | 1 | clip-replace-clear-sequence 的 reset 后像素 |
| XDraw_EnableSmoothingMode |528 | 30 | 30 | 30 | smooth-on/off、斜线重置、轴线保留 |
| XDraw_EnableWndTransparent |529 | 3 | 3 | 3 | transparent-toggle-recolor-sequence |
| XDraw_FillRect |538 | 35 | 35 | 35 | 五行基础、fill-rect、clip、transparent |
| XDraw_FillRectF |541 | 21 | 21 | 20 | fill-rect-f、分数坐标、mixed |
| XDraw_DrawRect |511 | 19 | 19 | 19 | draw-rect、inset 和各线宽、initial |
| XDraw_DrawRectF |512 | 20 | 20 | 20 | draw-rect-f、分数坐标和线宽 |
| XDraw_DrawLine |506 | 16 | 16 | 16 | line 正反轴线、正反斜线、零长和 offset |
| XDraw_DrawLineF |507 | 20 | 20 | 20 | line-f、亚像素短轴线、smoothing-line-f |
| XDraw_FillEllipse |531 | 18 | 18 | 18 | fill-ellipse、边序、零尺寸和 offset |
| XDraw_FillEllipseF |532 | 26 | 26 | 26 | fill-ellipse-f、分数和 smoothing 序列 |
| XDraw_DrawEllipse |499 | 18 | 18 | 18 | draw-ellipse、中心 pen 的线宽与退化尺寸 |
| XDraw_DrawEllipseF |500 | 21 | 21 | 20 | draw-ellipse-f、分数线宽、mixed |

## 整缓冲矩阵和验收入口

五行基础均使用灰底 `{128,128,128,255}` 和 RECT `{12,16,28,30}`，分别为 alpha0 红、alpha255 红、alpha128 红、alpha255 蓝、alpha255 红 offset `(3,4)`。独立字面量断言覆盖全部 4,096 像素，其中 alpha128 红的内部 BGRA 为 `{64,64,192,255}`。

主矩阵包含默认与半透明颜色、正负 offset、负坐标、反序边界、零宽高、整数 0/负/2 线宽、浮点负/2.5 线宽、smoothing 开关、clip offset、分数/亚像素尺寸及大整数减 offset。每行保存 baseline、draw、GdiFlush、destroy 四阶段完整字节，状态序列另保存中间阶段。比较同时覆盖参考实现与实现、独立原生控制、每进程原生参考和暂存包，主矩阵合计 5,558 次缓冲比较，91,062,272 字节，差异为零。

D2D 激活且调用方未启动 GDI+ 时，参考实现返回空 `XDraw_CreateGDI`。本批修正实现构造的 `GdiplusNotInitialized` 分支，使其返回空且保持句柄数。调用方持有独立 GDI+ token 时，两边均可创建同 HDC 画布，基础红矩形为 224 像素。两个子场景均经参考实现、实现、暂存包三个独立进程执行，另有 16 次四阶段完整缓冲比较。这个范围只覆盖调用方 HDC 的 GDI+ 图形。

测试覆盖同一 HDC 上的 GDI/GDI+ 混合绘制、库创建的画笔/刷子/区域回收、调用方的 HDC/DIB 和外部对象存活、144 次双画布循环及热身后的 128 次精确 GDI 计数。9 轮动态装载和卸载逐次确认模块消失，且调用方的 DC 仍可用。

[CMake 测试](../CMakeLists.txt)包括正常绘制、动态卸载和原生像素比较。当前[公开构建](../README.md#构建并试用)只验证发布包的装载与链接。

## 已验证、未验证和真机验收

已验证范围为上述有限输入、当前 Windows/GDI+ 版本、正常销毁顺序和暂存包路径。NULL RECT、NULL/失效/错误类型句柄的安全处理仅在实现侧执行并验证缓冲及句柄数，参考实现可能终止进程的输入按安全扩展记录。Direct2D render target、`XDraw_Create`、透明窗口的自动类型继承、退出时仍存活的画布、跨线程并发调用及其他 Windows/GDI+ 版本均留待相应任务验证。

- [x] 在有效窗口中分别验证导入库链接消费者和隔离对照。
- [x] 五行基础及有区分度矩阵保存四阶段完整 BGRA，所有 17 个导出有实际调用及逐接口文件证据。
- [x] 正常资源生命周期、同 HDC 混合、caller ownership、句柄数及真实卸载通过。
- [x] scoped 完整 CTest、暂存 GDI/DPI smoke 和独立参考实现回归通过。
- [x] 该批 214 项验收中 192 项经过对照；新增的 17 项归入绘图阶段。

完整命令和保护检查以本批最终报告及审计为准。task-1-report.md final-audit.json
