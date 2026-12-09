# XImage 缩放尺寸与等分的行为证据

`XImage_SetScaleSize(HIMAGE,int,int)@984` 与 `XImage_SetSplitEqual(HIMAGE,int,int)@985` 已通过根公共 Release 验收，并由真实 type63 图片消费。两入口沿公开 SDK 的 `void WINAPI` 签名与原 ordinal；公头原有声明继续使用。本批在正式357基线上新增两项，当前正式 **359 行为 / 414 导出 / 55 待补 / 337 参考实现对照**。独立审查、根采用及公共 Release 均已通过，收据与恢复点见[359验收报告](VERIFICATION-359.md)。

| 入口 | 冻结参考实现调用数 | 最终实际包调用数 | 直接消费者 |
|---|---:|---:|---|
| `XImage_SetScaleSize@984` | 1250 | 2500 | frame getter、模式切换、自然/拉伸/九宫格/tile/fixed-ratio/边框、共享 source 重算 |
| `XImage_SetSplitEqual@985` | 880 | 1760 | 无效保留、frame 有效宽度、自然/tile 源偏移、九宫格边界、两条 ModifyData |

调用数覆盖冻结 fixture 的两后端全部场景；实际包为 fresh dynamic 与真实公头/LIB linked 两种消费者。每后端 state suite 有 2732 checks、4293 条逐值 observation；两个 setter 的 state 调用分别为 276 和 88。完整 source/native BGRA 或 PBGRA、尺寸、类型、refs、registry 清理和实际卸载均参与验收。

## frame 尺寸与 source 尺寸分别保存

ScaleSize 保存参考 signed width/height；只有有 source、draw type 非 0、且两值都大于 0 时，frame getter 使用这两个值。否则 getter 使用 source 尺寸，其中有效 split count 大于 0 时宽度取 `source_width / count`，高度保持 source height。无 source 的 getter 始终为 0。

SplitEqual 只在 `index >= 0 && index < count` 时更新 count/index；非法组合保留上一次状态，`(0,0)` 不清除。默认 count=0、index=-1。两个 frame 的 scale/split/模式/居中状态独立，修改这些属性不改 source 的完整尺寸、native 内容和引用。

9×5 与 10×7 非对称 opaque/alpha 输入覆盖 count=1/3/超过 source 宽度、三个 index、非法 count/index、正/零/负 scale、INT_MIN/MAX 状态、调用顺序和 type0–5 切换。极值只用于状态/getter；窗口绘制使用已经由固定参考实现证明可绘制的组合，包含 count=11 导致的零有效宽度。

## 六种模式遵循各自原生源矩形

| 模式 | 参考实现实测消费规则 |
|---|---|
| 0 natural | 忽略 scale 的尺寸覆盖；源 X=`index × frame有效宽度`，保留自然尺寸与 center；GDI+ 在局部画布裁剪，随后整数传送 |
| 1 stretch | 采完整 native bitmap，目标为 picture；near-size 条件成立时目标吸附到完整 native 尺寸 |
| 2 adaptive | 九宫格源边界使用 frame 有效宽高，不增加 split 源 X 偏移 |
| 3 tile | 源 X=`index × frame有效宽度`；tile 步长始终为完整 native 宽高，零 frame 宽度不会产生零步长循环 |
| 4 fixed-ratio | 目标几何使用 frame 有效尺寸；采完整 native bitmap，继承参考实现 near-size 规则 |
| 5 adaptive border | 先配置非零 adaptive 边距再切 type5，使用同一九宫格边界并跳过中心；无边距控制继续保留 |

GDI+ 与硬件 D2D 的 clip、九宫格和 tile 取整差异分别保留。默认自然绘制的直接 bridge 继续接受绝对 HDC 逻辑坐标；新增可选 source_x 默认 0。真实 PaintPicture 的 GDI natural 路径使用既有 GdiCanvas，避免 144DPI 奇数原点的局部 picture clip 被绝对 HDC 提前裁掉。

透明图片的 GDI ListView 背景传送分别取整源 inset 与绝对目标坐标，限制在内容视口内并排除滚动条。背景先经 `BitBlt` 提交，再绘制图片。

## S1：可见像素确实被父 viewport 裁剪

验证了 16 组裁剪前后配对：两种后端、96/144 DPI、原点 16/17、平铺和配置了边距的边框模式。平铺使用源图范围内的 2×4 尺寸、3 等分和索引 1。裁剪后图片仍可见，父视口外的像素确实消失。所有裁剪场景都调用 `XEle_SetRect`，图片对象始终为 64×48。

mode5 场景先调用一次 `XImage_SetDrawTypeAdaptive` 写入非零边距再切 type5。原有无边距 mode5 和 GDI mixed tile 空白控制保留。这里的颜色统计只用于判断输入是否能区分行为；验收 mask 始终由固定几何与已有 UI 排除区域定义。

## S2：两个 ModifyData 入口都重新计算并真实绘制

共验证 48 组重算：两种后端、六种模式、两种 DPI 和两种原点。主图 2 等分，一边缩放尺寸为 0，因此宽高随源图的 9×5→10×7→9×5 变为 **4×5→5×7→4×5**。共享源图的另一图片使用模式 4、缩放尺寸 13×11、3 等分，尺寸始终为 13×11。

每组分别执行一次 `XImage_ModifyData` 与一次 `XImgSrc_ModifyData`，每次之后都捕获 main 和 peer 的真实绘制，总计5个 stage。main/peer 的 native 内容一起更新，而各自 frame 状态独立。S1/S2 共绑定最终实际包160个相关 case，属于完整包1028个进程的子集。

## 固定 RGB 与实际包

参考实现 fixture 冻结514个 case、902张完整 client BMP；其中510个为绘制场景，另外4个为两后端 state/empty。完整固定 mask 包含全部 picture、ListView content 与可能触及的 clip 外部，沿已接受六模式的明确 UI 排除区域；picture 与 scrollbar 重叠部分强制纳入。验收不按候选颜色选区，RGB 容差为0。

从实际包新编动态加载和导入库链接两种消费者，每个后端各 257 个场景，共 **1,028 个进程、1,804 张 BMP、154,992,152 个比较像素、零差异、514 次动态卸载**。检查 12 个 x64 产物，确认库的 414 个导出序号正确、未使用槽位为空，无转发或外部参考模块依赖；动态加载消费者没有静态导入本库。

13个 comparator 测试覆盖缺调用/ordinal/场景、重复记录、native 像素、缩小几何、缺截图、黑/灰/有色越界、白/单通道 picture 错误、残留句柄、缺卸载以及 CTest 分组覆盖无重复。

| 同版绘制回归 | 进程 | BMP | 固定区域 RGB 像素 | 实际卸载 |
|---|---:|---:|---:|---:|
| 六种模式 | 20 | 388 | 32,984,500 | 10 |
| 自适应输入 | 16 | 440 | 37,508,176 | 8 |
| 图标提取 | 12 | 144 | 12,288,456 | 6 |
| 居中与自然绘制 | 6 | 212 | 按场景逐图比较 | 4 |

以上均无 RGB 差异。57 项受影响 CTest 和 1 项原生绘制检查通过，覆盖图片输入、数据更新、资源、复制、适配器与 ListView 的共享引用、登记失败与卸载。该批完成 126 个 Release 步骤与 165 项 CTest；发布包也完整复核了上述 1,028 个动态加载和链接场景。

## 原生失败恢复与保留的反例

在 GDI+ 自然绘制中，以超出位图限制的 `canvas_width=INT_MAX` 触发真实 `CreateCompatibleBitmap` 失败，返回 `E_OUTOFMEMORY`。96/144 DPI 下均未改变调用方像素，复杂裁剪、完整映射、源图内容及资源计数恢复；随后正常绘制成功，裁剪区外像素不变。故意保留 `HBITMAP` 的对照确认资源检查能检测差异。原有 8 组 DIB/DDB 箭头裁剪及 Direct2D 分配失败检查也通过。

资源测量的初始失败保留。无产品系统对照复现了默认 GDI+ notification 线程的计数波动，以及首次复杂 clip 下兼容画布回传的原生 GDI 对象增长。最终 fixture 使用项目已有的同步 notification 模式，并在同一 caller clip/map 上先执行一次纯 Win32/GDI+ 画布对照，再对产品调用要求精确等值；不放宽资源阈值。此前仅初始化直接 Graphics 或仅离屏 canvas 的对照不足，r1/r2/r3及diagnostic日志均保留。没有为这些测试改产品代码。

早期出现 22 个 RGB 失败场景，首次包验收仍有 4 个像素不同。近尺寸吸附改用完整原生尺寸，GDI+ 传送内容背景并在局部画布裁剪；最终完整包复现并关闭这些差异。

247 项工具测试均通过，含首次缺少本地输入的 11 项补验和新增覆盖检查。

## 真实环境与接续验收

验收覆盖 Windows 10 19045 x64、MSVC 19.44、GDI+ 与硬件 Direct2D、手动 96/144 DPI 和原点 16/17。其他系统和显示驱动、自动跨屏 DPI 切换及有符号极值在窗口中的绘制未验证。[公开构建](../README.md#构建并试用)只做装载和链接冒烟；使用这些入口的应用应另外验证实际绘制模式和裁剪。
