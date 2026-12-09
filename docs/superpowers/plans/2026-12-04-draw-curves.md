# GDI+曲线与多边形续作计划

**目标：** 复用已验收的caller-HDC画布，在真实GDI+像素路径补齐8个SDK入口：XDraw_DrawArc/DrawArcF、DrawCurve/DrawCurveF、DrawPolygon/DrawPolygonF、FillPolygon/FillPolygonF。保留全库修复契约，HDRAW状态只能由一个owner改写。

**输入：** src/draw_core.cpp、tests/draw_gdiplus_test.cpp、tools/compare_draw_gdiplus_oracle.py、docs/EVIDENCE-XDRAW-GDIPLUS.md，以及剩余CSV绑定的0007/7be60、7bf70、7bb50、7bd70、7c4c0、7c6d0、7c7b0、7c9c0参考实现入口和底层调用链。

- [ ] 参考实现核实坐标offset、半像素偏置、点数组是否改写、线宽、alpha、smoothing和clip消费；弧度输入遵守SDK的startAngle/sweepAngle度数及浮点ABI，恢复代码遗漏参数需补机器证据。
- [ ] 正式包缺8项RED；共享测试分别在参考实现/实现/Win32 GDI+参考的真实64×64 DIB运行，完整像素缓冲和调用方数组护栏比较。点数0/1/2/3与空指针仅按参考实现安全合同分流；弧度正负、超过360、零/负尺寸、分数点与非零offset、透明0/128/255必须实际覆盖。
- [ ] 在现有DrawObject/同锁/画布生命周期中实现真实GDI+调用，保持笔刷、裁剪、矩阵及调用方HDC所有权。只抽取本组共享的可读辅助函数，不复制另一套画布状态。
- [ ] scoped完整像素比较、每API非零实际调用、旧图元/颜色填充回归与真实卸载通过。候选独立目录与参考实现隔离。
- [ ] 独立审查、公共Release及实际dist像素/消费者验收后增加正式计数；未实现D2D真实target与非96paint路径保留其工作流，不把空效果纳入本组验收。

可写src/draw_core.cpp、新独立测试/比较器和本组证据文档；CMake/exports/catalog/build/正式coverage仍由主会话单写整合。此小批可与图片source/frame、分组适配器并行研究，但总活跃子代理遵守当前上限。
