#pragma once
#define ADAPTER_IMAGE_COMPLETE_APIS(X) \
 X(XAdMap_AddItemImage, 120) X(XAdMap_GetItemImage, 125) X(XAdMap_SetItemImage, 127) \
 X(XAdTable_SetItemImage, 170) X(XAdTable_SetItemImageEx, 171) \
 X(XAdTable_GetItemImage, 153) X(XAdTable_GetItemImageEx, 154)
#define ADAPTER_ROW_IMAGE_SCOPED_APIS(X) \
 X(XAdTable_AddRowImage, 134) X(XAdTable_AddRowImageEx, 135) \
 X(XAdTable_InsertRowImage, 163) X(XAdTable_InsertRowImageEx, 164)
#ifdef ADAPTER_IMAGE_READY
#define ADAPTER_IMAGE_APIS(X) ADAPTER_IMAGE_COMPLETE_APIS(X)
#else
#define ADAPTER_IMAGE_APIS(X) ADAPTER_IMAGE_COMPLETE_APIS(X) ADAPTER_ROW_IMAGE_SCOPED_APIS(X)
#endif
