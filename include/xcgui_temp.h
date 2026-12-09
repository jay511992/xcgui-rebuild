// Public ABI for the independently rebuilt XCGUI template subset.
// Prototypes mirror module_xcgui.h for the 16 phase-1 and 6 XML-loading APIs.
// This header intentionally contains no original XCGUI.dll dependency or
// implementation detail.
#ifndef XCGUI_REBUILD_TEMP_H
#define XCGUI_REBUILD_TEMP_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void* HTEMP;

// Values copied from module_xcgui.h (listItemTemp_type_).
typedef enum listItemTemp_type_ {
    listItemTemp_type_tree = 0x01,
    listItemTemp_type_listBox = 0x02,
    listItemTemp_type_list_head = 0x04,
    listItemTemp_type_list_item = 0x08,
    listItemTemp_type_listView_group = 0x10,
    listItemTemp_type_listView_item = 0x20,
    listItemTemp_type_list = listItemTemp_type_list_head | listItemTemp_type_list_item,
    listItemTemp_type_listView = listItemTemp_type_listView_group | listItemTemp_type_listView_item
} listItemTemp_type_;

// Subset of XC_OBJECT_TYPE used by the rebuilt node factory and tests.
typedef enum XC_OBJECT_TYPE {
    XC_ERROR = -1,
    XC_NOTHING = 0,
    XC_WINDOW = 1,
    XC_MODALWINDOW = 2,
    XC_FRAMEWND = 3,
    XC_FLOATWND = 4,
    XC_COMBOBOXWINDOW = 11,
    XC_POPUPMENUWINDOW = 12,
    XC_POPUPMENUCHILDWINDOW = 13,
    XC_OBJECT_UI = 19,
    XC_WIDGET_UI = 20,
    XC_ELE = 21,
    XC_BUTTON = 22,
    XC_RICHEDIT = 23,
    XC_COMBOBOX = 24,
    XC_SCROLLBAR = 25,
    XC_SCROLLVIEW = 26,
    XC_LIST = 27,
    XC_LISTBOX = 28,
    XC_LISTVIEW = 29
} XC_OBJECT_TYPE;

#ifdef XCGUI_TEMP_BUILD
#define XTEMP_API
#else
#define XTEMP_API __declspec(dllimport)
#endif

// UTF-8 XML loading. Ex supports the paired list (12) and listView (48) types.
XTEMP_API HTEMP WINAPI XTemp_Load(listItemTemp_type_ nType, const wchar_t* pFileName);
XTEMP_API BOOL WINAPI XTemp_LoadEx(listItemTemp_type_ nType, const wchar_t* pFileName, HTEMP* pOutTemp1, HTEMP* pOutTemp2);
XTEMP_API HTEMP WINAPI XTemp_LoadFromString(listItemTemp_type_ nType, const char* pStringXML);
XTEMP_API BOOL WINAPI XTemp_LoadFromStringEx(listItemTemp_type_ nType, const char* pStringXML, HTEMP* pOutTemp1, HTEMP* pOutTemp2);
XTEMP_API HTEMP WINAPI XTemp_LoadFromMem(listItemTemp_type_ nType, const void* data, int length);
XTEMP_API BOOL WINAPI XTemp_LoadFromMemEx(listItemTemp_type_ nType, const void* data, int length, HTEMP* pOutTemp1, HTEMP* pOutTemp2);

XTEMP_API HTEMP WINAPI XTemp_Create(listItemTemp_type_ nType);
XTEMP_API BOOL WINAPI XTemp_Destroy(HTEMP hTemp);
XTEMP_API HTEMP WINAPI XTemp_Clone(HTEMP hTemp);
XTEMP_API listItemTemp_type_ WINAPI XTemp_GetType(HTEMP hTemp);

XTEMP_API void* WINAPI XTemp_CreateNode(XC_OBJECT_TYPE nType);
XTEMP_API BOOL WINAPI XTemp_AddNodeRoot(HTEMP hTemp, void* pNode);
XTEMP_API BOOL WINAPI XTemp_AddNode(void* pParentNode, void* pNode);
XTEMP_API void* WINAPI XTemp_GetNode(void* pNode, int itemID);
XTEMP_API void* WINAPI XTemp_CloneNode(void* pNode);
XTEMP_API BOOL WINAPI XTemp_SetNodeAttribute(void* pNode, const wchar_t* pName, const wchar_t* pAttr);
XTEMP_API BOOL WINAPI XTemp_SetNodeAttributeEx(void* pNode, int itemID, const wchar_t* pName, const wchar_t* pAttr);

XTEMP_API BOOL WINAPI XTemp_List_InsertNode(HTEMP hTemp, int index, void* pNode);
XTEMP_API BOOL WINAPI XTemp_List_DeleteNode(HTEMP hTemp, int index);
XTEMP_API int WINAPI XTemp_List_GetCount(HTEMP hTemp);
XTEMP_API void* WINAPI XTemp_List_GetNode(HTEMP hTemp, int index);
XTEMP_API BOOL WINAPI XTemp_List_MoveColumn(HTEMP hTemp, int iColSrc, int iColDest);

#ifdef __cplusplus
}
#endif

#endif  // XCGUI_REBUILD_TEMP_H
