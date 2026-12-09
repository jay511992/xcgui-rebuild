# XCGUI 接口进度

当前验收基线覆盖 **374 / 2,006** 个目标入口，还有 **1,632** 项待完成。

| 状态 | 入口数 |
|---|---:|
| 已通过行为验收 | 374 |
| 已导出，行为待补 | 55 |
| 尚未导出 | 1,577 |

最近一次验收新增 `XFont_CreateFromFile`、`XFont_CreateFromMem` 和 `XFont_CreateFromRes`，并修正 `XFont_CreateFromFont` 的克隆行为。支持的来源、所有权和后端限制见[私有字体验收报告](VERIFICATION-374.md)。

42 个非 ZIP 的 SVG 入口仍在验证中，未计入上述 374 项。已导出的 55 项待补行为涉及 ListView 及其控件支撑接口、Table 绑定与销毁。逐项状态见[接口清单](../tools/api_coverage.csv)，阶段与家族汇总见[覆盖台账](COVERAGE.md)。
