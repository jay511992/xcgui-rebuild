# XImage 内存与资源自适应加载证据

`XImage_LoadMemoryAdaptive@964` 与 `XImage_LoadResAdaptive@967` 创建具有 type2、默认居中和四个原样有符号边距的 frame，绑定 type63 后通过原生 GDI+ / 硬件 D2D 实际绘制。正式公共包已接受 **355 verified / 410 exported / 55 pending / 333 oracle**。公共验收已闭合115项；CTest复用139项有效结果、定向补验3项，共142/142项通过；详见[正式验收报告](VERIFICATION-355.md)。

完整可复核交付位于 `.scratch/repair-20261204/image-adaptive-inputs/`。该目录内的 `report.md/json`、`review-repairs.md/json`、`changed-files.json`、`candidate.diff` 和 `verification-commands.json` 给出实际路径、逐项验证命令/退出码和环境边界。

## 两入口的实现与实际消费

两个 loader 复用 `LoadFrame` 和既有 `XImgSrc_LoadMemory` / `XImgSrc_LoadRes`。只有成功创建 frame 才调用既有 `XImage_SetDrawTypeAdaptive`；失败沿用 source/frame/native 的清理合同。公开头已有正确 WINAPI 声明，导出表保留原 ordinal。

参考实现固定 gate 的独立进程冻结了两后端各51个正常场景、各4个父 clip 场景，共110张正式 oracle BMP。正常矩阵覆盖内存PNG/BMP、EXE/动态库资源与NULL默认模块、五种资源标签、非对称/零/负/超源边距、64×48和4×3目标、96/144 DPI、刷新/换图/换绑。`RT_BITMAP`资源在GDI成功、WIC返回NULL，其余四种编码资源标签两后端成功；保留此参考实现区别。另8张父clip图由两个新loader分别建立type63，真实调用 `XEle_SetRect` 把父viewport设为48×55，picture始终64×48并跨越父右/下边。

比较器沿用六模式固定几何mask：客户端完整RGB，来源明确的group header/scrollbar排除区，完整picture强制纳入，即使picture与滚动条重叠也不排除。黑/灰/白、有色、单通道越界、缩geometry、缺场景/调用/卸载/native拒错均有测试；像素容差为0。

## 同一审查的修复与反证

- R1：旧简化滚动条导致每张96 DPI图288、144 DPI图648像素不同。按参考实现几何/颜色实现默认正常态轨道、全宽滑块和各后端原生箭头，最终包32张相关BMP的完整固定mask零差异。没有升账XSBar等55项pending行为。
- R2：内存/资源PNG超源边距96 DPI正常目标共4像素，参考实现`c09658`、旧候选`c09758`。原生最小对照定位为GDI+负source extent在world translation与参考实现局部canvas的采样算术差别。GDI非0模式改为局部compatible canvas绘制后1:1 BitBlt；保留端点取整、picture/tile独立clip和D2D路径。最终包8张相关BMP的16个指定坐标均为`c09658`。
- R3已撤回：新增native回归直接调用未加显式clip复制的生产箭头分支。DIB/DDB、96/144 DPI、height8/父复杂clip共8组，整画布clip外变化为0，map/clip恢复。无clip正对照证明每组上下箭头实际跨界。初始测试即通过；Bacon核实反证并撤回R3，主已接受，生产没有R3补丁。见 `r3-findings.md` 和 `evidence/r3-counterevidence.json`。

## 已验证

实际包 `candidate/dist/x64/` 的公开头/LIB新编消费者：

| 收据（相对交付目录） | 新编消费者 | 进程 | BMP | 固定mask RGB像素 | 动态真卸载 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `evidence/adaptive-package-r1/package-receipt.json` | 2 | 16 | 440 | 37,508,176 | 8 |
| `evidence/modes-package-r1/package-receipt.json` | 2 | 20 | 388 | 32,984,500 | 10 |

两套逐场景均0 RGB差异；合计4个新编消费者、36进程、828 BMP、70,492,676像素、18真卸载。R3只增加测试，生产diff和包构建产物保持相同，以上收据继续适用。参考实现110 BMP与原生诊断图不混入包统计。

20个C++分配失败点、512次真实坏编码覆盖两loader和双后端，1638 checks；2048次source/frame登记NULL或bad_alloc注入，4478 checks；恢复handle/native/process/GDI/USER计数。410原ordinal、名称同址与PE装载所有权、ABI、包smoke和真卸载通过。

完整CTest的参考结果为 **140/142，exit8**。`xcgui_tool_contract_tests` 和 `xcgui_behavior_coverage_test` 因scratch相对SDK/recovered路径缺失失败。只读路径适配后224项工具测试通过，exit0；R3最终原生测试另行构建运行，exit0。原日志与补验并列保留；公共验收已闭合115项；CTest复用139项有效结果、定向补验3项，共142/142项通过。

## 寿命与验证边界

内存buffer由只读guarded分配提供，loader返回后释放，再读取/绘制native。候选资源提前卸载套件验证既有owning stream保证；参考实现WIC借用资源字节，提前卸载在CopyPixels失败，因此正常参考实现oracle持有资源模块至最后native读取。不能将候选更强寿命保证写成参考实现也支持。AddRef后的WIC对象跨frame/source/core/动态库销毁仍可读，最后Release=0。

环境为Windows 10 Pro 19045 x64、MSVC19.44/SDK10.0.26100.0、GDI+与D3D_DRIVER_TYPE_HARDWARE/D2D DXGI surface；GPU与虚拟显示器详见 `evidence/environment.json`。只验证手动96/144 DPI，未扩展到其他OS/GPU/平滑与透明度设置。

新GdiCanvas及primitive系统失败分支只做静态路径审查；已有renderer故障注入只覆盖D2D图片路径。未逐点注入新GDI/primitive系统API失败。同一次独立审查已接受，根355公共验收和实际包验证已闭合。

## 接线

`CMakeLists.txt` 接入adaptive动态probe、8个双后端/四套件验证、比较器和allocation测试；既有publication测试补两loader，既有native renderer测试增加R3回归。`build.ps1` 打包两fixture与资源并运行公开头/LIB包工具。行为catalog和覆盖生成器增加两入口；根公共Release重新生成coverage账，不用scratch路径适配器修改正式工具。
