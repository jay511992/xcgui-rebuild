// Reuse the accepted dynamic loader signatures and template fixture; no DLL import.
#define wmain accepted_binding_main
#include "listview_binding_probe.cpp"
#undef wmain

static std::wstring review_mode;
static HXCGUI review_adapter;
static int review_callbacks = 0;
static bool review_fired = false;
static HELE review_list;
static bool defer_draw_handler = false;
static int CALLBACK review_lifecycle(HELE list, listView_item_* item, int, BOOL*) {
    ++review_callbacks;
    const bool group_case = review_mode.find(L"group-") == 0;
    if (review_fired || (group_case ? item->iItem != -1 : item->iItem < 0)) return 0;
    review_fired = true;
    std::printf("ACTION|callback=%d,%d\n", item->iGroup, item->iItem);
    if (review_mode.find(L"destroy-window") != std::wstring::npos) p_XWnd_DestroyWindow(p_XWidget_GetHWINDOW(list));
    else if (review_mode.find(L"destroy") != std::wstring::npos) p_XEle_Destroy(list);
    else if (review_mode.find(L"delete") != std::wstring::npos) {
        if (item->iItem < 0) p_XAdListView_Group_DeleteItem(review_adapter, item->iGroup);
        else p_XAdListView_Item_DeleteItem(review_adapter, item->iGroup, item->iItem);
    }
    else if (review_mode.find(L"refresh") != std::wstring::npos) p_XListView_RefreshData(list);
    else p_XAdListView_DeleteAllGroup(review_adapter);
    std::printf("ACTION|returned\n");
    return 0;
}
static int CALLBACK review_draw(HELE list, HDRAW draw, listView_item_* item, BOOL* handled) {
    if (defer_draw_handler) return 0;
    if (review_mode == L"draw-handled") {
        ++review_callbacks;
        RECT marker{item->rcItem.left+4,item->rcItem.top+4,item->rcItem.left+12,item->rcItem.top+12};
        p_XDraw_FillRectColor(draw,&marker,0xff0000ff);
        *handled = TRUE;
        return 0;
    }
    return review_lifecycle(list,item,0,handled);
}
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout,nullptr,_IONBF,0);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    try {
        const bool oracle = argc == 5 && std::wstring(argv[1]) == L"--original";
        require(argc == (oracle ? 5 : 4), "DLL, output, case; optional --original");
        const int arg = oracle ? 2 : 1;
        const std::filesystem::path dll(argv[arg]), output(argv[arg+1]);
        review_mode=argv[arg+2];
        require(dll.is_absolute(),"absolute DLL path");
        if(oracle) {
            require(test_support::digest_file(dll)=="fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d","pinned original");
            require(test_support::absent(L"XCGUI_rebuilt.dll"),"no rebuilt");
        } else require(test_support::absent(L"XCGUI.dll"),"no original");
        auto module=LoadLibraryW(dll.c_str());require(module!=nullptr,"load target");
#define LOAD(name) p_##name.fn=reinterpret_cast<decltype(p_##name.fn)>(GetProcAddress(module,#name)); require(p_##name.fn!=nullptr,"export " #name);
        APIS(LOAD) MORE_APIS(LOAD) EXTRA_APIS(LOAD) CONDITION_APIS(LOAD)
#undef LOAD
        ImmDisableIME(GetCurrentThreadId());
        if(oracle) reinterpret_cast<decltype(&::XC_EnableErrorMessageBox)>(GetProcAddress(module,"XC_EnableErrorMessageBox"))(FALSE);
        require(p_XInitXCGUI(FALSE)!=FALSE,"GDI initialization");
        const int before=p_XC_GetHandleCount();
        if(review_mode==L"growth") {
            std::vector<HELE> views;
            for(int i=0;i<1105;++i) {
                auto view=p_XListView_CreateEx(0,0,10,10,nullptr);
                require(view!=nullptr,"create beyond initial registry");
                auto data=p_XListView_GetAdapter(view);
                require(data!=nullptr,"each new view owns its adapter");
                require(p_XAdListView_Group_AddItemText(data,L"g",-1)==0,"growth group");
                require(p_XAdListView_Item_AddItemText(data,0,L"i",-1)==0,"growth item");
                views.push_back(view);
            }
            for(auto view:views) {
                require(p_XObj_GetType(view)==XC_LISTVIEW,"old handle identity after growth");
                auto data=p_XListView_GetAdapter(view);
                require(wcscmp(p_XAdListView_Group_GetText(data,0,0),L"g")==0,"old data after growth");
                p_XEle_Destroy(view);
            }
            std::printf("OBS|growth=1105|cleanup=%d\n",p_XC_GetHandleCount()-before);
            require(p_XC_GetHandleCount()==before,"growth exact cleanup");
        } else {
            auto window=p_XWnd_Create(60,60,420,300,L"ListView completion review",nullptr,0);
            require(window!=nullptr,"window");auto hwnd=p_XWnd_GetHWND(window);
            review_list=p_XListView_Create(16,16,340,200,window);require(review_list!=nullptr,"list");
            auto list=review_list;
            require(p_XListView_SetItemTemplate(list,make_template(true)),"group template");
            require(p_XListView_SetItemTemplate(list,make_template(false)),"item template");
            p_XListView_SetItemSize(list,120,36);
            review_adapter=p_XListView_CreateAdapter(list);require(review_adapter!=nullptr,"adapter");
            p_XAd_AddRef(review_adapter);
            const bool crowded=review_mode.find(L"many-")==0;
            const int group_count=crowded?96:1, item_count=crowded?64:3;
            for(int g=0;g<group_count;++g) {
                const auto group=p_XAdListView_Group_AddItemText(review_adapter,L"Group",-1);
                require(group==g,"append group");
                for(int i=0;i<item_count;++i)require(p_XAdListView_Item_AddItemText(review_adapter,g,L"Item",-1)==i,"append item");
            }
            if(review_mode==L"group-events") {
                require(p_XEle_RegEventC1(list,XE_LISTVIEW_TEMP_CREATE,reinterpret_cast<void*>(&review_lifecycle)),"group create handler");
                require(p_XEle_RegEventC1(list,XE_LISTVIEW_TEMP_CREATE_END,reinterpret_cast<void*>(&review_lifecycle)),"group end handler");
                require(p_XEle_RegEventC1(list,XE_LISTVIEW_TEMP_DESTROY,reinterpret_cast<void*>(&review_lifecycle)),"group destroy handler");
            }
            if(review_mode==L"delete-many") {
                for(int i=0;i<item_count;++i)require(p_XAdListView_Item_DeleteItem(review_adapter,0,0)!=FALSE,"delete many items");
                require(p_XAdListView_Group_DeleteItem(review_adapter,0)!=FALSE,"delete many-item group");
            }
            if(review_mode==L"unknown") {
                auto temp=p_XTemp_Create(listItemTemp_type_listView_item);
                auto root=p_XTemp_CreateNode(XC_ELE_LAYOUT);
                auto child=p_XTemp_CreateNode(static_cast<XC_OBJECT_TYPE>(24)); // real SDK edit node, unsupported here
                attribute(child,L"itemID",L"777");
                attribute(child,L"layout.width",L"fill");attribute(child,L"layout.height",L"fill");
                require(p_XTemp_AddNode(root,child) && p_XTemp_AddNodeRoot(temp,root),"valid unsupported tree");
                const auto accepted=p_XListView_SetItemTemplate(list,temp);
                std::printf("OBS|unsupported-accepted=%d\n",accepted);
                if(!oracle) require(!accepted,"unsupported template must reject rather than forge an edit control");
                if(!accepted)p_XTemp_Destroy(temp);
            }
            ShowWindow(hwnd,SW_SHOWNOACTIVATE);p_XWnd_Redraw(window,TRUE);
            const bool group_create = review_mode.find(L"group-create-") == 0;
            const bool group_end = review_mode.find(L"group-end-") == 0;
            const bool group_draw = review_mode.find(L"group-draw-") == 0;
            const bool create_mutation = review_mode.find(L"create-") == 0 || group_create;
            const bool end_mutation = review_mode.find(L"end-") == 0 || group_end;
            const bool draw_mutation = review_mode.find(L"draw-") == 0 || group_draw;
            if (create_mutation || end_mutation || draw_mutation || review_mode==L"draw-handled") {
                review_fired=false;review_callbacks=0;
                const int event = draw_mutation || review_mode==L"draw-handled" ? XE_LISTVIEW_DRAWITEM :
                                  end_mutation ? XE_LISTVIEW_TEMP_CREATE_END : XE_LISTVIEW_TEMP_CREATE;
                void* callback = event == XE_LISTVIEW_DRAWITEM ? reinterpret_cast<void*>(&review_draw) : reinterpret_cast<void*>(&review_lifecycle);
                require(p_XEle_RegEventC1(list,event,callback),"target mutation callback");
                if (draw_mutation || review_mode==L"draw-handled") p_XWnd_Redraw(window,TRUE);
                else { p_XListView_RefreshData(list); p_XWnd_Redraw(window,TRUE); }
            }
            if(review_mode.find(L"delete-")==0) {
                require(p_XEle_RegEventC1(list,XE_LISTVIEW_TEMP_DESTROY,reinterpret_cast<void*>(&review_lifecycle)),"destroy handler");
                p_XAdListView_Item_DeleteItem(review_adapter,0,0);
            }
            if (!create_mutation && !end_mutation && !draw_mutation && review_mode!=L"draw-handled") p_XWnd_Redraw(window,TRUE);
            if(review_mode==L"draw-handled") {
                auto dc=GetDC(hwnd);auto pixel=GetPixel(dc,23,23);ReleaseDC(hwnd,dc);
                std::printf("OBS|handled-pixel=%06lx|callbacks=%d\n",pixel,review_callbacks);
                require(pixel==RGB(255,0,0),"handled draw keeps callback pixels (return value zero)");
            } else if(review_mode!=L"unknown") require(review_fired,"mutation callback ran");
            std::printf("OBS|returned|list-type=%d|groups=%d|callbacks=%d\n",p_XObj_GetType(list),p_XAdListView_Group_GetCount(review_adapter),review_callbacks);
            pump();
            const bool destroys_window = review_mode.find(L"destroy-window") != std::wstring::npos;
            if (!destroys_window) p_XWnd_DestroyWindow(window);
            if (destroys_window) require(!IsWindow(hwnd),"callback window destruction completes after paint");
            else require(!IsWindow(hwnd),"native window destroyed");
            if (review_mode.find(L"destroy") != std::wstring::npos)
                require(p_XObj_GetType(list) == static_cast<XC_OBJECT_TYPE>(-1),"deferred control destruction unregisters the view");
            if (review_mode.find(L"delete") != std::wstring::npos) {
                if (review_mode.find(L"group-") == 0)
                    require(p_XAdListView_Group_GetCount(review_adapter) == 0,"group callback deletion is reflected in data");
                else
                    require(p_XAdListView_Item_GetCount(review_adapter,0) == 2,"item callback deletion is reflected in data");
            }
            p_XAd_Release(review_adapter);
            std::printf("OBS|cleanup=%d\n",p_XC_GetHandleCount()-before);
            require(p_XC_GetHandleCount()==before,"callback exact cleanup");
        }
        p_XExitXCGUI();require(FreeLibrary(module)!=FALSE,"actual unload");
        require(test_support::absent(dll.filename().c_str()),"module absent after unload");
        std::printf("UNLOADED|1\nRESULT=PASS checks=%d\n",test_support::checks);return 0;
    } catch(const std::exception& error) {std::fprintf(stderr,"FAIL %s\n",error.what());return 1;}
}
