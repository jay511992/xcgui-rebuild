# 216 项正式公共包验收 · 2026-12-03

当前正式交付 **216/2006（10.77%），剩余1790**。Task3原ordinal修复、GDI回归修正和Task4坐标入口均已完成公共验收；本批公共Release 44/44步骤、CTest 40/40通过，参考实现对照集合194。216项原序号全部匹配；严格全库门禁仍退出1，缺少1790项。

本轮先验收214项原ordinal，再整合 `XDraw_ConvRect` / `XDraw_ConvXY` 两项，正式覆盖214→216、剩余1792→1790、参考实现对照集合192→194。实际交付位于 `dist/x64/`，新增 `xcgui_draw_helpers_test.exe`；动态库与LIB来自同一次公共构建。

| 验收 | Task3：214项原序号 | Task4：216项坐标辅助 |
|---|---:|---:|
| 公共Release步骤 | 42/42 | 44/44 |
| CTest | 39/39 | 40/40 |
| 命名导出／原ordinal差异 | 214／0 | 216／0 |
| 导出base／槽位／零洞 | 36／1935／1721 | 36／1935／1719 |
| 严格全库门禁 | exit1，缺1792 | exit1，缺1790 |

GDI回归的可控复现确认：后台通知初始化临时持有的调色板与窗口DC在旧基线之后释放，计数9→7。测试先用独立token同步完成通知初始化，再运行库自身Init/Exit；32轮资源计数仍要求精确相等。+1泄漏、-1变化及对象幸存负例均失败；公共包GDI检查6734、参考实现6800，937条观测一致。[根因与回归](../.scratch/repair-20261203/gdi-fix/report.md)；[独立审查](../.scratch/repair-20261203/gdi-review/review.md)。

Task4资源测试也因同一竞态出现7→5，并用同样的同步初始化修正。修正后21次canvas／GDI／process资源检查全部严格相等，参考实现123检查、实现130检查通过。[Task4回归证据](../.scratch/repair-20261203/task4-gdi-fix/report.md)；[增量独立审查](../.scratch/repair-20261203/task4-gdi-review/review.md)。

两处资源计数测试都在通知初始化完成后测量。默认冷启动仍由画布核、GDI+和实际卸载测试覆盖；这两处测试不单独证明库是进程中首个／最后一个GDI+使用者的生命周期。

两个坐标入口保持SDK的void签名及原序号487/488：ConvRect修改调用方可写RECT backing，ConvXY接收按值坐标。参考实现／实现各实际调用每个入口10次；13条观测、63份完整产物、377952字节比较零差异，覆盖INT32边界、双侧护栏、像素／状态保持和调用方资源释放。范围为caller-HDC、DPI96；真实非96 paint画布属于W06。[逐项证据](EVIDENCE-XDRAW-HELPERS.md)；[独立审查](../.scratch/repair-20261203/task4-review/review.md)。

现有GDI+四方完整缓冲比较5558次、focused D2D比较16次，差异0；九轮实际动态库加载／卸载通过。旧265／2786、DPI、字体、动画等回归、ABI、PE、coverage及参考实现／恢复树保护均通过公共入口。

```text
UNMET final PE: names=216/2006; slots=1935/2006; missing=1790; extra=0; export-ordinal mismatches=0
UNMET final behavior ledger: remaining=1790
Missing examples: BkObject_CalcClientRect_, BkObject_DrawObject, BkObject_GetGradient_Data, CSS_ObjectStyleToInt, CSS_ObjectStyleToString, CSS_ObjectTypeToInt, CSS_ObjectTypeToString, Draw_BeginDraw
```

实际动态库 SHA256：`b795775caace8a33a7c2bd9df0196c95f12e24858db837e8e148ef8335d01f17`；匹配LIB：`78876ddabf5fa2802e4338bb44754c0b6ebb840727bc0c9e31d007bd92f6e4b2`。正式产物与对应源码检查点保存在该次验收目录的 `accepted-checkpoint/`。

参考证据：[Task3 receipt](../.scratch/repair-20261203/release-214-ordinals/receipt.json)、[Task4 receipt](../.scratch/repair-20261203/release-216-helpers/receipt.json)、[公共步骤与退出码](../.scratch/repair-20261203/release-216-helpers/xcgui-acceptance-steps.json)、[完整日志](../.scratch/repair-20261203/release-216-helpers/public-release.stdout.log)、[产物清单](../.scratch/repair-20261203/release-216-helpers/artifacts.json)、[坐标比较](../.scratch/repair-20261203/release-216-helpers/draw-helpers-comparison/comparison.json)。

已验证：正式216子集的名称／原序号、两新增入口实际调用与整缓冲、严格GDI资源检查、旧回归、真实卸载和隔离参考实现对照。

未验证：W06非96 paint画布、活画布直接XExit、真实D2D render target、任意caller-HDC并发、其他Windows版本，以及剩余1790项行为、2006完整槽位和36组共享地址关系。

真环境验收清单：

- [x] Windows x64公共Release实际构建，动态库／LIB／测试复制到dist并核对。
- [x] dist实际坐标helper、GDI、原序号动态加载测试通过；参考实现保持独立进程。
- [x] RECT／XY护栏、全像素、caller所有权和全部CTest通过。
- [x] 九轮真实卸载、默认初始化与旧回归通过。
- [ ] W06及其他后续波次、完整2006／36别名关系验收。

下一批为Task5的 `XDraw_FillRectColor` / `XDraw_FillRectColorF`，按现有计划先核定颜色参数和brush副作用，再实施与验收。
