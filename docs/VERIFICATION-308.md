# 图片来源9项正式验收：308 / 2006

当前正式交付 **308/2006（15.35%），剩余1698**。本批新增9项图片内存、资源、HBITMAP/HICON输入及来源查询。公共76项要求、78项CTest、实际dist头/LIB新编消费者和独立审查通过；308项原ordinal全部匹配，286项有隔离参考实现对照。

## 已完成的候选证据

- [实现者冻结交付](../.scratch/repair-20261204/image-inputs/report.md)：9个SDK签名及原ordinal、28/28 scoped CTest、184条参考实现/候选观察一致。
- PNG透明像素及BMP8/24/32位、资源NULL/显式模块和字符串/整数类型、调用方编码内存和Win32句柄释放后的读取均已实测。
- 来源文本由Source持有；成功或失败ModifyData后文字及地址稳定。帧持源+1，Source/Frame创建失败保留正确所有权。
- 1536次注册返回0/异常注入，共3208检查通过；原24图片路径及真实卸载回归通过。
- 独立候选包的公共头/LIB新消费者GDI+560、D2D514检查通过；两后端输入循环和各9次新路径卸载通过，D2D另有9次保留WIC跨卸载验证。

## 资源模块寿命差异

正常对照保持资源动态库加载直至Source销毁，参考实现和候选均通过。参考实现D2D在首次读取前卸载资源动态库后，WIC CopyPixels失败；候选复制资源字节，在该场景及保留WIC跨实现动态库卸载后仍可读取。这是候选更强的资源寿命保证，不能写成参考实现也通过提前卸载。失败参考记录在实现者`evidence/original-d2d-01.*`。

## 正式接受条件

- [x] [独立审查](../.scratch/repair-20261204/review-image-inputs/report.md)接受完整源码及同版证据。
- [x] 公共76项要求及78项CTest通过，ABI/PE/export ordinal准确；[合并证据](../.scratch/repair-20261204/release-308-image-inputs/public-reconciliation.json)。首次公共执行75步骤通过，末步因覆盖说明缺少isolated original标记失败；修正该描述后重生成台账与校验通过，业务输入和二进制不变，初始失败记录保留。
- [x] [实际dist公开头/LIB新消费者](../.scratch/repair-20261204/package-consumer308/receipt.json)GDI+560/D2D514检查；包路径加载/销毁/真实卸载通过。
- [x] 正式coverage、剩余清单与计划同步到308/2006，剩余1698；原ordinal零差异，严格全库门禁仍因缺项退出1。

其他Windows/codec版本、JPEG/TIFF/GIF多帧和色彩元数据、超大图片及系统级OOM尚无本批验证。File/SVG/ZIP、裁剪/自适应及控件绘制继续所属后继计划。

[正式验收记录](../.scratch/repair-20261204/release-308-image-inputs/receipt.json)包含首次末步失败、定向修正、有效公共证据和实际包检查点。
