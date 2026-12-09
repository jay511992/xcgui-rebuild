# 214 项原ordinal公共验收 · 2026-12-03

Task3已完成：公共Release 42/42步骤、CTest 39/39通过，实际214个命名入口按原ordinal加载零差异、真实卸载成功。导出base36、1935槽位、1721个零洞；正式数仍214、剩余1792，全库门禁exit1。GDI初始化竞态已完成因果修正，严格资源检查通过。

[本次receipt](../.scratch/repair-20261203/release-214-ordinals/receipt.json) · [步骤与参考退出码](../.scratch/repair-20261203/release-214-ordinals/xcgui-acceptance-steps.json) · [完整包清单](../.scratch/repair-20261203/release-214-ordinals/artifacts.json)。后续Task4已正式增加两个坐标入口，当前发布与已验证／未验证范围见[216项报告](VERIFICATION-216.md)。下面保留首次214发布的参考结果。

## 2026-12-02 首次214验收（历史参考结果）

当前正式包已验收214/2006，剩余1792。本轮收口已有17个GDI+候选。原ordinal修复属于下一批，本报告中的全库失败保持参考结果。

公共build.ps1 Release的41个步骤全部退出0，CTest 37/37通过；冻结输入前后SHA256一致。独立审查见[报告](../.scratch/repair-20261202/task-1/gdiplus-review.md)和[机器门禁](../.scratch/repair-20261202/task-1/gdiplus-review.json)。

正式包名称集合与214项accepted API准确一致，ABI为202项SDK声明加12项静态证据；17个GDI+导出均被实际调用，隔离参考实现/实现/native/正式包共5558次完整缓冲比较和16次focused D2D比较，像素差异0。对照集合192个唯一导出。

从dist实际运行normal GDI+以及动态卸载EXE；九轮LoadLibraryExW/FreeLibrary确认模块消失、caller HDC/DIB仍可用，未加载参考实现。参考实现仅由独立SHA256门禁后的进程加载。保护与recovery检查通过，恢复树/SDK/旧测试字节不变。

严格全库门禁实际退出1：

```text
UNMET final PE: names=214/2006; slots=214/2006; missing=1792; extra=0; export-ordinal mismatches=214
UNMET final behavior ledger: remaining=1792
Missing examples: BkObject_CalcClientRect_, BkObject_DrawObject, BkObject_GetGradient_Data, CSS_ObjectStyleToInt, CSS_ObjectStyleToString, CSS_ObjectTypeToInt, CSS_ObjectTypeToString, Draw_BeginDraw
Ordinal examples: XAnimaGroup_AddItem(1 != 202), XAnimaGroup_Create(2 != 203), XAnimaItem_EnableAutoDestroy(3 != 204), XAnimaItem_EnableCompleteRelease(4 != 205), XAnimaItem_GetUserData(5 != 206)
```

实际动态库 SHA256：`026cb78e03bf2e4748eb17f776849d79d1424e5cea28cda9ecf91e40c4b7f4c5`；匹配LIB：`3983e2508253964a5cacdc07660d8a619bbde3a65ab14ba8b44236f834cb7c33`。逐件清单见[artifacts.json](../.scratch/repair-20261202/release-214-accepted-2/artifacts.json)，公共命令和退出码见[steps](../.scratch/repair-20261202/release-214-accepted-2/xcgui-acceptance-steps.json)，[构建摘要](../.scratch/repair-20261202/release-214-accepted-2/summary.json)和[receipt](../.scratch/repair-20261202/task-2/receipt.json)。

首次公共运行在旧GDI lifecycle精确资源等值断言失败，实际delta=-2；随后同一正式包与已验收候选包的两次独立进程复现均为6732/0、delta=0。保留[首次日志](../.scratch/repair-20261202/release-214-accepted/public-release.stdout.log)及[诊断结果](../.scratch/repair-20261202/evidence/gdi-diagnostic.json)。未放宽测试、未修改源码，进行了一次新的公共验收；首次瞬时下降的具体GDI缓存来源仍未证实。

已验证：214项正式子集、17个GDI+实际调用及整缓冲、旧GDI/DPI/字体/动画等回归、真实卸载、独立参考实现对照、ABI/PE/coverage、输入保护。

未验证：原ordinal兼容（下一Task3）、活画布直接XExit、真实D2D render target、caller-HDC并发、其他Windows/GDI+版本，以及剩余1792项。不能用该子集替代参考实现。

真环境验收清单：

- [x] Windows x64上通过公共Release实际编译、复制并核对dist字节。
- [x] 实际dist加载、17项逐API绘制调用、全部旧回归与CTest通过。
- [x] 独立参考实现/native完整BGRA比较零差异；正常程序无参考实现依赖。
- [x] 九轮模块真实卸载，caller资源继续可用，保护门禁通过。
- [ ] 原ordinal、完整2006槽位和36组别名兼容。
- [ ] 可见UI、所有资源/事件/渲染波次以及其他OS验收。
