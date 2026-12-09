# 17 个 GDI+ 导出的独立实现契约

本批继续已有的全库实现路线，在已验收的 197 个导出之上闭合可以在调用方 DIB 中观察的 GDI+ 状态与图元。全部 2006 项和参考 ordinal 的最终目标仍保留。依据为当前 SDK、只读恢复源码以及已经证明普通窗口独立 HDC 可以产生像素的五行矩阵；这些是行为规范，不以旧报告的裁剪推断代替它们。

采用现有 `DrawObject` 与 `HDRAW` 句柄，补上独占的真实 GDI+ 资源和绘制状态，保留调用方 HDC 的所有权及已有 20 个原生 GDI 接口。逐接口反编译路径和参考实现 ordinal 已固定到 `.scratch/sdd-20261201-gdiplus/api-evidence.json`。D2D 渲染目标涉及另一组依赖，本批只验收 GDI+ 路径。单纯补声明或返回固定值不能解决本批问题。

## Global Constraints

- Windows x64、C++17、已安装的 MSVC 与 Windows SDK；使用本机 VS 内置 CMake。工具和运行配置只对任务进程生效。
- 原 `../XCGUI`、`../XCGUI`、参考模块头和整个 `../xcgui_recovered/` 保持只读；旧 `tests/temp_api_test.cpp` 与 `tests/temp_xml_test.cpp` 保持逐字节不变。
- 实现动态库 和正常测试不得加载、链接或转发参考实现；参考实现只由独立的绝对路径、SHA256 校验后的 oracle 进程加载。
- 不用空壳、固定成功值或仅编译来计算 implemented；只有真实实现、精确导出、实际调用和可观察的行为验收通过后才能发布覆盖率。
- 保留 197 个已交付接口及旧回归，新增接口严格匹配参考 WINAPI ABI。原序号差异继续如实报告。
- HDC、DIB 与外部 GDI 对象由调用方管理；Graphics、SolidBrush 和临时 Pen 由画布管理。正常生命周期先释放画布资源，再关闭 GDI+；真实加载、绘制、销毁和卸载必须验收。
- 日志、参考缓冲、快照、审查包与进度只写本批 `.scratch/sdd-20261201-gdiplus/`；不联网安装、不更改全局环境、不发布到外部服务。

## 接口和可观察行为

状态 7 项：`XDraw_SetBrushColor`、`XDraw_SetLineWidth`、`XDraw_SetLineWidthF`、`XDraw_SetClipRect`、`XDraw_ClearClip`、`XDraw_EnableSmoothingMode`、`XDraw_EnableWndTransparent`。

图元 10 项：`XDraw_FillRect`、`XDraw_FillRectF`、`XDraw_DrawRect`、`XDraw_DrawRectF`、`XDraw_DrawLine`、`XDraw_DrawLineF`、`XDraw_FillEllipse`、`XDraw_FillEllipseF`、`XDraw_DrawEllipse`、`XDraw_DrawEllipseF`。

准确的输入变换、边序、临时 Pen 状态与原生调用从每个公开函数及其下游恢复函数确定。公开 `RGBA` 是 `0xAABBGGRR`，转换成 GDI+ ARGB 时交换红蓝通道；最高字节为 alpha。普通画布初始透明黑刷、像素单位、默认平滑、线宽 `1.0f`。偏移方向是减去画布 offset；不从窗口的手动 DPI 或未实现的 paint 状态猜测额外变换。

测试必须覆盖 alpha0/128/255 和红蓝颜色、整数/分数/负坐标、正负 offset、零和反向尺寸、连续两次 clip 的 replace、ClearClip、透明开关前后与重新设色、整数/浮点/非正线宽、轮廓矩形 inset pen、正向轴线末端减 1，以及斜线临时平滑后重设 `0` 的行为。异常数字只有静态证据或隔离参考实现实测允许时才提出等价结论，不能伪装完整支持。

参考实现/实现两端在独立进程中执行同规格 64×64 top-down BGRA DIB。保存完整 baseline、draw、GdiFlush、destroy 缓冲；对这 17 项给出实际调用计数，并在两端或独立控制中验证 native GDI+ 参考。观测比较既包含状态又包含完整字节，不能只比较一个非空句柄。参考实现存在的安全差异和未测分支要明确记录。

## 交付门槛

本批交付包括真实 动态库/导入库、新的独立图元测试、公共构建与比较入口、逐接口证据和准确台账。一次 scoped 实现验收与任务审查后，再执行干净公共 Release、全部 CTest、dist 图元/GDI/DPI smoke、前后保护、精确 ABI/PE 和严格全库门禁。预计实现数为 214、待实现数为 1792；实际数字必须来自产物和验收。最终报告分列已验证与未验证范围并给出真机验收清单。
