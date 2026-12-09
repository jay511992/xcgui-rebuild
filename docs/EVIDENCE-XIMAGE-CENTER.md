# 图片居中状态与type63真实消费

本批实现 `XImage_EnableCenter@941` 与 `XImage_IsCenter@952`。每个frame保存默认TRUE的原样BOOL，既有type63模板在每次绘制时读取当前frame：0按picture左上绘制，任意非零值按自然尺寸居中。超出picture的图片按参考实现裁剪。源码位于 `src/images/image_model.cpp` 和 `src/element_model.cpp`，没有新增公共声明。

根公共Release已通过92步骤、118项CTest与实际dist新编消费者，正式覆盖345→347，402导出中55支撑pending继续保留。候选参考证据根为 `.scratch/repair-20261204/image-center/`；本次正式证据见[347报告](VERIFICATION-347.md)。

## 参考实现和候选证明了哪些行为

固定参考实现经既有 `tests/oracle_support.h::digest_file` gate隔离加载。最终参考实现记录是 `evidence/original-gdi-position/` 和 `evidence/original-wic-position/`，各有34个真实HWND截图，分别557/559个观察、52种正调用、118/120个sanity checks。每后端居中setter实际调用34次、getter45次。参考实现进程退出0、handle delta0、实际卸载；WIC native在frame/source和动态库卸载后仍可读取，最终Release0。

- 新frame默认1。同source另建frame仍默认1，主frame保持原值；释放后再建也恢复1。
- BOOL 2和-7原值返回；两者按非零消费，与TRUE保持相同位置。状态变更不改引用、source尺寸或native BGRA。
- 已实例化后仅Redraw即消费最新状态；RefreshItem、换图、换模板、滚动复用/返回和换绑adapter后仍读取当前frame。
- 12×8小图、128×32大图、13×9奇数图片，64×48与65×49目标，96/144DPI矩形完整记录。大图内加定位条纹，能检出奇数目标下错误的一像素源裁剪位置。
- 两后端控件销毁、adapter释放后frame/source refs恢复1,2，最终handle delta0。

无效句柄沿用现有RequireFrame错误路径，本批没有扩大其合法输入集合。既有图片创建/修改NULL、错误source/空frame等合同随图片回归运行；新两项在NULL/错误类型上没有另做终止进程的参考实现实验。

96DPI每后端22场景的完整sample RGB均与参考实现精确一致，无容差。默认小图sample `[17,46,81,94)`，居中bounds `[43,66,55,74)`，关闭后bounds `[17,46,29,54)`。奇数65×49目标+13×9图片居中bounds `[43,66,56,75)`。128×32大图在64×48目标居中可见bounds `[17,54,81,86)`，关闭后为 `[17,46,81,78)`，picture外输入palette为0。

## 144DPI采样差异已修复

后继自然图片渲染已正式接受：两后端各34个居中场景完整RGB和几何均与参考实现一致，原GDI 3890/WIC 4652个144DPI差异像素归零。当前比较器拒绝pending_raster，不再接受旧近似采样。初版差异和参考负结果保留在历史 [347居中报告](VERIFICATION-347.md)；当前包证据见 [渲染验收](VERIFICATION-347-RENDERER.md)。

## 两次RED和最终检查

实际345包动态测试同时输出 `MISSING|XImage_EnableCenter|941` 和 `MISSING|XImage_IsCenter|952`，退出1且真实UNLOAD1。随后只加状态/导出、不改绘制的中间候选被比较器拒绝，证明真实消费是验收条件。记录为 `logs/red-actual345.json` 和 `logs/red-state-only-consumer.json`。

最终受影响CTest为64/64，覆盖图片源/frame/native、复制、adapter、ListView绑定/生命周期/分配回滚、ABI头、402 ordinal和5个新增居中测试。原113 CTest加5项后总注册118项，本轮没有重复跑不受影响的其余54项。

`tools/verify_image_center_package.py` 使用实际候选包公开头及LIB新编动态/linked消费者；GDI/WIC四个进程完整验证34场景，各动态进程真实卸载。linked程序记录UNLOAD0，静态import生命周期没有被冒充为卸载。`evidence/public-package/package-receipt.json` 含所有编译和运行命令/退出码。包PE检查402导出、原ordinal无偏差、无forwarder、无参考实现import；动态消费者无实现库静态import。

比较器拒绝非零进程、stderr、伪/提前/重复PASS、缺失/重复/错误ordinal、OBS和CALL、BOOL2规范化、错误完整矩形/位置、缺失卸载、错误参考实现gate及与stdout不一致的receipt。14个拒错测试通过。每个真实BMP都回读核对nonwhite、bounds、palette与sample RGB。当前96/144DPI均采用参考实现精确值，旧pending比较分支已移除。

## 使用和验收入口

```text
xcgui_image_center_test.exe <absolute-library> <evidence-dir> <gdi|wic>
xcgui_image_center_package_test.exe <absolute-library> <evidence-dir> <gdi|wic>
python -B tools/compare_image_center.py --probe <exe> --library <library> --backend gdi --role rebuilt --expected tests/image_center_expected.json --evidence-dir <output>
python -B tools/verify_image_center_package.py --package <dist/x64> --cmake <cmake.exe> --build-dir <scratch/public-build> --evidence-dir <scratch/public-smoke>
```

真实环境验收：

- [x] GDI/WIC真实HWND、type53+63模板与真实adapter绑定，显式96/144DPI。
- [x] 状态变化、奇数/大图裁剪、复用/换绑、完整像素及几何记录；关键原/候和实际包BMP已查看。
- [x] 实际候选包公开头/LIB新编、四个运行进程、真实动态卸载和native寿命。
- [x] 根公共Release及实际dist验收通过，两项已纳入正式347行为。
- [ ] 真人在目标部署桌面确认系统缩放和交互；当前证据为本机真实窗口自动采集。
- [x] 后继renderer已完成144DPI参考实现精确采样parity；其他控件支撑缺口仍单独待补。
