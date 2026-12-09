# 图片源与图片帧：24 个参考像素接口

本增量实现 BGRA 参考数据的图片源和图片帧，以及尺寸、原生指针、共享修改和引用生命周期。源的 type/base 为 82，帧为 88；内部 Kind 分别为 9、10。没有图片绘制、缩放、裁剪或文件解码状态混入这一计数。

## 像素和所有权

`XImgSrc_LoadFromData(data, width, height)` 复制紧密排列的 `width * height * 4` 字节 BGRA。调用成功后调用者可立即释放输入。GDI+ 后端拥有真实 `Gdiplus::Bitmap`，像素格式为 `PixelFormat32bppARGB`，透明像素的参考 RGB 仍保留。D2D 后端使用现有 WIC factory 创建 BGRA `IWICBitmap`，再创建真实 `IWICFormatConverter` 转成 `GUID_WICPixelFormat32bppPBGRA`。不在产品 SDK 中引入 COM 头或改动 `POINTF`。

源和帧的初始 refcount 均为 0，autoDestroy 默认为 TRUE。`XImage_LoadSrc` 创建独立帧并持有源 +1；多帧共享同一个源。帧 AddRef 只改变帧计数，不重复持源。帧 Destroy 或 Release 导致销毁时只释放源一次。Release 先减一，autoDestroy 启用且结果小于 1 时销毁；禁用后负计数仍可访问。重新启用 autoDestroy 不立即销毁，后续 Release 才触发。显式 Destroy 忽略自身引用计数。

`ModifyData` 先完成新的原生对象，再替换同一源中的像素对象；所有共享帧立即看到新尺寸和像素。NULL 和非正尺寸返回 FALSE，保留旧对象指针、像素、尺寸、句柄和引用数。原生指针是借用值；成功修改或销毁后旧 GDI+ 指针失效。WIC 消费者可按 COM 规则 AddRef 保留旧对象，之后负责 Release。跨 `XExitXCGUI` 保留 COM 接口时，消费者还需维持自己的 COM apartment。

`XImage_LoadFromData` 创建一帧一源，帧 refs=0，源 refs=1。`XImage_LoadSrc(NULL)` 返回 NULL；参考实现对非空但无效的源句柄创建空帧，源为 NULL、宽高为 0，候选保持该行为。

帧注册成功后才提交源引用。`XImage_LoadSrc` 发布失败不会改变调用者源的句柄、refs 或 native 对象；`XImage_LoadFromData` 若不能发布帧，会销毁本次私有创建的源。正常 Release 的 autoDestroy 规则不能用作恢复调用者 refs0 源的失败回滚。

## 共享注册表容量与首轮审查修复

1000 是初始槽位数，不是上限。参考实现 `sub_180026510` 会扩容；新的真实 动态库 回归在 GDI+、D2D 均创建到 1001、2001、4001 个 live 对象，原有源/帧句柄、type/base、refs 与原生像素在扩容后保持有效，注销高低槽位后继续分配，并在全部清理后真正卸载、重载三轮。`RegisterObject/LookupObject/UnregisterObject/ForEachObject` 已统一使用动态容量，现有注册表函数签名与 Kind 值保持原合同。

实现用指针向量按需增长，内存失败返回 0 并保留原槽位与 live count。`tests/registry_growth_test.cpp` 在真实注册表分配时注入一次 `bad_alloc`，验证恢复后再次扩容以及 ForEach 遍历 4001 个对象和提前终止；9009 项检查通过。`tests/image_publication_failure_test.cpp` 在测试专用链接边界分别注入注册返回 0 和 `bad_alloc`，使用真实产品源码及 GDI+/WIC 对象验证 refs=0/2/-2 的调用者源失败不变、私有源清理和后续成功恢复，91 项检查通过。此测试没有给产品 动态库 增加测试入口。

本轮证据位于 `.scratch/repair-20261204/images/repair/evidence/`：`red-live-dist`、`red-registry-allocation`、`red-publication-rollback` 均先观察到预期失败；对应 GREEN 及 `original-growth-*`、`package-growth-*` 通过。容量参考实现/候选观察一致，每个包后端有 24472 项检查；测试验证句柄存活、注销和容量复用，不要求分配器返回与参考实现相同的已回收句柄编号。

`tests/anima_lifecycle_test.cpp` 中原有“1000 槽必耗尽”断言也已改为真实创建 2001 个分组对象、核对计数和高低句柄类型。其余直接消费者仍通过现有 registry 接口使用对象；窗口查找所依赖的 ForEach 高槽覆盖由注册表测试验证。

## 图片比较器要求完整记录

每个 backend/mode 必须包含唯一的 `EXPORTS|present=24|missing=0` 和完整、无重复的已知 OBS 集合，值须满足固定参考实现合同，包括实际 BGRA/PBGRA 像素。正常模式最后恰有一个完整 `RESULT=PASS checks=<正整数> failures=0`，stderr 必须为空。`destroyed-source` 必须以唯一 before 检查点结束，不能有 after 或任何普通 verdict。

`tests/test_image_data_oracle.py` 用保存的 12 份真实日志做损坏输入测试：先 RED（9 组测试、16 个失败子例），修复后 9 组通过；覆盖零/负/非整数 checks、失败或残缺/重复 verdict、两端同缺像素、全部观察缺失、重复/未知 key、像素漂移、错误 backend、缺 exports、进程错误和 fatal 检查点损坏。成功比较仍保留原有 `comparison.json` 六项列表格式。本轮真实双进程比较仍为 48 项完整观察匹配。

## 参考实现显式销毁的边界

参考实现 `XImgSrc_Destroy` 会立刻销毁仍被帧引用的源，帧不被销毁，也仍返回原来的源句柄。随后销毁这个帧会进入 `XImgSrc_Release` 的无效句柄错误路径。独立参考实现 probe 关闭错误框后验证进程以 0 退出且无法返回到调用后的检查点；候选沿用现有 `XDebug_Print(2, ...)` 错误出口。调用者必须在最后一个使用者结束后才能显式 Destroy 源。

## 首次图片候选证据（已复用）

参考实现静态来源记录在 `.scratch/repair-20261204/images/api-selection.json`，逐项包含参考 SDK 返回类型、参数、ordinal、VA 和恢复文件。实现参照 `efca0/efe60/ee7e0/f0f50` 的像素构造替换以及 `f0840/f12f0/f05b0/f60b0` 的引用释放关系。此前 `.scratch/repair-20261204/image-contract/REPORT.md` 的 GDI+/D2D 实验作为既有合同使用。

首次候选证据位于 `.scratch/repair-20261204/images/evidence/`：

- `dist-red-24.stdout.log`：首次实现前 dist 的 24 个图片入口全部缺失，probe 返回预期的 3。
- `paired/comparison.json`：GDI+、D2D 共 48 项参考实现/候选观察相同，正常数据用例还执行 161/162 个候选检查、169/170 个含 SHA 门禁的参考实现检查。
- `candidate-*-resources-large.stdout.log`：每后端 2,000 次 256×256 创建、256×128 共享替换与连续释放，实际大图像素读回、XC 槽位、GDI/OS 句柄及热身后私有内存有界。
- `targeted-ctest.stdout.log`：19/19 图片、对象、字体、GDI+/GDI、XML、初始化及适配器数据回归通过。额外 `consumer-target-ctest.stdout.log` 为 2/2 公共头/导入库消费者测试。
- `package-*-consumer.stdout.log`：scoped 包头文件和 LIB 在另一个 CMake 工程重新编译的消费者分别通过 122/123 个检查；`package-*-dynamic.stdout.log` 再从包路径动态加载。
- `package-*-unload.stdout.log`：每后端 18 次真正卸载并重载（9 次热身、9 次计量）；模块确实消失，下一次载入注册表归零；持有独立 COM 引用的 WIC 在库卸载后仍能读像素，最终 Release 返回 0。
- `pe-check.json`：精确 ordinal、x64、无转发、无参考实现导入；动态测试不静态导入实现动态库。参考实现仅由绝对路径且 SHA256 门禁的独立 probe 加载。

测试的输入是非对称 3×2 BGRA：`ff123456,8000ff00,400000ff,00112233,ffffa500,80402010`；D2D 期望 PBGRA：`ff123456,80008000,40000040,00000000,ffffa500,80201008`。输入区置为只读、末尾紧邻不可访问页，调用后立即 VirtualFree；这同时检测写入、越界读取和借用输入。

初次 D2D 卸载测试在第二次加载后取内存基线，有一次在第八次加载触发 4 MiB 增长上限。18 次无图片核心对照与有图片对照均显示早期 Windows D2D 运行时内存继续增长、随后进入平台，详见 `diagnostic-d2d-core.stdout.log` / `diagnostic-d2d-images.stdout.log`。最终测试改为 9 次热身再计量 9 次，保留 4 MiB 上限及每轮真实卸载/引用检查。图片分配本身另由大图循环的内存断言覆盖；初始失败保存在 `evidence/history/package-d2d-unload.*.0.log`。

## 卸载内存测量更新（355公共包）

上述首次候选的PrivateUsage上限是历史结果。355公共r2的纯系统D3D11对照在不加载本库时也能突破该上限；当前卸载测试保留18轮、9次预热和全部引用/句柄/真实卸载检查，将4MiB增长上限改为约束HeapWalk统计的活跃堆分配。PrivateUsage和空闲堆仅记录诊断，不再宣称进程总commit有界；直接VirtualAlloc、其他分配器、driver及GPU显存不在该指标覆盖内。实际8MiB产品堆分配和多余WIC引用均触发正式断言失败。大图循环和解码输入循环的原内存门禁不变。见[355验收报告](VERIFICATION-355.md)和[资源修复证据](../.scratch/repair-20261204/image-adaptive-inputs/public-ctest-repair/report.md)。

## 集成与验收边界

公共 299 修复前版本已有 62/62 步骤、58/58 CTest、新编 dist 消费者证据。首轮独立审查指出的 IMG-R1/IMG-R2 修复已落在真实源码，精确修复补丁、测试接入片段和 scoped 包在 `.scratch/repair-20261204/images/repair/`。此次修复不增加 API 数量，scoped 包仍是 299 导出。首次旧 300 快照只作为历史图片合同证据。

修复后的 18 项受影响图片、对象、动画、字体、窗口、适配器和绘图回归通过；真实 scoped 包用包内头/LIB 重编消费者，两后端 122/123 项检查通过，各 18 次真实卸载分别 544/580 项检查通过。公共 CMake/build/包清单接入仍由主会话采用 `repair/targets.cmake` 与 `public-acceptance.ps1.inc`。

已验证同线程正常拥有/释放、参考实现错误出口、真实双后端和 scoped 包路径。并发访问、跨后端切换时保留活图像、未清理图像直接退出/卸载、任意无效地址、超大分配失败、裁剪缩放/显示状态、编码图片输入、真实控件图片绑定和绘制不属于本次已验收行为。

主会话仍需复核修复并刷新公共 Release；原来的 299 公共验收不能冒充修复后包证据。此次 scoped 修复验证已完成，主会话采用后再确认正式 dist 的容量、图片比较器和包消费者路径。
