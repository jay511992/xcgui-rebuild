# XCGUI · Windows x64 图形界面库

这是面向 Windows x64 的 XCGUI 接口独立实现，提供窗口与事件、模板、绘图、图像、字体和动画功能。源码使用 C++17，绘图支持 GDI+ 和 Direct2D。

**2,006 个目标入口中，374 项已通过行为验收，1,632 项待完成。** 当前动态库导出 429 项，其中 55 项行为尚未补齐；另有 1,577 项尚未导出。具体支持范围见[覆盖台账](docs/COVERAGE.md)。

## 构建并试用

在 Windows x64 上准备 Visual Studio 2022 或 Build Tools 的 C++ 桌面开发组件、Windows SDK、CMake 3.21 以上和 Python 3.10 以上。让 PowerShell 能找到 `cmake`，然后从仓库根目录运行：

```powershell
.\build.ps1 -Configuration Release
```

产物位于 `dist/x64/`，包含动态库、导入库、公共头文件和两个冒烟程序。脚本在实际包上检查按名称和序号装载 429 个入口并成功卸载，以及通过导入库调用缓动接口。

应用可从[公共头文件](include/)选取声明，链接随包的导入库，并把动态库放在应用旁。接口返回的句柄只在本库内使用。头文件中尚未导出的声明不能链接。

## 文档

- [当前进度与后续范围](docs/PROGRESS.md)
- [逐函数状态与导出序号](tools/api_coverage.csv)
- [在应用环境验证](docs/HANDOFF.md)
- [最近一次私有字体验收](docs/VERIFICATION-374.md)

本项目实现按 [MIT 许可](LICENSE) 发布。接口声明保留各文件随附的权利声明。
