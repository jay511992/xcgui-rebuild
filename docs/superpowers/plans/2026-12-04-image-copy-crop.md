# 图片内存裁剪与原生Bitmap复制

在正式308基础上独立实现4个SDK入口：`XImgSrc_LoadMemoryRect`（ordinal1005）、`XImage_LoadMemoryRect`（965）、`XImgSrc_LoadFromImage`（1003）、`XImage_LoadFromImage`（962）。主会话单写图片模块；两个适配器owner不涉及这些文件。先在`.scratch/repair-20261204/image-copy/`建立baseline/candidate，公共整合后再增加正式计数。

参考实现证据见`image-copy-contract/original-r1/commands.json`：GDI+裁剪111检查/复制53检查，D2D裁剪105检查/复制35检查，正常清理、实际卸载通过。两后端共52条OBS。SDK声明在11812、11817、12004、12019；内部裁剪链0xef410→0xf0da0，复制0xef790和0xf3fb0。参考实现、SDK和recovered只读。

实现用GDI+真实Graphics的DrawImage裁剪到请求尺寸、原生Bitmap的Clone保留像素格式；D2D用WIC转换器后CreateBitmapFromSourceRect，保留实际IWICBitmap对象而不是把它换成转换器。负坐标/越界在两后端不同，按实测数据验收。D2D原生GDI+复制返回NULL，不创建句柄。输入缓冲/原生对象由调用方立即释放后仍可读。新资源沿用Source/Frame发布与失败回滚。

- [x] 核对SDK/ordinal/内部链并跑隔离参考实现，记录像素、尺寸、格式、引用、来源及原生接口类型。
- [x] 新测试对实际308包缺4导出RED；固定观察集与每入口调用记录。
- [x] 扩展NativePixels和Source/Frame，保留现有Decode/ModifyData/发布合同。
- [x] 参考实现/候选逐值对照、无效输入、发布失败/资源清理、保留WIC引用、九次实际卸载和新包公开头/LIB消费者通过；旧图片33入口定向回归。
- [x] 独立审查及公共Release/实际dist验收后，更新覆盖/报告/剩余清单。

正式四项要求包括真实裁剪和独立图片生命周期。图像绘制模式、文件/SVG/ZIP等入口仍按总计划推进，不混入本批。

2026-12-04公共验收：图片裁剪/复制4项并入332行为子集；104 CTest及实际dist图片边界、裁剪/复制对照通过。详见[VERIFICATION-332](../../VERIFICATION-332.md)。
