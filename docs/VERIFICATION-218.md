# 218 项正式公共包验收 · 2026-12-03

当前正式交付 **218/2006（10.87%），剩余1788**。Task1–5已完成；本批增加 `XDraw_FillRectColor` / `XDraw_FillRectColorF`，W01四个入口全部验收。公共Release 46/46步骤、CTest 41/41通过，参考实现对照集合196。218项原序号全部匹配；严格全库门禁仍退出1，缺少1788项。

正式覆盖216→218，剩余1790→1788，参考实现对照集合194→196。交付目录为 `dist/x64/`，动态库、LIB和helper测试来自同一次公共构建。上一批结果见[216项报告](VERIFICATION-216.md)。

两个颜色入口保留SDK三参数签名和原ordinal539/540。实现共享内部画刷转换与画布锁；参考实现指令和实际像素共同确认：颜色填充使用未减0.5的坐标，反向矩形在改变画刷前返回，零宽／零高仍改变后续绘图使用的颜色。

参考实现与正式包分别执行26个场景，每个入口各13次调用、每侧414项检查。29条观测和182份完整产物、共2,131,584字节一致；同时覆盖alpha255/128/0、透明标志、RGB通道、偏移、RECTF小数边界、反向／零边长，以及后续普通FillRect的持久画刷状态。

正偏移`{3,4}`在`[9,25)×[12,26)`改变224像素；灰底上红色alpha128的BGRA为`{64,64,192,255}`。透明标志把alpha255调为254，实机混合结果为`{1,1,255,255}`。完整输入和两侧护栏保持不变，调用者HDC状态、所有权和实际释放通过检查。

颜色资源检查在同步通知初始化和首次原生栅格初始化后建立基线；参考实现与原生GDI+均观察到首次填充保留一个GDI对象。此后26个场景仍要求资源计数严格相等。该对象的身份、最终释放时点，以及最后一个GDI+ token结束后是否回到首次初始化前的绝对资源基线，尚未测量。既有测试验证了默认启动路径、九轮真实动态库卸载和首次循环之后的资源稳定；完整冷启动到最终退出的绝对资源归零仍需相应边界证据。

| 公共验收 | 结果 |
|---|---:|
| Release步骤 | 46/46 |
| CTest | 41/41 |
| 已交付名称／原ordinal差异 | 218／0 |
| 导出base／槽位／零洞 | 36／1935／1717 |
| 严格全库门禁 | exit1，缺1788 |

GDI通知初始化fixture、坐标入口、既有绘图、字体、DPI、动画、真实动态库卸载和旧回归均通过同一次公共入口。源码与正式包检查点保存在本轮 `accepted-checkpoint/`。

```text
UNMET final PE: names=218/2006; slots=1935/2006; missing=1788; extra=0; export-ordinal mismatches=0
UNMET final behavior ledger: remaining=1788
Missing examples: BkObject_CalcClientRect_, BkObject_DrawObject, BkObject_GetGradient_Data, CSS_ObjectStyleToInt, CSS_ObjectStyleToString, CSS_ObjectTypeToInt, CSS_ObjectTypeToString, Draw_BeginDraw
```

实际动态库 SHA256：`991a5f569971d13e485f08067e629fbde454e713a631c1755d6e2dacdb2cb264`；匹配LIB：`82e2deb9be6232910eda7a297b94a9e7c99aa30d23ecf4a6340618b792949518`。

证据：[实现与参考实现合同](../.scratch/repair-20261203/task5/task-5-report.md)、[独立审查](../.scratch/repair-20261203/task5-review/review.md)、[验收记录](../.scratch/repair-20261203/release-218-fill-color/receipt.json)、[公共步骤](../.scratch/repair-20261203/release-218-fill-color/xcgui-acceptance-steps.json)、[实际日志](../.scratch/repair-20261203/release-218-fill-color/public-release.stdout.log)、[产物清单](../.scratch/repair-20261203/release-218-fill-color/artifacts.json)。

已验证：两颜色入口的SDK三参数签名、原序号、实际调用、完整像素、输入护栏、画刷状态副作用、caller所有权，以及正式218子集的公共回归和实际包。

未验证：上述首次原生栅格GDI对象的最终释放，W06非96 paint画布、真实D2D render target、活画布直接XExit、任意caller-HDC并发、参考实现非法handle/pointer致命分支、其他Windows版本，以及其余1788项行为、完整2006槽位和36组共享地址关系。

实机验收清单：

- [x] Windows x64 Release实际构建与全部CTest通过。
- [x] 参考实现与实现隔离进程执行两颜色入口，完整缓冲与颜色序列状态一致。
- [x] 正式dist执行coords／fill-color、GDI回归与九轮实际动态库卸载。
- [x] 名称、原序号、ABI、覆盖台账和保护检查通过。
- [ ] 首次原生栅格对象最终释放及初始化前后绝对资源归零；若后续验收要求此保证，再补该边界证据。
- [ ] W06及其余后续波次、完整2006／36别名关系验收。

下一项为Task6未公开ABI证据闭合：先解决GetOffsetWnd返回及调用方证据，仍0/236项获准。
