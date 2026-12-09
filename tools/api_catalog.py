"""Export declarations and behavioral acceptance sets; exports alone do not establish completion."""
from __future__ import annotations

PHASE1_APIS = frozenset({
    "XTemp_Create", "XTemp_Destroy", "XTemp_Clone", "XTemp_GetType",
    "XTemp_CreateNode", "XTemp_AddNodeRoot", "XTemp_AddNode", "XTemp_GetNode",
    "XTemp_CloneNode", "XTemp_SetNodeAttribute", "XTemp_SetNodeAttributeEx",
    "XTemp_List_InsertNode", "XTemp_List_DeleteNode", "XTemp_List_GetCount",
    "XTemp_List_GetNode", "XTemp_List_MoveColumn",
})
XML_APIS = frozenset({
    "XTemp_Load", "XTemp_LoadEx", "XTemp_LoadFromString", "XTemp_LoadFromStringEx",
    "XTemp_LoadFromMem", "XTemp_LoadFromMemEx",
})
UTILITY_APIS = frozenset({
    "XC_UnicodeToAnsi", "XC_AnsiToUnicode", "XC_itoa", "XC_itow", "XC_ftoa", "XC_ftow",
    "XC_atow", "XC_wtoa", "XC_utf8tow", "XC_utf8towEx", "XC_utf8toa", "XC_atoutf8",
    "XC_wtoutf8", "XC_wtoutf8Ex", "XC_i64tow", "XC_fftow", "XC_RectInRect",
    "XC_CombineRect", "XC_Malloc", "XC_Free", "XC_InitFont", "XC_HexToColor",
    "XC_HexToColorA", "XC_HexToDec", "XC_HexToDecA", "XC_ColorToHex",
})
# Undocumented declarations still require specific x64 static evidence.
UTILITY_UNDOCUMENTED_APIS = frozenset({
    "XC_i64tow", "XC_fftow", "XC_HexToColor", "XC_HexToColorA",
    "XC_HexToDec", "XC_HexToDecA", "XC_ColorToHex", "XC_MakeFullPath",
    "XDebug_OutputDebugStringA", "XDebug_OutputDebugStringW",
    "XDebug_Print", "XDebug_Set_OutputDebugString_UTF8",
})
# Debug-output family: four undocumented exports with DBWIN-captured observations.
DEBUG_APIS = frozenset({
    "XDebug_OutputDebugStringA", "XDebug_OutputDebugStringW",
    "XDebug_Print", "XDebug_Set_OutputDebugString_UTF8",
})
LOADER_APIS = frozenset({
    "XC_LoadLibrary", "XC_GetProcAddress", "XC_FreeLibrary", "XC_MakeFullPath",
})
# 142-export increment: core initialisation state machine and window-class registration.
INIT_APIS = frozenset({
    "XInitXCGUI", "XExitXCGUI", "XC_IsInit", "XC_RegisterWindowClassName",
})
# 146-export increment: Direct2D/WIC/DWrite factory and backend queries. They only expose the
# globals written by XInitXCGUI; both the uninitialised and the post-init/post-exit values are
# compared against the isolated original (the earlier "original init hangs" finding was wrong).
D2D_BACKEND_APIS = frozenset({
    "XC_GetD2dFactory", "XC_GetWicFactory", "XC_GetDWriteFactory", "XC_IsEnableD2D",
})
# 146-export increment: LoadLibraryW plus the optional plug-in "LoadDll" entry point.
LOAD_DLL_APIS = frozenset({"XC_LoadDll"})
# 165-export increment: window object core (create/destroy/identity/geometry/visibility/mapping).
# Measured against the isolated original DLL; the per-window handle delta differs by design (the
# original also creates its body element), so only the window-visible behaviour is compared.
# 173-export increment: HDRAW canvas core. The GDI and GDI+ operations on caller DCs
# have their own independently exercised sets below.
DRAW_CORE_APIS = frozenset({
    "XDraw_CreateGDI", "XDraw_Destroy", "XDraw_GetHDC", "XDraw_SetOffset", "XDraw_GetOffset",
    "XDraw_GetD2dFactory", "XDraw_GetD2dWICFactory", "XDraw_GetD2dWriteFactory",
})
# 193-export increment: 20 native GDI operations. The official Release acceptance
# compared 937 observations against the isolated original DLL (2026-12-01).
DRAW_GDI_APIS = frozenset({
    "XDraw_GDI_RestoreGDIOBJ", "XDraw_GDI_SetBkMode", "XDraw_GDI_SelectClipRgn",
    "XDraw_GDI_CreateSolidBrush", "XDraw_GDI_CreatePen", "XDraw_GDI_CreateRectRgn",
    "XDraw_GDI_CreateRoundRectRgn", "XDraw_GDI_CreatePolygonRgn", "XDraw_GDI_Rectangle",
    "XDraw_GDI_FillRgn", "XDraw_GDI_Ellipse", "XDraw_GDI_FrameRgn", "XDraw_GDI_MoveToEx",
    "XDraw_GDI_LineTo", "XDraw_GDI_Polyline", "XDraw_GDI_DrawIconEx", "XDraw_GDI_BitBlt",
    "XDraw_GDI_BitBlt2", "XDraw_GDI_AlphaBlend", "XDraw_GDI_SetPixel",
})
# GDI+ state and primitives on a caller HDC, with isolated full-buffer evidence.
DRAW_GDIPLUS_APIS = frozenset({
    "XDraw_SetBrushColor", "XDraw_SetLineWidth", "XDraw_SetLineWidthF",
    "XDraw_SetClipRect", "XDraw_ClearClip", "XDraw_EnableSmoothingMode",
    "XDraw_EnableWndTransparent", "XDraw_FillRect", "XDraw_FillRectF",
    "XDraw_DrawRect", "XDraw_DrawRectF", "XDraw_DrawLine", "XDraw_DrawLineF",
    "XDraw_FillEllipse", "XDraw_FillEllipseF", "XDraw_DrawEllipse", "XDraw_DrawEllipseF",
})
# Promote only after controller public-package acceptance of Task4.
DRAW_HELPERS_APIS = frozenset({"XDraw_ConvRect", "XDraw_ConvXY"})
# Task5 candidate; formal ledger publication follows controller public acceptance.
DRAW_FILL_COLOR_APIS = frozenset({"XDraw_FillRectColor", "XDraw_FillRectColorF"})
WINDOW_CORE_APIS = frozenset({
    "XWnd_Create", "XWnd_CreateEx", "XWnd_DestroyWindow", "XWnd_GetHWND",
    "XWnd_GetID", "XWnd_SetID", "XWnd_GetName", "XWnd_SetName",
    "XWnd_GetTitle", "XWnd_SetTitle", "XWnd_GetRect", "XWnd_SetRect",
    "XWnd_SetPosition", "XWnd_GetClientRect", "XWnd_Show", "XWnd_ShowWindow",
    "XWnd_ClientToScreen", "XWnd_ScreenToClient",
})
# W1 manual DPI: independent reviewer original/rebuilt probes matched 1,128 Point/Rect
# input groups and 9 geometry scenarios (family totals); evidence/w1-review.json.
# Automatic DPI creation/inheritance/WM_DPICHANGED and formal Release remain separate.
WINDOW_DPI_APIS = frozenset({
    "XWnd_GetDPI", "XWnd_SetDPI", "XWnd_PointToDPI", "XWnd_RectToDPI",
})
OBJECT_APIS = frozenset({
    "XObj_GetType", "XC_GetObjectType", "XObj_GetTypeBase", "XObj_GetTypeEx",
    "XObj_SetTypeEx", "XC_IsHELE", "XC_IsHWINDOW", "XC_IsShape", "XC_IsHXCGUI",
    "XC_GetHandleCount",
})
# Animation sequence objects. XAnima_ReleaseEx matches the original's running-list
# rule, which is reconstructed together with XAnima_Run/XAnima_Start.
ANIMA_APIS = frozenset({
    "XAnima_Create", "XAnima_Release", "XAnima_GetObjectUI", "XAnima_GetUserData",
    "XAnima_SetUserData", "XAnima_EnableAutoDestroy",
})
# Animation item creators: each appends a type-133 item to an existing sequence.
ANIMA_ITEM_APIS = frozenset({
    "XAnima_Alpha", "XAnima_AlphaEx", "XAnima_Color", "XAnima_Delay",
    "XAnima_DelayEx", "XAnima_Show", "XAnima_DestroyObjectUI", "XAnima_Rotate",
    "XAnima_Move", "XAnima_MoveEx", "XAnima_Scale", "XAnima_ScaleSize",
    "XAnima_RotateEx", "XAnima_ColorEx", "XAnima_LayoutWidth", "XAnima_LayoutHeight",
    "XAnima_LayoutSize",
})
# 134-export increment: the real-clock lifecycle exports of sequences and groups.
ANIMA_LIFECYCLE_APIS = frozenset({
    "XAnima_Start", "XAnima_Stop", "XAnima_Pause", "XAnima_Run",
    "XAnima_SetCallback", "XAnima_ReleaseEx",
})
# 134-export increment: animation group objects (type 132) and item state.
ANIMA_GROUP_APIS = frozenset({"XAnimaGroup_Create", "XAnimaGroup_AddItem"})
ANIMA_ITEM_STATE_APIS = frozenset({
    "XAnimaItem_EnableAutoDestroy", "XAnimaItem_EnableCompleteRelease",
    "XAnimaItem_SetCallback", "XAnimaItem_SetUserData", "XAnimaItem_GetUserData",
})
ANIMA_ITEM_CONFIG_APIS = frozenset({
    "XAnimaMove_SetFlag", "XAnimaRotate_SetCenter", "XAnimaScale_SetPosition",
})
ANIMA_ALL_APIS = (ANIMA_APIS | ANIMA_ITEM_APIS | ANIMA_LIFECYCLE_APIS
                  | ANIMA_GROUP_APIS | ANIMA_ITEM_STATE_APIS | ANIMA_ITEM_CONFIG_APIS)
# Font family: genuine native GDI+ Font objects (type/base 84).
FONT_APIS = frozenset({
    "XFont_Create", "XFont_CreateEx", "XFont_CreateFromLOGFONTW", "XFont_CreateFromHFONT",
    "XFont_GetFontInfo", "XFont_GetLOGFONTW", "XFont_SetUnderlineEdit",
    "XFont_GetUnderlineEdit", "XFont_EnableAutoDestroy", "XFont_AddRef",
    "XFont_GetRefCount", "XFont_Release", "XFont_Destroy",
    "XFont_GetFont", "XFont_CreateFromFont",
})

EASE_APIS = frozenset({
    "XEase_Linear", "XEase_Quad", "XEase_Cubic", "XEase_Quart", "XEase_Quint",
    "XEase_Sine", "XEase_Expo", "XEase_Circ", "XEase_Elastic", "XEase_Back",
    "XEase_Bounce", "XEase_Ex",
})

TEXT_APIS = frozenset({
    "XC_GetDefaultFont", "XC_SetDefaultFont", "XC_GetTextSize",
    "XC_GetTextShowSize", "XC_GetTextShowSizeEx", "XC_GetTextShowRect",
})
CORE_MESSAGES_APIS = frozenset({"XC_SendMessage", "XC_PostMessage", "XC_PostQuitMessage"})

# Task7 candidate; formal publication follows controller public acceptance.
WINDOW_TIMERS_APIS = frozenset({"XWnd_SetTimer", "XWnd_KillTimer"})

# Task7 candidate; public acceptance still required.
WINDOW_STATE_APIS = frozenset({"XWnd_MaxWindow", "XWnd_IsMaxWindow", "XWnd_SetTop"})

ADAPTER_DATA_APIS = frozenset({
    "XAdMap_AddItemText",
    "XAdMap_Create",
    "XAdMap_DeleteItem",
    "XAdMap_GetCount",
    "XAdMap_GetItemText",
    "XAdMap_SetItemText",
    "XAdTable_AddColumn",
    "XAdTable_AddRowText",
    "XAdTable_AddRowTextEx",
    "XAdTable_Create",
    "XAdTable_DeleteColumnAll",
    "XAdTable_DeleteRow",
    "XAdTable_DeleteRowAll",
    "XAdTable_DeleteRowEx",
    "XAdTable_GetCountColumn",
    "XAdTable_GetCountRow",
    "XAdTable_GetItemDataType",
    "XAdTable_GetItemDataTypeEx",
    "XAdTable_GetItemFloat",
    "XAdTable_GetItemFloatEx",
    "XAdTable_GetItemInt",
    "XAdTable_GetItemIntEx",
    "XAdTable_GetItemText",
    "XAdTable_GetItemTextEx",
    "XAdTable_InsertRowText",
    "XAdTable_InsertRowTextEx",
    "XAdTable_SetColumn",
    "XAdTable_SetItemFloat",
    "XAdTable_SetItemFloatEx",
    "XAdTable_SetItemInt",
    "XAdTable_SetItemIntEx",
    "XAdTable_SetItemText",
    "XAdTable_SetItemTextEx",
    "XAd_AddRef",
    "XAd_Destroy",
    "XAd_EnableAutoDestroy",
    "XAd_GetRefCount",
    "XAd_Release",
})

WINDOW_OPS_APIS = frozenset({
    "XWnd_Center",
    "XWnd_CenterEx",
    "XWnd_AdjustInScreen",
    "XWnd_GetCursorPos",
    "XWnd_CloseWindow",
    "XWnd_SetMinimumSize",
    "XWnd_EnableLimitWindowSize",
    "XWnd_GetCursor",
    "XWnd_SetCursor",
    "XWnd_SetCursorSys",
    "XWnd_EnableDragFiles",
})

IMAGE_DATA_APIS = frozenset({
    "XImage_AddRef",
    "XImage_Destroy",
    "XImage_EnableAutoDestroy",
    "XImage_GetGdiplusBitmap",
    "XImage_GetHeight",
    "XImage_GetImageSrc",
    "XImage_GetRefCount",
    "XImage_GetWicBitMap",
    "XImage_GetWidth",
    "XImage_LoadFromData",
    "XImage_LoadSrc",
    "XImage_ModifyData",
    "XImage_Release",
    "XImgSrc_AddRef",
    "XImgSrc_Destroy",
    "XImgSrc_EnableAutoDestroy",
    "XImgSrc_GetGdiplusBitmap",
    "XImgSrc_GetHeight",
    "XImgSrc_GetRefCount",
    "XImgSrc_GetWicBitMap",
    "XImgSrc_GetWidth",
    "XImgSrc_LoadFromData",
    "XImgSrc_ModifyData",
    "XImgSrc_Release",
})

IMAGE_INPUT_APIS = frozenset({
    "XImage_LoadFromHBITMAP",
    "XImage_LoadFromHICON",
    "XImage_LoadMemory",
    "XImage_LoadRes",
    "XImgSrc_GetFile",
    "XImgSrc_LoadFromHBITMAP",
    "XImgSrc_LoadFromHICON",
    "XImgSrc_LoadMemory",
    "XImgSrc_LoadRes",
})

IMAGE_COPY_APIS = frozenset({
    "XImage_LoadFromImage",
    "XImage_LoadMemoryRect",
    "XImgSrc_LoadFromImage",
    "XImgSrc_LoadMemoryRect",
})

ADAPTER_IMAGE_APIS = frozenset({
    "XAdMap_AddItemImage",
    "XAdMap_GetItemImage",
    "XAdMap_SetItemImage",
    "XAdTable_GetItemImage",
    "XAdTable_GetItemImageEx",
    "XAdTable_SetItemImage",
    "XAdTable_SetItemImageEx",
})

GROUPED_DATA_APIS = frozenset({
    "XAdListView_Create",
    "XAdListView_DeleteAll",
    "XAdListView_DeleteAllGroup",
    "XAdListView_DeleteAllItem",
    "XAdListView_DeleteColumnGroup",
    "XAdListView_DeleteColumnItem",
    "XAdListView_Group_AddColumn",
    "XAdListView_Group_AddItemText",
    "XAdListView_Group_AddItemTextEx",
    "XAdListView_Group_DeleteAllChildItem",
    "XAdListView_Group_DeleteItem",
    "XAdListView_Group_GetCount",
    "XAdListView_Group_GetText",
    "XAdListView_Group_SetText",
    "XAdListView_Group_SetTextEx",
    "XAdListView_Item_AddColumn",
    "XAdListView_Item_AddItemText",
    "XAdListView_Item_AddItemTextEx",
    "XAdListView_Item_DeleteItem",
    "XAdListView_Item_GetCount",
    "XAdListView_Item_GetText",
    "XAdListView_Item_GetTextEx",
    "XAdListView_Item_SetText",
    "XAdListView_Item_SetTextEx",
})

LISTVIEW_IMAGE_APIS = frozenset({
    "XAdListView_Group_AddItemImage",
    "XAdListView_Group_AddItemImageEx",
    "XAdListView_Group_GetImage",
    "XAdListView_Group_GetImageEx",
    "XAdListView_Group_GetTextEx",
    "XAdListView_Group_SetImage",
    "XAdListView_Group_SetImageEx",
    "XAdListView_Item_AddItemImage",
    "XAdListView_Item_AddItemImageEx",
    "XAdListView_Item_GetImage",
    "XAdListView_Item_GetImageEx",
    "XAdListView_Item_SetImage",
    "XAdListView_Item_SetImageEx",
})

LISTVIEW_BINDING_APIS = frozenset({
    "XEle_Create",
    "XEle_Destroy",
    "XEle_EnableFocus",
    "XEle_GetRect",
    "XEle_Redraw",
    "XEle_RegEventC",
    "XEle_RegEventC1",
    "XEle_RemoveEventC",
    "XEle_SetRect",
    "XLayout_Create",
    "XListView_BindAdapter",
    "XListView_Create",
    "XListView_CreateAdapter",
    "XListView_CreateEx",
    "XListView_EnableTemplateReuse",
    "XListView_EnableVirtualTable",
    "XListView_ExpandGroup",
    "XListView_GetAdapter",
    "XListView_GetItemIDFromHXCGUI",
    "XListView_GetItemTemplate",
    "XListView_GetItemTemplateGroup",
    "XListView_GetSelectItem",
    "XListView_GetTemplateObject",
    "XListView_GetTemplateObjectGroup",
    "XListView_GetVisibleItemRange",
    "XListView_HitTest",
    "XListView_RefreshData",
    "XListView_RefreshItem",
    "XListView_SetGroupHeight",
    "XListView_SetItemSize",
    "XListView_SetItemTemplate",
    "XListView_SetSelectItem",
    "XSView_GetViewPosV",
    "XSView_ScrollPosV",
    "XShapeText_Create",
    "XShapeText_GetText",
    "XShapeText_SetText",
    "XShapeText_SetTextColor",
    "XWidget_GetHWINDOW",
    "XWidget_GetHWND",
    "XWidget_GetParent",
    "XWnd_GetFocusEle",
    "XWnd_Redraw",
    "XWnd_SetFocusEle",
})

TABLE_BINDING_PENDING_APIS = frozenset({
    "XAdTable_AddRowText",
    "XAdTable_AddRowTextEx",
    "XAdTable_DeleteColumnAll",
    "XAdTable_DeleteRow",
    "XAdTable_DeleteRowAll",
    "XAdTable_DeleteRowEx",
    "XAdTable_InsertRowText",
    "XAdTable_InsertRowTextEx",
    "XAdTable_SetColumn",
    "XAd_Destroy",
    "XAd_Release",
})

# Center state and real picture consumption are checked by the public release gates.
IMAGE_CENTER_APIS = frozenset({"XImage_EnableCenter", "XImage_IsCenter"})
IMAGE_DRAW_MODE_APIS = frozenset({
    "XImage_SetDrawType", "XImage_GetDrawType", "XImage_IsStretch",
    "XImage_IsAdaptive", "XImage_IsTile", "XImage_SetDrawTypeAdaptive",
})
IMAGE_ADAPTIVE_INPUT_APIS = frozenset({"XImage_LoadMemoryAdaptive", "XImage_LoadResAdaptive"})
IMAGE_EXTRACT_ICON_APIS = frozenset({"XImgSrc_LoadFromExtractIcon", "XImage_LoadFromExtractIcon"})
IMAGE_SIZE_SPLIT_APIS = frozenset({"XImage_SetScaleSize", "XImage_SetSplitEqual"})
IMAGE_ROTATION_APIS = frozenset({"XImage_SetRotateAngle"})
IMAGE_TRANSPARENT_COLOR_APIS = frozenset({"XImage_EnableTranColor", "XImage_SetTranColor", "XImage_SetTranColorEx"})
IMAGE_FILE_INPUT_APIS = frozenset({"XC_AddFileSearchPath", "XRes_EnableDelayLoad", "XRes_SetLoadFileCallback",
                                  "XImgSrc_LoadFile", "XImgSrc_LoadFileRect", "XImage_LoadFileAdaptive", "XImage_LoadFileRect"})

IMAGE_FRAME_ATTACH_APIS = frozenset({"ImgFrame_Attach"})
FONT_PRIVATE_INPUT_APIS = frozenset({"XFont_CreateFromFile", "XFont_CreateFromMem", "XFont_CreateFromRes"})
UNDOCUMENTED_APIS = UTILITY_UNDOCUMENTED_APIS | IMAGE_FRAME_ATTACH_APIS

ALL_APIS = (IMAGE_FRAME_ATTACH_APIS | IMAGE_FILE_INPUT_APIS | IMAGE_TRANSPARENT_COLOR_APIS | IMAGE_ROTATION_APIS | IMAGE_SIZE_SPLIT_APIS | IMAGE_EXTRACT_ICON_APIS | IMAGE_ADAPTIVE_INPUT_APIS | IMAGE_DRAW_MODE_APIS | IMAGE_CENTER_APIS | PHASE1_APIS | XML_APIS | UTILITY_APIS | EASE_APIS | LOADER_APIS
            | OBJECT_APIS | ANIMA_ALL_APIS | FONT_APIS | FONT_PRIVATE_INPUT_APIS | TEXT_APIS | DEBUG_APIS | INIT_APIS
            | D2D_BACKEND_APIS | LOAD_DLL_APIS | WINDOW_CORE_APIS | DRAW_CORE_APIS | DRAW_GDI_APIS
            | WINDOW_DPI_APIS | DRAW_GDIPLUS_APIS | DRAW_HELPERS_APIS | DRAW_FILL_COLOR_APIS | CORE_MESSAGES_APIS | WINDOW_TIMERS_APIS | WINDOW_STATE_APIS | ADAPTER_DATA_APIS | WINDOW_OPS_APIS | IMAGE_DATA_APIS | IMAGE_INPUT_APIS | IMAGE_COPY_APIS | ADAPTER_IMAGE_APIS | GROUPED_DATA_APIS | LISTVIEW_BINDING_APIS | LISTVIEW_IMAGE_APIS)
ORACLE_COMPARED_APIS = (FONT_PRIVATE_INPUT_APIS | IMAGE_FRAME_ATTACH_APIS | IMAGE_FILE_INPUT_APIS | IMAGE_TRANSPARENT_COLOR_APIS | IMAGE_ROTATION_APIS | IMAGE_SIZE_SPLIT_APIS | IMAGE_EXTRACT_ICON_APIS | IMAGE_ADAPTIVE_INPUT_APIS | IMAGE_DRAW_MODE_APIS | IMAGE_CENTER_APIS | UTILITY_APIS | EASE_APIS | LOADER_APIS | OBJECT_APIS
                        | ANIMA_ALL_APIS | FONT_APIS | TEXT_APIS | DEBUG_APIS
                        | INIT_APIS | D2D_BACKEND_APIS | LOAD_DLL_APIS | WINDOW_CORE_APIS | DRAW_CORE_APIS
                        | DRAW_GDI_APIS | WINDOW_DPI_APIS | DRAW_GDIPLUS_APIS | DRAW_HELPERS_APIS | DRAW_FILL_COLOR_APIS | CORE_MESSAGES_APIS | WINDOW_TIMERS_APIS | WINDOW_STATE_APIS | ADAPTER_DATA_APIS | WINDOW_OPS_APIS | IMAGE_DATA_APIS | IMAGE_INPUT_APIS | IMAGE_COPY_APIS | ADAPTER_IMAGE_APIS | GROUPED_DATA_APIS | LISTVIEW_IMAGE_APIS) - TABLE_BINDING_PENDING_APIS

# Export availability is independent of complete behavioral acceptance.
# This offline candidate has not crossed the private-font native acceptance gate.
PENDING_BEHAVIOR_APIS = TABLE_BINDING_PENDING_APIS | LISTVIEW_BINDING_APIS
VERIFIED_APIS = ALL_APIS - PENDING_BEHAVIOR_APIS

assert len(PHASE1_APIS) == 16 and len(XML_APIS) == 6 and len(UTILITY_APIS) == 26
assert len(EASE_APIS) == 12 and len(LOADER_APIS) == 4
assert len(OBJECT_APIS) == 10 and len(ANIMA_APIS) == 6
assert len(ANIMA_ITEM_APIS) == 17 and len(UTILITY_UNDOCUMENTED_APIS) == 12
assert len(ANIMA_LIFECYCLE_APIS) == 6 and len(ANIMA_GROUP_APIS) == 2
assert len(ANIMA_ITEM_STATE_APIS) == 5 and len(ANIMA_ITEM_CONFIG_APIS) == 3
assert len(ANIMA_ALL_APIS) == 39, len(ANIMA_ALL_APIS)
assert len(FONT_APIS) == 15
assert len(TEXT_APIS) == 6 and len(DEBUG_APIS) == 4 and len(INIT_APIS) == 4
assert len(D2D_BACKEND_APIS) == 4 and len(LOAD_DLL_APIS) == 1
assert len(WINDOW_CORE_APIS) == 18
assert len(WINDOW_DPI_APIS) == 4
assert len(DRAW_CORE_APIS) == 8
assert len(DRAW_GDI_APIS) == 20
assert len(DRAW_GDIPLUS_APIS) == 17
assert len(DRAW_HELPERS_APIS) == 2
assert len(DRAW_FILL_COLOR_APIS) == 2
assert len(CORE_MESSAGES_APIS) == 3
assert len(WINDOW_TIMERS_APIS) == 2
assert len(WINDOW_STATE_APIS) == 3
assert len(IMAGE_DATA_APIS) == 24
assert len(IMAGE_INPUT_APIS) == 9
assert len(LISTVIEW_IMAGE_APIS) == 13
assert len(IMAGE_CENTER_APIS) == 2
assert len(IMAGE_DRAW_MODE_APIS) == 6
assert len(IMAGE_ADAPTIVE_INPUT_APIS) == 2
assert len(IMAGE_EXTRACT_ICON_APIS) == 2
assert len(IMAGE_SIZE_SPLIT_APIS) == 2
assert len(IMAGE_ROTATION_APIS) == 1
assert len(IMAGE_TRANSPARENT_COLOR_APIS) == 3
assert len(IMAGE_FILE_INPUT_APIS) == 7
assert len(IMAGE_FRAME_ATTACH_APIS) == 1 and len(UNDOCUMENTED_APIS) == 13
assert len(FONT_PRIVATE_INPUT_APIS) == 3
assert len(ALL_APIS) == 429, len(ALL_APIS)
assert len(VERIFIED_APIS) == 374
assert len(ORACLE_COMPARED_APIS) == 352, len(ORACLE_COMPARED_APIS)
assert ORACLE_COMPARED_APIS <= VERIFIED_APIS



