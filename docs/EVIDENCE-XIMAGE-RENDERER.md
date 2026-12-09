# 自然图片绘制的后端与生命周期

`src/images/natural_renderer.cpp` 使用GDI+ DrawImage或硬件D3D11/DXGI surface上的D2D DrawBitmap。逻辑HDC坐标按原映射转device坐标，保存并恢复映射和clip；硬件路径以原HDC背景为底图完成一次alpha合成，再1:1传回HDC，避免再次采样。完整外层region在回传时仍有效。

`src/element_model.cpp::PaintPicture` 继续读取frame原样center状态并按整数除法求位置；native图片/source引用不变。`src/init_core.cpp::ReleaseBackend` 先释放renderer缓存，再释放图形工厂。分配失败返回E_OUTOFMEMORY；GDI+与硬件失败不会用近似绘制冒充成功。

分配失败测试在测试程序内触发真实分配失败。绘图资源计数在系统一次性 region 缓存建立后测量，仍要求零增长。

比较器 `compare_image_center.py` 不再接受pending_raster；renderer比较器额外覆盖alpha/outer clip。ListView比较器保留参考实现记录、完整几何和RGB，两处旧默认按钮背景缺口按精确历史基线单列，不计图片采样一致。

正式结果、已验证/未验证行为与真实环境清单见 [渲染验收](VERIFICATION-347-RENDERER.md)。

## 重复绘制与释放分别验收

`tests/image_renderer_test.cpp` 在同一真实窗口、图片源、DPI和后端下先执行固定128次绘制，随后以固定128次绘制验证GDI、USER和进程句柄计数精确相等。该稳定条件通过后，再执行原来的128次测量，三类资源仍要求精确零增量。两段检查分别失败，不循环选择基线，不增加容差或等待。全部38个画面的完整RGB、原有状态和引用检查保持原值。

这项前提把进程句柄断言限定在稳定绘制期。首批native初始化的句柄总量不在该断言内。纯native D3D11/D2D/WIC对照首次绘制会建立驱动线程和同步对象；GPU完成事件返回S_OK后这些资源仍存在，释放设备时才回收其中一部分，因此GPU完成不能作为进程句柄归零条件。正式旧失败的+6没有对象身份记录，不能认定那6个属于驱动，也不能凭后续运行未复现判定其已释放。

`tests/image_renderer_native_test.cpp` 另验renderer设备寿命：先执行一次纯系统`FormatMessageW(ERROR_INVALID_PARAMETER)`，建立已定位的Windows MUI资源加载生命周期，再以第一个完整释放后的计数为基线。保持调用者DC、clip、图片和工厂有效，执行两个固定的“创建renderer、128次成功绘制、ReleaseNaturalRenderer”周期。每个释放点的GDI、USER和进程句柄均须精确恢复，像素仍须正确；之后原有调用者DC/clip清理断言继续执行。该检查覆盖renderer持有的设备资源，不声称进程内所有native缓存均被销毁。

动态fixture每次都销毁窗口，回收库内对象计数及frame/source引用，执行XExitXCGUI和实际FreeLibrary，要求目标模块已不在进程中。WIC消费者持有的native对象在卸载后仍须可读，最后Release必须返回0。真实Event句柄跨第二批128次绘制或原测量批次保留的两个负例，分别被稳定条件和原资源断言拒绝；句柄清理和实际卸载仍成功。

重复完整卸载时，固定参考实现的进程总句柄曾从214增至217，而两次GDI均为0、USER均为1、模块均已卸载且WIC引用均为0。阶段身份采样再次复现+3：两个有名Theme Section和一个匿名EtwRegistration，全部在第二次LoadLibraryW返回时已出现，早于消费者COM、XInit和绘制，并跨后续清理保留。该证据定位到参考实现或其系统依赖的模块加载阶段，尚不能区分参考实现的未释放持有与系统主题缓存；“第一次卸载后全进程总句柄恒定”因此未获支持，不能作为参考实现绘制期合同。相同前提下实现三个完整卸载周期的GDI、USER和进程句柄精确相等。

既有实际包验证了像素、对象与原生引用和 Attach。一次 128 次绘制的测量零增长并不能证明冷启动已完成所有一次性初始化。

## 正式374的晚到MUI注册已有同进程归属

374 项验收初次运行的释放基线为 GDI 11、USER 2、进程句柄 223；两个 128 次绘制周期释放后均为 11、2、224，两次精确恢复断言因此失败。

另一次同进程诊断复现了 218→219，并定位到 `MuiResourceLoaderTraceLogging` 的一次性 ETW 注册。同次运行的 File 句柄一进一出，净计数不变。

不链接渲染器或 D3D 的对照程序只调用一次 `FormatMessageW(ERROR_INVALID_PARAMETER)`，即产生同一路径的 ETW 注册。这一结果限于所测 Windows 10.0.19045 环境；先前看到的显卡驱动注册并不能解释该次净新增句柄。

测试因此把一次明确的MUI系统资源加载放在renderer计数之前；调用失败即失败。全部精确计数断言、两个128paint周期及像素检查保持原值，不按EtwRegistration类型过滤，也不增加容差、等待或绘制次数。`candidate-ctest1`通过，两次释放都为GDI11、USER2、句柄224；独立包路径`package/bin/renderer.exe` smoke通过，两次都为11、2、220。真实Event及独立ETW provider注册分别跨两周期保留的负控制均使220→221，两次原资源断言精确拒绝，清理后各回到220。

最终只调整测试的基线设置，保留生产绘制路径和精确计数。
