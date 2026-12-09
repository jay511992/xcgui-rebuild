#include "xcgui_rebuild.h"
#include <windows.h>
#include <imm.h>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <string>

#define APIS(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XWnd_Create) X(XWnd_GetHWND) \
 X(XWnd_DestroyWindow) X(XWnd_Redraw) X(XListView_CreateEx) X(XListView_Create) X(XListView_CreateAdapter) \
 X(XListView_GetAdapter) X(XListView_BindAdapter) X(XListView_SetItemTemplate) X(XListView_SetItemSize) \
 X(XListView_GetTemplateObject) X(XListView_GetTemplateObjectGroup) X(XShapeText_GetText) X(XObj_GetType) \
 X(XAdListView_Group_AddItemText) X(XAdListView_Item_AddItemText) X(XAdListView_Group_DeleteItem) \
 X(XAdListView_Item_DeleteItem) X(XAdListView_DeleteAllGroup) X(XAd_GetRefCount) X(XAd_AddRef) X(XAd_Release) \
 X(XTemp_Create) X(XTemp_CreateNode) X(XTemp_SetNodeAttribute) X(XTemp_AddNode) X(XTemp_AddNodeRoot) \
 X(XEle_Destroy) X(XListView_EnableVirtualTable) X(XListView_GetSelectItem) X(XEle_RegEventC1) X(XEle_RemoveEventC)
#define DECL(name) static decltype(&::name) f_##name;
APIS(DECL)
#undef DECL
static int checks=0, selections=0;
static void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static int CALLBACK selected(HELE,int group,int item,BOOL*){check(group==0 && item==0,"actual input index");++selections;return 0;}
static HTEMP make_template(bool group){
    auto temp=f_XTemp_Create(group?listItemTemp_type_listView_group:listItemTemp_type_listView_item);
    auto root=f_XTemp_CreateNode(XC_ELE_LAYOUT),text=f_XTemp_CreateNode(XC_SHAPE_TEXT);
    check(temp && root && text,"template allocation");
    for(auto node:{root,text}){
        check(f_XTemp_SetNodeAttribute(node,L"layout.width",L"fill"),"width");
        check(f_XTemp_SetNodeAttribute(node,L"layout.height",L"fill"),"height");
    }
    check(f_XTemp_SetNodeAttribute(root,L"itemID",L"10"),"root id");
    check(f_XTemp_SetNodeAttribute(text,L"itemID",L"11"),"text id");
    check(f_XTemp_SetNodeAttribute(text,L"content",L"{binding field=caption}"),"binding expression");
    check(f_XTemp_AddNode(root,text),"child attached");check(f_XTemp_AddNodeRoot(temp,root),"root attached");return temp;
}
static void pump(){MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message!=WM_QUIT){TranslateMessage(&msg);DispatchMessageW(&msg);}}}
int wmain(int argc,wchar_t** argv){
    try{
        check(argc==2,"absolute package DLL argument");std::filesystem::path dll(argv[1]);check(dll.is_absolute(),"absolute path");
        check(GetModuleHandleW(L"XCGUI.dll")==nullptr,"no original module");ImmDisableIME(GetCurrentThreadId());
        int unloads=0;
        for(int cycle=0;cycle<12;++cycle){
#ifdef BINDING_LINKED_CONSUMER
            HMODULE module=GetModuleHandleW(dll.filename().c_str());
#define LOAD(name) f_##name=&::name;
#else
            HMODULE module=LoadLibraryW(dll.c_str());
#define LOAD(name) f_##name=reinterpret_cast<decltype(f_##name)>(GetProcAddress(module,#name));check(f_##name!=nullptr,#name);
#endif
            check(module!=nullptr,"actual package module");APIS(LOAD)
#undef LOAD
            wchar_t loaded[32768]{};GetModuleFileNameW(module,loaded,32768);check(std::filesystem::equivalent(dll,loaded),"exact package loaded");
            check(f_XInitXCGUI(FALSE),"GDI init");int before=f_XC_GetHandleCount();
            auto window=f_XWnd_Create(90,90,480,300,L"Packaged ListView consumer",nullptr,0);check(window!=nullptr,"window");
            HWND hwnd=f_XWnd_GetHWND(window);check(IsWindow(hwnd),"real HWND");
            auto list=f_XListView_Create(12,12,440,200,window);check(list!=nullptr,"list");
            check(f_XListView_SetItemTemplate(list,make_template(true)),"group template");
            check(f_XListView_SetItemTemplate(list,make_template(false)),"item template");
            f_XListView_SetItemSize(list,120,36);
            auto adapter=f_XListView_CreateAdapter(list);check(adapter!=nullptr,"adapter from template fields");f_XAd_AddRef(adapter);
            check(f_XAdListView_Group_AddItemText(adapter,L"包内真实分组🙂",-1)==0,"group insert");
            check(f_XAdListView_Item_AddItemText(adapter,0,L"public consumer 一",-1)==0,"item insert");
            check(f_XAdListView_Item_AddItemText(adapter,0,L"public consumer 二",-1)==1,"second insert");
            ShowWindow(hwnd,SW_SHOWNOACTIVATE);f_XWnd_Redraw(window,TRUE);pump();
            auto text=f_XListView_GetTemplateObject(list,0,0,11);check(text && f_XObj_GetType(text)==62,"live text shape");
            check(wcscmp(f_XShapeText_GetText(text),L"public consumer 一")==0,"bound text consumed");
            check(f_XEle_RegEventC1(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&selected)),"event registration");
            SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(22,52));SendMessageW(hwnd,WM_LBUTTONUP,0,MAKELPARAM(22,52));
            int group=-1,item=-1;check(f_XListView_GetSelectItem(list,&group,&item) && group==0 && item==0,"selection through native input");
            check(f_XEle_RemoveEventC(list,XE_LISTVIEW_SELECT,reinterpret_cast<void*>(&selected)),"event removal");
            f_XListView_EnableVirtualTable(list,TRUE);check(!f_XAdListView_Item_DeleteItem(adapter,0,0),"data deleted, controller FALSE");
            auto extra=f_XListView_CreateEx(12,220,440,60,window);check(extra!=nullptr,"default external usage");
            auto automatic=f_XListView_GetAdapter(extra);check(f_XAd_GetRefCount(automatic)==1,"default adapter ownership");
            check(f_XAdListView_Group_AddItemText(automatic,L"Default group",-1)==0,"default columns available");
            f_XWnd_Redraw(window,TRUE);pump();check(f_XListView_GetTemplateObjectGroup(extra,0,1)!=nullptr,"actual default template instance");
            f_XEle_Destroy(extra);check(f_XObj_GetType(automatic)==-1,"automatic adapter released");
            f_XWnd_DestroyWindow(window);check(!IsWindow(hwnd),"real window destroyed");check(f_XObj_GetType(list)==-1,"list destroyed");
            check(f_XAd_GetRefCount(adapter)==1,"caller owns remaining reference");f_XAd_Release(adapter);
            check(f_XC_GetHandleCount()==before,"zero live handle delta");f_XExitXCGUI();
#ifndef BINDING_LINKED_CONSUMER
            check(FreeLibrary(module)!=FALSE,"FreeLibrary");check(GetModuleHandleW(dll.filename().c_str())==nullptr,"module absent");++unloads;
#endif
            std::printf("CYCLE|%d|cleanup=0\n",cycle);
        }
        check(selections==12,"callback per cycle");std::printf("RESULT=PASS checks=%d cycles=12 unloads=%d\n",checks,unloads);return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"FAIL %s\n",error.what());return 1;}
}
