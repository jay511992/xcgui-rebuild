# XImage 缩放尺寸与等分的行为证据

`XImage_SetScaleSize(HIMAGE,int,int)@984` 与 `XImage_SetSplitEqual(HIMAGE,int,int)@985` 已通过根公共 Release 验收，并由真实 type63 图片消费。两入口沿公开 SDK 的 `void WINAPI` 签名与原 ordinal；公头原有声明继续使用。本批在正式357基线上新增两项，当前正式 **359 行为 / 414 导出 / 55 待补 / 337 参考实现对照**。独立审查、根采用及公共 Release 均已通过，收据与恢复点见[359验收报告](VERIFICATION-359.md)。

证据根为 `.scratch/repair-20261204/image-size-split/`；下文相对证据路径均以该目录为起点。完整收据、环境、命令退出码见 `report.json`、`commands.json` 和 `evidence/environment.json`。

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

透明图片下的 GDI ListView content 背景还遵循参考实现第二次画布传送：源 inset 与绝对 destination 分别取整，限于 content viewport，排除 scrollbar；它在 picture 绘制之前执行原生 BitBlt。对应静态链为 `sub_1800CE6D0 / sub_1800412D0`。这使 odd-origin/144DPI 父 clip 底边背景与参考实现一致。

## S1：可见像素确实被父 viewport 裁剪

`evidence/s1-s2-closure.json` 核实 16 组 full/clip 配对：两后端 × 96/144DPI × 原点16/17 × visible tile/configured mode5。tile 使用 source 范围内的 scale2×4、count3/index1；每组裁剪前有图像、裁剪后仍有图像，且父 viewport 外原有的图像像素确实消失。所有 clipped 场景均实际调用 `XEle_SetRect`，picture 本身始终为64×48。

mode5 场景先调用一次 `XImage_SetDrawTypeAdaptive` 写入非零边距再切 type5。原有无边距 mode5 和 GDI mixed tile 空白控制保留。这里的颜色统计只用于判断输入是否能区分行为；验收 mask 始终由固定几何与已有 UI 排除区域定义。

## S2：两个 ModifyData 入口都重新计算并真实绘制

同一 closure 收据核实 48 组 recompute：两后端 × 六模式 × 两DPI × 两原点。main 为 count2、单边 scale=0，因此宽高随 source 的9×5→10×7→9×5变为 **4×5→5×7→4×5**。peer 固定 type4、scale13×11、count3，frame 尺寸始终13×11。

每组分别执行一次 `XImage_ModifyData` 与一次 `XImgSrc_ModifyData`，每次之后都捕获 main 和 peer 的真实绘制，总计5个 stage。main/peer 的 native 内容一起更新，而各自 frame 状态独立。S1/S2 共绑定最终实际包160个相关 case，属于完整包1028个进程的子集。

## 固定 RGB 与实际包

参考实现 fixture 冻结514个 case、902张完整 client BMP；其中510个为绘制场景，另外4个为两后端 state/empty。完整固定 mask 包含全部 picture、ListView content 与可能触及的 clip 外部，沿已接受六模式的明确 UI 排除区域；picture 与 scrollbar 重叠部分强制纳入。验收不按候选颜色选区，RGB 容差为0。

最终 `evidence/package-size-r2/package-receipt.json`：fresh dynamic/linked 两消费者，两后端各257场景，共 **1028进程、1804 BMP、154992152比较像素、0差异、514次真实动态卸载**。包路径为本批 `candidate/dist/x64`，动态库/导入库/公头/fixtures 来自本批源码与 build；最终 native 测试 exe 单独刷新，产品 动态库/导入库 未变。12个 PE（产品构建产物+11个新编公开消费者）通过414个原 ordinal、零洞、无转发/参考实现导入及动态消费者无静态产品导入的检查。

13个 comparator 测试覆盖缺调用/ordinal/场景、重复记录、native 像素、缩小几何、缺截图、黑/灰/有色越界、白/单通道 picture 错误、残留句柄、缺卸载以及 CTest 分组覆盖无重复。

| 同版共享 renderer 回归 | 进程 | BMP | 固定 RGB 像素 | 实际卸载 | 收据 |
|---|---:|---:|---:|---:|---|
| 六模式 | 20 | 388 | 32984500 | 10 | `evidence/regression-modes-r1/package-receipt.json` |
| Adaptive inputs | 16 | 440 | 37508176 | 8 | `evidence/regression-adaptive-r1/package-receipt.json` |
| ExtractIcon | 12 | 144 | 12288456 | 6 | `evidence/regression-extract-r1/package-receipt.json` |
| Center / natural renderer | 6 | 212 | 原收据逐图 exact RGB | 4 | `evidence/regression-center-r1/package-receipt.json` |

以上均零 RGB 差异。57项受影响 CTest 加1项 native renderer 检查通过；覆盖图片输入、ModifyData、native资源、复制、adapter/ListView共享引用、发布失败与卸载。真实根公共 build.ps1 的126个步骤与完整165项 CTest均已通过。

根实际包位于 `dist/x64/`。正式公共构建使用256项冻结输入；根包独立新编dynamic/linked消费者再次完成1028进程、1804张BMP、154,992,152个固定RGB像素零差异与514次动态卸载。[根包收据](../.scratch/repair-20261204/release-359-image-size-split-r1/image-size-split-public-evidence/package-receipt.json)与[正式验收收据](../.scratch/repair-20261204/release-359-image-size-split-r1/receipt.json)绑定；下述候选历史证据继续保留。

## 原生失败恢复与保留的反例

新 GDI natural 路径以超出原生 bitmap 限制的 canvas_width=INT_MAX 触发真实 CreateCompatibleBitmap 失败，返回 E_OUTOFMEMORY；96/144DPI下均未改 caller 像素，复杂 clip、完整映射、source 内容和资源计数恢复，随后正常绘制成功且 clip 外像素不变。保留 HBITMAP 的正向对照能触发资源不等判定。最终证据为 `evidence/gdi-native-failure-r4.stdout.log`；原有8组DIB/DDB截箭头及D2D C++/native失败检查同时通过。

资源测量的初始失败保留。无产品系统对照复现了默认 GDI+ notification 线程的计数波动，以及首次复杂 clip 下兼容画布回传的原生 GDI 对象增长。最终 fixture 使用项目已有的同步 notification 模式，并在同一 caller clip/map 上先执行一次纯 Win32/GDI+ 画布对照，再对产品调用要求精确等值；不放宽资源阈值。此前仅初始化直接 Graphics 或仅离屏 canvas 的对照不足，r1/r2/r3及diagnostic日志均保留。没有为这些测试改产品代码。

早期22个RGB失败及最终包首次4像素反例分别保存在 `evidence/candidate-rgb-r1.json`、`evidence/rgb-diagnosis-r1.json`、`evidence/package-size-r1/`。最终修复为 near-size完整native尺寸、GDI content背景传送、局部natural picture clip；仅调整自然坐标原点的中间方案已经撤回。最终完整包关闭这些反例，参考实现 baseline 未重写。

Python工具初次246项中235通过，11项因scratch相对SDK/recovered路径报错；只读路径适配补验全部通过。新增coverage测试先因两API仍pending而RED，晋升后6项coverage测试通过。最终247项唯一工具测试的证据由原通过结果、路径补验和新增测试组成；完整日志见 commands 清单。

## 真实环境与接续验收

本机 Windows 10 Pro x64 10.0.19045；MSVC19.44.35227.0、Windows SDK10.0.26100.0、Release/C++17/W4/WX、Python3.14、VS内置CMake。真实 GUI session1，手动DPI96/144、偶/奇原点16/17；GDI+与D3D11硬件设备/D2D原生路径。系统枚举的 NVIDIA RTX3060Ti 驱动32.0.16.1047及虚拟显示驱动详情在 environment.json；未单独查询D3D实际选中adapter身份。

其它Windows/显示驱动、自动跨屏DPI切换及signed极值的窗口绘制未验证。参考实现/SDK/recovered只用于既有固定gate或只读元数据。同一次独立审查已接受，30项增量已采用，根coverage已重新生成并独立校验。正式收据记录22个旧失败case在根包dynamic/linked两类消费者中的闭合结果。

接线：CMake新增dynamic probe和LIB linked目标、两后端各state+mode0–5共14组及comparator，共165注册测试；state组包括empty。build.ps1复制fixture，执行两后端linked state/empty及fresh完整包，consumer build目录使用短名 `size-public-build`。新增GDI故障测试复用既有native renderer目标，无产品测试开关。
