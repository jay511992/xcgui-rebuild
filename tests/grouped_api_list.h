#pragma once
// Official SDK signatures are taken via decltype, original PE ordinals from the repair inventory.
#define GROUPED_APIS(X) \
    X(XAdListView_Create, 83) \
    X(XAdListView_DeleteAll, 84) \
    X(XAdListView_DeleteAllGroup, 85) \
    X(XAdListView_DeleteAllItem, 86) \
    X(XAdListView_DeleteColumnGroup, 87) \
    X(XAdListView_DeleteColumnItem, 88) \
    X(XAdListView_Group_AddColumn, 89) \
    X(XAdListView_Group_AddItemText, 92) \
    X(XAdListView_Group_AddItemTextEx, 93) \
    X(XAdListView_Group_DeleteAllChildItem, 94) \
    X(XAdListView_Group_DeleteItem, 95) \
    X(XAdListView_Group_GetCount, 96) \
    X(XAdListView_Group_GetText, 99) \
    X(XAdListView_Group_SetText, 103) \
    X(XAdListView_Group_SetTextEx, 104) \
    X(XAdListView_Item_AddColumn, 105) \
    X(XAdListView_Item_AddItemText, 108) \
    X(XAdListView_Item_AddItemTextEx, 109) \
    X(XAdListView_Item_DeleteItem, 110) \
    X(XAdListView_Item_GetCount, 111) \
    X(XAdListView_Item_GetText, 114) \
    X(XAdListView_Item_GetTextEx, 115) \
    X(XAdListView_Item_SetText, 118) \
    X(XAdListView_Item_SetTextEx, 119)
