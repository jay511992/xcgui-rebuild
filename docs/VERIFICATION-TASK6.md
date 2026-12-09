# Task6：门禁已验收，GetOffsetWnd 返回 ABI 待核定

2026-12-03，Task6完成 **4/5步骤**。目标绑定修正与后继小批流程通过独立审查；`XDraw_GetOffsetWnd` 的返回类型、输出符号性和完整参数清单仍缺决定性证据，Step4未验收。未公开ABI核定 **0/236**，Task6接收时正式交付为218/2006；后续SDK消息、计时器及窗口状态小批已独立交付[226/2006](VERIFICATION-226.md)。

此前已修复实际门禁缺陷：旧CLI忽略合同中的目标动态库，一个有效证据记录改成不存在的导出名仍会通过。现在会校验目标动态库身份，并把选中记录的名称、原ordinal、入口RVA和证据映像绑定到真实PE导出。相同改名输入由旧版退出0变为修正版退出1。原有无target通用校验与按小批选择的用法继续可用。

该修正的聚焦测试 **44/44** 通过，归档补查复用同一门禁候选的结果。修正前基线为40项，新增4项目标绑定测试；历史34项之外的6项已在基线中。[实机命令与退出码](../.scratch/repair-20261203/task6/final-acceptance.json) · [测试差额](../.scratch/repair-20261203/task6/test-count-delta.json) · [独立审查](../.scratch/repair-20261203/task6-review/review.md)。

已验证：指定参考实现<reference-version>的getter为ordinal578、RVA `0x77560`；8项参考证据与机器字节绑定通过。两个64位输出指针各写入32位值，来自canvas `+0x60/+0x64`。已有setter调用方能说明字段来源。相邻SDK声明为void的 `XDraw_GetOffset` 同样在退出时留下EAX，因此EAX残值不能决定getter返回类型。

按用户指定的 `<workspace>` 上级项目完成源码、IDE、插件、示例、导入库、PDB、ZIP和工程元数据调查。主体检查包含1,020个PE及26,749个声明/文本文件；追加检查1,727个本地文件、另5个UI工程/头文件、既有143个ZIP中的1,221个遗漏格式成员、60个首层嵌套ZIP中的272个候选成员，并解析686个工程/解决方案XML。代码补全声明追到v3.3.9 / 2024-07-30的旧SDK，其中只有 `XDraw_GetOffset`。已读取范围内未发现真实getter调用方或权威类型声明。[完整调查与逐项索引](superpowers/evidence/2026-12-03-getoffsetwnd/investigation.md)。

剩余归档已读取：本机Rime附带的7-Zip24.05可处理旧tar路径读取失败的RAR/7z。原清单的15个归档、5个已知内层归档及7个新发现内层归档，共27条来源路径链，list/extract均退出0，剩余未读0。实际读取384个相关成员、298,187,723字节，逐项大小与清单一致；字节数累计包含内层归档容器及其展开内容。其余56个目录项、162个图像/媒体/驱动目录资产项有明确分类。76个PE的普通及延迟导入中仅2个示例EXE导入XCGUI，均无getter名称或XCGUI ordinal导入。选中成员未找到getter声明或真实调用方。[读取实测](../.scratch/repair-20261203/task6-archives/reader-smoke.json) · [完整覆盖与当前CLI验收](../.scratch/repair-20261203/task6-archives/acceptance.json) · [归档清单及结果](../.scratch/repair-20261203/task6-archives/archive-summary.json)。

未验证：GetOffsetWnd公开返回ABI、输出值符号性与完整源级参数清单。`.e/.ec` 等二进制仅搜索参考名称，未作语义解码；编码后的动态调用与未提供的外部工程仍未排除。已列入本轮清单的内层归档均已消费，原[未读输入清单](../.scratch/repair-20261203/task6/unread-inputs.json)现用于核对旧缺口，不再表示当前读取失败。

实机验收清单：

- [x] 安装的Python3.14执行44项聚焦测试，退出0。
- [x] 当前CLI处理完整模拟合同，退出0；仅证明工具正例。
- [x] 同一改名合同在旧版被误放行，修正版正确拒绝。
- [x] 归档补查后，本机Python3.14再次运行当前CLI检查真实GetOffsetWnd名单，退出1、`passed=[]`，正确拒绝未核定合同。
- [x] 8项真实证据完整性与参考实现578 / `0x77560`身份检查通过。
- [x] 236项唯一名称、各波计数与W14单项名单核对通过；[后继小批入口](pending-abi-usage.md)已采用。
- [x] 已安装7-Zip真实读取原失败RAR/7z，全部27条归档路径链完成列目录和选中内容读取。
- [x] 602个清单项核对为384个已读成员、56个目录、162个明确排除资产；7个新发现内层归档全部检查。
- [ ] GetOffsetWnd真实合同通过门禁；依赖绑定目标版本的权威声明、带类型符号或足以消除歧义的实际调用方。

独立审查接收门禁和工作流，未发现需返修问题。随后补充的上级项目调查没有新增类型证据；工具、测试和合同schema与审查候选一致，补充内容仅涉及调查及分析注记，同候选运行结果继续适用。[候选一致性记录](../.scratch/repair-20261203/task6/freeze-review-check.json)。

归档补查另经[独立审查](../.scratch/repair-20261203/task6-archives-review/review.md)，归档覆盖PASS、findings为空，已接收。审查逐项核对原20输入、27份参考目录、384个保留成员、7个新内层归档及162个排除项，并确认最终文档差异与实机记录一致；ABI结论仍为UNRESOLVED，Task6整体未完成。

下一步由参考实现提供方/真实消费者提供能绑定参考实现<reference-version>的权威声明、带类型调试符号，或能消除类型歧义的实际getter调用方。ABI分析者据此核定返回和全参数；如为外部IAT或动态调用证据，补足其目标绑定及相应负例，再使真实selected CLI退出0，才能接收Step4。当前资料不足以在void和整数返回之间作可靠选择。

[总计划](superpowers/plans/2026-12-02-full-function-repair.md) · [当前进度](PROGRESS.md) · [小批使用方式](pending-abi-usage.md)。
