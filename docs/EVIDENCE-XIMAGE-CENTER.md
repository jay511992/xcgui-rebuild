# 图片居中状态与type63真实消费

本批实现 `XImage_EnableCenter@941` 与 `XImage_IsCenter@952`。每个frame保存默认TRUE的原样BOOL，既有type63模板在每次绘制时读取当前frame：0按picture左上绘制，任意非零值按自然尺寸居中。超出picture的图片按参考实现裁剪。源码位于 `src/images/image_model.cpp` 和 `src/element_model.cpp`，没有新增公共声明。

本批正式覆盖从 345 增至 347。在 402 个导出中，55 个支撑入口仍待补行为。92 个 Release 步骤、118 项 CTest 和实际包新编消费者通过，见[验收报告](VERIFICATION-347.md)。

## 参考实现和候选证明了哪些行为

GDI+、WIC 对照各捕获 34 张真实窗口截图，分别完成 557、559 条观测及 118、120 项检查，覆盖 52 种实际调用。每后端设置居中 34 次、查询 45 次。两侧确认句柄无净增长及实际卸载；独立持有的 WIC 对象在帧、来源和库释放后仍可读取，最终 `Release` 返回 0。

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

`tools/verify_image_center_package.py` 使用实际包的公共头和导入库新编两个消费者。GDI+/WIC 四个进程完整验证 34 场景，动态消费者确认实际卸载，链接消费者保持映射至进程退出。402 个导出序号均匹配且无转发；动态消费者没有静态导入本库。

14 项拒错测试覆盖异常退出、缺失或重复结果、序号和调用数、`BOOL` 值 2 被误规范化、错误几何和未卸载。每张 BMP 回读核对非白像素、范围、调色板和样本 RGB；96、144 DPI 均按所记录的精确值比对。

## 测试入口

定向测试在 [CMakeLists.txt](../CMakeLists.txt) 注册，名称以 `xcgui_image_center_` 开头，覆盖 GDI+ 与 WIC 的动态加载和导入库消费者。[测试源码](../tests/image_center_test.cpp) 使用真实控件绘制；[期望记录](../tests/image_center_expected.json) 保存各场景的检查值。

真实环境验收：

- [x] GDI/WIC真实HWND、type53+63模板与真实adapter绑定，显式96/144DPI。
- [x] 状态变化、奇数/大图裁剪、复用/换绑、完整像素及几何记录；关键原/候和实际包BMP已查看。
- [x] 实际候选包公开头/LIB新编、四个运行进程、真实动态卸载和native寿命。
- [x] 根公共Release及实际dist验收通过，两项已纳入正式347行为。
- [ ] 真人在目标部署桌面确认系统缩放和交互；当前证据为本机真实窗口自动采集。
- [x] 后继renderer已完成144DPI参考实现精确采样parity；其他控件支撑缺口仍单独待补。
