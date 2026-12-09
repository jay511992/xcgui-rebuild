# 370项正式验收：文件图片、搜索目录与延迟加载

当前公共包验收 **370/2006 个行为入口，剩余1636项行为未完成**。PE导出425项，其中55项仍待补完整行为，另有1581项尚未导出。公共Release 132/132步骤、369/369 CTest通过；实际dist 34场景及文件输入新编消费者通过，原ordinal零差异。

七个入口已纳入[实际动态库/导入库和公共头](../dist/x64/)，已有图片尺寸、native读取、真实绘制、两个ModifyData和两个模板文件入口同步使用本批实现。

| 原ordinal | 新增入口 |
|---|---|
| 312 | `XC_AddFileSearchPath` |
| 1457 | `XRes_EnableDelayLoad` |
| 1464 | `XRes_SetLoadFileCallback` |
| 997 | `XImgSrc_LoadFile` |
| 998 | `XImgSrc_LoadFileRect` |
| 956 | `XImage_LoadFileAdaptive` |
| 957 | `XImage_LoadFileRect` |

## 首次消费、路径与文件寿命

Init依次保存EXE目录和当时CWD，之后添加的目录按注册顺序查找。同动态库的Exit→Init保留目录、延迟开关和callback；真正卸载重载恢复初始状态。缺失文件、callback创建文件、更换与清除callback、失败后重试均按参考实现观测实现。

GDI普通source与adaptive可延迟发布，公开native getter只观察已存指针；宽高和首次绘制才尝试消费。延迟开关或callback关闭时，待加载对象仍保持未解码。WIC普通文件立即解码；GDI FileRect查找路径并生成裁剪bitmap，WIC FileRect直接使用输入路径并保留clipper。

GDI延迟对象在发布和native观察后尚未锁文件，宽高或首次绘制成功解码后锁至source释放。WIC从发布起锁文件，外部仍持有native时，要等最后的native引用释放才解锁。

两个模板入口继续支持图形初始化前的本地文件调用，并保留本地路径限制、16MiB上限、普通/Ex解析语义及失败输出归零。搜索或回调解析后的最终路径同样受这些限制。逐项观测和后端差异见[文件输入证据](EVIDENCE-XIMAGE-FILE-INPUTS.md)。

初始化前使用相对本地路径沿用实现库已有行为：本次输入读取成功，而参考实现返回失败。这项按同一fixture的绝对路径内容核验，保留参考实现失败记录；其余模板路径、内容及回调序列继续逐项对照。

## 已验证行为与实际包

| 验收项 | 结果 |
|---|---|
| 公共Release | 132/132最终步骤通过，319项构建输入；CTest目录修正按下述补验记录绑定 |
| 完整CTest | 369/369通过：199项未变结果复用，170项目录修正后重新通过 |
| 新编公开消费者 | dynamic/linked × GDI+/WIC，338个隔离进程 |
| 完整客户区RGB | 1328张360×260 BMP，124,300,800像素，零差异、零容差、无排除区 |
| 动态卸载 | 172次实际卸载，文件释放及对象回收纳入验收 |
| ABI与台账 | 425导出、370行为、55已导出待行为、348参考实现对照；原ordinal零差异 |

170个参考实现场景包含140个修订后补采输入和30个未变复用输入；664张参考实现图保存62,150,400个完整RGB像素。132个绘制场景分别用4×3和8×6非对称数据执行两次ModifyData，主图和共享peer都发生可见变化，独立guard保持不变；64组full/cut真实裁剪通过。比较器拒绝关键字段缺失、相同修改画面、不可见guard、回调错误、单通道差异及漏卸载。

同版候选319项受影响CTest通过，其中316项覆盖图片、模板及故障恢复，另3项覆盖init/factory/loader。故障测试4070条断言包含768次发布失败与116次真实分配失败，核对资源计数回到基线、文件释放和同source成功恢复后的完整像素。根完整CTest与实际交付包结果见上表。

根首次完整CTest中，134项文件输入测试因复制后的EXE路径长263–278字符触发Windows `WinError 206`，未能启动；其余235项通过。修复将170个文件输入测试的证据目录改为短且唯一的路径，保持测试名称、suite、fixture、完整RGB标准和生产代码不变。原构建重新配置后补跑全部170项，复用199项未受影响的成功结果及113项公共步骤，再执行尚未运行的公共尾部。实际动态库/导入库和新旧包证据复用同一构建；[原失败](../.scratch/repair-20261204/release-370-image-file-inputs-r1/path-failure-r1/failure-audit.json)、[完整CTest绑定](../.scratch/repair-20261204/release-370-image-file-inputs-r1/ctest-acceptance.json)和[路径修复采用](../.scratch/repair-20261204/image-file-inputs-integration/path-repair-adopted.json)保留全过程。

既有图片居中、六模式、adaptive、ExtractIcon、尺寸/等分、旋转、透明色及原34场景smoke通过本次根公共验收。历史图片套件继续使用各自已接受的比较范围。

## 真实环境验收清单

- [x] Windows 10 Pro x64，10.0.19045，AMD64；真实GDI+与WIC/hardware D2D后端。
- [x] 手动96/144DPI、16/17布局原点、四个loader的立即/延迟输入、首次type63绘制及可见父裁剪。
- [x] 实际`dist/x64`公头/LIB新编dynamic与linked消费者；搜索目录、callback、模板内容、文件锁和动态真卸载。
- [x] 两份既有模板回归和新增模板文件输入回归；已有图片及ListView消费者回归。
- [x] 七项原ordinal、完整覆盖台账与严格全库剩余项核对。运行目录为`.scratch/repair-20261204/release-370-image-file-inputs-r1/`。

## 未验证行为与剩余项

其他OS、远程文件系统和越过参考实现MAX_PATH缓冲的长路径未验证；本次证据限定于上述本机环境与输入。

普通`XImage_LoadFile@955`包含SVG分支，仍待后续实现；ZIP和字体文件加载另属后续批次。44个ListView支撑入口与11个Table绑定/销毁入口仍待完整行为。此前发现的ListView滚动条滑块长度反例保留在[363正式报告](VERIFICATION-363.md)，本批不将其计为已修复。

严格全库门禁退出1：1581项尚未导出、1636项行为待完成，extra=0、export-ordinal mismatches=0。

## 收据与恢复位置

- [正式收据](../.scratch/repair-20261204/release-370-image-file-inputs-r1/receipt.json)、[公共步骤](../.scratch/repair-20261204/release-370-image-file-inputs-r1/xcgui-acceptance-steps.json)、[运行摘要](../.scratch/repair-20261204/release-370-image-file-inputs-r1/summary.json)。
- [同次独立审查](../.scratch/repair-20261204/review-image-file-inputs/report.md)、[候选报告](../.scratch/repair-20261204/image-file-inputs/report.md)。
- [采用记录](../.scratch/repair-20261204/image-file-inputs-integration/adopted.json)、[采用前备份](../.scratch/repair-20261204/image-file-inputs-integration/root-before/)、[正式源码与实际包恢复点](../.scratch/repair-20261204/release-370-image-file-inputs-r1/accepted-checkpoint/)。
- [剩余函数清单](../.scratch/repair-20261204/pending-functions.csv)。
