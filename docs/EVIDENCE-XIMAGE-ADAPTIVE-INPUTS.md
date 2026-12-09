# XImage 内存与资源自适应加载证据

`XImage_LoadMemoryAdaptive@964` 与 `XImage_LoadResAdaptive@967` 创建具有 type2、默认居中和四个原样有符号边距的 frame，绑定 type63 后通过原生 GDI+ / 硬件 D2D 实际绘制。正式公共包已接受 **355 verified / 410 exported / 55 pending / 333 oracle**。公共验收已闭合115项；CTest复用139项有效结果、定向补验3项，共142/142项通过；详见[正式验收报告](VERIFICATION-355.md)。

## 两入口的实现与实际消费

两个 loader 复用 `LoadFrame` 和既有 `XImgSrc_LoadMemory` / `XImgSrc_LoadRes`。只有成功创建 frame 才调用既有 `XImage_SetDrawTypeAdaptive`；失败沿用 source/frame/native 的清理合同。公开头已有正确 WINAPI 声明，导出表保留原 ordinal。

两后端各验证 51 个正常场景和 4 个父级裁剪场景，共 110 张参考画布。输入覆盖内存 PNG/BMP、可执行程序和动态库资源、空句柄选择默认模块、五种资源标签、非对称/零/负/超源边距、64×48 和 4×3 的目标、96/144 DPI 以及刷新、换图和重新绑定。`RT_BITMAP` 资源在 GDI+ 中成功、在 WIC 中返回空值；其余四种编码资源标签在两后端均成功。裁剪场景使用两个入口创建 type-63 图片，再用 `XEle_SetRect` 将父视口设为 48×55，使 64×48 的图片跨越父视口右边和底边。

比较器沿用六模式固定几何mask：客户端完整RGB，来源明确的group header/scrollbar排除区，完整picture强制纳入，即使picture与滚动条重叠也不排除。黑/灰/白、有色、单通道越界、缩geometry、缺场景/调用/卸载/native拒错均有测试；像素容差为0。

## 同一审查的修复与反证

- R1：旧简化滚动条导致每张96 DPI图288、144 DPI图648像素不同。按参考实现几何/颜色实现默认正常态轨道、全宽滑块和各后端原生箭头，最终包32张相关BMP的完整固定mask零差异。没有升账XSBar等55项pending行为。
- R2：内存/资源PNG超源边距96 DPI正常目标共4像素，参考实现`c09658`、旧候选`c09758`。原生最小对照定位为GDI+负source extent在world translation与参考实现局部canvas的采样算术差别。GDI非0模式改为局部compatible canvas绘制后1:1 BitBlt；保留端点取整、picture/tile独立clip和D2D路径。最终包8张相关BMP的16个指定坐标均为`c09658`。
- 滚动条箭头在 DIB/DDB、96/144 DPI、8 单位高度和复杂父级裁剪下共验证 8 组。裁剪区外像素无变化，坐标映射和裁剪状态均恢复。取消裁剪的对照确认上下箭头确实跨界；无需额外复制裁剪区。

## 已验证

从实际包的头文件和导入库新编消费者：

| 验证组 | 新编消费者 | 进程 | BMP | 固定区域 RGB 像素 | 确认卸载 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 内存与资源自适应输入 | 2 | 16 | 440 | 37,508,176 | 8 |
| 六种绘制模式回归 | 2 | 20 | 388 | 32,984,500 | 10 |

两组逐场景均无 RGB 差异；合计 4 个新编消费者、36 个进程、828 张 BMP、70,492,676 个像素、18 次动态卸载。110 张参考画布与诊断图未计入包统计。

20个C++分配失败点、512次真实坏编码覆盖两loader和双后端，1638 checks；2048次source/frame登记NULL或bad_alloc注入，4478 checks；恢复handle/native/process/GDI/USER计数。410原ordinal、名称同址与PE装载所有权、ABI、包smoke和真卸载通过。

首次完整回归为 140/142；两个工具测试因缺少本地测试输入而失败。补齐输入后 224 项工具测试通过，再单独补跑箭头绘制测试。该批 115 个验收步骤完成，CTest 合计 **142/142**（139 项有效结果加 3 项补验）。

## 寿命与验证边界

内存buffer由只读guarded分配提供，loader返回后释放，再读取/绘制native。候选资源提前卸载套件验证既有owning stream保证；参考实现WIC借用资源字节，提前卸载在CopyPixels失败，因此正常参考实现oracle持有资源模块至最后native读取。不能将候选更强寿命保证写成参考实现也支持。AddRef后的WIC对象跨frame/source/core/动态库销毁仍可读，最后Release=0。

验收使用 Windows 10 19045 x64、MSVC 19.44、SDK 10.0.26100.0、GDI+ 和硬件 Direct2D。DPI 只覆盖手动设置的 96 和 144；其他系统、显卡、平滑与透明度设置未验证。

新GdiCanvas及primitive系统失败分支只做静态路径审查；已有renderer故障注入只覆盖D2D图片路径。未逐点注入新GDI/primitive系统API失败。同一次独立审查已接受，根355公共验收和实际包验证已闭合。

绘制、分配和登记失败分别由 CMake 测试目标覆盖。当前[公开构建](../README.md#构建并试用)只运行实包装载和链接冒烟，不重复上述图像矩阵。
