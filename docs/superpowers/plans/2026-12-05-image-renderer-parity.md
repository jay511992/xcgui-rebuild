# 图片自然尺寸渲染与144 DPI采样修复

**Goal:** 修复既有type63图片控件的自然尺寸绘制，使居中批次的96/144 DPI完整图片区域和参考实现逐像素一致，保持已接受的几何、引用和卸载合同。

**Architecture:** 用参考实现对应的GDI+与硬件D2D绘制路径替换`src/element_model.cpp::PaintPicture`中的统一AlphaBlend采样。沿用现有图片source/frame、窗口DPI与DC裁剪；渲染实现者拥有必要私有接口及直接调用者，公共ABI不变。

**Tech Stack:** Windows x64、C++17、MSVC、GDI+、D2D/D3D11、现有CMake/Python比较入口。

**Spec:** [全库合同](../specs/2026-12-02-full-function-repair-design.md)、[居中证据](../../EVIDENCE-XIMAGE-CENTER.md)、[native后端复现](../../../.scratch/repair-20261204/image-tile-formula/report.md)。

## 设计决定

已有参考实现与native实验表明，D2D软件DC target在144 DPI会出现通道差1，硬件surface target可逐像素重现。选择对应native后端；手工近似插值不能满足精确RGB合同。已有frame中心状态与窗口逻辑坐标保留，先完成自然尺寸路径，再据此推进六种draw type，避免同时引入多组未知量。

本批不新增公开入口，不把55项支撑pending整体晋升；修复的是当前已明确记录的渲染缺口。中心批次347公共验收与本候选独立，最终根验收后才替换正式包。此选择属于既定全库实施中的依赖顺序。

## Global Constraints

- 参考实现<reference-version>、参考SDK、recovered、旧历史测试和证据只读；不联网、不安装、不改全局环境。
- 参考实现仅允许在既有固定完整性门禁后的独立探针进程加载；正常库和消费者不加载参考实现。
- 主会话独占根整合、公共Release、catalog和正式文档。实现者仅写`.scratch/repair-20261204/image-renderer/`，在其中复制必要的当前源码创建候选，不复制旧dist冒充新包。
- 子代理继承主模型，无嵌套子代理；qiandao cyber错误停止并报告、不自动重试。无Git，不初始化仓库。
- 当前根公共`release-347-image-center-r1`运行期间禁止修改根src/include/tests/tools/CMake/build。实现者先静态和离线工作，主会话释放GUI资源后再执行窗口探针。
- 保留完整矩形、像素和参考实现负结果，不通过容差、缩小区域、改口径或软件fallback消除差异。硬件不可用时明确返回失败/可诊断结果，不能伪称通过。

## Review Focus

- 小图、大图、奇数尺寸、center原值2/-7、刷新/复用/换绑后的图像位置与裁剪。
- GDI+与WIC/D2D的native格式、半透明图像、当前HDC映射和外层clip恢复。
- 144DPI完整区域的混合色及WIC一行/列边缘；96DPI已有44场景不退化。
- 重绘循环、失败创建路径、真实窗口销毁与动态库卸载，不遗留COM/GDI或硬件资源。
- 共享修复对listview_image_binding比较器和fixture的影响：参考实现记录保留，移除被修复差异的旧候选基准，拒错能力保持。

## Task 1: 完整渲染候选

**Files:** 候选`src/element_model.cpp`、必要私有图片渲染文件及直接生命周期调用者；候选`CMakeLists.txt`/`build.ps1`接线；`tests/image_center_expected.json`、`tools/compare_image_center.py`、直接受影响的ListView图片fixture/比较器/测试；`docs/EVIDENCE-XIMAGE-RENDERER.md`。

**Inputs:** 根当前402导出候选；`.scratch/repair-20261204/image-center/`完整参考实现、candidate-comparison与包证据；`image-tile-formula/native.cpp`、`native_d2d.cpp`及其零差异比较；现有`src/images/native_pixels.*`与`src/init.cpp`资源模式（以实际文件为准）。

**Contract owner:** 实现者定义最小私有渲染接口并完成所有直接调用者，不让其他写者猜接口。保持现有公开头、入口数量和导出序号。

- [x] 将当前候选在参考实现完整RGB严格比较下的差异保存为RED；复用已有固定参考实现和居中探针，不重新遍历已查明合同。
- [x] 实现对应native采样与DPI/clip转换；以具体反例指导坐标或资源修正，不加猜测性兼容层。
- [x] 使两后端各34个居中场景完整RGB、完整几何、状态、refs与native寿命通过；实际差异归零后再移除比较器中的renderer-pending接受分支。
- [x] 对受影响ListView图片模板的所有参考实现/候选记录更新有效断言；透明度和外层clip至少各一个真实回归，保留参考实现真实值。
- [x] 运行受影响CTest、实际候选公开头/LIB新编四进程、动态卸载和重复绘制资源检查；检查关键实际BMP。
- [x] 返回`report.md/json`、`changed-files.json`、可读diff、命令/证据、verified/unverified、真实环境清单和根整合说明。候选catalog保持347/402/55，不生成根正式覆盖。

## Task 2: 整合与正式包

- [x] 主会话检查实际diff和图像；一个独立审查者审完整候选及证据，具体修复归实现者。
- [x] 顺序采用改动，运行一次新根公共Release及其实际dist新编消费者，核对347/402/55和原ordinal不变。
- [x] 保存恢复检查点和验收记录，刷新受影响正式文档中的144DPI缺口描述；准确保留尚未实现的绘图模式和其余全库任务。
- [ ] 接续`SetDrawType/GetDrawType/IsStretch/IsAdaptive/IsTile/SetDrawTypeAdaptive`的完整renderer批次。

2026-12-06：自然尺寸批次正式接受，94公共步骤/121CTest，详见[渲染报告](../../VERIFICATION-347-RENDERER.md)。六模式仍为后继待办。
