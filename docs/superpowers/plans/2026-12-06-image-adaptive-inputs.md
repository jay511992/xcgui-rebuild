# 内存与资源自适应图片加载

**目标：** 完成 `XImage_LoadMemoryAdaptive@964` 和 `XImage_LoadResAdaptive@967`，从编码图片或模块资源直接创建具有四边距和type2的frame，真实九宫格绘制、引用与失败清理均符合参考实现。

**依赖：** 六模式批次先完成独立审查并采用。它提供 `Frame::draw`、`XImage_SetDrawTypeAdaptive` 和真实GDI+/硬件D2D消费者。基础内存/资源解码和原生持有合同已接受，复用当前 `LoadFrame`、`XImgSrc_LoadMemory`、`XImgSrc_LoadRes`，不重做解码器。

**权威输入：** SDK `../../module_xcgui.h`，参考实现导出表 `../xcgui_recovered/exports.json`，只读反编译 `decompiled/000f/00000001800f3ef0.cpp` 与 `00000001800f3720.cpp`。两函数均WINAPI；内存入口 `(const void*, int, int left, int top, int right, int bottom)`，资源入口 `(int id, const wchar_t* type, int left, int top, int right, int bottom, HMODULE)`，返回HIMAGE。

参考实现两个入口在成功后设置type2和四个原样有符号边距；解码失败返回NULL并清理私有frame/source。四边距无额外有效性判断。具体资源标签、引用、返回失败行为仍以最小隔离参考实现探针锁定，不从伪代码猜测异常输入。

## 完整候选由单一实现者负责

写目录 `.scratch/repair-20261204/image-adaptive-inputs/`，建立base/candidate；根源码、正式dist及coverage由主独占。基线只有在六模式正式接受后才为353行为/408导出/55pending；两个入口完整接受后为355行为/410导出/55pending、1651剩余行为。

- [x] 在当前包验证两名称缺失；固定gate隔离参考实现，锁定内存PNG/BMP与资源EXE/动态库模块、NULL默认模块、缺资源/错误类型/损坏编码的合同。
- [x] 覆盖四个边距不对称、零、负、超源、4×3小目标及96/144 DPI；新frame默认center及type2、原生图/源信息、frame/source引用和调用方缓冲区/资源模块寿命。
- [x] 实现两入口与全部直接接线，依既有LoadFrame保持失败不泄漏，不添加私人公共API、不伪造成功。
- [x] 用两入口创建的图真实绑定type63，比较两后端完整图片及外部绘制区域；刷新/换图/换绑、最后销毁与真卸载，不能只与手动setter字段相同即计完成。
- [x] 每个新入口的分配/解码/登记失败均检查handle/native恢复；原六模式和内存/资源回归继续通过。复用已有fixture和资源，新增必要反例，不重跑整个参考实现研究。
- [x] 候选包用公开头/LIB新编dynamic/linked消费者，真实模块装载、卸载、图像仍可用的寿命范围据参考实现判定。核实410原ordinal和准确ABI。
- [x] 返回report.md/json、changed-files.json、可读diff、实际命令退出码、已验证/未验证和环境清单；GUI/DBWIN使用由主协调。无嵌套子代理。

## 主整合与验收

- [x] 对完整候选进行一次独立审查，必要修复回原owner；不重复已有效的检查。
- [x] 备份并采用增量，运行新公共Release与实际包消费者；355/410只有通过后才正式记账。
- [x] 更新覆盖/剩余清单、正式报告、唯一检查点及恢复副本，继续全库后继任务。

原dll/lib、SDK/recovered及旧temp测试只读；无Git、安装、联网或全局配置改动。所有长输出保留证据文件；不计算额外普通内容哈希。qiandao cyber错误立即停下报告、不重试。
