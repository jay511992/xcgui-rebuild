// Behavioural test for all 16 phase-1 exports.
// The executable links only against the generated import library and the
// public header; it never loads the original XCGUI.dll.
#include "xcgui_temp.h"

#include <windows.h>
#include <psapi.h>

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <initializer_list>
#include <map>
#include <string>

static int g_checks = 0;
static int g_failures = 0;
static std::map<std::string, int> g_calls;

#define CHECK(expr)                                                       \
    do {                                                                  \
        ++g_checks;                                                       \
        if (!(expr)) {                                                    \
            ++g_failures;                                                 \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr);  \
        }                                                                 \
    } while (0)

static HTEMP T_Create(listItemTemp_type_ type) {
    ++g_calls["XTemp_Create"];
    return XTemp_Create(type);
}
static BOOL T_Destroy(HTEMP temp) {
    ++g_calls["XTemp_Destroy"];
    return XTemp_Destroy(temp);
}
static HTEMP T_Clone(HTEMP temp) {
    ++g_calls["XTemp_Clone"];
    return XTemp_Clone(temp);
}
static listItemTemp_type_ T_GetType(HTEMP temp) {
    ++g_calls["XTemp_GetType"];
    return XTemp_GetType(temp);
}
static void* T_CreateNode(XC_OBJECT_TYPE type) {
    ++g_calls["XTemp_CreateNode"];
    return XTemp_CreateNode(type);
}
static BOOL T_AddNodeRoot(HTEMP temp, void* node) {
    ++g_calls["XTemp_AddNodeRoot"];
    return XTemp_AddNodeRoot(temp, node);
}
static BOOL T_AddNode(void* parent, void* node) {
    ++g_calls["XTemp_AddNode"];
    return XTemp_AddNode(parent, node);
}
static void* T_GetNode(void* node, int item_id) {
    ++g_calls["XTemp_GetNode"];
    return XTemp_GetNode(node, item_id);
}
static void* T_CloneNode(void* node) {
    ++g_calls["XTemp_CloneNode"];
    return XTemp_CloneNode(node);
}
static BOOL T_SetNodeAttribute(void* node, const wchar_t* name, const wchar_t* value) {
    ++g_calls["XTemp_SetNodeAttribute"];
    return XTemp_SetNodeAttribute(node, name, value);
}
static BOOL T_SetNodeAttributeEx(void* node, int item_id, const wchar_t* name, const wchar_t* value) {
    ++g_calls["XTemp_SetNodeAttributeEx"];
    return XTemp_SetNodeAttributeEx(node, item_id, name, value);
}
static BOOL T_ListInsert(HTEMP temp, int index, void* node) {
    ++g_calls["XTemp_List_InsertNode"];
    return XTemp_List_InsertNode(temp, index, node);
}
static BOOL T_ListDelete(HTEMP temp, int index) {
    ++g_calls["XTemp_List_DeleteNode"];
    return XTemp_List_DeleteNode(temp, index);
}
static int T_ListCount(HTEMP temp) {
    ++g_calls["XTemp_List_GetCount"];
    return XTemp_List_GetCount(temp);
}
static void* T_ListGet(HTEMP temp, int index) {
    ++g_calls["XTemp_List_GetNode"];
    return XTemp_List_GetNode(temp, index);
}
static BOOL T_ListMove(HTEMP temp, int source, int destination) {
    ++g_calls["XTemp_List_MoveColumn"];
    return XTemp_List_MoveColumn(temp, source, destination);
}

static bool module_basename_is(HMODULE module, const wchar_t* expected) {
    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        return false;
    }
    const wchar_t* base = std::wcsrchr(path, L'\\');
    base = base != nullptr ? base + 1 : path;
    return _wcsicmp(base, expected) == 0;
}

static bool original_xcgui_loaded() {
    // GetModuleHandle does not load a module; it only reports an existing one.
    if (GetModuleHandleW(L"XCGUI.dll") != nullptr) {
        return true;
    }
    HMODULE modules[2048] = {};
    DWORD needed = 0;
    if (EnumProcessModules(GetCurrentProcess(), modules, static_cast<DWORD>(sizeof(modules)), &needed)) {
        const std::size_t count = needed / sizeof(HMODULE);
        for (std::size_t i = 0; i < count && i < 2048; ++i) {
            if (module_basename_is(modules[i], L"XCGUI.dll")) {
                return true;
            }
        }
    }
    return false;
}

static void* make_node(XC_OBJECT_TYPE type, int item_id) {
    void* node = T_CreateNode(type);
    CHECK(node != nullptr);
    if (node == nullptr) {
        return nullptr;
    }
    wchar_t text[32] = {};
    swprintf_s(text, L"%d", item_id);
    CHECK(T_SetNodeAttribute(node, L"itemID", text) == TRUE);
    return node;
}

static bool list_order(HTEMP temp, std::initializer_list<void*> expected) {
    if (T_ListCount(temp) != static_cast<int>(expected.size())) {
        return false;
    }
    int index = 0;
    for (void* node : expected) {
        if (T_ListGet(temp, index) != node) {
            return false;
        }
        ++index;
    }
    return true;
}

static void section(const char* name, int failures_before, int checks_before) {
    if (g_failures == failures_before) {
        std::printf("PASS %s (%d checks)\n", name, g_checks - checks_before);
    } else {
        std::printf("FAIL %s (%d new failures)\n", name, g_failures - failures_before);
    }
}

int wmain() {
    int failures = g_failures;
    int checks = g_checks;

    CHECK(!original_xcgui_loaded());
    HMODULE rebuilt = GetModuleHandleW(L"XCGUI_rebuilt.dll");
    CHECK(rebuilt != nullptr);
    CHECK(module_basename_is(rebuilt, L"XCGUI_rebuilt.dll"));
    section("module independence", failures, checks);

    failures = g_failures;
    checks = g_checks;
    const int valid_types[] = {1, 2, 4, 8, 16, 32};
    for (int type : valid_types) {
        HTEMP temp = T_Create(static_cast<listItemTemp_type_>(type));
        CHECK(temp != nullptr);
        CHECK(T_GetType(temp) == static_cast<listItemTemp_type_>(type));
        CHECK(T_Destroy(temp) == TRUE);
        CHECK(T_Destroy(temp) == FALSE);
    }
    const int invalid_types[] = {0, 3, 12, 48, 64, -1};
    for (int type : invalid_types) {
        CHECK(T_Create(static_cast<listItemTemp_type_>(type)) == nullptr);
    }
    CHECK(T_Destroy(nullptr) == FALSE);
    CHECK(T_GetType(nullptr) == static_cast<listItemTemp_type_>(0));
    CHECK(T_Clone(nullptr) == nullptr);
    section("template create/type/destroy", failures, checks);

    failures = g_failures;
    checks = g_checks;
    const int single_root_types[] = {2, 16, 32};
    int root_item_id = 900;
    for (int type : single_root_types) {
        HTEMP single = T_Create(static_cast<listItemTemp_type_>(type));
        CHECK(single != nullptr);
        void* node = make_node(XC_ELE, root_item_id++);
        CHECK(T_AddNodeRoot(single, node) == TRUE);
        CHECK(T_AddNodeRoot(single, node) == FALSE);
        CHECK(T_ListCount(single) == 0);
        CHECK(T_Destroy(single) == TRUE);
    }
    section("single-root template types", failures, checks);

    failures = g_failures;
    checks = g_checks;
    HTEMP tree = T_Create(listItemTemp_type_tree);
    CHECK(tree != nullptr);
    void* root = make_node(XC_ELE, 100);
    void* child = make_node(XC_BUTTON, 101);
    void* grand = make_node(XC_ELE, 102);
    CHECK(T_SetNodeAttribute(nullptr, L"a", L"b") == FALSE);
    CHECK(T_SetNodeAttribute(root, nullptr, L"b") == FALSE);
    CHECK(T_SetNodeAttribute(root, L"a", nullptr) == FALSE);
    CHECK(T_SetNodeAttribute(root, L"", L"ignored") == TRUE);
    CHECK(T_GetNode(root, 100) == root);
    CHECK(T_GetNode(root, 999) == nullptr);
    CHECK(T_SetNodeAttribute(root, L"itemID", L" 100") == TRUE);
    CHECK(T_GetNode(root, 100) == root);
    CHECK(T_SetNodeAttribute(root, L"itemID", L"200") == TRUE);
    CHECK(T_GetNode(root, 100) == nullptr);
    CHECK(T_GetNode(root, 200) == root);
    CHECK(T_SetNodeAttribute(root, L"itemID", L"100") == TRUE);

    CHECK(T_AddNode(nullptr, child) == FALSE);
    CHECK(T_AddNode(root, nullptr) == FALSE);
    CHECK(T_AddNode(root, root) == FALSE);
    CHECK(T_AddNode(root, child) == TRUE);
    CHECK(T_AddNode(child, grand) == TRUE);
    CHECK(T_AddNode(grand, root) == FALSE);
    CHECK(T_AddNode(grand, child) == FALSE);
    CHECK(T_GetNode(root, 101) == child);
    CHECK(T_GetNode(root, 102) == grand);
    CHECK(T_GetNode(child, 102) == grand);
    CHECK(T_GetNode(child, 100) == nullptr);

    CHECK(T_AddNodeRoot(nullptr, root) == FALSE);
    CHECK(T_AddNodeRoot(tree, nullptr) == FALSE);
    CHECK(T_AddNodeRoot(tree, root) == TRUE);
    CHECK(T_AddNodeRoot(tree, root) == FALSE);
    void* extra = make_node(XC_ELE, 103);
    CHECK(T_AddNodeRoot(tree, extra) == FALSE);
    section("node attributes and tree lookup", failures, checks);

    failures = g_failures;
    checks = g_checks;
    HTEMP list = T_Create(listItemTemp_type_list_head);
    CHECK(list != nullptr);
    void* a = make_node(XC_ELE, 1);
    void* b = make_node(XC_ELE, 2);
    void* c = make_node(XC_ELE, 3);
    void* d = make_node(XC_ELE, 4);
    CHECK(T_AddNodeRoot(list, a) == TRUE);
    CHECK(T_AddNodeRoot(list, b) == TRUE);
    CHECK(T_AddNodeRoot(list, c) == TRUE);
    CHECK(T_AddNodeRoot(list, d) == TRUE);
    CHECK(T_ListCount(list) == 4);
    CHECK(list_order(list, {a, b, c, d}));
    CHECK(T_ListGet(list, -1) == nullptr);
    CHECK(T_ListGet(list, 4) == nullptr);
    CHECK(T_ListGet(nullptr, 0) == nullptr);
    CHECK(T_ListCount(nullptr) == 0);
    CHECK(T_ListCount(tree) == 0);
    CHECK(T_ListGet(tree, 0) == nullptr);
    CHECK(T_ListInsert(tree, 0, extra) == FALSE);
    CHECK(T_ListDelete(tree, 0) == FALSE);

    void* e = make_node(XC_ELE, 5);
    CHECK(T_ListInsert(nullptr, 0, e) == FALSE);
    CHECK(T_ListInsert(list, -1, e) == FALSE);
    CHECK(T_ListInsert(list, 99, e) == FALSE);
    CHECK(T_ListInsert(list, 0, nullptr) == FALSE);
    CHECK(T_ListInsert(list, 0, e) == TRUE);
    CHECK(T_ListCount(list) == 5);
    CHECK(list_order(list, {e, a, b, c, d}));

    void* f = make_node(XC_ELE, 6);
    CHECK(T_ListInsert(list, 2, f) == TRUE);
    CHECK(list_order(list, {e, a, f, b, c, d}));
    void* g = make_node(XC_ELE, 7);
    CHECK(T_ListInsert(list, T_ListCount(list), g) == TRUE);
    CHECK(T_ListCount(list) == 7);
    CHECK(list_order(list, {e, a, f, b, c, d, g}));
    CHECK(T_ListInsert(list, 1, e) == FALSE);
    section("list insert/count/get", failures, checks);

    failures = g_failures;
    checks = g_checks;
    CHECK(T_ListMove(list, 0, 2) == TRUE);
    CHECK(list_order(list, {a, e, f, b, c, d, g}));
    CHECK(T_ListMove(list, 6, 0) == TRUE);
    CHECK(list_order(list, {g, a, e, f, b, c, d}));
    CHECK(T_ListMove(list, 1, 7) == TRUE);
    CHECK(list_order(list, {g, e, f, b, c, d, a}));
    CHECK(T_ListMove(list, 0, 0) == FALSE);
    CHECK(T_ListMove(list, -1, 2) == FALSE);
    CHECK(T_ListMove(list, 0, 8) == FALSE);
    CHECK(T_ListMove(list, 7, 0) == FALSE);
    CHECK(T_ListMove(nullptr, 0, 1) == FALSE);
    CHECK(T_ListMove(tree, 0, 1) == FALSE);

    CHECK(T_ListDelete(list, 0) == TRUE);
    CHECK(list_order(list, {e, f, b, c, d, a}));
    CHECK(T_ListDelete(list, 2) == TRUE);
    CHECK(list_order(list, {e, f, c, d, a}));
    CHECK(T_ListDelete(list, 4) == TRUE);
    CHECK(list_order(list, {e, f, c, d}));
    CHECK(T_ListCount(list) == 4);
    CHECK(T_ListDelete(list, 4) == FALSE);
    CHECK(T_ListDelete(list, -1) == FALSE);
    CHECK(T_ListDelete(nullptr, 0) == FALSE);
    CHECK(T_ListDelete(tree, 0) == FALSE);
    section("list move/delete", failures, checks);

    failures = g_failures;
    checks = g_checks;
    HTEMP list_item = T_Create(listItemTemp_type_list_item);
    CHECK(list_item != nullptr);
    void* li1 = make_node(XC_ELE, 801);
    void* li2 = make_node(XC_ELE, 802);
    CHECK(T_AddNodeRoot(list_item, li1) == TRUE);
    CHECK(T_AddNodeRoot(list_item, li2) == TRUE);
    CHECK(T_ListCount(list_item) == 2);
    CHECK(T_ListGet(list_item, 1) == li2);
    CHECK(T_ListMove(list_item, 0, 2) == TRUE);
    CHECK(T_ListGet(list_item, 0) == li2);
    CHECK(T_ListGet(list_item, 1) == li1);
    CHECK(T_ListDelete(list_item, 0) == TRUE);
    CHECK(T_ListCount(list_item) == 1);
    CHECK(T_Destroy(list_item) == TRUE);
    section("list_item type 8", failures, checks);

    failures = g_failures;
    checks = g_checks;
    HTEMP clones = T_Create(listItemTemp_type_list_head);
    CHECK(clones != nullptr);
    void* origin = make_node(XC_ELE, 500);
    void* origin_child = make_node(XC_BUTTON, 501);
    void* origin_grand = make_node(XC_ELE, 502);
    CHECK(T_AddNode(origin, origin_child) == TRUE);
    CHECK(T_AddNode(origin_child, origin_grand) == TRUE);
    CHECK(T_SetNodeAttribute(origin_grand, L"tag", L"deep") == TRUE);

    void* clone = T_CloneNode(origin);
    CHECK(clone != nullptr);
    CHECK(clone != origin);
    CHECK(T_CloneNode(nullptr) == nullptr);
    CHECK(T_GetNode(clone, 500) == clone);
    CHECK(T_GetNode(clone, 501) != nullptr);
    CHECK(T_GetNode(clone, 501) != origin_child);
    CHECK(T_GetNode(clone, 502) != nullptr);
    CHECK(T_GetNode(clone, 502) != origin_grand);
    CHECK(T_SetNodeAttribute(clone, L"itemID", L"1500") == TRUE);
    CHECK(T_GetNode(origin, 500) == origin);
    CHECK(T_GetNode(clone, 1500) == clone);
    CHECK(T_GetNode(clone, 500) == nullptr);
    CHECK(T_AddNodeRoot(clones, clone) == TRUE);
    CHECK(T_AddNodeRoot(clones, origin) == TRUE);
    CHECK(T_AddNodeRoot(clones, clone) == FALSE);
    CHECK(T_ListCount(clones) == 2);

    HTEMP cloned_list = T_Clone(clones);
    CHECK(cloned_list != nullptr);
    CHECK(cloned_list != clones);
    CHECK(T_GetType(cloned_list) == listItemTemp_type_list_head);
    CHECK(T_ListCount(cloned_list) == 2);
    void* cloned_first = T_ListGet(cloned_list, 0);
    void* original_first = T_ListGet(clones, 0);
    CHECK(cloned_first != nullptr);
    CHECK(cloned_first != original_first);
    CHECK(T_GetNode(cloned_first, 1500) == cloned_first);
    void* cloned_second = T_ListGet(cloned_list, 1);
    CHECK(cloned_second != nullptr);
    CHECK(T_GetNode(cloned_second, 501) != nullptr);
    CHECK(T_SetNodeAttribute(cloned_second, L"itemID", L"9999") == TRUE);
    CHECK(T_GetNode(cloned_second, 9999) == cloned_second);
    CHECK(T_GetNode(original_first, 1500) == original_first);
    CHECK(T_GetNode(T_ListGet(clones, 1), 501) != nullptr);

    HTEMP cloned_tree = T_Clone(tree);
    CHECK(cloned_tree != nullptr);
    CHECK(cloned_tree != tree);
    CHECK(T_GetType(cloned_tree) == listItemTemp_type_tree);
    void* orphan2 = make_node(XC_ELE, 700);
    CHECK(T_AddNodeRoot(cloned_tree, orphan2) == FALSE);
    section("clone node/template deep copy", failures, checks);

    failures = g_failures;
    checks = g_checks;
    void* ex_root = make_node(XC_ELE, 600);
    void* ex_child = make_node(XC_ELE, 601);
    CHECK(T_AddNode(ex_root, ex_child) == TRUE);
    CHECK(T_SetNodeAttributeEx(ex_root, 601, L"itemID", L"1601") == TRUE);
    CHECK(T_GetNode(ex_root, 1601) == ex_child);
    CHECK(T_GetNode(ex_root, 601) == nullptr);
    CHECK(T_SetNodeAttributeEx(ex_root, 999, L"itemID", L"1") == FALSE);
    CHECK(T_SetNodeAttributeEx(nullptr, 1601, L"itemID", L"1") == FALSE);
    CHECK(T_SetNodeAttributeEx(ex_root, 1601, nullptr, L"1") == FALSE);
    CHECK(T_SetNodeAttributeEx(ex_root, 1601, L"itemID", nullptr) == FALSE);
    section("attribute Ex lookup", failures, checks);

    failures = g_failures;
    checks = g_checks;
    HTEMP park = T_Create(listItemTemp_type_list_head);
    CHECK(park != nullptr);
    CHECK(T_ListInsert(park, 0, extra) == TRUE);
    CHECK(T_ListInsert(park, 1, ex_root) == TRUE);
    CHECK(T_ListInsert(park, 2, orphan2) == TRUE);
    CHECK(T_ListCount(park) == 3);

    CHECK(T_Destroy(list) == TRUE);
    CHECK(T_Destroy(list) == FALSE);
    CHECK(T_GetType(list) == static_cast<listItemTemp_type_>(0));
    CHECK(T_ListCount(list) == 0);
    CHECK(T_Destroy(clones) == TRUE);
    CHECK(T_Destroy(cloned_list) == TRUE);
    CHECK(T_Destroy(tree) == TRUE);
    CHECK(T_Destroy(cloned_tree) == TRUE);
    CHECK(T_Destroy(park) == TRUE);
    CHECK(T_Destroy(nullptr) == FALSE);
    CHECK(!original_xcgui_loaded());
    CHECK(GetModuleHandleW(L"XCGUI_rebuilt.dll") != nullptr);
    section("destroy and final independence", failures, checks);

    const char* required[] = {
        "XTemp_Create", "XTemp_Destroy", "XTemp_Clone", "XTemp_GetType",
        "XTemp_CreateNode", "XTemp_AddNodeRoot", "XTemp_AddNode", "XTemp_GetNode",
        "XTemp_CloneNode", "XTemp_SetNodeAttribute", "XTemp_SetNodeAttributeEx",
        "XTemp_List_InsertNode", "XTemp_List_DeleteNode", "XTemp_List_GetCount",
        "XTemp_List_GetNode", "XTemp_List_MoveColumn",
    };
    for (const char* name : required) {
        CHECK(g_calls[name] > 0);
    }
    CHECK(g_failures == 0);

    std::printf("%s: %d checks, %d failures\n", g_failures == 0 ? "PASS" : "FAIL", g_checks, g_failures);
    std::printf("API call counts:\n");
    for (const char* name : required) {
        std::printf("  %-28s %d\n", name, g_calls[name]);
    }
    return g_failures == 0 ? 0 : 1;
}
