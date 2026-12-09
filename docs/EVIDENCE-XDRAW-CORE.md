# HDRAW 画布核（`XDraw_*`）实测记录

本文件保留 173 批隔离探针在原件 `XCGUI.dll` 上实测的画布语义与零像素观察，并在 193 批纠正其因果推断。**撤回“空 paint 矩形裁剪／必须先复现 WM_PAINT”的结论**；旧观察不证明所有库外图元调用都不产生像素。探针独立进程运行、不进入交付链；原件 SHA-256 为 `fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。

## 一、可观测的画布语义（已实现并对照）

输入：`XInitXCGUI(FALSE)` → `XWnd_Create(0,0,64,64)` → 64×64 32bpp DIB 内存 DC。

| 观测 | 原库结果 |
|---|---|
| `XDraw_CreateGDI(hwnd, memdc)` | 非空句柄；`XObj_GetType` = **83**；`XC_GetHandleCount` +1 |
| `XDraw_GetHDC(h)` | 与传入的 `memdc` **指针相同** |
| `XDraw_GetOffset`（新建） | `0,0` |
| `XDraw_SetOffset(3,4)` → `GetOffset` | `3,4`；`(-2,-7)` 原样保存 |
| `XDraw_Destroy(h)` | 句柄槽释放，`XObj_GetType` → -1，计数回到起点 |
| `XDraw_Create(hwnd)`（GDI+ 后端） | **NULL**（原库要求 D2D 后端，见 `dword_18033A6E0` 检查） |
| `XDraw_GetD2dFactory/GetD2dWICFactory/GetD2dWriteFactory(h)` | 与 `XC_GetD2dFactory/Wic/DWrite` 同一实现（同 RVA），返回进程级工厂；GDI+ 模式全为 0，D2D 模式全非空 |

## 二、绘制图元为何不计覆盖

三次探针在**真实窗口 + 内存 DC** 上执行：

1. `SetBrushColor(RGB(255,0,0))` + `FillRect(0,0,64,64)` → 整个 DIB 非零像素 **0**（`GdiFlush()` 前后都是 0）；
2. `SetLineWidth(3)` + `SetBrushColor(green)` + `DrawLine(2,2,60,2)` → 仍为 **0**；
3. `SetBrushColor(blue)` + `DrawRect(20,30,50,60)`、`SetClipRect`/`ClearClip`、`SetOffset(3,4)` + `FillRect` → 仍为 **0**，`XDraw_Destroy` 之后也为 **0**。

以上是历史动态观察，仍予保留。第二、三例只记录了 `green` / `blue`，没有颜色整数，不能补猜其 alpha。原报告随后将零像素解释为“空 paint 矩形裁剪／库外必然不出像素”，该推断现已撤回。

193 批的 [advisor 静态复核](../.scratch/xcgui-510b546b/evidence/advisor-REPORT.md) 确认：`XDraw_FillRect`（RVA `0x79F20`）展开四边后调用 `sub_180070E10`，检查边序并分派到 `GdipFillRectangle`；`sub_18006FF60` 只做坐标变换，构造器默认 DPI 为 `96.0f`，此时四边减去 offset。显式裁剪由 `SetClipRect` 调 `GdipSetClipRectI(...,0)`，`ClearClip` 调 `GdipResetClip`，没有上述空 paint 矩形门禁。

公共 SDK 的 `RGBA(r,g,b,a)` 布局为 **`0xAABBGGRR`**。`SetBrushColor` 的 GDI+ 分支提取最高字节 alpha 并交换 R/B；首例 `RGB(255,0,0)=0x000000FF` 转为 ARGB `0x00FF0000`，alpha 为 0，透明合成足以解释零变化。这是静态颜色链的解释，**不是新的动态成功证明**。

在后续窗口 DPI 批次，本机已用有效普通窗口和独立 64×64 top-down DIB 完成五行复测。背景为不透明灰色，矩形为 `[12,16,28,30)`。透明红改变 0 个像素；不透明红、半透明红和不透明蓝各改变 224 个像素；红色加 `(3,4)` 偏移后仍改变 224 个，边界移到 `[9,12,25,26)`。五组原件与 native GDI+ 完整 BGRA 逐字节相同，刷新和销毁后像素稳定。在新进程复跑后，45 个缓冲的哈希与初次运行一致。[实验方法、原始缓冲和验收清单](../.scratch/xcgui-510b546b/gdiplus-matrix/REPORT.md)

这组数据可作为实现 7 个 GDI+ 状态接口及 10 个图元接口的参考。17 项重建端接口和 D2D 路径仍待实现和验收。原生 Win32 GDI 的 20 项另有正式包测试。[GDI 证据](EVIDENCE-XDRAW-GDI.md)

## 三、为什么 `XDraw_Create` 未实现

`XDraw_Create(hWindow)` 反编译要求：

1. `dword_18033A6E0`（D2D 后端）非 0；
2. 句柄是类型 1 的窗口；
3. `sub_1801F7FB0(window)` 成功取得该窗口的 **D2D 渲染目标**并挂到画布 `+160`。

本工程尚无 D2D 渲染目标/位图模型，实现它只能伪造，故本批**不导出** `XDraw_Create`，`not_implemented` 状态保持。

## 四、结论

- 已实现并可对照：`CreateGDI`、`Destroy`、`GetHDC`、`SetOffset`、`GetOffset` 与三个工厂 getter（8 项，13 条观测）。
- 193 批另验收 20 项 `XDraw_GDI_*`；`XDraw_*` 共 134 项，当前 **28 项已实现（8 core + 20 GDI）、106 项未实现**。
- 上述不透明 GDI+ 矩阵、17 项 GDI+ 状态／图元与 D2D 目标模型仍未验收；撤回旧推断不增加覆盖，也不代表任一下一批业务实施已获授权。
