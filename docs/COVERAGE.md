# XCGUI 2006 导出覆盖台账

在 **2006** 个目标入口中，**374** 项已通过行为验收，**1632** 项待完成。

当前动态库导出 429 项，其中 55 项已导出但行为待补；另有 1577 项尚未导出。准确的函数名和序号见 [CSV 清单](../tools/api_coverage.csv)。

窗口手动 DPI 的计算规则、实测范围和限制见 [EVIDENCE-XWND-DPI.md](EVIDENCE-XWND-DPI.md)；自动 DPI 创建、父窗继承与 `WM_DPICHANGED` 更新不计入这四项手动路径的覆盖范围。
GDI+ 的整缓冲像素对照、每个导出的调用与适用范围见 [EVIDENCE-XDRAW-GDIPLUS.md](EVIDENCE-XDRAW-GDIPLUS.md)。
`implemented` 表示已通过对应输入范围的行为验收。仅声明、仅导出或仅能编译的入口不计入。

## 阶段汇总

| 阶段 | 分类总数 | 已实现 | 未实现 |
|---|---:|---:|---:|
| phase 1 (delivered) | 16 | 16 | 0 |
| phase 2 (template XML/resource loading) | 55 | 8 | 47 |
| phase 3 (object model, windows, widgets) | 1185 | 156 | 1029 |
| phase 4 (rendering, images, SVG) | 301 | 126 | 175 |
| phase 5 (remaining utilities and formats) | 449 | 68 | 381 |

阶段 2 的 **55** 项 = `XTemp_*` **13** 项（6 已实现、7 未实现） + `XC_Load*` **27** 项 + `XLayout_*` **7** 项 + `XRes_*` **8** 项；共 **47** 项仍未实现。
两个动态模块加载入口归入阶段 3。
剩余 7 个 `XTemp_*`：`XTemp_Get`、`XTemp_LoadZip`、`XTemp_LoadZipEx`、`XTemp_LoadZipMem`、`XTemp_LoadZipMemEx`、`XTemp_LoadZipRes`、`XTemp_LoadZipResEx`。

## 已交付 374 项

| 导出 | 序号 | 家族 | 阶段 |
|---|---:|---|---|
| `ImgFrame_Attach` | 22 | ImgFrame_ | phase 5 (remaining utilities and formats) |
| `XAdListView_Create` | 83 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_DeleteAll` | 84 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_DeleteAllGroup` | 85 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_DeleteAllItem` | 86 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_DeleteColumnGroup` | 87 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_DeleteColumnItem` | 88 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_AddColumn` | 89 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_AddItemImage` | 90 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_AddItemImageEx` | 91 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_AddItemText` | 92 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_AddItemTextEx` | 93 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_DeleteAllChildItem` | 94 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_DeleteItem` | 95 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_GetCount` | 96 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_GetImage` | 97 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_GetImageEx` | 98 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_GetText` | 99 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_GetTextEx` | 100 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_SetImage` | 101 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_SetImageEx` | 102 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_SetText` | 103 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Group_SetTextEx` | 104 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_AddColumn` | 105 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_AddItemImage` | 106 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_AddItemImageEx` | 107 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_AddItemText` | 108 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_AddItemTextEx` | 109 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_DeleteItem` | 110 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_GetCount` | 111 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_GetImage` | 112 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_GetImageEx` | 113 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_GetText` | 114 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_GetTextEx` | 115 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_SetImage` | 116 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_SetImageEx` | 117 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_SetText` | 118 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdListView_Item_SetTextEx` | 119 | XAdListView_ | phase 3 (object model, windows, widgets) |
| `XAdMap_AddItemImage` | 120 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_AddItemText` | 121 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_Create` | 122 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_DeleteItem` | 123 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_GetCount` | 124 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_GetItemImage` | 125 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_GetItemText` | 126 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_SetItemImage` | 127 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdMap_SetItemText` | 128 | XAdMap_ | phase 5 (remaining utilities and formats) |
| `XAdTable_AddColumn` | 129 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_Create` | 138 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetCountColumn` | 147 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetCountRow` | 148 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemDataType` | 149 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemDataTypeEx` | 150 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemFloat` | 151 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemFloatEx` | 152 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemImage` | 153 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemImageEx` | 154 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemInt` | 155 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemIntEx` | 156 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemText` | 157 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_GetItemTextEx` | 158 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemFloat` | 168 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemFloatEx` | 169 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemImage` | 170 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemImageEx` | 171 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemInt` | 172 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemIntEx` | 173 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemText` | 174 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAdTable_SetItemTextEx` | 175 | XAdTable_ | phase 3 (object model, windows, widgets) |
| `XAd_AddRef` | 197 | XAd_ | phase 5 (remaining utilities and formats) |
| `XAd_EnableAutoDestroy` | 199 | XAd_ | phase 5 (remaining utilities and formats) |
| `XAd_GetRefCount` | 200 | XAd_ | phase 5 (remaining utilities and formats) |
| `XAnimaGroup_AddItem` | 202 | XAnimaGroup_ | phase 5 (remaining utilities and formats) |
| `XAnimaGroup_Create` | 203 | XAnimaGroup_ | phase 5 (remaining utilities and formats) |
| `XAnimaItem_EnableAutoDestroy` | 204 | XAnimaItem_ | phase 5 (remaining utilities and formats) |
| `XAnimaItem_EnableCompleteRelease` | 205 | XAnimaItem_ | phase 5 (remaining utilities and formats) |
| `XAnimaItem_GetUserData` | 206 | XAnimaItem_ | phase 5 (remaining utilities and formats) |
| `XAnimaItem_SetCallback` | 207 | XAnimaItem_ | phase 5 (remaining utilities and formats) |
| `XAnimaItem_SetUserData` | 208 | XAnimaItem_ | phase 5 (remaining utilities and formats) |
| `XAnimaMove_SetFlag` | 209 | XAnimaMove_ | phase 5 (remaining utilities and formats) |
| `XAnimaRotate_SetCenter` | 210 | XAnimaRotate_ | phase 5 (remaining utilities and formats) |
| `XAnimaScale_SetPosition` | 211 | XAnimaScale_ | phase 5 (remaining utilities and formats) |
| `XAnima_Alpha` | 212 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_AlphaEx` | 213 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Color` | 214 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_ColorEx` | 215 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Create` | 216 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Delay` | 217 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_DelayEx` | 218 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_DestroyObjectUI` | 219 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_EnableAutoDestroy` | 220 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_GetObjectUI` | 221 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_GetUserData` | 222 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_LayoutHeight` | 223 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_LayoutSize` | 224 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_LayoutWidth` | 225 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Move` | 226 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_MoveEx` | 227 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Pause` | 228 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Release` | 229 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_ReleaseEx` | 230 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Rotate` | 231 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_RotateEx` | 232 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Run` | 233 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Scale` | 234 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_ScaleSize` | 235 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_SetCallback` | 236 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_SetUserData` | 237 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Show` | 238 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Start` | 239 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XAnima_Stop` | 240 | XAnima_ | phase 5 (remaining utilities and formats) |
| `XC_AddFileSearchPath` | 312 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_AnsiToUnicode` | 314 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_ColorToHex` | 36 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_CombineRect` | 316 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_Free` | 327 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_FreeLibrary` | 328 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetD2dFactory` | 329 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetDWriteFactory` | 330 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetDefaultFont` | 331 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetHandleCount` | 332 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetObjectType` | 338 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetProcAddress` | 339 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetTextShowRect` | 341 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetTextShowSize` | 342 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetTextShowSizeEx` | 343 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetTextSize` | 344 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_GetWicFactory` | 345 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_HexToColor` | 39 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_HexToColorA` | 40 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_HexToDec` | 41 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_HexToDecA` | 42 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_InitFont` | 346 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsEnableD2D` | 347 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsHELE` | 348 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsHWINDOW` | 349 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsHXCGUI` | 350 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsInit` | 351 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_IsShape` | 353 | XC_ | phase 3 (object model, windows, widgets) |
| 模块加载入口（序号 354） | 354 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_LoadLibrary` | 367 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_MakeFullPath` | 45 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_Malloc` | 381 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_PostMessage` | 383 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_PostQuitMessage` | 384 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_RectInRect` | 385 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_RegisterWindowClassName` | 387 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_SendMessage` | 388 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_SetDefaultFont` | 393 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_UnicodeToAnsi` | 402 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_atoutf8` | 403 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_atow` | 404 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_fftow` | 405 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_ftoa` | 406 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_ftow` | 407 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_i64tow` | 409 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_itoa` | 410 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_itow` | 411 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_utf8toa` | 412 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_utf8tow` | 413 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_utf8towEx` | 414 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_wtoa` | 415 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_wtoutf8` | 416 | XC_ | phase 3 (object model, windows, widgets) |
| `XC_wtoutf8Ex` | 417 | XC_ | phase 3 (object model, windows, widgets) |
| `XDebug_OutputDebugStringA` | 482 | XDebug_ | phase 5 (remaining utilities and formats) |
| `XDebug_OutputDebugStringW` | 483 | XDebug_ | phase 5 (remaining utilities and formats) |
| `XDebug_Print` | 484 | XDebug_ | phase 5 (remaining utilities and formats) |
| `XDebug_Set_OutputDebugString_UTF8` | 485 | XDebug_ | phase 5 (remaining utilities and formats) |
| `XDraw_ClearClip` | 486 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_ConvRect` | 487 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_ConvXY` | 488 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_CreateGDI` | 490 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_Destroy` | 492 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawEllipse` | 499 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawEllipseF` | 500 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawLine` | 506 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawLineF` | 507 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawRect` | 511 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_DrawRectF` | 512 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_EnableSmoothingMode` | 528 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_EnableWndTransparent` | 529 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillEllipse` | 531 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillEllipseF` | 532 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillRect` | 538 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillRectColor` | 539 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillRectColorF` | 540 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_FillRectF` | 541 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_AlphaBlend` | 550 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_BitBlt` | 551 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_BitBlt2` | 552 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_CreatePen` | 553 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_CreatePolygonRgn` | 554 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_CreateRectRgn` | 555 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_CreateRoundRectRgn` | 556 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_CreateSolidBrush` | 557 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_DrawIconEx` | 558 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_Ellipse` | 559 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_FillRgn` | 560 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_FrameRgn` | 561 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_LineTo` | 562 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_MoveToEx` | 563 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_Polyline` | 564 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_Rectangle` | 565 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_RestoreGDIOBJ` | 566 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_SelectClipRgn` | 567 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_SetBkMode` | 568 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GDI_SetPixel` | 569 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GetD2dFactory` | 571 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GetD2dWICFactory` | 573 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GetD2dWriteFactory` | 574 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GetHDC` | 576 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_GetOffset` | 577 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_SetBrushColor` | 603 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_SetClipRect` | 604 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_SetLineWidth` | 607 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_SetLineWidthF` | 608 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XDraw_SetOffset` | 609 | XDraw_ | phase 4 (rendering, images, SVG) |
| `XEase_Back` | 620 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Bounce` | 621 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Circ` | 622 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Cubic` | 623 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Elastic` | 624 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Ex` | 625 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Expo` | 626 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Linear` | 627 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Quad` | 628 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Quart` | 629 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Quint` | 630 | XEase_ | phase 5 (remaining utilities and formats) |
| `XEase_Sine` | 631 | XEase_ | phase 5 (remaining utilities and formats) |
| `XExitXCGUI` | 896 | OTHER | phase 3 (object model, windows, widgets) |
| `XFont_AddRef` | 902 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_Create` | 903 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateEx` | 904 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromFile` | 905 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromFont` | 906 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromHFONT` | 907 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromLOGFONTW` | 908 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromMem` | 909 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_CreateFromRes` | 910 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_Destroy` | 913 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_EnableAutoDestroy` | 914 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_GetFont` | 915 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_GetFontInfo` | 916 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_GetLOGFONTW` | 917 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_GetRefCount` | 918 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_GetUnderlineEdit` | 919 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_Release` | 920 | XFont_ | phase 4 (rendering, images, SVG) |
| `XFont_SetUnderlineEdit` | 921 | XFont_ | phase 4 (rendering, images, SVG) |
| `XImage_AddRef` | 938 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_Destroy` | 939 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_EnableAutoDestroy` | 940 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_EnableCenter` | 941 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_EnableTranColor` | 942 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetDrawType` | 943 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetGdiplusBitmap` | 944 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetHeight` | 945 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetImageSrc` | 946 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetRefCount` | 947 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetWicBitMap` | 949 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_GetWidth` | 950 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_IsAdaptive` | 951 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_IsCenter` | 952 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_IsStretch` | 953 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_IsTile` | 954 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFileAdaptive` | 956 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFileRect` | 957 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFromData` | 958 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFromExtractIcon` | 959 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFromHBITMAP` | 960 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFromHICON` | 961 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadFromImage` | 962 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadMemory` | 963 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadMemoryAdaptive` | 964 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadMemoryRect` | 965 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadRes` | 966 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadResAdaptive` | 967 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_LoadSrc` | 968 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_ModifyData` | 979 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_Release` | 980 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetDrawType` | 981 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetDrawTypeAdaptive` | 982 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetRotateAngle` | 983 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetScaleSize` | 984 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetSplitEqual` | 985 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetTranColor` | 986 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImage_SetTranColorEx` | 987 | XImage_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_AddRef` | 988 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_Destroy` | 989 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_EnableAutoDestroy` | 990 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetFile` | 991 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetGdiplusBitmap` | 992 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetHeight` | 993 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetRefCount` | 994 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetWicBitMap` | 995 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_GetWidth` | 996 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFile` | 997 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFileRect` | 998 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFromData` | 999 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFromExtractIcon` | 1000 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFromHBITMAP` | 1001 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFromHICON` | 1002 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadFromImage` | 1003 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadMemory` | 1004 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadMemoryRect` | 1005 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_LoadRes` | 1006 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_ModifyData` | 1011 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XImgSrc_Release` | 1012 | XImgSrc_ | phase 4 (rendering, images, SVG) |
| `XInitXCGUI` | 1013 | OTHER | phase 3 (object model, windows, widgets) |
| `XObj_GetType` | 1399 | XObj_ | phase 3 (object model, windows, widgets) |
| `XObj_GetTypeBase` | 1400 | XObj_ | phase 3 (object model, windows, widgets) |
| `XObj_GetTypeEx` | 1401 | XObj_ | phase 3 (object model, windows, widgets) |
| `XObj_SetTypeEx` | 1402 | XObj_ | phase 3 (object model, windows, widgets) |
| `XRes_EnableDelayLoad` | 1457 | XRes_ | phase 2 (template XML/resource loading) |
| `XRes_SetLoadFileCallback` | 1464 | XRes_ | phase 2 (template XML/resource loading) |
| `XTemp_AddNode` | 1696 | XTemp_ | phase 1 (delivered) |
| `XTemp_AddNodeRoot` | 1697 | XTemp_ | phase 1 (delivered) |
| `XTemp_Clone` | 1698 | XTemp_ | phase 1 (delivered) |
| `XTemp_CloneNode` | 1699 | XTemp_ | phase 1 (delivered) |
| `XTemp_Create` | 1700 | XTemp_ | phase 1 (delivered) |
| `XTemp_CreateNode` | 1701 | XTemp_ | phase 1 (delivered) |
| `XTemp_Destroy` | 1702 | XTemp_ | phase 1 (delivered) |
| `XTemp_GetNode` | 1704 | XTemp_ | phase 1 (delivered) |
| `XTemp_GetType` | 1705 | XTemp_ | phase 1 (delivered) |
| `XTemp_List_DeleteNode` | 1706 | XTemp_ | phase 1 (delivered) |
| `XTemp_List_GetCount` | 1707 | XTemp_ | phase 1 (delivered) |
| `XTemp_List_GetNode` | 1708 | XTemp_ | phase 1 (delivered) |
| `XTemp_List_InsertNode` | 1709 | XTemp_ | phase 1 (delivered) |
| `XTemp_List_MoveColumn` | 1710 | XTemp_ | phase 1 (delivered) |
| `XTemp_Load` | 1711 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_LoadEx` | 1712 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_LoadFromMem` | 1713 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_LoadFromMemEx` | 1714 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_LoadFromString` | 1715 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_LoadFromStringEx` | 1716 | XTemp_ | phase 2 (template XML/resource loading) |
| `XTemp_SetNodeAttribute` | 1723 | XTemp_ | phase 1 (delivered) |
| `XTemp_SetNodeAttributeEx` | 1724 | XTemp_ | phase 1 (delivered) |
| `XWnd_AdjustInScreen` | 1856 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_Center` | 1860 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_CenterEx` | 1861 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_ClientToScreen` | 1863 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_CloseWindow` | 1864 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_Create` | 1865 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_CreateEx` | 1867 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_DestroyWindow` | 1869 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_EnableDragFiles` | 1874 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_EnableLimitWindowSize` | 1879 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetClientRect` | 1894 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetCursor` | 1895 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetCursorPos` | 1896 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetDPI` | 1897 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetHWND` | 1903 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetID` | 1904 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetName` | 1907 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetRect` | 1909 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_GetTitle` | 1914 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_IsMaxWindow` | 1923 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_KillTimer` | 1924 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_MaxWindow` | 1926 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_PointToDPI` | 1927 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_RectToDPI` | 1928 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_ScreenToClient` | 1934 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetCursor` | 1942 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetCursorSys` | 1943 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetDPI` | 1944 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetID` | 1948 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetMinimumSize` | 1950 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetName` | 1952 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetPosition` | 1954 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetRect` | 1955 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetTimer` | 1958 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetTitle` | 1959 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_SetTop` | 1961 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_Show` | 1967 | XWnd_ | phase 3 (object model, windows, widgets) |
| `XWnd_ShowWindow` | 1970 | XWnd_ | phase 3 (object model, windows, widgets) |

## 家族汇总

| 家族 | 总数 | 已实现 | 未实现 | 后续阶段 | 依赖/主要阻碍 |
|---|---:|---:|---:|---|---|
| XDraw_ | 134 | 49 | 85 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XList_ | 131 | 0 | 131 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XWnd_ | 119 | 38 | 81 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core；exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| XC_ | 117 | 53 | 64 | phase 2 (template XML/resource loading)、phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model；needs resource/XML/asset loader and corresponding object/layout model |
| XEle_ | 114 | 0 | 114 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering；exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| XEdit_ | 100 | 0 | 100 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XListView_ | 81 | 0 | 81 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering；exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| XListBox_ | 77 | 0 | 77 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XTree_ | 69 | 0 | 69 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XEditor_ | 59 | 0 | 59 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XComboBox_ | 52 | 0 | 52 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| XImage_ | 50 | 38 | 12 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XAdTable_ | 48 | 22 | 26 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering；exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| XMenu_ | 40 | 0 | 40 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| XAdListView_ | 37 | 37 | 0 | — | 已交付 |
| XSvg_ | 33 | 0 | 33 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XTableUI_ | 31 | 0 | 31 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XAnima_ | 29 | 29 | 0 | — | 已交付 |
| XTemp_ | 29 | 22 | 7 | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| XSView_ | 28 | 0 | 28 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified；exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| XBkObj_ | 26 | 0 | 26 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XBtn_ | 26 | 0 | 26 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XTabBar_ | 26 | 0 | 26 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XWidget_ | 26 | 0 | 26 | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model；exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| XImgSrc_ | 25 | 21 | 4 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XPane_ | 22 | 0 | 22 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XTable_ | 21 | 0 | 21 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XAdTree_ | 20 | 0 | 20 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XFont_ | 20 | 18 | 2 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XPGrid_ | 20 | 0 | 20 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XShape_ | 20 | 0 | 20 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| XBkM_ | 19 | 0 | 19 | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| OTHER | 18 | 2 | 16 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XSBar_ | 18 | 0 | 18 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XEditorTable_ | 17 | 0 | 17 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XFrameWnd_ | 16 | 0 | 16 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XDateTime_ | 12 | 0 | 12 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XEase_ | 12 | 12 | 0 | — | 已交付 |
| XShapeGroupBox_ | 11 | 0 | 11 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XToolBar_ | 11 | 0 | 11 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| get_ | 11 | 0 | 11 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| set_ | 11 | 0 | 11 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XNotifyMsg_ | 10 | 0 | 10 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XProgBar_ | 10 | 0 | 10 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XShapeText_ | 10 | 0 | 10 | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion；not yet assessed; behavior not yet verified |
| XSliderBar_ | 10 | 0 | 10 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| XAdMap_ | 9 | 9 | 0 | — | 已交付 |
| XTrayIcon_ | 9 | 0 | 9 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XLayoutBox_ | 8 | 0 | 8 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XMenuBar_ | 8 | 0 | 8 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XRes_ | 8 | 2 | 6 | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| XShapeRect_ | 8 | 0 | 8 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Draw_ | 7 | 0 | 7 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XLayoutFrame_ | 7 | 0 | 7 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XLayout_ | 7 | 0 | 7 | phase 2 (template XML/resource loading) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion；needs resource/XML/asset loader and corresponding object/layout model |
| XModalWnd_ | 7 | 0 | 7 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| XMonthCal_ | 7 | 0 | 7 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XTextLink_ | 6 | 0 | 6 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XUI_ | 6 | 0 | 6 | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| XAd_ | 5 | 3 | 2 | phase 5 (remaining utilities and formats) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| XAnimaItem_ | 5 | 5 | 0 | — | 已交付 |
| XFloatWnd_ | 5 | 0 | 5 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| XShapeEllipse_ | 5 | 0 | 5 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| CSS_ | 4 | 0 | 4 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Table_ | 4 | 0 | 4 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XDebug_ | 4 | 4 | 0 | — | 已交付 |
| XEditFile_ | 4 | 0 | 4 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XObj_ | 4 | 4 | 0 | — | 已交付 |
| BkObject_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Edit_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Ele_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Shape_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XEditColor_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XShapeGif_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XShapeLine_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XShapePic_ | 3 | 0 | 3 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XAnimaGroup_ | 2 | 2 | 0 | — | 已交付 |
| XCSS_ | 2 | 0 | 2 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XEditFolder_ | 2 | 0 | 2 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XMsg_ | 2 | 0 | 2 | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| XPropertyList_ | 2 | 0 | 2 | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| EditorTable_ | 1 | 0 | 1 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| ImgFrame_ | 1 | 1 | 0 | — | 已交付 |
| ShapeGroupBox_ | 1 | 0 | 1 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| ShapeText_ | 1 | 0 | 1 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| Svg_ | 1 | 0 | 1 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| XAnimaMove_ | 1 | 1 | 0 | — | 已交付 |
| XAnimaRotate_ | 1 | 1 | 0 | — | 已交付 |
| XAnimaScale_ | 1 | 1 | 0 | — | 已交付 |
| XEditSet_ | 1 | 0 | 1 | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |

## 全部 2006 个导出逐项台账

| # | 导出 | 家族 | 状态 | 阶段 | 依赖/主要阻碍 |
|---:|---|---|---|---|---|
| 1 | `BkObject_CalcClientRect_` | BkObject_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2 | `BkObject_DrawObject` | BkObject_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 3 | `BkObject_GetGradient_Data` | BkObject_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 4 | `CSS_ObjectStyleToInt` | CSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 5 | `CSS_ObjectStyleToString` | CSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 6 | `CSS_ObjectTypeToInt` | CSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 7 | `CSS_ObjectTypeToString` | CSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 8 | `Draw_BeginDraw` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 9 | `Draw_Clear` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 10 | `Draw_Copy` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 11 | `Draw_Create` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 12 | `Draw_CreateBitmap` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 13 | `Draw_EndDraw` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 14 | `Draw_Image` | Draw_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 15 | `Edit_FormatCodeAll` | Edit_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 16 | `Edit_FormatCodeSelect` | Edit_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 17 | `Edit_FormatRow` | Edit_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 18 | `EditorTable_GetText` | EditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 19 | `Ele_SetFont` | Ele_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 20 | `Ele_SetTextColor` | Ele_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 21 | `Ele_SetTextColorA` | Ele_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 22 | `ImgFrame_Attach` | ImgFrame_ | implemented | phase 5 (remaining utilities and formats) | implemented: raw64 slot equality/storage, low32 frame lookup and release-before-validation match isolated reference; guarded slots, references, shared sources, all native pixels, external native lifetime and fresh header/LIB consumers verified; see EVIDENCE-IMAGE-FRAME-ATTACH.md |
| 23 | `IsImageType` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 24 | `ShapeGroupBox_SetFont` | ShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 25 | `ShapeText_SetFont` | ShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 26 | `Shape_SetBorderColor` | Shape_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 27 | `Shape_SetFillColor` | Shape_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 28 | `Shape_SetTextColor` | Shape_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 29 | `Svg_GetSizeSrc` | Svg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 30 | `Table_SetBorderColor` | Table_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 31 | `Table_SetFont` | Table_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 32 | `Table_SetTextColor` | Table_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 33 | `Table_SetTextColorA` | Table_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 34 | `XAdListView_Create` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 35 | `XAdListView_DeleteAll` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 36 | `XAdListView_DeleteAllGroup` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 37 | `XAdListView_DeleteAllItem` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 38 | `XAdListView_DeleteColumnGroup` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 39 | `XAdListView_DeleteColumnItem` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 40 | `XAdListView_Group_AddColumn` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 41 | `XAdListView_Group_AddItemImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 42 | `XAdListView_Group_AddItemImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 43 | `XAdListView_Group_AddItemText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 44 | `XAdListView_Group_AddItemTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 45 | `XAdListView_Group_DeleteAllChildItem` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 46 | `XAdListView_Group_DeleteItem` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 47 | `XAdListView_Group_GetCount` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 48 | `XAdListView_Group_GetImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 49 | `XAdListView_Group_GetImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 50 | `XAdListView_Group_GetText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 51 | `XAdListView_Group_GetTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 52 | `XAdListView_Group_SetImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 53 | `XAdListView_Group_SetImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 54 | `XAdListView_Group_SetText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 55 | `XAdListView_Group_SetTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 56 | `XAdListView_Item_AddColumn` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 57 | `XAdListView_Item_AddItemImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 58 | `XAdListView_Item_AddItemImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 59 | `XAdListView_Item_AddItemText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 60 | `XAdListView_Item_AddItemTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 61 | `XAdListView_Item_DeleteItem` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 62 | `XAdListView_Item_GetCount` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 63 | `XAdListView_Item_GetImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 64 | `XAdListView_Item_GetImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 65 | `XAdListView_Item_GetText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 66 | `XAdListView_Item_GetTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 67 | `XAdListView_Item_SetImage` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 68 | `XAdListView_Item_SetImageEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: ListView group/item image cells and named group text match isolated reference; image references, template refresh/reuse, rendered pixels and actual package unload exercised; see EVIDENCE-XAD-LISTVIEW-IMAGES.md |
| 69 | `XAdListView_Item_SetText` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 70 | `XAdListView_Item_SetTextEx` | XAdListView_ | implemented | phase 3 (object model, windows, widgets) | implemented: grouped text data and ten live-controller mutations match isolated reference; deletion FALSE propagation, template instances, binding lifetime and actual package exercised |
| 71 | `XAdMap_AddItemImage` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 72 | `XAdMap_AddItemText` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 73 | `XAdMap_Create` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 74 | `XAdMap_DeleteItem` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 75 | `XAdMap_GetCount` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 76 | `XAdMap_GetItemImage` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 77 | `XAdMap_GetItemText` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 78 | `XAdMap_SetItemImage` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 79 | `XAdMap_SetItemText` | XAdMap_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 80 | `XAdTable_AddColumn` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 81 | `XAdTable_AddItemImage` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 82 | `XAdTable_AddItemImageEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 83 | `XAdTable_AddItemText` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 84 | `XAdTable_AddItemTextEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 85 | `XAdTable_AddRowImage` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 86 | `XAdTable_AddRowImageEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 87 | `XAdTable_AddRowText` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 88 | `XAdTable_AddRowTextEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 89 | `XAdTable_Create` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 90 | `XAdTable_DeleteColumnAll` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 91 | `XAdTable_DeleteItem` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 92 | `XAdTable_DeleteItemAll` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 93 | `XAdTable_DeleteItemEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 94 | `XAdTable_DeleteRow` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 95 | `XAdTable_DeleteRowAll` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 96 | `XAdTable_DeleteRowEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 97 | `XAdTable_GetCount` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 98 | `XAdTable_GetCountColumn` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 99 | `XAdTable_GetCountRow` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 100 | `XAdTable_GetItemDataType` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 101 | `XAdTable_GetItemDataTypeEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 102 | `XAdTable_GetItemFloat` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 103 | `XAdTable_GetItemFloatEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 104 | `XAdTable_GetItemImage` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 105 | `XAdTable_GetItemImageEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 106 | `XAdTable_GetItemInt` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 107 | `XAdTable_GetItemIntEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 108 | `XAdTable_GetItemText` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 109 | `XAdTable_GetItemTextEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 110 | `XAdTable_InsertItemImage` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 111 | `XAdTable_InsertItemImageEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 112 | `XAdTable_InsertItemText` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 113 | `XAdTable_InsertItemTextEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 114 | `XAdTable_InsertRowImage` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 115 | `XAdTable_InsertRowImageEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 116 | `XAdTable_InsertRowText` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 117 | `XAdTable_InsertRowTextEx` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 118 | `XAdTable_SetColumn` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 119 | `XAdTable_SetItemFloat` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 120 | `XAdTable_SetItemFloatEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 121 | `XAdTable_SetItemImage` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 122 | `XAdTable_SetItemImageEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: Map/Table image cells match isolated reference pixel and reference semantics; allocation rollback, caller ownership and actual package unload exercised |
| 123 | `XAdTable_SetItemInt` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 124 | `XAdTable_SetItemIntEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 125 | `XAdTable_SetItemText` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 126 | `XAdTable_SetItemTextEx` | XAdTable_ | implemented | phase 3 (object model, windows, widgets) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 127 | `XAdTable_Sort` | XAdTable_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 128 | `XAdTree_AddColumn` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 129 | `XAdTree_Create` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 130 | `XAdTree_DeleteColumnAll` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 131 | `XAdTree_DeleteItem` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 132 | `XAdTree_DeleteItemAll` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 133 | `XAdTree_GetCount` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 134 | `XAdTree_GetCountColumn` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 135 | `XAdTree_GetItemImage` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 136 | `XAdTree_GetItemImageEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 137 | `XAdTree_GetItemText` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 138 | `XAdTree_GetItemTextEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 139 | `XAdTree_InsertItemImage` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 140 | `XAdTree_InsertItemImageEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 141 | `XAdTree_InsertItemText` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 142 | `XAdTree_InsertItemTextEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 143 | `XAdTree_SetColumn` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 144 | `XAdTree_SetItemImage` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 145 | `XAdTree_SetItemImageEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 146 | `XAdTree_SetItemText` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 147 | `XAdTree_SetItemTextEx` | XAdTree_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 148 | `XAd_AddRef` | XAd_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 149 | `XAd_Destroy` | XAd_ | not_implemented | phase 5 (remaining utilities and formats) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 150 | `XAd_EnableAutoDestroy` | XAd_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 151 | `XAd_GetRefCount` | XAd_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed Map/Table text/numeric data and adapter lifetime; actual calls, export ordinals, ownership and native unload match isolated reference; see EVIDENCE-XAD-DATA.md |
| 152 | `XAd_Release` | XAd_ | not_implemented | phase 5 (remaining utilities and formats) | exported, incomplete: List/ListBox/ComboBox binding synchronization and bound Table destruction remain to be implemented; retained data-only tests do not close this obligation |
| 153 | `XAnimaGroup_AddItem` | XAnimaGroup_ | implemented | phase 5 (remaining utilities and formats) | implemented: type-132 animation group with ordered members, measured against the isolated reference |
| 154 | `XAnimaGroup_Create` | XAnimaGroup_ | implemented | phase 5 (remaining utilities and formats) | implemented: type-132 animation group with ordered members, measured against the isolated reference |
| 155 | `XAnimaItem_EnableAutoDestroy` | XAnimaItem_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item user data/callback/lifecycle flags, measured against the isolated reference |
| 156 | `XAnimaItem_EnableCompleteRelease` | XAnimaItem_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item user data/callback/lifecycle flags, measured against the isolated reference |
| 157 | `XAnimaItem_GetUserData` | XAnimaItem_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item user data/callback/lifecycle flags, measured against the isolated reference |
| 158 | `XAnimaItem_SetCallback` | XAnimaItem_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item user data/callback/lifecycle flags, measured against the isolated reference |
| 159 | `XAnimaItem_SetUserData` | XAnimaItem_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item user data/callback/lifecycle flags, measured against the isolated reference |
| 160 | `XAnimaMove_SetFlag` | XAnimaMove_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed item configuration with observable interpolation, measured against the isolated reference |
| 161 | `XAnimaRotate_SetCenter` | XAnimaRotate_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed item configuration with observable interpolation, measured against the isolated reference |
| 162 | `XAnimaScale_SetPosition` | XAnimaScale_ | implemented | phase 5 (remaining utilities and formats) | implemented: typed item configuration with observable interpolation, measured against the isolated reference |
| 163 | `XAnima_Alpha` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 164 | `XAnima_AlphaEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 165 | `XAnima_Color` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 166 | `XAnima_ColorEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 167 | `XAnima_Create` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 168 | `XAnima_Delay` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 169 | `XAnima_DelayEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 170 | `XAnima_DestroyObjectUI` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 171 | `XAnima_EnableAutoDestroy` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 172 | `XAnima_GetObjectUI` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 173 | `XAnima_GetUserData` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 174 | `XAnima_LayoutHeight` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 175 | `XAnima_LayoutSize` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 176 | `XAnima_LayoutWidth` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 177 | `XAnima_Move` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 178 | `XAnima_MoveEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 179 | `XAnima_Pause` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 180 | `XAnima_Release` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 181 | `XAnima_ReleaseEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 182 | `XAnima_Rotate` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 183 | `XAnima_RotateEx` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 184 | `XAnima_Run` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 185 | `XAnima_Scale` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 186 | `XAnima_ScaleSize` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 187 | `XAnima_SetCallback` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 188 | `XAnima_SetUserData` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation object, measured against the isolated reference |
| 189 | `XAnima_Show` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: animation item, measured against the isolated reference |
| 190 | `XAnima_Start` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 191 | `XAnima_Stop` | XAnima_ | implemented | phase 5 (remaining utilities and formats) | implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; running-list counts measured against the isolated reference |
| 192 | `XBkM_AddBorder` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 193 | `XBkM_AddFill` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 194 | `XBkM_AddImage` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 195 | `XBkM_AddInfo` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 196 | `XBkM_AddRef` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 197 | `XBkM_Clear` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 198 | `XBkM_Create` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 199 | `XBkM_Destroy` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 200 | `XBkM_Draw` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 201 | `XBkM_DrawEx` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 202 | `XBkM_EnableAutoDestroy` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 203 | `XBkM_GetCount` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 204 | `XBkM_GetObject` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 205 | `XBkM_GetRefCount` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 206 | `XBkM_GetStateTextColor` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 207 | `XBkM_GetStateTextColorEx` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 208 | `XBkM_Release` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 209 | `XBkM_SetBkInfo` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 210 | `XBkM_SetInfo` | XBkM_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 211 | `XBkObj_EnableBorder` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 212 | `XBkObj_EnableFill` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 213 | `XBkObj_GetAlign` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 214 | `XBkObj_GetBorderColor` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 215 | `XBkObj_GetBorderWidth` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 216 | `XBkObj_GetFillColor` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 217 | `XBkObj_GetFont` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 218 | `XBkObj_GetImage` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 219 | `XBkObj_GetMargin` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 220 | `XBkObj_GetRectRoundAngle` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 221 | `XBkObj_GetRotate` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 222 | `XBkObj_GetText` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 223 | `XBkObj_GetTextAlign` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 224 | `XBkObj_IsBorder` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 225 | `XBkObj_IsFill` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 226 | `XBkObj_SetAlign` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 227 | `XBkObj_SetBorderColor` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 228 | `XBkObj_SetBorderWidth` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 229 | `XBkObj_SetFillColor` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 230 | `XBkObj_SetFont` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 231 | `XBkObj_SetImage` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 232 | `XBkObj_SetMargin` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 233 | `XBkObj_SetRectRoundAngle` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 234 | `XBkObj_SetRotate` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 235 | `XBkObj_SetText` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 236 | `XBkObj_SetTextAlign` | XBkObj_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 237 | `XBtn_AddAnimationFrame` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 238 | `XBtn_ClearAnimation` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 239 | `XBtn_Create` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 240 | `XBtn_EnableAnimation` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 241 | `XBtn_EnableHotkeyPrefix` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 242 | `XBtn_GetBindEle` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 243 | `XBtn_GetGroupID` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 244 | `XBtn_GetIcon` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 245 | `XBtn_GetState` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 246 | `XBtn_GetStateEx` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 247 | `XBtn_GetText` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 248 | `XBtn_GetTextAlign` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 249 | `XBtn_IsCheck` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 250 | `XBtn_SetBindEle` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 251 | `XBtn_SetCheck` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 252 | `XBtn_SetGroupID` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 253 | `XBtn_SetIcon` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 254 | `XBtn_SetIconAlign` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 255 | `XBtn_SetIconDisable` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 256 | `XBtn_SetIconSpace` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 257 | `XBtn_SetOffset` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 258 | `XBtn_SetOffsetIcon` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 259 | `XBtn_SetState` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 260 | `XBtn_SetText` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 261 | `XBtn_SetTextAlign` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 262 | `XBtn_SetTypeEx` | XBtn_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 263 | `XCSS_LoadXML_FromFile` | XCSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 264 | `XCSS_LoadXML_FromStringW` | XCSS_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 265 | `XC_AddFileSearchPath` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 266 | `XC_Alert` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 267 | `XC_AnsiToUnicode` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 268 | `XC_CallUiThread` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 269 | `XC_ColorToHex` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 270 | `XC_CombineRect` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 271 | `XC_CreateObject` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 272 | `XC_DebugToFileInfo` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 273 | `XC_EnableAutoDPI` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 274 | `XC_EnableAutoExitApp` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 275 | `XC_EnableAutoRedrawUI` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 276 | `XC_EnableDPI` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 277 | `XC_EnableDebugFile` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 278 | `XC_EnableErrorMessageBox` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 279 | `XC_EnableGdiDrawText` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 280 | `XC_EnableResMonitor` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 281 | `XC_EnableWindowSysNc` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 282 | `XC_Free` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 283 | `XC_FreeLibrary` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (loader/path subset) |
| 284 | `XC_GetD2dFactory` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: returns the real ID2D1Factory/IWICImagingFactory/IDWriteFactory created by XInitXCGUI and the backend flag set at init; uninitialised and post-init/post-exit values are measured against the isolated reference |
| 285 | `XC_GetDWriteFactory` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: returns the real ID2D1Factory/IWICImagingFactory/IDWriteFactory created by XInitXCGUI and the backend flag set at init; uninitialised and post-init/post-exit values are measured against the isolated reference |
| 286 | `XC_GetDefaultFont` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 287 | `XC_GetHandleCount` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 288 | `XC_GetIterface` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 289 | `XC_GetObjectByID` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 290 | `XC_GetObjectByIDName` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 291 | `XC_GetObjectByName` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 292 | `XC_GetObjectByUID` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 293 | `XC_GetObjectByUIDName` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 294 | `XC_GetObjectType` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 295 | `XC_GetProcAddress` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (loader/path subset) |
| 296 | `XC_GetProperty` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 297 | `XC_GetTextShowRect` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 298 | `XC_GetTextShowSize` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 299 | `XC_GetTextShowSizeEx` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 300 | `XC_GetTextSize` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 301 | `XC_GetWicFactory` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: returns the real ID2D1Factory/IWICImagingFactory/IDWriteFactory created by XInitXCGUI and the backend flag set at init; uninitialised and post-init/post-exit values are measured against the isolated reference |
| 302 | `XC_HexToColor` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 303 | `XC_HexToColorA` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 304 | `XC_HexToDec` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 305 | `XC_HexToDecA` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 306 | `XC_InitFont` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 307 | `XC_IsEnableD2D` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: returns the real ID2D1Factory/IWICImagingFactory/IDWriteFactory created by XInitXCGUI and the backend flag set at init; uninitialised and post-init/post-exit values are measured against the isolated reference |
| 308 | `XC_IsHELE` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 309 | `XC_IsHWINDOW` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 310 | `XC_IsHXCGUI` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 311 | `XC_IsInit` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: real COM/GDI+/D2D/WIC/DWrite initialisation plus the init state machine and window-class registry; the full state machine is measured against the isolated reference, including the process-terminating re-entry paths |
| 312 | `XC_IsSViewExtend` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 313 | `XC_IsShape` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 314 | 模块加载入口（序号 354） | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: LoadLibraryW plus the optional plug-in module entry point, measured against the isolated reference |
| 315 | `XC_LoadFont` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 316 | `XC_LoadImage` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 317 | `XC_LoadLayout` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 318 | `XC_LoadLayoutEx` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 319 | `XC_LoadLayoutFromString` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 320 | `XC_LoadLayoutFromStringEx` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 321 | `XC_LoadLayoutFromStringUtf8` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 322 | `XC_LoadLayoutFromStringUtf8Ex` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 323 | `XC_LoadLayoutZip` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 324 | `XC_LoadLayoutZipEx` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 325 | `XC_LoadLayoutZipMem` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 326 | `XC_LoadLayoutZipMemEx` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 327 | `XC_LoadLayoutZipResEx` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 328 | `XC_LoadLayout_Create` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 329 | `XC_LoadLibrary` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (loader/path subset) |
| 330 | `XC_LoadResource` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 331 | `XC_LoadResourceFromString` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 332 | `XC_LoadResourceFromStringUtf8` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 333 | `XC_LoadResourceZip` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 334 | `XC_LoadResourceZipMem` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 335 | `XC_LoadResourceZipRes` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 336 | `XC_LoadStyle` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 337 | `XC_LoadStyleFromString` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 338 | `XC_LoadStyleFromStringUtf8` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 339 | `XC_LoadStyleFromStringW` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 340 | `XC_LoadStyleZip` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 341 | `XC_LoadStyleZipMem` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 342 | `XC_LoadStyleZipRes` | XC_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 343 | `XC_MakeFullPath` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (loader/path subset) |
| 344 | `XC_Malloc` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 345 | `XC_MessageBox` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 346 | `XC_MessageBoxTop` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 347 | `XC_PostMessage` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: native HWND send/post and calling-thread quit; exact64 payload/results, ordered async delivery, owner-thread callbacks, nested send and handler destruction match isolated reference; invalid-window safe no-op is a deliberate divergence; see EVIDENCE-XC-MESSAGES.md |
| 348 | `XC_PostQuitMessage` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: native HWND send/post and calling-thread quit; exact64 payload/results, ordered async delivery, owner-thread callbacks, nested send and handler destruction match isolated reference; invalid-window safe no-op is a deliberate divergence; see EVIDENCE-XC-MESSAGES.md |
| 349 | `XC_RectInRect` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 350 | `XC_RegFunExit` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 351 | `XC_RegisterWindowClassName` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: real COM/GDI+/D2D/WIC/DWrite initialisation plus the init state machine and window-class registry; the full state machine is measured against the isolated reference, including the process-terminating re-entry paths |
| 352 | `XC_SendMessage` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: native HWND send/post and calling-thread quit; exact64 payload/results, ordered async delivery, owner-thread callbacks, nested send and handler destruction match isolated reference; invalid-window safe no-op is a deliberate divergence; see EVIDENCE-XC-MESSAGES.md |
| 353 | `XC_SetActivateTopWindow` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 354 | `XC_SetCallBack_LoadLayout` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 355 | `XC_SetD2dTextAntialiasMode` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 356 | `XC_SetD2dTextRenderingMode` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 357 | `XC_SetDefaultFont` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference |
| 358 | `XC_SetLayoutFrameColor` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 359 | `XC_SetPaintFrequency` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 360 | `XC_SetProperty` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 361 | `XC_SetTextRenderingHint` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 362 | `XC_SetWindowIcon` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 363 | `XC_ShowLayoutFrame` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 364 | `XC_ShowSvgFrame` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 365 | `XC_Sys_ShellExecute` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 366 | `XC_UnicodeToAnsi` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 367 | `XC_atoutf8` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 368 | `XC_atow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 369 | `XC_fftow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 370 | `XC_ftoa` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 371 | `XC_ftow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 372 | `XC_hWindowFromHWnd` | XC_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 373 | `XC_i64tow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 374 | `XC_itoa` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 375 | `XC_itow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 376 | `XC_utf8toa` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 377 | `XC_utf8tow` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 378 | `XC_utf8towEx` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 379 | `XC_wtoa` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 380 | `XC_wtoutf8` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 381 | `XC_wtoutf8Ex` | XC_ | implemented | phase 3 (object model, windows, widgets) | implemented: verified against the isolated reference (utility subset) |
| 382 | `XComboBox_AddItemImage` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 383 | `XComboBox_AddItemImageEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 384 | `XComboBox_AddItemText` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 385 | `XComboBox_AddItemTextEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 386 | `XComboBox_BindAdapter` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 387 | `XComboBox_Create` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 388 | `XComboBox_CreateAdapter` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 389 | `XComboBox_DeleteColumnAll` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 390 | `XComboBox_DeleteItem` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 391 | `XComboBox_DeleteItemAll` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 392 | `XComboBox_DeleteItemEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 393 | `XComboBox_EnableDrawButton` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 394 | `XComboBox_EnableDropHeightFixed` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 395 | `XComboBox_EnableEdit` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 396 | `XComboBox_GetAdapter` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 397 | `XComboBox_GetButtonRect` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 398 | `XComboBox_GetCount` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 399 | `XComboBox_GetCountColumn` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 400 | `XComboBox_GetDropHeight` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 401 | `XComboBox_GetItemFloat` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 402 | `XComboBox_GetItemFloatEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 403 | `XComboBox_GetItemImage` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 404 | `XComboBox_GetItemImageEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 405 | `XComboBox_GetItemInt` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 406 | `XComboBox_GetItemIntEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 407 | `XComboBox_GetItemTemplate` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 408 | `XComboBox_GetItemText` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 409 | `XComboBox_GetItemTextEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 410 | `XComboBox_GetSelItem` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 411 | `XComboBox_GetState` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 412 | `XComboBox_InsertItemImage` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 413 | `XComboBox_InsertItemImageEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 414 | `XComboBox_InsertItemText` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 415 | `XComboBox_InsertItemTextEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 416 | `XComboBox_PopupDropList` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 417 | `XComboBox_SetBindName` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 418 | `XComboBox_SetButtonSize` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 419 | `XComboBox_SetDropHeight` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 420 | `XComboBox_SetItemFloat` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 421 | `XComboBox_SetItemFloatEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 422 | `XComboBox_SetItemImage` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 423 | `XComboBox_SetItemImageEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 424 | `XComboBox_SetItemInt` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 425 | `XComboBox_SetItemIntEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 426 | `XComboBox_SetItemTemplate` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 427 | `XComboBox_SetItemTemplateXML` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 428 | `XComboBox_SetItemTemplateXMLFromMem` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 429 | `XComboBox_SetItemTemplateXMLFromString` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 430 | `XComboBox_SetItemTemplateXMLFromZipRes` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 431 | `XComboBox_SetItemText` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 432 | `XComboBox_SetItemTextEx` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 433 | `XComboBox_SetSelItem` | XComboBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 434 | `XDateTime_Create` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 435 | `XDateTime_EnableSplitSlash` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 436 | `XDateTime_GetButton` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 437 | `XDateTime_GetDate` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 438 | `XDateTime_GetSelBkColor` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 439 | `XDateTime_GetStyle` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 440 | `XDateTime_GetTime` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 441 | `XDateTime_Popup` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 442 | `XDateTime_SetDate` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 443 | `XDateTime_SetSelBkColor` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 444 | `XDateTime_SetStyle` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 445 | `XDateTime_SetTime` | XDateTime_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 446 | `XDebug_OutputDebugStringA` | XDebug_ | implemented | phase 5 (remaining utilities and formats) | implemented: debug-output family; DBWIN-captured bytes are identical to the isolated reference |
| 447 | `XDebug_OutputDebugStringW` | XDebug_ | implemented | phase 5 (remaining utilities and formats) | implemented: debug-output family; DBWIN-captured bytes are identical to the isolated reference |
| 448 | `XDebug_Print` | XDebug_ | implemented | phase 5 (remaining utilities and formats) | implemented: debug-output family; DBWIN-captured bytes are identical to the isolated reference |
| 449 | `XDebug_Set_OutputDebugString_UTF8` | XDebug_ | implemented | phase 5 (remaining utilities and formats) | implemented: debug-output family; DBWIN-captured bytes are identical to the isolated reference |
| 450 | `XDraw_ClearClip` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 451 | `XDraw_ConvRect` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: caller-HDC DPI96 coordinate helpers; mutable RECT backing, by-value XY, guards, complete BGRA buffers and caller ownership match the isolated reference; non96 paint canvas remains W06; see EVIDENCE-XDRAW-HELPERS.md |
| 452 | `XDraw_ConvXY` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: caller-HDC DPI96 coordinate helpers; mutable RECT backing, by-value XY, guards, complete BGRA buffers and caller ownership match the isolated reference; non96 paint canvas remains W06; see EVIDENCE-XDRAW-HELPERS.md |
| 453 | `XDraw_Create` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 454 | `XDraw_CreateGDI` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 455 | `XDraw_D2D_Clear` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 456 | `XDraw_Destroy` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 457 | `XDraw_Dottedline` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 458 | `XDraw_DottedlineF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 459 | `XDraw_DrawArc` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 460 | `XDraw_DrawArcF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 461 | `XDraw_DrawCurve` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 462 | `XDraw_DrawCurveF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 463 | `XDraw_DrawEllipse` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 464 | `XDraw_DrawEllipseF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 465 | `XDraw_DrawEllipseRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 466 | `XDraw_DrawGradientEllipse` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 467 | `XDraw_DrawGroupBox_Rect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 468 | `XDraw_DrawGroupBox_RoundRect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 469 | `XDraw_DrawImageExAlpha` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 470 | `XDraw_DrawLine` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 471 | `XDraw_DrawLineF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 472 | `XDraw_DrawPolygon` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 473 | `XDraw_DrawPolygonF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 474 | `XDraw_DrawPolygonRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 475 | `XDraw_DrawRect` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 476 | `XDraw_DrawRectF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 477 | `XDraw_DrawRoundRect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 478 | `XDraw_DrawRoundRectEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 479 | `XDraw_DrawRoundRectExF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 480 | `XDraw_DrawRoundRectF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 481 | `XDraw_DrawRoundRectGradientRotate2` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 482 | `XDraw_DrawRoundRectRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 483 | `XDraw_DrawSvg` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 484 | `XDraw_DrawSvgEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 485 | `XDraw_DrawSvgSize` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 486 | `XDraw_DrawSvgSrc` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 487 | `XDraw_DrawText` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 488 | `XDraw_DrawTextF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 489 | `XDraw_DrawTextGradientRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 490 | `XDraw_DrawTextUnderline` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 491 | `XDraw_DrawTextUnderlineF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 492 | `XDraw_EnableSmoothingMode` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 493 | `XDraw_EnableWndTransparent` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 494 | `XDraw_FillCheckerboard` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 495 | `XDraw_FillEllipse` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 496 | `XDraw_FillEllipseF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 497 | `XDraw_FillEllipseRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 498 | `XDraw_FillGradientEllipse` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 499 | `XDraw_FillPolygon` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 500 | `XDraw_FillPolygonF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 501 | `XDraw_FillPolygonRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 502 | `XDraw_FillRect` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 503 | `XDraw_FillRectColor` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: caller-HDC DPI96 three-argument color fills; RGBA, transparency, unshifted fractional rectangles and persistent brush/reversed-bound ordering match isolated reference full buffers; non96 paint canvas remains W06; see EVIDENCE-XDRAW-HELPERS.md |
| 504 | `XDraw_FillRectColorF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: caller-HDC DPI96 three-argument color fills; RGBA, transparency, unshifted fractional rectangles and persistent brush/reversed-bound ordering match isolated reference full buffers; non96 paint canvas remains W06; see EVIDENCE-XDRAW-HELPERS.md |
| 505 | `XDraw_FillRectF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 506 | `XDraw_FillRoundRect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 507 | `XDraw_FillRoundRectEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 508 | `XDraw_FillRoundRectExF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 509 | `XDraw_FillRoundRectF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 510 | `XDraw_FillRoundRectGradientRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 511 | `XDraw_FillRoundRectRotate` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 512 | `XDraw_FocusRect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 513 | `XDraw_FocusRectF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 514 | `XDraw_GDI_AlphaBlend` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 515 | `XDraw_GDI_BitBlt` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 516 | `XDraw_GDI_BitBlt2` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 517 | `XDraw_GDI_CreatePen` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 518 | `XDraw_GDI_CreatePolygonRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 519 | `XDraw_GDI_CreateRectRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 520 | `XDraw_GDI_CreateRoundRectRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 521 | `XDraw_GDI_CreateSolidBrush` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 522 | `XDraw_GDI_DrawIconEx` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 523 | `XDraw_GDI_Ellipse` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 524 | `XDraw_GDI_FillRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 525 | `XDraw_GDI_FrameRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 526 | `XDraw_GDI_LineTo` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 527 | `XDraw_GDI_MoveToEx` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 528 | `XDraw_GDI_Polyline` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 529 | `XDraw_GDI_Rectangle` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 530 | `XDraw_GDI_RestoreGDIOBJ` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 531 | `XDraw_GDI_SelectClipRgn` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 532 | `XDraw_GDI_SetBkMode` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 533 | `XDraw_GDI_SetPixel` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native Win32 GDI pixels/state/ownership on caller DCs; 937 observations across the 20-export family match the isolated reference (family total, not per-export coverage); full BGRA buffers and owned brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md |
| 534 | `XDraw_GetD2dBitmap` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 535 | `XDraw_GetD2dFactory` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 536 | `XDraw_GetD2dRenderTarget` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 537 | `XDraw_GetD2dWICFactory` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 538 | `XDraw_GetD2dWriteFactory` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 539 | `XDraw_GetFont` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 540 | `XDraw_GetHDC` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 541 | `XDraw_GetOffset` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 542 | `XDraw_GetOffsetWnd` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 543 | `XDraw_Gif` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 544 | `XDraw_GradientDrawPolygon` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 545 | `XDraw_GradientFill` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 546 | `XDraw_GradientFill2` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 547 | `XDraw_GradientFill2F` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 548 | `XDraw_GradientFill4` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 549 | `XDraw_GradientFill4F` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 550 | `XDraw_GradientFillPolygon` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 551 | `XDraw_Image` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 552 | `XDraw_ImageAdaptive` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 553 | `XDraw_ImageAdaptiveF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 554 | `XDraw_ImageEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 555 | `XDraw_ImageExF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 556 | `XDraw_ImageF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 557 | `XDraw_ImageMask` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 558 | `XDraw_ImageMaskEllipse` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 559 | `XDraw_ImageMaskRect` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 560 | `XDraw_ImageSuper` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 561 | `XDraw_ImageSuperEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 562 | `XDraw_ImageSuperExF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 563 | `XDraw_ImageSuperF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 564 | `XDraw_ImageSuperMask` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 565 | `XDraw_ImageTile` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 566 | `XDraw_ImageTileF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 567 | `XDraw_SetBrushColor` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 568 | `XDraw_SetClipRect` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 569 | `XDraw_SetD2dTextRenderingMode` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 570 | `XDraw_SetFont` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 571 | `XDraw_SetLineWidth` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 572 | `XDraw_SetLineWidthF` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ state and primitives on caller HDCs; full BGRA buffers match the isolated reference and native controls; see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs |
| 573 | `XDraw_SetOffset` | XDraw_ | implemented | phase 4 (rendering, images, SVG) | implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with brush offset state and the canvas factory getters; 13 observations are identical to the isolated reference |
| 574 | `XDraw_SetTextAlign` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 575 | `XDraw_SetTextRenderingHint` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 576 | `XDraw_SetTextVertical` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 577 | `XDraw_TextOut` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 578 | `XDraw_TextOutA` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 579 | `XDraw_TextOutAF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 580 | `XDraw_TextOutEx` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 581 | `XDraw_TextOutExF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 582 | `XDraw_TextOutF` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 583 | `XDraw_TriangularArrow` | XDraw_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 584 | `XEase_Back` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 585 | `XEase_Bounce` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 586 | `XEase_Circ` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 587 | `XEase_Cubic` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 588 | `XEase_Elastic` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 589 | `XEase_Ex` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 590 | `XEase_Expo` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 591 | `XEase_Linear` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 592 | `XEase_Quad` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 593 | `XEase_Quart` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 594 | `XEase_Quint` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 595 | `XEase_Sine` | XEase_ | implemented | phase 5 (remaining utilities and formats) | implemented: bit-exact against the isolated reference (12/12 easing exports) |
| 596 | `XEditColor_Create` | XEditColor_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 597 | `XEditColor_GetColor` | XEditColor_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 598 | `XEditColor_SetColor` | XEditColor_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 599 | `XEditFile_Create` | XEditFile_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 600 | `XEditFile_SetDefaultFile` | XEditFile_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 601 | `XEditFile_SetOpenFileType` | XEditFile_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 602 | `XEditFile_SetRelativeDir` | XEditFile_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 603 | `XEditFolder_Create` | XEditFolder_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 604 | `XEditFolder_SetDefaultDir` | XEditFolder_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 605 | `XEditSet_Create` | XEditSet_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 606 | `XEdit_AddByStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 607 | `XEdit_AddChatBegin` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 608 | `XEdit_AddChatEnd` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 609 | `XEdit_AddData` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 610 | `XEdit_AddObject` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 611 | `XEdit_AddStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 612 | `XEdit_AddStyleEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 613 | `XEdit_AddText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 614 | `XEdit_AddTextEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 615 | `XEdit_AddTextUser` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 616 | `XEdit_AutoScroll` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 617 | `XEdit_AutoScrollEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 618 | `XEdit_CancelSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 619 | `XEdit_ClipboardCopy` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 620 | `XEdit_ClipboardCopyAll` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 621 | `XEdit_ClipboardCut` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 622 | `XEdit_ClipboardPaste` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 623 | `XEdit_CommentSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 624 | `XEdit_CopySelectTextFormatToClipboard` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 625 | `XEdit_Create` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 626 | `XEdit_CreateEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 627 | `XEdit_Delete` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 628 | `XEdit_DeleteRow` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 629 | `XEdit_DeleteSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 630 | `XEdit_EnableAutoCancelSel` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 631 | `XEdit_EnableAutoSelAll` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 632 | `XEdit_EnableAutoWrap` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 633 | `XEdit_EnableForwardBack` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 634 | `XEdit_EnableMultiLine` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 635 | `XEdit_EnablePassword` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 636 | `XEdit_EnableReadOnly` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 637 | `XEdit_EnableUrlUnderline` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 638 | `XEdit_ForwardBack_Skip` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 639 | `XEdit_FreeData` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 640 | `XEdit_GetAt` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 641 | `XEdit_GetChatFlags` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 642 | `XEdit_GetCurCol` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 643 | `XEdit_GetCurPos` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 644 | `XEdit_GetCurPosEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 645 | `XEdit_GetCurRow` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 646 | `XEdit_GetData` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 647 | `XEdit_GetLength` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 648 | `XEdit_GetLengthRow` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 649 | `XEdit_GetPoint` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 650 | `XEdit_GetRowCount` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 651 | `XEdit_GetRowCountEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 652 | `XEdit_GetSelectRange` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 653 | `XEdit_GetSelectText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 654 | `XEdit_GetSelectTextLength` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 655 | `XEdit_GetSelectText_Temp` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 656 | `XEdit_GetStyleInfo` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 657 | `XEdit_GetText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 658 | `XEdit_GetTextRow` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 659 | `XEdit_GetTextRow_Temp` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 660 | `XEdit_GetText_Temp` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 661 | `XEdit_GetVisibleRowRange` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 662 | `XEdit_GoBack` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 663 | `XEdit_GoForward` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 664 | `XEdit_IndentationSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 665 | `XEdit_InsertChatBegin` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 666 | `XEdit_InsertObject` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 667 | `XEdit_InsertText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 668 | `XEdit_InsertTextEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 669 | `XEdit_IsAutoWrap` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 670 | `XEdit_IsEmpty` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 671 | `XEdit_IsInSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 672 | `XEdit_IsMultiLine` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 673 | `XEdit_IsPassword` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 674 | `XEdit_IsReadOnly` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 675 | `XEdit_ModifyStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 676 | `XEdit_MoveEnd` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 677 | `XEdit_PosToRowCol` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 678 | `XEdit_Redo` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 679 | `XEdit_ReleaseStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 680 | `XEdit_RowColToPos` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 681 | `XEdit_SelectAll` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 682 | `XEdit_SetBackFont` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 683 | `XEdit_SetCaretColor` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 684 | `XEdit_SetCaretWidth` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 685 | `XEdit_SetCharSpaceSize` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 686 | `XEdit_SetChatIndentation` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 687 | `XEdit_SetChatMaxWidth` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 688 | `XEdit_SetCurPos` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 689 | `XEdit_SetCurPosEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 690 | `XEdit_SetCurStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 691 | `XEdit_SetDefaultText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 692 | `XEdit_SetDefaultTextColor` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 693 | `XEdit_SetPasswordCharacter` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 694 | `XEdit_SetRowHeight` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 695 | `XEdit_SetRowHeightEx` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 696 | `XEdit_SetRowSpace` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 697 | `XEdit_SetSelect` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 698 | `XEdit_SetSelectBkColor` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 699 | `XEdit_SetSelectTextStyle` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 700 | `XEdit_SetSpaceSize` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 701 | `XEdit_SetTabSpace` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 702 | `XEdit_SetText` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 703 | `XEdit_SetTextAlign` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 704 | `XEdit_SetTextInt` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 705 | `XEdit_Undo` | XEdit_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 706 | `XEditorTable_AddClass` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 707 | `XEditorTable_AddFunction` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 708 | `XEditorTable_AddGlobalVar` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 709 | `XEditorTable_AddGlobalVar2` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 710 | `XEditorTable_AddLocalVar` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 711 | `XEditorTable_AddMemberVar` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 712 | `XEditorTable_AddNewClass` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 713 | `XEditorTable_AddNewClassFunction` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 714 | `XEditorTable_AddNewFunction` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 715 | `XEditorTable_AddNullRow` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 716 | `XEditorTable_AddProperty` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 717 | `XEditorTable_AddRowTextLength` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 718 | `XEditorTable_CheckMenuFlags` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 719 | `XEditorTable_Create` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 720 | `XEditorTable_DeleteRow` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 721 | `XEditorTable_GetLineno` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 722 | `XEditorTable_Update` | XEditorTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 723 | `XEditor_AddConst` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 724 | `XEditor_AddExcludeDefVarKeyword` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 725 | `XEditor_AddFunction` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 726 | `XEditor_AddKeyword` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 727 | `XEditor_AdjustLayout_Handle_FlowLine_if_else` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 728 | `XEditor_ClearBookmark` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 729 | `XEditor_ClearBreakpoint` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 730 | `XEditor_Create` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 731 | `XEditor_EnableAutoBracketPair` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 732 | `XEditor_EnableBgText` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 733 | `XEditor_EnableConvertChar` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 734 | `XEditor_EnableMarginBreakpoint` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 735 | `XEditor_Expand` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 736 | `XEditor_ExpandAll` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 737 | `XEditor_ExpandEx` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 738 | `XEditor_ExpandSwitch` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 739 | `XEditor_FunArgsExpand_AddArg` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 740 | `XEditor_FunArgsExpand_Expand` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 741 | `XEditor_GetBreakpointCount` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 742 | `XEditor_GetBreakpoints` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 743 | `XEditor_GetColor` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 744 | `XEditor_GetDepth` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 745 | `XEditor_GetDepthEx` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 746 | `XEditor_GetExpandState` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 747 | `XEditor_GetRunRow` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 748 | `XEditor_HitKey` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 749 | `XEditor_IsBreakpoint` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 750 | `XEditor_IsEmptyRow` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 751 | `XEditor_IsPinYin` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 752 | `XEditor_PasteText` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 753 | `XEditor_RemoveBookmark` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 754 | `XEditor_RemoveBreakpoint` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 755 | `XEditor_SetAutoMatchMode` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 756 | `XEditor_SetAutoMatchSelectMode` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 757 | `XEditor_SetBgTexts` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 758 | `XEditor_SetBreakpoint` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 759 | `XEditor_SetCallback_AutoMatch` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 760 | `XEditor_SetCallback_AutoMatchClose` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 761 | `XEditor_SetCallback_AutoMatchOption` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 762 | `XEditor_SetCallback_FunctionBgText` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 763 | `XEditor_SetCallback_FunctionCopyText` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 764 | `XEditor_SetCallback_FunctionExpand` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 765 | `XEditor_SetCallback_FunctionExpandAutoMatch` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 766 | `XEditor_SetCallback_FunctionPasteText` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 767 | `XEditor_SetCallback_GetColor` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 768 | `XEditor_SetCallback_GetRowRype` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 769 | `XEditor_SetCallback_IsFunction` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 770 | `XEditor_SetCallback_PopupFunArgs` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 771 | `XEditor_SetCallback_PopupTips` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 772 | `XEditor_SetColor` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 773 | `XEditor_SetCurRow` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 774 | `XEditor_SetError` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 775 | `XEditor_SetExpandState` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 776 | `XEditor_SetIcon` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 777 | `XEditor_SetRunRow` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 778 | `XEditor_SetSelectKey` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 779 | `XEditor_SetTipsDelay` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 780 | `XEditor_SwitchBookmark` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 781 | `XEditor_ToExpandRow` | XEditor_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 782 | `XEle_AddBkBorder` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 783 | `XEle_AddBkFill` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 784 | `XEle_AddBkImage` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 785 | `XEle_AddChild` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 786 | `XEle_AdjustLayout` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 787 | `XEle_AdjustLayoutEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 788 | `XEle_ClearBkInfo` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 789 | `XEle_Create` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 790 | `XEle_Destroy` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 791 | `XEle_DrawEle` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 792 | `XEle_DrawFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 793 | `XEle_Enable` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 794 | `XEle_EnableBkTransparent` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 795 | `XEle_EnableCanvas` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 796 | `XEle_EnableDrawBorder` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 797 | `XEle_EnableDrawFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 798 | `XEle_EnableEvent_XE_MOUSEWHEEL` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 799 | `XEle_EnableEvent_XE_PAINT_END` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 800 | `XEle_EnableFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 801 | `XEle_EnableKeyTab` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 802 | `XEle_EnableMouseThrough` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 803 | `XEle_EnableSwitchFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 804 | `XEle_EnableTopmost` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 805 | `XEle_EnableTransparentChannel` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 806 | `XEle_GetAlpha` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 807 | `XEle_GetBkInfoCount` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 808 | `XEle_GetBkManager` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 809 | `XEle_GetBkManagerEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 810 | `XEle_GetBorderSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 811 | `XEle_GetChildByID` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 812 | `XEle_GetChildByIndex` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 813 | `XEle_GetChildCount` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 814 | `XEle_GetClientRect` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 815 | `XEle_GetContentSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 816 | `XEle_GetCursor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 817 | `XEle_GetFocusBorderColor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 818 | `XEle_GetFont` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 819 | `XEle_GetFontEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 820 | `XEle_GetHeight` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 821 | `XEle_GetPadding` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 822 | `XEle_GetPosition` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 823 | `XEle_GetRect` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 824 | `XEle_GetRectLogic` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 825 | `XEle_GetSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 826 | `XEle_GetStateFlags` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 827 | `XEle_GetTextColor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 828 | `XEle_GetTextColorEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 829 | `XEle_GetToolTip` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 830 | `XEle_GetUserData` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 831 | `XEle_GetWidth` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 832 | `XEle_GetWndClientRect` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 833 | `XEle_GetWndClientRectDPI` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 834 | `XEle_GetZOrder` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 835 | `XEle_HitChildEle` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 836 | `XEle_InsertChild` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 837 | `XEle_IsBkTransparent` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 838 | `XEle_IsChildEle` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 839 | `XEle_IsDrawFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 840 | `XEle_IsEnable` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 841 | `XEle_IsEnableCanvas` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 842 | `XEle_IsEnableEvent_XE_PAINT_END` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 843 | `XEle_IsEnableFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 844 | `XEle_IsEnable_XE_MOUSEWHEEL` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 845 | `XEle_IsFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 846 | `XEle_IsFocusEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 847 | `XEle_IsKeyTab` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 848 | `XEle_IsMouseThrough` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 849 | `XEle_IsSwitchFocus` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 850 | `XEle_KillXCTimer` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 851 | `XEle_PointClientToWndClient` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 852 | `XEle_PointClientToWndClientDPI` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 853 | `XEle_PointWndClientToEleClient` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 854 | `XEle_PopupToolTip` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 855 | `XEle_PostEvent` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 856 | `XEle_RectClientToWndClient` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 857 | `XEle_RectClientToWndClientDPI` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 858 | `XEle_RectWndClientToEleClient` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 859 | `XEle_Redraw` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 860 | `XEle_RedrawRect` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 861 | `XEle_RegEventC` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 862 | `XEle_RegEventC1` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 863 | `XEle_Remove` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 864 | `XEle_RemoveEventC` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 865 | `XEle_SendEvent` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 866 | `XEle_SetAlpha` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 867 | `XEle_SetBkInfo` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 868 | `XEle_SetBkManager` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 869 | `XEle_SetBorderSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 870 | `XEle_SetCapture` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 871 | `XEle_SetCursor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 872 | `XEle_SetDragBorder` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 873 | `XEle_SetDragBorderBindEle` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 874 | `XEle_SetFocusBorderColor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 875 | `XEle_SetFont` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 876 | `XEle_SetHeight` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 877 | `XEle_SetLockScroll` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 878 | `XEle_SetMaxSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 879 | `XEle_SetMinSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 880 | `XEle_SetPadding` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 881 | `XEle_SetPosition` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 882 | `XEle_SetPositionLogic` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 883 | `XEle_SetRect` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 884 | `XEle_SetRectEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 885 | `XEle_SetRectLogic` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 886 | `XEle_SetSize` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 887 | `XEle_SetTextColor` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 888 | `XEle_SetToolTip` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 889 | `XEle_SetToolTipDuration` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 890 | `XEle_SetToolTipEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 891 | `XEle_SetUserData` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 892 | `XEle_SetWidth` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 893 | `XEle_SetXCTimer` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 894 | `XEle_SetZOrder` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 895 | `XEle_SetZOrderEx` | XEle_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 896 | `XExitXCGUI` | OTHER | implemented | phase 3 (object model, windows, widgets) | implemented: real COM/GDI+/D2D/WIC/DWrite initialisation plus the init state machine and window-class registry; the full state machine is measured against the isolated reference, including the process-terminating re-entry paths |
| 897 | `XFloatWnd_EnableCaptionContent` | XFloatWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 898 | `XFloatWnd_GetCaptionButtonClose` | XFloatWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 899 | `XFloatWnd_GetCaptionShapeText` | XFloatWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 900 | `XFloatWnd_GetTitle` | XFloatWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 901 | `XFloatWnd_SetTitle` | XFloatWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 902 | `XFont_AddRef` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 903 | `XFont_Create` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 904 | `XFont_CreateEx` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 905 | `XFont_CreateFromFile` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: GDI+/DirectWrite private File/Mem/Res fonts; getters, four measurements, format order and full RGB scenes against the isolated reference; native failure boundaries recorded separately; lifetime, recovery and fresh dynamic/linked package PASS; see EVIDENCE-FONT-PRIVATE-INPUTS.md |
| 906 | `XFont_CreateFromFont` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 907 | `XFont_CreateFromHFONT` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 908 | `XFont_CreateFromLOGFONTW` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 909 | `XFont_CreateFromMem` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: GDI+/DirectWrite private File/Mem/Res fonts; getters, four measurements, format order and full RGB scenes against the isolated reference; native failure boundaries recorded separately; lifetime, recovery and fresh dynamic/linked package PASS; see EVIDENCE-FONT-PRIVATE-INPUTS.md |
| 910 | `XFont_CreateFromRes` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: GDI+/DirectWrite private File/Mem/Res fonts; getters, four measurements, format order and full RGB scenes against the isolated reference; native failure boundaries recorded separately; lifetime, recovery and fresh dynamic/linked package PASS; see EVIDENCE-FONT-PRIVATE-INPUTS.md |
| 911 | `XFont_CreateFromZip` | XFont_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 912 | `XFont_CreateFromZipMem` | XFont_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 913 | `XFont_Destroy` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 914 | `XFont_EnableAutoDestroy` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 915 | `XFont_GetFont` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 916 | `XFont_GetFontInfo` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 917 | `XFont_GetLOGFONTW` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 918 | `XFont_GetRefCount` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 919 | `XFont_GetUnderlineEdit` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 920 | `XFont_Release` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 921 | `XFont_SetUnderlineEdit` | XFont_ | implemented | phase 4 (rendering, images, SVG) | implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference |
| 922 | `XFrameWnd_AddPane` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 923 | `XFrameWnd_Attach` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 924 | `XFrameWnd_Create` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 925 | `XFrameWnd_CreateEx` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 926 | `XFrameWnd_GetDragFloatWndTopFlag` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 927 | `XFrameWnd_GetLayoutAreaRect` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 928 | `XFrameWnd_GetPaneSplitBarWidth` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 929 | `XFrameWnd_GetViewRect` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 930 | `XFrameWnd_LoadLayoutFile` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 931 | `XFrameWnd_MergePane` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 932 | `XFrameWnd_SaveLayoutToFile` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 933 | `XFrameWnd_SetLayoutMargin` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 934 | `XFrameWnd_SetPaneSplitBarColor` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 935 | `XFrameWnd_SetPaneSplitBarWidth` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 936 | `XFrameWnd_SetTabBarHeight` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 937 | `XFrameWnd_SetView` | XFrameWnd_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 938 | `XImage_AddRef` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 939 | `XImage_Destroy` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 940 | `XImage_EnableAutoDestroy` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 941 | `XImage_EnableCenter` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: raw per-frame BOOL, independent defaults and real natural-size picture position/clipping match isolated reference; refresh/reuse and package lifetime verified; 144-DPI renderer sampling remains pending; see EVIDENCE-XIMAGE-CENTER.md |
| 942 | `XImage_EnableTranColor` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: per-frame enable and source ARGB matching agree with isolated reference; setters do not enable filtering, ordinary color matches alpha255, and Ex matches its source alpha; all six GDI+ modes consume the filter while hardware D2D retains no-filter behavior; complete-client RGB, parent clip, shared-source ModifyData, native ImageAttributes failure recovery and fresh public-header/LIB package consumers verified; see EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md |
| 943 | `XImage_GetDrawType` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 944 | `XImage_GetGdiplusBitmap` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 945 | `XImage_GetHeight` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 946 | `XImage_GetImageSrc` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 947 | `XImage_GetRefCount` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 948 | `XImage_GetSvg` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 949 | `XImage_GetWicBitMap` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 950 | `XImage_GetWidth` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 951 | `XImage_IsAdaptive` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 952 | `XImage_IsCenter` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: raw per-frame BOOL, independent defaults and real natural-size picture position/clipping match isolated reference; refresh/reuse and package lifetime verified; 144-DPI renderer sampling remains pending; see EVIDENCE-XIMAGE-CENTER.md |
| 953 | `XImage_IsStretch` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 954 | `XImage_IsTile` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 955 | `XImage_LoadFile` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 956 | `XImage_LoadFileAdaptive` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 957 | `XImage_LoadFileRect` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 958 | `XImage_LoadFromData` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 959 | `XImage_LoadFromExtractIcon` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: ExtractIconW first-group and native GDI+/WIC icon pixels match isolated reference; temporary HICON cleanup, file deletion, refs and type63 parent clipping verified; fresh public-header/LIB consumers and actual package unload pass; see EVIDENCE-XIMAGE-EXTRACT-ICON.md |
| 960 | `XImage_LoadFromHBITMAP` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 961 | `XImage_LoadFromHICON` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 962 | `XImage_LoadFromImage` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory crop and native GDI+ copy match isolated reference; backend bounds, pixel formats, independent storage and publication rollback exercised |
| 963 | `XImage_LoadMemory` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 964 | `XImage_LoadMemoryAdaptive` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory/resource adaptive frames match isolated reference signed margins, default state, native pixels and references; real type63 pictures including parent clip, failure rollback and fresh public-header/LIB package consumers verified; reference WIC resource modules remain loaded through final native reads; see EVIDENCE-XIMAGE-ADAPTIVE-INPUTS.md |
| 965 | `XImage_LoadMemoryRect` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory crop and native GDI+ copy match isolated reference; backend bounds, pixel formats, independent storage and publication rollback exercised |
| 966 | `XImage_LoadRes` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 967 | `XImage_LoadResAdaptive` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory/resource adaptive frames match isolated reference signed margins, default state, native pixels and references; real type63 pictures including parent clip, failure rollback and fresh public-header/LIB package consumers verified; reference WIC resource modules remain loaded through final native reads; see EVIDENCE-XIMAGE-ADAPTIVE-INPUTS.md |
| 968 | `XImage_LoadSrc` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 969 | `XImage_LoadSvg` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 970 | `XImage_LoadSvgFile` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 971 | `XImage_LoadSvgString` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 972 | `XImage_LoadSvgStringUtf8` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 973 | `XImage_LoadSvgStringW` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 974 | `XImage_LoadZip` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 975 | `XImage_LoadZipAdaptive` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 976 | `XImage_LoadZipMem` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 977 | `XImage_LoadZipRect` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 978 | `XImage_LoadZipRes` | XImage_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 979 | `XImage_ModifyData` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 980 | `XImage_Release` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 981 | `XImage_SetDrawType` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 982 | `XImage_SetDrawTypeAdaptive` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: six per-frame draw modes are consumed by real type63 pictures through native GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md |
| 983 | `XImage_SetRotateAngle` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: exact old-float return and independent per-frame angles match isolated reference; native GDI+ rotation in six modes and hardware D2D natural/adaptive/tile/border rotation, including installed D2D stretch/fixed-ratio angle non-consumption, match complete-client RGB; parent clipping, following draws, source lifetime and fresh public-header/LIB package verified; nonfinite angles are state-only; see EVIDENCE-XIMAGE-ROTATION.md |
| 984 | `XImage_SetScaleSize` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: signed per-frame scale and valid-only split state, effective getters and all six native draw modes match isolated reference; shared-source ModifyData, independent peer state and real parent clipping verified at 96/144 DPI and even/odd origins; fresh public-header/LIB package consumers pass fixed complete RGB and actual unload; see EVIDENCE-XIMAGE-SIZE-SPLIT.md |
| 985 | `XImage_SetSplitEqual` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: signed per-frame scale and valid-only split state, effective getters and all six native draw modes match isolated reference; shared-source ModifyData, independent peer state and real parent clipping verified at 96/144 DPI and even/odd origins; fresh public-header/LIB package consumers pass fixed complete RGB and actual unload; see EVIDENCE-XIMAGE-SIZE-SPLIT.md |
| 986 | `XImage_SetTranColor` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: per-frame enable and source ARGB matching agree with isolated reference; setters do not enable filtering, ordinary color matches alpha255, and Ex matches its source alpha; all six GDI+ modes consume the filter while hardware D2D retains no-filter behavior; complete-client RGB, parent clip, shared-source ModifyData, native ImageAttributes failure recovery and fresh public-header/LIB package consumers verified; see EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md |
| 987 | `XImage_SetTranColorEx` | XImage_ | implemented | phase 4 (rendering, images, SVG) | implemented: per-frame enable and source ARGB matching agree with isolated reference; setters do not enable filtering, ordinary color matches alpha255, and Ex matches its source alpha; all six GDI+ modes consume the filter while hardware D2D retains no-filter behavior; complete-client RGB, parent clip, shared-source ModifyData, native ImageAttributes failure recovery and fresh public-header/LIB package consumers verified; see EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md |
| 988 | `XImgSrc_AddRef` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 989 | `XImgSrc_Destroy` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 990 | `XImgSrc_EnableAutoDestroy` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 991 | `XImgSrc_GetFile` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 992 | `XImgSrc_GetGdiplusBitmap` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 993 | `XImgSrc_GetHeight` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 994 | `XImgSrc_GetRefCount` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 995 | `XImgSrc_GetWicBitMap` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 996 | `XImgSrc_GetWidth` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 997 | `XImgSrc_LoadFile` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 998 | `XImgSrc_LoadFileRect` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 999 | `XImgSrc_LoadFromData` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 1000 | `XImgSrc_LoadFromExtractIcon` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: ExtractIconW first-group and native GDI+/WIC icon pixels match isolated reference; temporary HICON cleanup, file deletion, refs and type63 parent clipping verified; fresh public-header/LIB consumers and actual package unload pass; see EVIDENCE-XIMAGE-EXTRACT-ICON.md |
| 1001 | `XImgSrc_LoadFromHBITMAP` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 1002 | `XImgSrc_LoadFromHICON` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 1003 | `XImgSrc_LoadFromImage` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory crop and native GDI+ copy match isolated reference; backend bounds, pixel formats, independent storage and publication rollback exercised |
| 1004 | `XImgSrc_LoadMemory` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 1005 | `XImgSrc_LoadMemoryRect` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: encoded-memory crop and native GDI+ copy match isolated reference; backend bounds, pixel formats, independent storage and publication rollback exercised |
| 1006 | `XImgSrc_LoadRes` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real encoded-memory, resource and native bitmap/icon sources; source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; actual package consumers, publication rollback and unload verified; see EVIDENCE-XIMAGE-INPUTS.md |
| 1007 | `XImgSrc_LoadZip` | XImgSrc_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1008 | `XImgSrc_LoadZipMem` | XImgSrc_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1009 | `XImgSrc_LoadZipRect` | XImgSrc_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1010 | `XImgSrc_LoadZipRes` | XImgSrc_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1011 | `XImgSrc_ModifyData` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 1012 | `XImgSrc_Release` | XImgSrc_ | implemented | phase 4 (rendering, images, SVG) | implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; input copies, shared replacement, native pointers and reference ownership match isolated reference; actual package calls and native unload verified; see EVIDENCE-XIMAGE-DATA.md |
| 1013 | `XInitXCGUI` | OTHER | implemented | phase 3 (object model, windows, widgets) | implemented: real COM/GDI+/D2D/WIC/DWrite initialisation plus the init state machine and window-class registry; the full state machine is measured against the isolated reference, including the process-terminating re-entry paths |
| 1014 | `XLayoutBox_EnableAutoWrap` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1015 | `XLayoutBox_EnableHorizon` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1016 | `XLayoutBox_EnableOverflowHide` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1017 | `XLayoutBox_SetAlignBaseline` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1018 | `XLayoutBox_SetAlignH` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1019 | `XLayoutBox_SetAlignV` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1020 | `XLayoutBox_SetSpace` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1021 | `XLayoutBox_SetSpaceRow` | XLayoutBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1022 | `XLayoutFrame_Create` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1023 | `XLayoutFrame_CreateEx` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1024 | `XLayoutFrame_EnableLayout` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1025 | `XLayoutFrame_GetHeightIn` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1026 | `XLayoutFrame_GetWidthIn` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1027 | `XLayoutFrame_IsEnableLayout` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1028 | `XLayoutFrame_ShowLayoutFrame` | XLayoutFrame_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1029 | `XLayout_Create` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1030 | `XLayout_CreateEx` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1031 | `XLayout_EnableLayout` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1032 | `XLayout_GetHeightIn` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1033 | `XLayout_GetWidthIn` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1034 | `XLayout_IsEnableLayout` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1035 | `XLayout_ShowLayoutFrame` | XLayout_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1036 | `XListBox_AddItemImage` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1037 | `XListBox_AddItemImageEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1038 | `XListBox_AddItemText` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1039 | `XListBox_AddItemTextEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1040 | `XListBox_AddSelectItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1041 | `XListBox_BindAdapter` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1042 | `XListBox_CancelSelectAll` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1043 | `XListBox_CancelSelectItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1044 | `XListBox_Create` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1045 | `XListBox_CreateAdapter` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1046 | `XListBox_CreateEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1047 | `XListBox_DeleteColumnAll` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1048 | `XListBox_DeleteItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1049 | `XListBox_DeleteItemAll` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1050 | `XListBox_DeleteItemEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1051 | `XListBox_EnableFixedRowHeight` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1052 | `XListBox_EnableMultiSel` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1053 | `XListBox_EnableTemplateReuse` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1054 | `XListBox_EnableVirtualTable` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1055 | `XListBox_GetAdapter` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1056 | `XListBox_GetCountColumn_AD` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1057 | `XListBox_GetCount_AD` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1058 | `XListBox_GetItemData` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1059 | `XListBox_GetItemFloat` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1060 | `XListBox_GetItemFloatEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1061 | `XListBox_GetItemHeight` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1062 | `XListBox_GetItemHeightDefault` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1063 | `XListBox_GetItemImage` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1064 | `XListBox_GetItemImageEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1065 | `XListBox_GetItemIndexFromHXCGUI` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1066 | `XListBox_GetItemInfo` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1067 | `XListBox_GetItemInt` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1068 | `XListBox_GetItemIntEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1069 | `XListBox_GetItemMouseStay` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1070 | `XListBox_GetItemTemplate` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1071 | `XListBox_GetItemText` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1072 | `XListBox_GetItemTextEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1073 | `XListBox_GetRowSpace` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1074 | `XListBox_GetSelectAll` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1075 | `XListBox_GetSelectCount` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1076 | `XListBox_GetSelectItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1077 | `XListBox_GetTemplateObject` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1078 | `XListBox_GetVisibleRowRange` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1079 | `XListBox_HitTest` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1080 | `XListBox_HitTestOffset` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1081 | `XListBox_InsertItemImage` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1082 | `XListBox_InsertItemImageEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1083 | `XListBox_InsertItemText` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1084 | `XListBox_InsertItemTextEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1085 | `XListBox_RefreshData` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1086 | `XListBox_RefreshItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1087 | `XListBox_SelectAll` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1088 | `XListBox_SetDragRectColor` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1089 | `XListBox_SetDrawItemBkFlags` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1090 | `XListBox_SetItemData` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1091 | `XListBox_SetItemFloat` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1092 | `XListBox_SetItemFloatEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1093 | `XListBox_SetItemHeight` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1094 | `XListBox_SetItemHeightDefault` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1095 | `XListBox_SetItemImage` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1096 | `XListBox_SetItemImageEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1097 | `XListBox_SetItemInfo` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1098 | `XListBox_SetItemInt` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1099 | `XListBox_SetItemIntEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1100 | `XListBox_SetItemTemplate` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1101 | `XListBox_SetItemTemplateXML` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1102 | `XListBox_SetItemTemplateXMLFromMem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1103 | `XListBox_SetItemTemplateXMLFromString` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1104 | `XListBox_SetItemTemplateXMLFromZipRes` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1105 | `XListBox_SetItemText` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1106 | `XListBox_SetItemTextEx` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1107 | `XListBox_SetRowSpace` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1108 | `XListBox_SetSelectItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1109 | `XListBox_SetSplitLineColor` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1110 | `XListBox_SetVirtualRowCount` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1111 | `XListBox_Sort` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1112 | `XListBox_VisibleItem` | XListBox_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1113 | `XListView_AddSelectItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1114 | `XListView_BindAdapter` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1115 | `XListView_CancelSelectAll` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1116 | `XListView_Create` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1117 | `XListView_CreateAdapter` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1118 | `XListView_CreateEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1119 | `XListView_DeleteAll` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1120 | `XListView_DeleteAllGroup` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1121 | `XListView_DeleteAllItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1122 | `XListView_DeleteColumnGroup` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1123 | `XListView_DeleteColumnItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1124 | `XListView_EnableMultiSel` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1125 | `XListView_EnableTemplateReuse` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1126 | `XListView_EnableVirtualTable` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1127 | `XListView_ExpandGroup` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1128 | `XListView_GetAdapter` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1129 | `XListView_GetGroupHeight` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1130 | `XListView_GetGroupUserData` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1131 | `XListView_GetItemIDFromHXCGUI` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1132 | `XListView_GetItemSize` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1133 | `XListView_GetItemTemplate` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1134 | `XListView_GetItemTemplateGroup` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1135 | `XListView_GetItemUserData` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1136 | `XListView_GetSelectAll` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1137 | `XListView_GetSelectItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1138 | `XListView_GetSelectItemCount` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1139 | `XListView_GetTemplateObject` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1140 | `XListView_GetTemplateObjectGroup` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1141 | `XListView_GetVisibleItemRange` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1142 | `XListView_Group_AddColumn` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1143 | `XListView_Group_AddItemImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1144 | `XListView_Group_AddItemImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1145 | `XListView_Group_AddItemText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1146 | `XListView_Group_AddItemTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1147 | `XListView_Group_DeleteAllChildItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1148 | `XListView_Group_DeleteItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1149 | `XListView_Group_GetCount` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1150 | `XListView_Group_GetImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1151 | `XListView_Group_GetImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1152 | `XListView_Group_GetText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1153 | `XListView_Group_GetTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1154 | `XListView_Group_SetImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1155 | `XListView_Group_SetImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1156 | `XListView_Group_SetText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1157 | `XListView_Group_SetTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1158 | `XListView_HitTest` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1159 | `XListView_HitTestOffset` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1160 | `XListView_Item_AddColumn` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1161 | `XListView_Item_AddItemImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1162 | `XListView_Item_AddItemImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1163 | `XListView_Item_AddItemText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1164 | `XListView_Item_AddItemTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1165 | `XListView_Item_DeleteItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1166 | `XListView_Item_GetCount` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1167 | `XListView_Item_GetImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1168 | `XListView_Item_GetImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1169 | `XListView_Item_GetText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1170 | `XListView_Item_GetTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1171 | `XListView_Item_SetImage` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1172 | `XListView_Item_SetImageEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1173 | `XListView_Item_SetText` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1174 | `XListView_Item_SetTextEx` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1175 | `XListView_RefreshData` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1176 | `XListView_RefreshItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1177 | `XListView_SetColumnSpace` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1178 | `XListView_SetDragRectColor` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1179 | `XListView_SetDrawItemBkFlags` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1180 | `XListView_SetGroupHeight` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1181 | `XListView_SetGroupUserData` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1182 | `XListView_SetItemSize` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1183 | `XListView_SetItemTemplate` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1184 | `XListView_SetItemTemplateXML` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1185 | `XListView_SetItemTemplateXMLFromMem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1186 | `XListView_SetItemTemplateXMLFromString` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1187 | `XListView_SetItemTemplateXMLFromZipRes` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1188 | `XListView_SetItemUserData` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1189 | `XListView_SetRowSpace` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1190 | `XListView_SetSelectAll` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1191 | `XListView_SetSelectItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1192 | `XListView_SetVirtualItemCount` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1193 | `XListView_VisibleItem` | XListView_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1194 | `XList_AddColumn` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1195 | `XList_AddColumnImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1196 | `XList_AddColumnImage2` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1197 | `XList_AddColumnText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1198 | `XList_AddColumnText2` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1199 | `XList_AddItemImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1200 | `XList_AddItemImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1201 | `XList_AddItemText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1202 | `XList_AddItemTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1203 | `XList_AddRowImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1204 | `XList_AddRowImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1205 | `XList_AddRowText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1206 | `XList_AddRowTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1207 | `XList_AddSelectItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1208 | `XList_AddSelectRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1209 | `XList_BindAdapter` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1210 | `XList_BindAdapterHeader` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1211 | `XList_CancelSelectAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1212 | `XList_CancelSelectItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1213 | `XList_CancelSelectRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1214 | `XList_Create` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1215 | `XList_CreateAdapter` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1216 | `XList_CreateAdapterHeader` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1217 | `XList_CreateAdapters` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1218 | `XList_CreateEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1219 | `XList_DeleteColumn` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1220 | `XList_DeleteColumnAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1221 | `XList_DeleteColumnAll_AD` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1222 | `XList_DeleteItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1223 | `XList_DeleteItemAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1224 | `XList_DeleteItemEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1225 | `XList_DeleteRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1226 | `XList_DeleteRowAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1227 | `XList_DeleteRowEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1228 | `XList_EnableDragChangeColumnWidth` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1229 | `XList_EnableFixedRowHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1230 | `XList_EnableItemBkFullRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1231 | `XList_EnableMultiSel` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1232 | `XList_EnableRowBkFull` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1233 | `XList_EnableTemplateReuse` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1234 | `XList_EnableVScrollBarTop` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1235 | `XList_EnableVirtualTable` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1236 | `XList_GetAdapter` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1237 | `XList_GetAdapterHeader` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1238 | `XList_GetColumnCount` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1239 | `XList_GetColumnWidth` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1240 | `XList_GetCountColumn_AD` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1241 | `XList_GetCount_AD` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1242 | `XList_GetHeaderColumnIndexFromHXCGUI` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1243 | `XList_GetHeaderHELE` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1244 | `XList_GetHeaderHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1245 | `XList_GetHeaderItemIndexFromHXCGUI` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1246 | `XList_GetHeaderTemplateObject` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1247 | `XList_GetItemData` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1248 | `XList_GetItemFloat` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1249 | `XList_GetItemFloatEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1250 | `XList_GetItemHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1251 | `XList_GetItemHeightDefault` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1252 | `XList_GetItemImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1253 | `XList_GetItemImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1254 | `XList_GetItemIndexFromHXCGUI` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1255 | `XList_GetItemInt` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1256 | `XList_GetItemIntEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1257 | `XList_GetItemTemplate` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1258 | `XList_GetItemTemplateHeader` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1259 | `XList_GetItemText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1260 | `XList_GetItemTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1261 | `XList_GetRowHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1262 | `XList_GetRowHeightDefault` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1263 | `XList_GetRowIndexFromHXCGUI` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1264 | `XList_GetRowSpace` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1265 | `XList_GetSelectAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1266 | `XList_GetSelectItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1267 | `XList_GetSelectItemCount` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1268 | `XList_GetSelectRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1269 | `XList_GetSelectRowCount` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1270 | `XList_GetTemplateObject` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1271 | `XList_GetVisibleRowRange` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1272 | `XList_HitTest` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1273 | `XList_HitTestOffset` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1274 | `XList_InsertColumn` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1275 | `XList_InsertItemImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1276 | `XList_InsertItemImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1277 | `XList_InsertItemText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1278 | `XList_InsertItemTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1279 | `XList_InsertRowImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1280 | `XList_InsertRowImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1281 | `XList_InsertRowText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1282 | `XList_InsertRowTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1283 | `XList_RefreshData` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1284 | `XList_RefreshDataHeader` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1285 | `XList_RefreshItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1286 | `XList_RefreshRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1287 | `XList_SetColumnMinWidth` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1288 | `XList_SetColumnWidth` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1289 | `XList_SetColumnWidthFixed` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1290 | `XList_SetDragRectColor` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1291 | `XList_SetDrawItemBkFlags` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1292 | `XList_SetDrawRowBkFlags` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1293 | `XList_SetHeaderHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1294 | `XList_SetItemData` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1295 | `XList_SetItemFloat` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1296 | `XList_SetItemFloatEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1297 | `XList_SetItemHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1298 | `XList_SetItemHeightDefault` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1299 | `XList_SetItemImage` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1300 | `XList_SetItemImageEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1301 | `XList_SetItemInt` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1302 | `XList_SetItemIntEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1303 | `XList_SetItemTemplate` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1304 | `XList_SetItemTemplateXML` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1305 | `XList_SetItemTemplateXMLFromMem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1306 | `XList_SetItemTemplateXMLFromString` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1307 | `XList_SetItemTemplateXMLFromZipRes` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1308 | `XList_SetItemText` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1309 | `XList_SetItemTextEx` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1310 | `XList_SetLockColumnLeft` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1311 | `XList_SetLockColumnRight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1312 | `XList_SetLockRowBottom` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1313 | `XList_SetLockRowBottomOverlap` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1314 | `XList_SetRowHeight` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1315 | `XList_SetRowHeightDefault` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1316 | `XList_SetRowSpace` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1317 | `XList_SetSelectAll` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1318 | `XList_SetSelectItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1319 | `XList_SetSelectRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1320 | `XList_SetSort` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1321 | `XList_SetSplitLineColor` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1322 | `XList_SetVirtualRowCount` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1323 | `XList_VisibleItem` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1324 | `XList_VisibleRow` | XList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1325 | `XMenuBar_AddButton` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1326 | `XMenuBar_Create` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1327 | `XMenuBar_DeleteButton` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1328 | `XMenuBar_EnableAutoWidth` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1329 | `XMenuBar_GetButton` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1330 | `XMenuBar_GetMenu` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1331 | `XMenuBar_GetSelect` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1332 | `XMenuBar_SetButtonHeight` | XMenuBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1333 | `XMenu_AddItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1334 | `XMenu_AddItemIcon` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1335 | `XMenu_CloseMenu` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1336 | `XMenu_Create` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1337 | `XMenu_DestroyMenu` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1338 | `XMenu_EnableCSS` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1339 | `XMenu_EnableDrawBackground` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1340 | `XMenu_EnableDrawItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1341 | `XMenu_GetBkManager` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1342 | `XMenu_GetBkManagerEx` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1343 | `XMenu_GetCssName` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1344 | `XMenu_GetEndChildItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1345 | `XMenu_GetFirstChildItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1346 | `XMenu_GetItemCount` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1347 | `XMenu_GetItemHeight` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1348 | `XMenu_GetItemText` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1349 | `XMenu_GetItemTextLength` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1350 | `XMenu_GetLeftSpaceText` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1351 | `XMenu_GetLeftWidth` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1352 | `XMenu_GetMenuBar` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1353 | `XMenu_GetNextSiblingItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1354 | `XMenu_GetParentItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1355 | `XMenu_GetPrevSiblingItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1356 | `XMenu_InsertItem` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1357 | `XMenu_InsertItemIcon` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1358 | `XMenu_IsItemCheck` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1359 | `XMenu_Popup` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1360 | `XMenu_SetAutoDestroy` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1361 | `XMenu_SetBkImage` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1362 | `XMenu_SetBkManager` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1363 | `XMenu_SetBorderColor` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1364 | `XMenu_SetBorderSize` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1365 | `XMenu_SetCssName` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1366 | `XMenu_SetItemCheck` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1367 | `XMenu_SetItemFlags` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1368 | `XMenu_SetItemHeight` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1369 | `XMenu_SetItemIcon` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1370 | `XMenu_SetItemText` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1371 | `XMenu_SetItemWidth` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1372 | `XMenu_SetLeftWidth` | XMenu_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1373 | `XModalWnd_Attach` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1374 | `XModalWnd_Create` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1375 | `XModalWnd_CreateEx` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1376 | `XModalWnd_DoModal` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1377 | `XModalWnd_EnableAutoClose` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1378 | `XModalWnd_EnableEscClose` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1379 | `XModalWnd_EndModal` | XModalWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1380 | `XMonthCal_Create` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1381 | `XMonthCal_GetButton` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1382 | `XMonthCal_GetSelDate` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1383 | `XMonthCal_GetToday` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1384 | `XMonthCal_SeSelDate` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1385 | `XMonthCal_SetTextColor` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1386 | `XMonthCal_SetToday` | XMonthCal_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1387 | `XMsg_Create` | XMsg_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1388 | `XMsg_CreateEx` | XMsg_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1389 | `XNotifyMsg_Popup` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1390 | `XNotifyMsg_PopupEx` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1391 | `XNotifyMsg_SetBorderSize` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1392 | `XNotifyMsg_SetCaptionHeight` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1393 | `XNotifyMsg_SetDuration` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1394 | `XNotifyMsg_SetParentMargin` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1395 | `XNotifyMsg_SetSpace` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1396 | `XNotifyMsg_SetWidth` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1397 | `XNotifyMsg_WindowPopup` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1398 | `XNotifyMsg_WindowPopupEx` | XNotifyMsg_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1399 | `XObj_GetType` | XObj_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 1400 | `XObj_GetTypeBase` | XObj_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 1401 | `XObj_GetTypeEx` | XObj_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 1402 | `XObj_SetTypeEx` | XObj_ | implemented | phase 3 (object model, windows, widgets) | implemented: handle table + type queries, measured against the isolated reference |
| 1403 | `XPGrid_AddItem` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1404 | `XPGrid_AddItemEle` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1405 | `XPGrid_AddItemString` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1406 | `XPGrid_CheckItemValueChange` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1407 | `XPGrid_Create` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1408 | `XPGrid_DeleteAll` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1409 | `XPGrid_EnableExpandCurGroupOnly` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1410 | `XPGrid_ExpandItem` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1411 | `XPGrid_GetItemData` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1412 | `XPGrid_GetItemHELE` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1413 | `XPGrid_GetItemValue` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1414 | `XPGrid_GetSelItem` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1415 | `XPGrid_HitTest` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1416 | `XPGrid_HitTestOffset` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1417 | `XPGrid_SetDrawItemBkFlags` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1418 | `XPGrid_SetItemData` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1419 | `XPGrid_SetItemValue` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1420 | `XPGrid_SetItemValueInt` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1421 | `XPGrid_SetSelItem` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1422 | `XPGrid_SetWidth` | XPGrid_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1423 | `XPane_Create` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1424 | `XPane_DockPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1425 | `XPane_DrawPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1426 | `XPane_FloatPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1427 | `XPane_GetButton` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1428 | `XPane_GetCaptionHeight` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1429 | `XPane_GetSplitBar` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1430 | `XPane_GetState` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1431 | `XPane_GetTabBar` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1432 | `XPane_GetTitle` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1433 | `XPane_GetViewRect` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1434 | `XPane_HidePane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1435 | `XPane_IsGroupActivate` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1436 | `XPane_IsShowPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1437 | `XPane_LockPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1438 | `XPane_SetCaptionHeight` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1439 | `XPane_SetSelect` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1440 | `XPane_SetSize` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1441 | `XPane_SetTitle` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1442 | `XPane_SetView` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1443 | `XPane_ShowButton` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1444 | `XPane_ShowPane` | XPane_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1445 | `XProgBar_Create` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1446 | `XProgBar_EnableHorizon` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1447 | `XProgBar_EnableShowText` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1448 | `XProgBar_EnableStretch` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1449 | `XProgBar_GetPos` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1450 | `XProgBar_GetRange` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1451 | `XProgBar_SetColorLoad` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1452 | `XProgBar_SetImageLoad` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1453 | `XProgBar_SetPos` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1454 | `XProgBar_SetRange` | XProgBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1455 | `XPropertyList_GetSize` | XPropertyList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1456 | `XPropertyList_GetString` | XPropertyList_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1457 | `XRes_EnableDelayLoad` | XRes_ | implemented | phase 2 (template XML/resource loading) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 1458 | `XRes_GetBkM` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1459 | `XRes_GetColor` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1460 | `XRes_GetFont` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1461 | `XRes_GetIDValue` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1462 | `XRes_GetImage` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1463 | `XRes_GetImageEx` | XRes_ | not_implemented | phase 2 (template XML/resource loading) | needs resource/XML/asset loader and corresponding object/layout model |
| 1464 | `XRes_SetLoadFileCallback` | XRes_ | implemented | phase 2 (template XML/resource loading) | implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; fresh public package consumers and failure recovery verified; legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md |
| 1465 | `XRunXCGUI` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1466 | `XSBar_Create` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1467 | `XSBar_EnableHorizon` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1468 | `XSBar_GetButtonDown` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1469 | `XSBar_GetButtonSlider` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1470 | `XSBar_GetButtonUp` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1471 | `XSBar_GetCurPos` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1472 | `XSBar_GetRange` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1473 | `XSBar_GetSliderMaxLength` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1474 | `XSBar_ScrollBottom` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1475 | `XSBar_ScrollDown` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1476 | `XSBar_ScrollPos` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1477 | `XSBar_ScrollTop` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1478 | `XSBar_ScrollUp` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1479 | `XSBar_SetRange` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1480 | `XSBar_SetSliderLength` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1481 | `XSBar_SetSliderMinLength` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1482 | `XSBar_SetSliderPadding` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1483 | `XSBar_ShowButton` | XSBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1484 | `XSView_Create` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1485 | `XSView_EnableAutoShowScrollBar` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1486 | `XSView_GetLineSize` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1487 | `XSView_GetScrollBarH` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1488 | `XSView_GetScrollBarV` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1489 | `XSView_GetTotalSize` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1490 | `XSView_GetViewHeight` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1491 | `XSView_GetViewPosH` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1492 | `XSView_GetViewPosV` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1493 | `XSView_GetViewRect` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1494 | `XSView_GetViewWidth` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1495 | `XSView_ScrollBottom` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1496 | `XSView_ScrollBottomLine` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1497 | `XSView_ScrollLeft` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1498 | `XSView_ScrollLeftLine` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1499 | `XSView_ScrollPosH` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1500 | `XSView_ScrollPosV` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1501 | `XSView_ScrollPosXH` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1502 | `XSView_ScrollPosYV` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1503 | `XSView_ScrollRight` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1504 | `XSView_ScrollRightLine` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1505 | `XSView_ScrollTop` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1506 | `XSView_ScrollTopLine` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1507 | `XSView_SetLineSize` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1508 | `XSView_SetScrollBarSize` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1509 | `XSView_SetTotalSize` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1510 | `XSView_ShowSBarH` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1511 | `XSView_ShowSBarV` | XSView_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1512 | `XShapeEllipse_Create` | XShapeEllipse_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1513 | `XShapeEllipse_EnableBorder` | XShapeEllipse_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1514 | `XShapeEllipse_EnableFill` | XShapeEllipse_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1515 | `XShapeEllipse_SetBorderColor` | XShapeEllipse_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1516 | `XShapeEllipse_SetFillColor` | XShapeEllipse_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1517 | `XShapeGif_Create` | XShapeGif_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1518 | `XShapeGif_GetImage` | XShapeGif_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1519 | `XShapeGif_SetImage` | XShapeGif_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1520 | `XShapeGroupBox_Create` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1521 | `XShapeGroupBox_EnableRoundAngle` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1522 | `XShapeGroupBox_GetRoundAngle` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1523 | `XShapeGroupBox_GetText` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1524 | `XShapeGroupBox_GetTextOffset` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1525 | `XShapeGroupBox_SetBorderColor` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1526 | `XShapeGroupBox_SetFontX` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1527 | `XShapeGroupBox_SetRoundAngle` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1528 | `XShapeGroupBox_SetText` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1529 | `XShapeGroupBox_SetTextColor` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1530 | `XShapeGroupBox_SetTextOffset` | XShapeGroupBox_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1531 | `XShapeLine_Create` | XShapeLine_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1532 | `XShapeLine_SetColor` | XShapeLine_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1533 | `XShapeLine_SetPosition` | XShapeLine_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1534 | `XShapePic_Create` | XShapePic_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1535 | `XShapePic_GetImage` | XShapePic_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1536 | `XShapePic_SetImage` | XShapePic_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1537 | `XShapeRect_Create` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1538 | `XShapeRect_EnableBorder` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1539 | `XShapeRect_EnableFill` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1540 | `XShapeRect_EnableRoundAngle` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1541 | `XShapeRect_GetRoundAngle` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1542 | `XShapeRect_SetBorderColor` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1543 | `XShapeRect_SetFillColor` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1544 | `XShapeRect_SetRoundAngle` | XShapeRect_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1545 | `XShapeText_Create` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1546 | `XShapeText_GetFont` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1547 | `XShapeText_GetText` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1548 | `XShapeText_GetTextColor` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1549 | `XShapeText_GetTextLength` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1550 | `XShapeText_SetFont` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1551 | `XShapeText_SetOffset` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1552 | `XShapeText_SetText` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1553 | `XShapeText_SetTextAlign` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1554 | `XShapeText_SetTextColor` | XShapeText_ | not_implemented | phase 5 (remaining utilities and formats) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1555 | `XShape_AdjustLayout` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1556 | `XShape_Destroy` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1557 | `XShape_GetAlpha` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1558 | `XShape_GetContentSize` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1559 | `XShape_GetHeight` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1560 | `XShape_GetPosition` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1561 | `XShape_GetRect` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1562 | `XShape_GetRectLogic` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1563 | `XShape_GetSize` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1564 | `XShape_GetWidth` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1565 | `XShape_GetWndClientRect` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1566 | `XShape_GetZOrder` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1567 | `XShape_Redraw` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1568 | `XShape_RemoveShape` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1569 | `XShape_SetAlpha` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1570 | `XShape_SetPosition` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1571 | `XShape_SetRect` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1572 | `XShape_SetRectLogic` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1573 | `XShape_SetSize` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1574 | `XShape_ShowLayout` | XShape_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1575 | `XSliderBar_Create` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1576 | `XSliderBar_EnableHorizon` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1577 | `XSliderBar_GetButton` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1578 | `XSliderBar_GetPos` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1579 | `XSliderBar_GetRange` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1580 | `XSliderBar_SetButtonHeight` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1581 | `XSliderBar_SetButtonWidth` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1582 | `XSliderBar_SetImageLoad` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1583 | `XSliderBar_SetPos` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1584 | `XSliderBar_SetRange` | XSliderBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1585 | `XSvg_AddRef` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1586 | `XSvg_Destroy` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1587 | `XSvg_EnableAlignPixel` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1588 | `XSvg_EnableAntialias` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1589 | `XSvg_EnableAutoDestroy` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1590 | `XSvg_GetAlpha` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1591 | `XSvg_GetHeight` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1592 | `XSvg_GetPosition` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1593 | `XSvg_GetRefCount` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1594 | `XSvg_GetRotate` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1595 | `XSvg_GetRotateAngle` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1596 | `XSvg_GetSize` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1597 | `XSvg_GetUserFillColor` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1598 | `XSvg_GetUserStrokeColor` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1599 | `XSvg_GetViewBox` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1600 | `XSvg_GetWidth` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1601 | `XSvg_LoadFile` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1602 | `XSvg_LoadRes` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1603 | `XSvg_LoadString` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1604 | `XSvg_LoadStringUtf8` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1605 | `XSvg_LoadStringW` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1606 | `XSvg_LoadZip` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1607 | `XSvg_LoadZipMem` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1608 | `XSvg_LoadZipRes` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1609 | `XSvg_Release` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1610 | `XSvg_SetAlpha` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1611 | `XSvg_SetPosition` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1612 | `XSvg_SetRotate` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1613 | `XSvg_SetRotateAngle` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1614 | `XSvg_SetSize` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1615 | `XSvg_SetUserFillColor` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1616 | `XSvg_SetUserStrokeColor` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1617 | `XSvg_Show` | XSvg_ | not_implemented | phase 4 (rendering, images, SVG) | needs D2D/GDI rendering backend, image/font model and resource pipeline |
| 1618 | `XTabBar_AddLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1619 | `XTabBar_Create` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1620 | `XTabBar_DeleteLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1621 | `XTabBar_DeleteLabelAll` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1622 | `XTabBar_EnableClose` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1623 | `XTabBar_EnableDropMenu` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1624 | `XTabBar_EnableTile` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1625 | `XTabBar_GetButtonDropMenu` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1626 | `XTabBar_GetButtonLeft` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1627 | `XTabBar_GetButtonRight` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1628 | `XTabBar_GetLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1629 | `XTabBar_GetLabelClose` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1630 | `XTabBar_GetLabelCount` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1631 | `XTabBar_GetLabelSpacing` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1632 | `XTabBar_GetSelect` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1633 | `XTabBar_GetindexByEle` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1634 | `XTabBar_InsertLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1635 | `XTabBar_MoveLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1636 | `XTabBar_SetCloseSize` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1637 | `XTabBar_SetDown` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1638 | `XTabBar_SetLabelSpacing` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1639 | `XTabBar_SetLabelWidth` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1640 | `XTabBar_SetSelect` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1641 | `XTabBar_SetTurnButtonSize` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1642 | `XTabBar_SetUp` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1643 | `XTabBar_ShowLabel` | XTabBar_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1644 | `XTableUI_Clear` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1645 | `XTableUI_ComboCol` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1646 | `XTableUI_ComboRow` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1647 | `XTableUI_Create` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1648 | `XTableUI_DeleteRow` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1649 | `XTableUI_GetColCount` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1650 | `XTableUI_GetItemRect` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1651 | `XTableUI_GetItemText` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1652 | `XTableUI_GetRowCount` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1653 | `XTableUI_InsertRow` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1654 | `XTableUI_Reset` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1655 | `XTableUI_SetAutoMatchIcon` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1656 | `XTableUI_SetAutoMatchMode` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1657 | `XTableUI_SetAutoMatchSelectMode` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1658 | `XTableUI_SetBorderColor` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1659 | `XTableUI_SetCallback_AutoMatch` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1660 | `XTableUI_SetCaretColor` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1661 | `XTableUI_SetColWidth` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1662 | `XTableUI_SetFont` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1663 | `XTableUI_SetItemBkColor` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1664 | `XTableUI_SetItemEdit` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1665 | `XTableUI_SetItemFlag` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1666 | `XTableUI_SetItemFont` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1667 | `XTableUI_SetItemLine` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1668 | `XTableUI_SetItemPadding` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1669 | `XTableUI_SetItemText` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1670 | `XTableUI_SetItemTextAlign` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1671 | `XTableUI_SetItemTextColor` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1672 | `XTableUI_SetItemTextEx` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1673 | `XTableUI_SetRowHeight` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1674 | `XTableUI_SetTextColor` | XTableUI_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1675 | `XTable_Clear` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1676 | `XTable_ComboCol` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1677 | `XTable_ComboRow` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1678 | `XTable_Create` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1679 | `XTable_GetItemRect` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1680 | `XTable_GetItemText` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1681 | `XTable_Reset` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1682 | `XTable_SetBorderColor` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1683 | `XTable_SetColWidth` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1684 | `XTable_SetFont` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1685 | `XTable_SetItemBkColor` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1686 | `XTable_SetItemFlag` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1687 | `XTable_SetItemFont` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1688 | `XTable_SetItemLine` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1689 | `XTable_SetItemPadding` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1690 | `XTable_SetItemText` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1691 | `XTable_SetItemTextAlign` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1692 | `XTable_SetItemTextColor` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1693 | `XTable_SetItemTextEx` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1694 | `XTable_SetRowHeight` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1695 | `XTable_SetTextColor` | XTable_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1696 | `XTemp_AddNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1697 | `XTemp_AddNodeRoot` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1698 | `XTemp_Clone` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1699 | `XTemp_CloneNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1700 | `XTemp_Create` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1701 | `XTemp_CreateNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1702 | `XTemp_Destroy` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1703 | `XTemp_Get` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1704 | `XTemp_GetNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1705 | `XTemp_GetType` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1706 | `XTemp_List_DeleteNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1707 | `XTemp_List_GetCount` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1708 | `XTemp_List_GetNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1709 | `XTemp_List_InsertNode` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1710 | `XTemp_List_MoveColumn` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1711 | `XTemp_Load` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1712 | `XTemp_LoadEx` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1713 | `XTemp_LoadFromMem` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1714 | `XTemp_LoadFromMemEx` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1715 | `XTemp_LoadFromString` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1716 | `XTemp_LoadFromStringEx` | XTemp_ | implemented | phase 2 (template XML/resource loading) | implemented: bounded UTF-8 XML/template loading; resources remain opaque text |
| 1717 | `XTemp_LoadZip` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1718 | `XTemp_LoadZipEx` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1719 | `XTemp_LoadZipMem` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1720 | `XTemp_LoadZipMemEx` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1721 | `XTemp_LoadZipRes` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1722 | `XTemp_LoadZipResEx` | XTemp_ | not_implemented | phase 2 (template XML/resource loading) | needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered |
| 1723 | `XTemp_SetNodeAttribute` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1724 | `XTemp_SetNodeAttributeEx` | XTemp_ | implemented | phase 1 (delivered) | implemented: template/node/attribute/list base |
| 1725 | `XTextLink_Create` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1726 | `XTextLink_EnableUnderlineLeave` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1727 | `XTextLink_EnableUnderlineStay` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1728 | `XTextLink_SetTextColorStay` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1729 | `XTextLink_SetUnderlineColorLeave` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1730 | `XTextLink_SetUnderlineColorStay` | XTextLink_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1731 | `XToolBar_Create` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1732 | `XToolBar_DeleteAllEle` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1733 | `XToolBar_DeleteEle` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1734 | `XToolBar_EnableButtonMenu` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1735 | `XToolBar_GetButtonLeft` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1736 | `XToolBar_GetButtonMenu` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1737 | `XToolBar_GetButtonRight` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1738 | `XToolBar_GetEle` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1739 | `XToolBar_InsertEle` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1740 | `XToolBar_InsertSeparator` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1741 | `XToolBar_SetSpace` | XToolBar_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1742 | `XTrayIcon_Add` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1743 | `XTrayIcon_Del` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1744 | `XTrayIcon_Modify` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1745 | `XTrayIcon_Reset` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1746 | `XTrayIcon_SetCallbackMessage` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1747 | `XTrayIcon_SetFocus` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1748 | `XTrayIcon_SetIcon` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1749 | `XTrayIcon_SetPopupBalloon` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1750 | `XTrayIcon_SetTips` | XTrayIcon_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1751 | `XTree_BindAdapter` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1752 | `XTree_Create` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1753 | `XTree_CreateAdapter` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1754 | `XTree_CreateEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1755 | `XTree_DeleteColumnAll` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1756 | `XTree_DeleteItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1757 | `XTree_DeleteItemAll` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1758 | `XTree_EnableConnectLine` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1759 | `XTree_EnableDragItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1760 | `XTree_EnableExpand` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1761 | `XTree_EnableTemplateReuse` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1762 | `XTree_ExpandAllChildItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1763 | `XTree_ExpandItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1764 | `XTree_GetAdapter` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1765 | `XTree_GetCount` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1766 | `XTree_GetCountColumn` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1767 | `XTree_GetEndChildItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1768 | `XTree_GetFirstChildItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1769 | `XTree_GetIndentation` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1770 | `XTree_GetItemData` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1771 | `XTree_GetItemHeight` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1772 | `XTree_GetItemHeightDefault` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1773 | `XTree_GetItemIDFromHXCGUI` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1774 | `XTree_GetItemImage` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1775 | `XTree_GetItemImageEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1776 | `XTree_GetItemTemplate` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1777 | `XTree_GetItemText` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1778 | `XTree_GetItemTextEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1779 | `XTree_GetNextSiblingItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1780 | `XTree_GetParentItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1781 | `XTree_GetPrevSiblingItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1782 | `XTree_GetRowSpace` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1783 | `XTree_GetSelectItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1784 | `XTree_GetTemplateObject` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1785 | `XTree_HitTest` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1786 | `XTree_HitTestOffset` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1787 | `XTree_InsertItemImage` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1788 | `XTree_InsertItemImageEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1789 | `XTree_InsertItemText` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1790 | `XTree_InsertItemTextEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1791 | `XTree_IsExpand` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1792 | `XTree_MoveItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1793 | `XTree_RefreshData` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1794 | `XTree_RefreshItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1795 | `XTree_SetConnectLineColor` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1796 | `XTree_SetConnectLineLength` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1797 | `XTree_SetDragInsertPositionColor` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1798 | `XTree_SetDrawItemBkFlags` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1799 | `XTree_SetExpandButtonSize` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1800 | `XTree_SetIndentation` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1801 | `XTree_SetItemData` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1802 | `XTree_SetItemHeight` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1803 | `XTree_SetItemHeightDefault` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1804 | `XTree_SetItemImage` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1805 | `XTree_SetItemImageEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1806 | `XTree_SetItemTemplate` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1807 | `XTree_SetItemTemplateSel` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1808 | `XTree_SetItemTemplateXML` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1809 | `XTree_SetItemTemplateXMLFromMem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1810 | `XTree_SetItemTemplateXMLFromString` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1811 | `XTree_SetItemTemplateXMLFromZipRes` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1812 | `XTree_SetItemTemplateXMLSel` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1813 | `XTree_SetItemTemplateXMLSelFromString` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1814 | `XTree_SetItemText` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1815 | `XTree_SetItemTextEx` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1816 | `XTree_SetRowSpace` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1817 | `XTree_SetSelectItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1818 | `XTree_SetSplitLineColor` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1819 | `XTree_VisibleItem` | XTree_ | not_implemented | phase 3 (object model, windows, widgets) | needs object model, layout, event dispatch and rendering |
| 1820 | `XUI_EnableCSS` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1821 | `XUI_GetCssName` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1822 | `XUI_GetStyle` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1823 | `XUI_SetCssName` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1824 | `XUI_SetStyle` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1825 | `XUI_UpdateCSS` | XUI_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1826 | `XWidget_EnableLayoutControl` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1827 | `XWidget_GetHWINDOW` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1828 | `XWidget_GetHWND` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1829 | `XWidget_GetID` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1830 | `XWidget_GetName` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1831 | `XWidget_GetParent` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1832 | `XWidget_GetParentEle` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1833 | `XWidget_GetUID` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1834 | `XWidget_IsLayoutControl` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1835 | `XWidget_IsShow` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1836 | `XWidget_LayoutItem_EnableFloat` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1837 | `XWidget_LayoutItem_EnableSwap` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1838 | `XWidget_LayoutItem_EnableWrap` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1839 | `XWidget_LayoutItem_GetHeight` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1840 | `XWidget_LayoutItem_GetMargin` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1841 | `XWidget_LayoutItem_GetWidth` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1842 | `XWidget_LayoutItem_SetAlign` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1843 | `XWidget_LayoutItem_SetHeight` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1844 | `XWidget_LayoutItem_SetMargin` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1845 | `XWidget_LayoutItem_SetMinSize` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1846 | `XWidget_LayoutItem_SetPosition` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1847 | `XWidget_LayoutItem_SetWidth` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1848 | `XWidget_SetID` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1849 | `XWidget_SetName` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1850 | `XWidget_SetUID` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1851 | `XWidget_Show` | XWidget_ | not_implemented | phase 3 (object model, windows, widgets) | needs core object/handle registry and base-class model |
| 1852 | `XWnd_AddBkBorder` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1853 | `XWnd_AddBkFill` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1854 | `XWnd_AddBkImage` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1855 | `XWnd_AddChild` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1856 | `XWnd_AdjustInScreen` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1857 | `XWnd_AdjustLayout` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1858 | `XWnd_AdjustLayoutEx` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1859 | `XWnd_Attach` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1860 | `XWnd_Center` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1861 | `XWnd_CenterEx` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1862 | `XWnd_ClearBkInfo` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1863 | `XWnd_ClientToScreen` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1864 | `XWnd_CloseWindow` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1865 | `XWnd_Create` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1866 | `XWnd_CreateCaret` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1867 | `XWnd_CreateEx` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1868 | `XWnd_DestroyCaret` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1869 | `XWnd_DestroyWindow` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1870 | `XWnd_DrawWindow` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1871 | `XWnd_EnableAutoFocus` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1872 | `XWnd_EnableDragBorder` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1873 | `XWnd_EnableDragCaption` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1874 | `XWnd_EnableDragFiles` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1875 | `XWnd_EnableDragWindow` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1876 | `XWnd_EnableDrawBk` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1877 | `XWnd_EnableLayout` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1878 | `XWnd_EnableLayoutOverlayBorder` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1879 | `XWnd_EnableLimitWindowSize` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1880 | `XWnd_EnableMaxWindow` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1881 | `XWnd_GetBkInfoCount` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1882 | `XWnd_GetBkManager` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1883 | `XWnd_GetBkManagerEx` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1884 | `XWnd_GetBodyRect` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1885 | `XWnd_GetBorderSize` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1886 | `XWnd_GetButton` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1887 | `XWnd_GetCaptureEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1888 | `XWnd_GetCaretHELE` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1889 | `XWnd_GetCaretInfo` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1890 | `XWnd_GetChild` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1891 | `XWnd_GetChildByID` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1892 | `XWnd_GetChildByIndex` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1893 | `XWnd_GetChildCount` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1894 | `XWnd_GetClientRect` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1895 | `XWnd_GetCursor` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1896 | `XWnd_GetCursorPos` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1897 | `XWnd_GetDPI` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: per-window signed manual DPI state and stepwise single-precision point/rect conversion with 96 identity and x64 overflow semantics; reviewer probes of the isolated reference and library matched 1128 Point/Rect input groups and 9 geometry scenarios (family totals, not per-export coverage); see EVIDENCE-XWND-DPI.md; automatic DPI creation/inheritance and WM_DPICHANGED updates remain unimplemented |
| 1898 | `XWnd_GetDragBorderSize` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1899 | `XWnd_GetDrawRect` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1900 | `XWnd_GetFocusEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1901 | `XWnd_GetFont` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1902 | `XWnd_GetFontEx` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1903 | `XWnd_GetHWND` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1904 | `XWnd_GetID` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1905 | `XWnd_GetIcon` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1906 | `XWnd_GetLayoutRect` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1907 | `XWnd_GetName` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1908 | `XWnd_GetPadding` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1909 | `XWnd_GetRect` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1910 | `XWnd_GetShadowInfo` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1911 | `XWnd_GetStayEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1912 | `XWnd_GetTextColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1913 | `XWnd_GetTextColorEx` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1914 | `XWnd_GetTitle` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1915 | `XWnd_GetTitleColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1916 | `XWnd_GetTransparentType` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1917 | `XWnd_HitChildEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1918 | `XWnd_InsertChild` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1919 | `XWnd_IsDragBorder` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1920 | `XWnd_IsDragCaption` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1921 | `XWnd_IsDragWindow` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1922 | `XWnd_IsEnableLayout` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1923 | `XWnd_IsMaxWindow` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native maximum/raw IsZoomed/topmost; monitor workarea and manual DPI minTrack; real owner messages, external ShowWindow, reentry/destruction and package tests match isolated reference; invalid handles safe no-op/FALSE diverge deliberately; see EVIDENCE-XWND-STATE.md |
| 1924 | `XWnd_KillTimer` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native HWND timers; UINT IDs including zero/high bits, replacement, independent windows/IDs, queued-message cancellation and callback destruction match isolated reference; invalid-window safe no-op is a deliberate divergence; see EVIDENCE-XWND-TIMERS.md |
| 1925 | `XWnd_KillXCTimer` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1926 | `XWnd_MaxWindow` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native maximum/raw IsZoomed/topmost; monitor workarea and manual DPI minTrack; real owner messages, external ShowWindow, reentry/destruction and package tests match isolated reference; invalid handles safe no-op/FALSE diverge deliberately; see EVIDENCE-XWND-STATE.md |
| 1927 | `XWnd_PointToDPI` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: per-window signed manual DPI state and stepwise single-precision point/rect conversion with 96 identity and x64 overflow semantics; reviewer probes of the isolated reference and library matched 1128 Point/Rect input groups and 9 geometry scenarios (family totals, not per-export coverage); see EVIDENCE-XWND-DPI.md; automatic DPI creation/inheritance and WM_DPICHANGED updates remain unimplemented |
| 1928 | `XWnd_RectToDPI` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: per-window signed manual DPI state and stepwise single-precision point/rect conversion with 96 identity and x64 overflow semantics; reviewer probes of the isolated reference and library matched 1128 Point/Rect input groups and 9 geometry scenarios (family totals, not per-export coverage); see EVIDENCE-XWND-DPI.md; automatic DPI creation/inheritance and WM_DPICHANGED updates remain unimplemented |
| 1929 | `XWnd_Redraw` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1930 | `XWnd_RedrawRect` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1931 | `XWnd_RegEventC` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1932 | `XWnd_RegEventC1` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1933 | `XWnd_RemoveEventC` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1934 | `XWnd_ScreenToClient` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1935 | `XWnd_SetBkInfo` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1936 | `XWnd_SetBkMagager` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1937 | `XWnd_SetBorderSize` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1938 | `XWnd_SetCaptionMargin` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1939 | `XWnd_SetCaptureEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1940 | `XWnd_SetCaretColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1941 | `XWnd_SetCaretPos` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1942 | `XWnd_SetCursor` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1943 | `XWnd_SetCursorSys` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1944 | `XWnd_SetDPI` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: per-window signed manual DPI state and stepwise single-precision point/rect conversion with 96 identity and x64 overflow semantics; reviewer probes of the isolated reference and library matched 1128 Point/Rect input groups and 9 geometry scenarios (family totals, not per-export coverage); see EVIDENCE-XWND-DPI.md; automatic DPI creation/inheritance and WM_DPICHANGED updates remain unimplemented |
| 1945 | `XWnd_SetDragBorderSize` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1946 | `XWnd_SetFocusEle` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | exported, scoped: real ListView text-template binding is exercised; remaining element/event/template/rendering contracts require completion |
| 1947 | `XWnd_SetFont` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1948 | `XWnd_SetID` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1949 | `XWnd_SetIcon` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1950 | `XWnd_SetMinimumSize` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native positioning/cursor/size/close operations; real window messages, ownership and package calls match isolated reference; see EVIDENCE-XWND-OPS.md |
| 1951 | `XWnd_SetMouseHoverTime` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1952 | `XWnd_SetName` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1953 | `XWnd_SetPadding` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1954 | `XWnd_SetPosition` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1955 | `XWnd_SetRect` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1956 | `XWnd_SetShadowInfo` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1957 | `XWnd_SetTextColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1958 | `XWnd_SetTimer` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native HWND timers; UINT IDs including zero/high bits, replacement, independent windows/IDs, queued-message cancellation and callback destruction match isolated reference; invalid-window safe no-op is a deliberate divergence; see EVIDENCE-XWND-TIMERS.md |
| 1959 | `XWnd_SetTitle` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1960 | `XWnd_SetTitleColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1961 | `XWnd_SetTop` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: native maximum/raw IsZoomed/topmost; monitor workarea and manual DPI minTrack; real owner messages, external ShowWindow, reentry/destruction and package tests match isolated reference; invalid handles safe no-op/FALSE diverge deliberately; see EVIDENCE-XWND-STATE.md |
| 1962 | `XWnd_SetTransparentAlpha` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1963 | `XWnd_SetTransparentColor` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1964 | `XWnd_SetTransparentType` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1965 | `XWnd_SetWindowPos` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1966 | `XWnd_SetXCTimer` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1967 | `XWnd_Show` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1968 | `XWnd_ShowCaret` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1969 | `XWnd_ShowLayoutFrame` | XWnd_ | not_implemented | phase 3 (object model, windows, widgets) | needs Win32 window/message-loop, layout, event and widget core |
| 1970 | `XWnd_ShowWindow` | XWnd_ | implemented | phase 3 (object model, windows, widgets) | implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on create) with stored id/name/title, Win32 geometry and ShowWindow forwarding; 17 observations are identical to the isolated reference |
| 1971 | `_XC_AddType` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1972 | `_XC_BindData` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1973 | `_XC_DebugPrintf` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1974 | `_XC_DebugPrintfW` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1975 | `_XC_GetBindData` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1976 | `_XC_SetType` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1977 | `_XEle_RegEvent` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1978 | `_XEle_RegEvent_js` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1979 | `_XEle_RemoveEvent` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1980 | `_XWnd_RegEvent` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1981 | `_XWnd_RegEvent_js` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1982 | `_XWnd_RemoveEvent` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1983 | `_xtrace` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1984 | `_xtracew` | OTHER | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1985 | `get_listBox_item` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1986 | `get_listView_item` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1987 | `get_list_header_item` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1988 | `get_list_item` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1989 | `get_menu_drawBackground` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1990 | `get_menu_drawItem` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1991 | `get_menu_popupWnd` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1992 | `get_point` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1993 | `get_rect` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1994 | `get_size` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1995 | `get_tree_item` | get_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1996 | `set_listBox_item` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1997 | `set_listView_item` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1998 | `set_list_header_item` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 1999 | `set_list_item` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2000 | `set_menu_drawBackground` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2001 | `set_menu_drawItem` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2002 | `set_menu_popupWnd` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2003 | `set_point` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2004 | `set_rect` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2005 | `set_size` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
| 2006 | `set_tree_item` | set_ | not_implemented | phase 5 (remaining utilities and formats) | not yet assessed; behavior not yet verified |
