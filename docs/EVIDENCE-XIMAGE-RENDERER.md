# 自然图片绘制的后端与生命周期

`src/images/natural_renderer.cpp` 使用GDI+ DrawImage或硬件D3D11/DXGI surface上的D2D DrawBitmap。逻辑HDC坐标按原映射转device坐标，保存并恢复映射和clip；硬件路径以原HDC背景为底图完成一次alpha合成，再1:1传回HDC，避免再次采样。完整外层region在回传时仍有效。

`src/element_model.cpp::PaintPicture` 继续读取frame原样center状态并按整数除法求位置；native图片/source引用不变。`src/init_core.cpp::ReleaseBackend` 先释放renderer缓存，再释放图形工厂。分配失败返回E_OUTOFMEMORY；GDI+与硬件失败不会用近似绘制冒充成功。

完整参考实现合同和native推导见 `.scratch/repair-20261204/image-tile-formula/report.md`。本批自然尺寸的RED、实现、像素比较、资源调查和修复记录见 `.scratch/repair-20261204/image-renderer/report.md`。分配故障回归由测试全局operator new触发真实分配点，产品无测试故障开关。资源基线先建立Windows一次性region缓存，严格零增长断言保留。

比较器 `compare_image_center.py` 不再接受pending_raster；renderer比较器额外覆盖alpha/outer clip。ListView比较器保留参考实现记录、完整几何和RGB，两处旧默认按钮背景缺口按精确历史基线单列，不计图片采样一致。

正式结果、已验证/未验证行为与真实环境清单见 [渲染验收](VERIFICATION-347-RENDERER.md)。

## 重复绘制与释放分别验收

`tests/image_renderer_test.cpp` 在同一真实窗口、图片源、DPI和后端下先执行固定128次绘制，随后以固定128次绘制验证GDI、USER和进程句柄计数精确相等。该稳定条件通过后，再执行原来的128次测量，三类资源仍要求精确零增量。两段检查分别失败，不循环选择基线，不增加容差或等待。全部38个画面的完整RGB、原有状态和引用检查保持原值。

这项前提把进程句柄断言限定在稳定绘制期。首批native初始化的句柄总量不在该断言内。纯native D3D11/D2D/WIC对照首次绘制会建立驱动线程和同步对象；GPU完成事件返回S_OK后这些资源仍存在，释放设备时才回收其中一部分，因此GPU完成不能作为进程句柄归零条件。正式旧失败的+6没有对象身份记录，不能认定那6个属于驱动，也不能凭后续运行未复现判定其已释放。

`tests/image_renderer_native_test.cpp` 另验renderer设备寿命：先执行一次纯系统`FormatMessageW(ERROR_INVALID_PARAMETER)`，建立已定位的Windows MUI资源加载生命周期，再以第一个完整释放后的计数为基线。保持调用者DC、clip、图片和工厂有效，执行两个固定的“创建renderer、128次成功绘制、ReleaseNaturalRenderer”周期。每个释放点的GDI、USER和进程句柄均须精确恢复，像素仍须正确；之后原有调用者DC/clip清理断言继续执行。该检查覆盖renderer持有的设备资源，不声称进程内所有native缓存均被销毁。

动态fixture每次都销毁窗口，回收库内对象计数及frame/source引用，执行XExitXCGUI和实际FreeLibrary，要求目标模块已不在进程中。WIC消费者持有的native对象在卸载后仍须可读，最后Release必须返回0。真实Event句柄跨第二批128次绘制或原测量批次保留的两个负例，分别被稳定条件和原资源断言拒绝；句柄清理和实际卸载仍成功。

重复完整卸载时，固定参考实现的进程总句柄曾从214增至217，而两次GDI均为0、USER均为1、模块均已卸载且WIC引用均为0。阶段身份采样再次复现+3：两个有名Theme Section和一个匿名EtwRegistration，全部在第二次LoadLibraryW返回时已出现，早于消费者COM、XInit和绘制，并跨后续清理保留。该证据定位到参考实现或其系统依赖的模块加载阶段，尚不能区分参考实现的未释放持有与系统主题缓存；“第一次卸载后全进程总句柄恒定”因此未获支持，不能作为参考实现绘制期合同。相同前提下rebuilt三个完整卸载周期的GDI、USER和进程句柄精确相等。

本次候选只调整测试、预期及接线。同版既有实际包的像素、对象/native引用和Attach证据继续适用；旧默认renderer包通过记录只证明该次128次测量零增长，不证明所有冷启动初始化已完成。完整取证、参考实现反例和候选证据见 `.scratch/repair-20261204/attach-root-repair/report.md`。参考实现卸载的全进程计数反例必须与稳定绘制及库、renderer所持资源的释放结果一同保留。

## 正式374的晚到MUI注册已有同进程归属

正式374中native测试的首个释放基线为GDI11、USER2、进程句柄223；两个128paint周期释放后都是11、2、224，两次精确恢复断言失败。参考EXE、日志和无调试器复现保存在 `.scratch/repair-20261204/font-root-repair/evidence/original-failure/` 与 `official-repro1/`，这项原FAIL保留。

`htrace1`在同一失败进程PID4808启用`ProcessHandleTracing(32)`成功；已知Event的OPEN/CLOSE验证了查询结构及记录顺序。它仍以218→219失败，净新增匿名EtwRegistration句柄0x7dc的最近OPEN由线程3772创建，12层用户态栈全部在ntdll。解析注册参数、provider元数据及`RtlRunOnceExecuteOnce`路径，定位到Windows `MuiResourceLoaderTraceLogging`，GUID为`{540dc156-e9d6-42dc-a225-29794149a495}`。同次记录还有File句柄一出一入，File计数净增量为0，不把不同值的File认定为同一对象。

`mui-control1`不链接renderer或D3D，仅调用一次系统`FormatMessageW(ERROR_INVALID_PARAMETER)`，产生句柄0x12c的同一注册：12层ntdll用户帧RVA与失败句柄全部一致。当前实证范围是Windows 10.0.19045、ntdll 10.0.19041.6456。先前nvwgf2umx/D3D注册栈只说明别的ETW注册活动，不能归属本次净新增句柄；此前NVIDIA归因已被这条同进程OPEN证据纠正。调试器只用于解析映像代码和元数据，调试器下的计数恢复不计PASS。

测试因此把一次明确的MUI系统资源加载放在renderer计数之前；调用失败即失败。全部精确计数断言、两个128paint周期及像素检查保持原值，不按EtwRegistration类型过滤，也不增加容差、等待或绘制次数。`candidate-ctest1`通过，两次释放都为GDI11、USER2、句柄224；独立包路径`package/bin/renderer.exe` smoke通过，两次都为11、2、220。真实Event及独立ETW provider注册分别跨两周期保留的负控制均使220→221，两次原资源断言精确拒绝，清理后各回到220。

本次采用项只有该测试及本证据文档，renderer生产实现保持原字节。对应根因、完整正负控制、包路径运行和字节绑定见 `.scratch/repair-20261204/font-root-repair/report.md`、`evidence/htrace-attribution.json` 与 `FROZEN.json`；正式374公共失败恢复和尾部验收由父整合完成。
