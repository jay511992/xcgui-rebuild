# 未公开 ABI 小批次验收

后继批次从 `docs/superpowers/evidence/2026-12-02-function-repair-plan/remaining-functions.csv` 中选择依赖闭合的小批，只把其中 `abi_gate=x64_evidence_before_code` 的名称写入 UTF-8 names 文件。已有 SDK 声明的接口继续使用原有流程。

例如，从项目根检查本次窗口偏移 getter：

```powershell
& 'C:\Program Files\Python314\python.exe' -B -X utf8 'tools/check_pending_abi.py' --contracts 'docs/pending-abi-contracts.json' --names 'docs/abi-batches/getoffsetwnd.names.txt'
exit $LASTEXITCODE
```

当前 `XDraw_GetOffsetWnd` 证据未闭合，此命令应输出逐名 FAIL、`REPORT` JSON，并返回 1。下游必须同时检查退出码为 0 和 REPORT 的 `failed=[]`，确认 `passed` 恰好等于本批全部名称，才能开始这些未公开接口的实现。单个 PASS 不能覆盖同批其他失败，空名单也不能跳过门禁。保留 names、contracts、证据文件和 CLI 输出供接入审视使用。

## 可核定的记录需要什么

每个参数和返回值都要关联参考指令证据；返回与完整参数清单还要关联所选函数的实际调用方。证据包含文件 SHA256、精确行号、指令字节、映像基址、RVA 和文件偏移。参数明确方向、所有权、可空性和输出宽度；浮点、栈、this/hidden 参数必须计入清单。64 位输出指针和 32 位被写入值是两个独立事实。

实际项目 CLI 使用文档中的 `target.target_binary_path` 与固定 `target_binary_digest` 校验原 PE，再逐名校验导出名、`original_ordinal`、`entry_rva` 和入口证据的映像身份。参考版本本由固定 SHA256 确定；`original_version` 是说明标签。不能用另一版本相同名字或相同 RVA 的证据替换目标。

`validate_contract(record, project_root)` 保留通用记录校验接口；不含 `target` 的合成文档仍可用于门禁测试。实际 XCGUI 批次始终使用带固定目标的 `docs/pending-abi-contracts.json`。合成测试 PASS 不计入 ABI 核定数。

现有 schema 支持同一认证映像内的 E8/E9 直接调用或尾跳。若找到外部 IAT、GetProcAddress 调用方或版本明确的权威声明，应先保存真实输入，再添加有对应负例的证据绑定方式；当前不会把这些资料自动当作已支持证明。不得为了放行当前记录降低调用目标校验。

## GetOffsetWnd 当前依赖

参考实现 `<reference-version>` 的 `XDraw_GetOffsetWnd` 为 ordinal 578 / RVA `0x77560`。已证实两个输出各写 4 字节，来自 canvas `+0x60/+0x64`。相邻的 SDK `void XDraw_GetOffset` 同样在返回时留下 EAX，因此这不能判定 GetOffsetWnd 的返回类型。

仍需对应目标版本的实际 getter 调用方、带类型的匹配调试符号或权威声明，以判定返回类型、输出值符号性及完整参数清单。调用方只忽略 EAX 也不足以证明 `void`。本机调查见 [证据记录](superpowers/evidence/2026-12-03-getoffsetwnd/investigation.md)。该次调查核定 0/236；本记录继续保持 `return_type=null`，选取 GetOffsetWnd 的真实门禁仍预期失败。

## ImgFrame_Attach ABI 已核定，入口候选验收通过

`docs/abi-batches/image-frame-attach.names.txt` 只选择 `ImgFrame_Attach`。本批门禁返回0，`failed=[]`、`passed=["ImgFrame_Attach"]`。固定目标版本<reference-version>，ordinal22、RVA0xf6340，声明为 `void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image)`。

`docs/abi-evidence/image-frame-attach/entry.txt` 保留完整49条指令；`caller-XBkObj_SetImage.txt` 绑定 SDK 返回void的调用方及其直接尾跳。RCX是调用者可读写8字节槽，RDX是借用frame，成功附加增加一份引用。完整参考64位值用于比较和存储，低32位用于注册表查找；先释放旧值，再清槽、验证并附加新值。指针拼写是本项目公头接口选择。NULL或不可写槽不属于可调用前提。

本批使ABI队列核定数为1/236，未核定235；原GetOffsetWnd未决记录保留。ABI证据、运行状态与逐入口验收见 [ImgFrame_Attach证据](EVIDENCE-IMAGE-FRAME-ATTACH.md)。ABI PASS不授予implemented状态。

同版最终参考实现62项、候选62项、fresh dynamic/linked实际包124项及27项受影响CTest均已通过。候选台账为371/426/55/349；参考实现期望逐项绑定 `original-r4`。正式根状态由主采用和公共Release确定。

## 核定后进入实现验收

ABI 核定与 implemented 分开记录。ABI PASS 后，批次仍需独立实现、准确导出、逐 API 实际调用、可观察结果、回归和正式包验收，完成这些条件后才能晋升正式implemented台账。公头和catalog中的导出可用状态与待行为状态分别记录；ABI工具测试不增加正式动态库完成数。本文建立时的正式226项包含另行验收的三个消息、两个计时器和三个窗口状态SDK接口，当时未公开ABI为0/236；后续正式数量以同一候选的公共Release收据与生成台账为准。

现有 `xcgui_tool_contract_tests` 已通过 `unittest discover -p test_*.py` 发现此门禁测试。门禁自身改动只需保留有针对性的 RED/GREEN 与本机 CLI smoke；后续实现按其所在批次执行公共验收。
