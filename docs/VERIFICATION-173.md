# 173 项验收：HDRAW 画布核（8 项）

本批实现 **HDRAW 画布对象核 8 项**，累计由 **165 → 173 / 2006**，未实现 **1833**。

## 一、8 项逐项证据

| 导出 | 原序号 | 实测语义 |
|---|---:|---|
| `XDraw_CreateGDI` | 490 | 在**调用方提供的 HDC** 上建画布；对象类型 83；注册 1 个句柄槽 |
| `XDraw_Destroy` | 492 | 释放句柄槽，之后类型查询返回 -1 |
| `XDraw_GetHDC` | 576 | 返回调用方传入的 HDC（指针相同） |
| `XDraw_SetOffset` | 609 | 写画布偏移 |
| `XDraw_GetOffset` | 577 | 读偏移；新建画布默认 `(0,0)`，负数原样保存 |
| `XDraw_GetD2dFactory` | 571 | 返回**进程级** `ID2D1Factory`（形参 `HDRAW` 被忽略，与 `XC_GetD2dFactory` 同 RVA） |
| `XDraw_GetD2dWICFactory` | 573 | 同上，WIC 工厂 |
| `XDraw_GetD2dWriteFactory` | 574 | 同上，DirectWrite 工厂 |

八项均有官方声明，`tools/check_abi.py` 输出 `173 = 161 SDK + 12 documented-by-static-evidence`。

## 二、双端对照（13 条观测完全一致）

`tests/draw_core_test.cpp`：两侧都先 `XInitXCGUI(FALSE)` + 建真实窗口 + 建 64×64 BGRA 内存 DC，再跑同一序列。`PASS XDraw_* canvas core 8 exports: 13 identical observations`：

| 观测 | 两侧结果 |
|---|---|
| `DRAW\|init` / `DRAW\|window` / `DRAW\|memory-dc` | `1` / `handle=1\|hwnd=1` / `dc=1\|bits=1` |
| `DRAW\|create-gdi` | `handle=1\|increased=1\|type=83` |
| `DRAW\|get-hdc` | `equal=1`（返回的就是调用方的 HDC） |
| `DRAW\|offset-default` | `0,0` |
| `DRAW\|offset-set` / `offset-negative` | `3,4` / `-2,-7` |
| `DRAW\|after-destroy` | `type=-1\|delta=0` |
| `DRAW\|factories-gdi` | `d2d=0\|wic=0\|dwrite=0` |
| `DRAW\|factory-alias` | `1\|1\|1`（与 `XC_Get*Factory` 返回值相同） |
| `DRAW\|d2d-init` | `1` |
| `DRAW\|factories-d2d` | `d2d=1\|wic=1\|dwrite=1\|alias=1` |

## 三、为什么绘制图元没有计入

三次隔离探针（本仓库外的 scratch 探针）在**真实窗口 + 内存 DC** 上调用 `XDraw_SetBrushColor` + `XDraw_FillRect` / `DrawLine` / `DrawRect` / `SetClipRect` / `ClearClip`，读取整个 64×64 DIB：

- 绘制前后（含 `GdiFlush()` 前后、`XDraw_Destroy` 之后）非零像素数始终为 **0**；
- 反编译显示 `XDraw_FillRect` → `sub_180070E10` → `sub_18006FF60`（偏移/变换/裁剪）→ `GdipFillRectangle`；即绘制被裁剪或变换到"绘制矩形"，而该矩形只由库自身的**窗口绘制周期**建立。

结论：在不复现窗口绘制契约之前，`XDraw_FillRect` 等图元无法做像素级验收，本批**不计覆盖**，并在 [EVIDENCE-XDRAW-CORE.md](<.\docs\EVIDENCE-XDRAW-CORE.md>) 记录全部探针结果。

同理，`XDraw_Create`（依赖 D2D 渲染目标）与 `XDraw_CreateGDI` 之外的 D2D 路径未实现。

## 四、命令与退出码

`powershell -NoProfile -ExecutionPolicy Bypass -File .\xcgui_rebuild\build.ps1 -Configuration Release`，**退出 0**；**35 个子命令全部退出 0**：

| 子命令 | 结果 |
|---|---|
| ABI 与 `.def` | `173 = 161 SDK + 12 documented-by-static-evidence` |
| 离线 PE | `exports 173, slots=173, no forwarders`；16 个 EXE 导入新 DLL |
| CTest | **30/30 passed** |
| 画布核对照（本批新增） | `13 identical observations` |
| 台账 | `implemented=173; not_implemented=1833` |

全库门禁仍如实退出 **1**：`names=173/2006; slots=173/2006; missing=1833; original-ordinal mismatches=173`。

## 五、交付变化

`dist/x64/` 现为 **23 个文件 + 4 个 fixtures**（新增 `xcgui_draw_test.exe`）：

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `XCGUI_rebuilt.dll` | 165888 | `8bd90e910113b4460a256623a1bcae1858a7fc6de80e97b65ed2d2099d7b30c6` |
| `xcgui_draw_test.exe` | 16896 | `fd4d5997cbd253631c2c2ff595c5c6e2e61af6664e294d76a6cf0b82b021c02c` |

PE 重新链接会带新时间戳，重跑构建后哈希会变。

## 六、本批未满足的合同条目

1. `XDraw_*` 共 134 项，本批仅 8 项；其余 126 项（含全部图元、文本、图像、渐变、SVG、GDI 直通）仍为 `not_implemented`；
2. 原库的窗口绘制契约未破解，图元无法像素级验收；
3. `XDraw_Create` 需要 D2D 渲染目标模型，未实现；
4. 无效句柄的安全空操作与原件的终止行为不同（既有偏离，继续记录）；
5. 序号仍是临时压缩序号；全库仍有 1833 项未实现。
