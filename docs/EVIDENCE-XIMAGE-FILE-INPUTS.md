# 文件输入七入口：共享查找、首次消费和文件寿命

本批新增 `XC_AddFileSearchPath@312`、`XRes_EnableDelayLoad@1457`、`XRes_SetLoadFileCallback@1464`、`XImgSrc_LoadFile@997`、`XImgSrc_LoadFileRect@998`、`XImage_LoadFileAdaptive@956`、`XImage_LoadFileRect@957`。两个既有模板文件入口、宽高、公开native getter、type63首次绘制及两路ModifyData一起接入真实消费者。

原件为本地版本2026.4.13.0，固定SHA-256 gate：`fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`。原件只在独立探针进程中加载。`tests/image_file_inputs_expected.json`保留170个原件记录、664张360×260完整客户区BMP的RGB内容，比较零容差，不排除区域。修订采用140个受输入变化影响的场景，复用30个未变场景；实际证据目录由本批`evidence/original-overrides-r2.json`精确列出。

## 原件观测决定消费时机

- Init依次追加EXE目录和当时CWD。之后注册目录按顺序搜索；改变进程CWD不会替换已存CWD。重复字符串、大小写、尾斜杠、绝对路径和缺失输入各有独立观测。
- GDI普通source/adaptive在delay开启时可发布空native。公开source/frame native getter只读已存指针；四种宽高首次访问分别用独立source，允许callback成功后才解码。首次真实type63绘制也使用未被宽高或native采样的source。
- GDI缺失或失败可以随后重试；关闭delay或清空callback会阻止待加载source消费。新增pending-clear输入在首次消费前清除callback，width仍0，重装callback后height为11。
- WIC普通文件立即解码为converter。FileRect在WIC侧直接使用入参，并保留clipper；GDI FileRect先解析搜索路径并复制裁剪结果。各native接口、裁剪范围、标签及全部像素独立保存。
- 同DLL的Exit→Init保留目录、delay和callback。真正卸载重载后，有效绝对路径立即native，证明delay默认关闭；仅开启delay后读取新的缺失绝对路径没有旧callback；新callback正向控制随后成功。
- GDI普通source/adaptive延迟发布后以及native只读后，delete/rename/replace均成功；独立width-first/paint-first解码后均以错误32拒绝。释放frame而保留source仍锁文件，释放source后解锁。WIC从发布即锁文件，外部保留native时source销毁仍锁，最后释放native才解锁。替换前后完整native像素和释放结果逐项对照。

## 两次修改必须在画面中可区分

source ModifyData写4×3非对称数据，frame ModifyData写另一份8×6非对称数据。8×6大于adaptive的2/1/3/2边距，保证边角和中心仍可见。132个render场景均核主图和共享peer分别发生可见变化，后续独立guard不变；64组full/cut核实真正裁去溢出主图像素，保留区域完全相同。

覆盖两后端、96/144DPI、16/17原点、立即/延迟、四个loader、首次paint、文件替换、source/frame两ModifyData和peer独立scale/split/rotation/透明色。修复144DPI stretch尺寸转换时，位置仍按picture位置转换，尺寸按父layout原点转换；模板内部节点创建复用当前绘制，不再额外请求一次重绘。GDI失败首次paint为6次callback，成功重试再1次。

## 模板的保留合同单列验收

**原件preinit-relative失败，既有重建端preinit-relative成功。** 这是本批明确保留的旧模板合同：初始化图形系统之前，普通和Ex入口仍可直接读取本地相对文件，即使已经注册搜索目录。候选比较仅对此项使用同fixture的preinit-absolute完整结果作为预期，原件冻结记录保持原样；其余模板记录严格对照原件。

ordinary和Ex的callback创建使用各自首次不存在的文件。两路分别观察创建回调及重新查找；普通结果8列，Ex item8/header7。新增模板回归还验证单列文件与memory入口语义、目录查找、本地路径限制、16MiB上限、失败输出归零和文件释放。旧`temp_api_test.cpp`和`temp_xml_test.cpp`作为独立回归。

## 失败与交付验证

`image_file_inputs_failure_test.cpp`链接真实生产静态subject，仅使用既有registry链接seam注入发布失败；全局operator new逐点注入真实C++分配失败，无生产测试开关。已验证768次发布失败、116次分配失败及4070条断言，包括source/frame回滚、文件独占打开、严格对象/系统/GDI/USER句柄计数、callback拒绝、坏编码、失败ModifyData和同source恢复后的完整像素。

比较器冻结审核要求S1首次值、路径、native状态/像素/身份及事件，32个逐字段删除反例均拒绝。还拒绝错误callback参数/顺序、缺卸载、缺场景、单通道变化、实际裁剪不足、不可见guard及两次ModifyData画面相同。

实际候选包`package/x64`以包内公头和LIB新编dynamic/linked消费者：338个进程全部通过，1328张BMP、124,300,800个完整RGB像素零差异，172次动态真卸载。linked保持正常静态导入寿命，真卸载重载由dynamic消费者验证。包内模板和425项ordinal smoke通过。

受影响CTest为316/316通过，另有init/factory/loader三项直接回归通过；台账相邻8项测试和425项ABI/PE核验通过。七项保持1 core + 2 resource + 4 image原分类，phase2严格为六个XML入口加两个文件控制，共8项完成、47项待补。逐API原件/包调用数量及路径见本批`evidence/api-evidence.json`，完整运行绑定见`report.json`。

本批已正式采用，当前370行为/425导出/55待行为/348原件对照。根公共Release、完整CTest与实际dist的结果见[370项正式报告](VERIFICATION-370.md)。

本地验收环境为Windows x64，真实GDI+/WIC/D2D设备，手动96/144DPI。其他OS、远程文件系统、越过原件MAX_PATH缓冲的长路径未验证。本批不晋升含SVG分支的`XImage_LoadFile@955`，不实现ZIP或字体文件入口。

逐API记录、原件目录映射及候选运行依据见[冻结候选报告](../.scratch/repair-20261204/image-file-inputs/report.md)；最终审查见[独立审查报告](../.scratch/repair-20261204/review-image-file-inputs/report.md)。
