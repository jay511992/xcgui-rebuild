# XWnd 手动 DPI 四项与既有几何分支证据

四项窗口 DPI 接口按窗口保存 DPI。五项既有窗口几何接口也使用这一值。正式验收见[197 项报告](VERIFICATION-197.md)。

## 四项新增接口

两种窗口创建入口都将该窗口的有符号整数 DPI 初始化为 96。

| 接口 | 行为 |
|---|---|
| `int WINAPI XWnd_GetDPI(HWINDOW)` | 原样返回有符号 32 位值。 |
| `void WINAPI XWnd_SetDPI(HWINDOW,int)` | 原样保存 32 位值，允许零、负数及两端极值。不移动窗口、不登记脏区、不改变其他窗口。 |
| `void WINAPI XWnd_PointToDPI(HWINDOW,POINT*)` | DPI 不是 96 且指针非空时，就地换算 x、y。 |
| `void WINAPI XWnd_RectToDPI(HWINDOW,RECT*)` | 对四边分别换算，按 left、right、top、bottom 写回，不调整反向矩形。 |

定义 `f(x)` 为依当前 MXCSR 舍入的 binary32 转换，`T(x)` 为 x64 向零截断成 int32：

```text
standalone_scale = f(double(dpi) / 96.0)
component        = T(f(f(f(coordinate) * standalone_scale) + 0.5f))
```

乘法和加法分步执行，不能用 round、double 乘加、FMA、钳制或先把 DPI 转成 float 的公式替换。DPI=96 必须直接保留原坐标，避免 `2^24+1` 和 `INT_MAX` 等经过 float 损失位数。DPI=0 的正向换算全0；负 DPI 照算，负坐标舍入并不对称。在默认浮点异常屏蔽条件下，超范围或 NaN 的 CVTTSS2SI/CVTTPS2DQ 结果为 `INT32_MIN`。本实现直接使用 SSE2 intrinsic，不依赖越界 C++ 浮点到整数转换。

独立转换使用双精度的除数 96；既有几何接口使用单精度的除数 96。各分量加入 `0.5f` 后再向零截断。

有效窗口加空 POINT/RECT 指针时，新增两个转换入口均无操作，与参考实现一致。无效、错误类型、过期 HWINDOW 的实现行为延续窗口核安全策略：GetDPI 返回0，其余无操作。参考实现先经致命日志/非法对象路径，不能把这种安全扩展称为参考实现等价；先前 GetDPI(NULL) 终止进程的观测仍有效。

## 五个既有接口的 DPI 路径

这些接口先将 DPI 转为单精度，再除以 `96.0f`：`geometry_scale = f(f(dpi) / 96.0f)`。大 DPI 输入可区分它与独立转换入口的比例。

| 接口 | 行为 |
|---|---|
| `XWnd_GetRect` | 调用 `GetWindowRect`。DPI 不是 96 时，即使系统返回失败，也逆变换输出里的四边，不只变换宽高。无 BOOL 返回值。 |
| `XWnd_SetRect` | 不改输入；先换算四边，再用 32 位回绕减法求宽高。`SetWindowPos` 使用 `NOZORDER` 与 `NOACTIVATE`。 |
| `XWnd_GetClientRect` | HWND 与输出均非空时调用系统接口，成功后才逆变换四边，保留系统 BOOL。透明阴影条件见下文。 |
| `XWnd_ClientToScreen` | 96 DPI 时返回系统 BOOL；其他 DPI 下查询物理原点，分别按 `T(f(f(f(f(input)*scale)+f(origin))+0.5f))` 换算。原点查询失败也继续计算；该分支总是返回 FALSE，但仍写回坐标。 |
| `XWnd_ScreenToClient` | 先调用系统接口修改坐标并保存 BOOL。DPI 不是 96 时，无论系统调用成败均逆变换两分量，随后返回保存的 BOOL。 |

逆变换分量为 `T(f(f(f(coordinate)/geometry_scale)+0.5f))`。DPI=0 的逆变换产生 Inf/NaN，再按 x64 CVTT 语义输出 `INT32_MIN`；没有除零保护、钳制或清零。GetRect/GetClientRect 使用与参考实现相同的四通道 SSE2 转换，且支持非16字节对齐的 RECT。SetRect 使用无符号减法加 memcpy 复原 int32 位模式，避免 C++ 有符号溢出 UB。`XWnd_SetPosition` 保持物理 x/y，不按 DPI 缩放，也不改变尺寸。

既有窗口核的无效对象、空输出防护仍是安全扩展。特别是原 GetRect/SetRect/ClientToScreen/ScreenToClient 的部分空指针路径不能宣称与实现端无操作等价。仍有效的对象对应一个已被外部 DestroyWindow 销毁的 native HWND 时，上表 native 失败后的变换规则已经进入实现，专门的双端失败夹具由 QA 验收。

## 自动 DPI 与消息可达性

对照观察中的自动 DPI 开关初始为关闭：

| 路径 | 行为与当前支持范围 |
|---|---|
| `XC_EnableAutoDPI` | 修改自动 DPI 开关。当前未导出。 |
| `XC_EnableDPI` | 修改进程感知设置。成功启用也设置自动开关；禁用不一定清除它。当前未导出。 |
| 创建窗口 | 自动模式下可继承已经登记的父窗 DPI，否则查询显示器，再回退到屏幕 `LOGPIXELSX`。非 96 DPI 会调整初始物理尺寸。当前创建固定使用 96。 |
| `WM_DPICHANGED` | 自动模式下，新 X-DPI 不同时更新窗口 DPI，并用建议矩形定位；开关关闭或 DPI 相同则不改变。当前未接入自动路径。 |

`XWnd_SetDPI` 只设置手动值。默认路径收到合成的 `WM_DPICHANGED` 后仍保留手动设定的 120；真实跨显示器切换、建议矩形和自动模式不在本批验收范围。

## 本批仍保留的限制

- `SetRect` 已验证物理位置、尺寸和 DPI 换算。本批不覆盖可见窗口自动重绘时的脏区调度。
- 非最大化、透明类型 2 的阴影内缩与相关控制入口不在本批范围。
- 本批 `XWnd_Create` 每窗增加一个已登记对象，未涵盖 `XBkM` 背景管理。
- 当前窗口模型的并发销毁、悬空调用方指针、非默认 MXCSR 舍入/异常屏蔽、真实跨显示器消息、不同OS/显示配置仍未由本轮自测验证。代码使用 SSE2 原生运算，没有擅自改动调用方浮点控制状态。

## 已执行验证与真实环境验收清单

验证环境为 Windows x64、MSVC 19.44.35227.0、CMake 3.31.6-msvc6 和 Windows SDK 10.0.26100.0。

- [x] 四项签名与五条既有路径的浮点和 BOOL 规则核对。
- [x] 实际包的旧窗口回归：28 项检查通过。
- [x] **89 项定向检查，零失败**：两个创建入口、独立窗口、9 种 DPI、负坐标、零、2^24 精度、整数极值、空输出、物理几何、消息、销毁及卸载。
- [x] [正式 Release](VERIFICATION-197.md) 核对 197 个导出和 175 项已对照行为。
- [x] 隔离对照：1,128 组 Point/Rect 输入及 9 组几何场景一致。
- [ ] 自动 DPI 启停、父窗继承、真实显示器切换及建议矩形。
