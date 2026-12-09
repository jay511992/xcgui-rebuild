// Fresh public header/import-LIB consumer, also used after package staging.
#include "xcgui_rebuild.h"
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <string>

static unsigned checks = 0;
static void check(bool value, const char* reason) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL|%s\n", reason); ExitProcess(1); }
}
static void original_absent() {
    HMODULE modules[1024]{}; DWORD bytes = 0;
    check(EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes) && bytes <= sizeof(modules), "module list");
    for (DWORD i = 0; i < bytes / sizeof(HMODULE); ++i) {
        wchar_t name[32768]{};
        check(GetModuleFileNameW(modules[i], name, 32768) != 0, "module name");
        const wchar_t* base = wcsrchr(name, L'\\');
        check(_wcsicmp(base ? base + 1 : name, L"XCGUI.dll") != 0, "original is never loaded");
    }
}
int main() {
    original_absent();
    check(XInitXCGUI(FALSE) != FALSE, "init");
    const int initial = XC_GetHandleCount();
    const auto map = XAdMap_Create(), table = XAdTable_Create();
    check(map && table && XC_GetHandleCount() == initial + 2, "registry integration");
    check(XObj_GetType(map) == XC_ADAPTER_MAP && XObj_GetType(table) == XC_ADAPTER_TABLE, "types");
    check(XObj_GetTypeBase(table) == XC_ADAPTER && XC_IsHXCGUI(map, XC_ADAPTER), "base type chain");
    check(XAdMap_AddItemText(map, L"中文", L"🌟 value") && XAdMap_GetCount(map) == 1, "map insert");
    check(XAdMap_AddItemText(map, L"中文", L"覆盖") && XAdMap_GetCount(map) == 1, "map replace duplicate");
    check(std::wstring(XAdMap_GetItemText(map, L"中文")) == L"覆盖", "map copied Unicode");
    check(XAdMap_SetItemText(map, L"中文", L"新值") && XAdMap_DeleteItem(map, L"中文"), "map set/delete");
    check(XAdTable_SetColumn(table, L"name,int,float") == 3, "table columns");
    for (int i = 0; i < 12; ++i) {
        const auto text = L"中文🌟-" + std::to_wstring(i);
        check(XAdTable_AddRowText(table, text.c_str()) == i, "append row");
        check(XAdTable_SetItemInt(table, i, 1, 11 - i), "set int");
        check(XAdTable_SetItemFloatEx(table, i, L"float", i * 0.25f), "set float");
    }
    check(XAdTable_GetCountRow(table) == 12 && XAdTable_GetCountColumn(table) == 3, "12x3");
    for (int i = 0; i < 12; ++i) {
        int integer = -1; float real = -1;
        check(XAdTable_GetItemIntEx(table, i, L"int", &integer) && integer == 11 - i, "inserted row int");
        check(XAdTable_GetItemFloat(table, i, 2, &real) && real == i * 0.25f, "inserted row float");
        check(std::wstring(XAdTable_GetItemText(table, i, 0)) == L"中文🌟-" + std::to_wstring(i), "inserted row text");
    }
    int guard = 0x12345678;
    check(!XAdTable_GetItemInt(table, 0, 0, &guard) && guard == 0x12345678, "failed output atomicity");
    check(XAdTable_DeleteRowEx(table, 1, 3) && XAdTable_GetCountRow(table) == 9, "delete range");
    XAdTable_DeleteRowAll(table);
    check(XAdTable_GetCountRow(table) == 0 && XAdTable_GetCountColumn(table) == 3, "clear rows keeps columns");
    check(XAd_AddRef(table) == 1 && XAd_Release(table) == 0, "reference destroys table");
    check(XObj_GetType(table) == XC_ERROR, "table handle truly gone");
    XAd_Destroy(map);
    check(XC_GetHandleCount() == initial, "all handles released");
    // Repeat allocation and destruction to catch objects that were only hidden.
    for (int i = 0; i < 1500; ++i) {
        auto h = XAdTable_Create();
        check(h != nullptr, "registry slots reused");
        XAd_Destroy(h);
    }
    check(XC_GetHandleCount() == initial, "no slot leak");
    XExitXCGUI();
    original_absent();
    std::printf("RESULT=PASS|checks=%u|package=public-header-import-lib\n", checks);
    return 0;
}
