# 图片源与图片帧基础实现计划

**目标：** 在现有对象注册表上建立真实像素、后端对象和引用所有权，为适配器图片单元和后续绘制提供可验收基础。依据全库修复契约和[本轮参考实现实验](../../../.scratch/repair-20261204/image-contract/REPORT.md)。

**范围：** XImgSrc_LoadFromData、ModifyData、GetWidth、GetHeight、GetGdiplusBitmap、GetWicBitMap、AddRef、GetRefCount、Release、Destroy、EnableAutoDestroy；XImage_LoadFromData、LoadSrc、ModifyData、GetWidth、GetHeight、GetImageSrc、GetGdiplusBitmap、GetWicBitMap、AddRef、GetRefCount、Release、Destroy、EnableAutoDestroy。仅当前所有权/像素/查询合同，不把未实现绘制状态计入交付。

**文件：** 一个实现者拥有src/images/内部后端及对象模型、object_model.h新增Kind、tests/image_data_test.cpp与对应卸载/参考实现比较，docs/EVIDENCE-XIMAGE-DATA.md。公共CMake/exports/catalog/build由主会话整合。待适配器owner释放object_model.h后启动。

- [x] 逐函数核对SDK签名、原ordinal、参考实现恢复代码及内部释放链，记录api-selection.json。
- [x] 正式226基线缺入口RED；复用参考实现实验并扩展新测试，真实3×2非对称像素、输入复制、双后端BGRA/PBGRA、共享源、替换尺寸、失败原子性、原生指针访问、引用和实际清理。
- [x] 实现可维护的Source/Frame对象，参考source refs0、frame refs0/持源+1；AddRef/Release/autoDestroy与参考实现一致，销毁后对象注册表恢复。GDI+返回真实Bitmap、D2D返回真实WIC格式转换对象，禁止伪造指针。
- [x] scoped候选双端逐项对照，真实动态库反复加载/销毁/卸载；像素、输入护栏及可计数的所有权断言通过。source/frame互相销毁及被引用对象显式Destroy行为须据参考实现确定，不猜测。
- [x] 完整独立审查与公共Release，实际dist消费者复编译/调用/卸载、原ordinal与coverage门禁通过后授予正式完成状态。

后续由适配器owner接入真实HIMAGE持有/替换/删除与生命周期，实现Map/Table图片项；随后继续图片file/memory/RC/ZIP及渲染。独立未公开ABI缺口继续单独跟踪。

2026-12-04完成：24项纳入正式299。容量/回滚及比较器修复已独立接受，公共68步骤/62CTest，实际dist新编消费者与卸载通过；证据见../../VERIFICATION-299.md。
