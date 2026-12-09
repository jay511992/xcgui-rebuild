#include "xcgui_rebuild.h"
#include "oracle_support.h"
#include "grouped_api_list.h"
#include <cstdio>
#include <type_traits>
#include <utility>

using test_support::require;
namespace api {
template<class F> struct Function {
    F proc = nullptr;
    int calls = 0;
    template<class... A> decltype(auto) operator()(A&&... args) {
        ++calls;
        return proc(std::forward<A>(args)...);
    }
};
#define DECLARE(name, ordinal) Function<decltype(&::name)> name;
GROUPED_APIS(DECLARE)
#undef DECLARE
#define SUPPORT(X) X(XInitXCGUI) X(XExitXCGUI) X(XC_GetHandleCount) X(XObj_GetType) \
 X(XObj_GetTypeBase) X(XC_IsHXCGUI) X(XAd_AddRef) X(XAd_Release) X(XAd_GetRefCount) \
 X(XAd_Destroy) X(XAd_EnableAutoDestroy)
#define DECLARE_SUPPORT(name) decltype(&::name) name = nullptr;
SUPPORT(DECLARE_SUPPORT)
#undef DECLARE_SUPPORT
}

void number(const char* name, const std::string& label, int value) {
    std::printf("OBS|%s|%s|%d\n", name, label.c_str(), value);
}
void text(const char* name, const std::string& label, const wchar_t* value) {
    std::printf("OBS|%s|%s|", name, label.c_str());
    if (!value) std::printf("NULL");
    else {
        std::printf("U16:");
        for (; *value; ++value) std::printf("%04x", static_cast<unsigned>(*value));
    }
    std::puts("");
}
#define N(name, label, ...) number(#name, label, api::name(__VA_ARGS__))
#define T(name, label, ...) text(#name, label, api::name(__VA_ARGS__))

// All group cells in snapshots have been explicitly set. The original's
// unfilled group cell AV has separate evidence and is not a valid text oracle.
std::wstring snapshot(HXCGUI h, int group_columns, int item_columns) {
    std::wstring result;
    const int groups = api::XAdListView_Group_GetCount(h);
    result += std::to_wstring(groups) + L";";
    for (int g = 0; g < groups; ++g) {
        for (int c = 0; c < group_columns; ++c) {
            const auto* value = api::XAdListView_Group_GetText(h, g, c);
            require(value != nullptr, "populated group cell");
            result += std::wstring(value) + L"|";
        }
        const int items = api::XAdListView_Item_GetCount(h, g);
        result += std::to_wstring(items) + L":";
        for (int i = 0; i < items; ++i) for (int c = 0; c < item_columns; ++c) {
            const auto* value = api::XAdListView_Item_GetText(h, g, i, c);
            require(value != nullptr, "item text never null");
            result += std::wstring(value) + L"|";
        }
    }
    return result;
}
void populate(HXCGUI h, int g, int count) {
    for (int c = 0; c < count; ++c) {
        const std::wstring value = L"组" + std::to_wstring(g) + L"列" + std::to_wstring(c);
        require(api::XAdListView_Group_SetText(h, g, c, value.c_str()) == TRUE, "fill group cell");
    }
}

void data() {
    const int baseline = api::XC_GetHandleCount();
    const auto h = api::XAdListView_Create();
    require(h != nullptr, "create group adapter");
    number("XAdListView_Create", "type", api::XObj_GetType(h));
    number("XAdListView_Create", "base", api::XObj_GetTypeBase(h));
    number("XAdListView_Create", "adapter-chain", api::XC_IsHXCGUI(h, XC_ADAPTER));
    number("XAdListView_Create", "group-chain", api::XC_IsHXCGUI(h, XC_ADAPTER_LISTVIEW));
    number("XAdListView_Create", "refs", api::XAd_GetRefCount(h));
    number("XAdListView_Create", "handles", api::XC_GetHandleCount() - baseline);
    N(XAdListView_Group_GetCount, "empty", h);
    N(XAdListView_Item_GetCount, "empty-group", h, 0);
    N(XAdListView_Group_AddItemText, "no-columns", h, L"fail", -1);
    N(XAdListView_Group_AddItemTextEx, "no-columns", h, L"name", L"fail", -1);
    int column = 0;
    for (const auto* name : {L"name", L"extra", L"name", L"Name", L"", L"中文😀"}) {
        N(XAdListView_Group_AddColumn, "column-" + std::to_string(column++), h, name);
    }
    N(XAdListView_Group_AddItemText, "append", h, L"g0😀", -1);
    N(XAdListView_Item_AddItemText, "no-columns", h, 0, L"fail", -1);
    N(XAdListView_Item_AddItemTextEx, "no-columns", h, 0, L"name", L"fail", -1);
    column = 0;
    for (const auto* name : {L"name", L"extra", L"name", L"Name", L"", L"中文😀"}) {
        N(XAdListView_Item_AddColumn, "column-" + std::to_string(column++), h, name);
    }
    N(XAdListView_Group_AddItemTextEx, "named-append", h, L"extra", L"g1", -1);
    N(XAdListView_Group_AddItemText, "front", h, L"front", 0);
    N(XAdListView_Group_AddItemTextEx, "at-end", h, L"Name", L"last", 3);
    N(XAdListView_Group_AddItemText, "negative-appends", h, L"tail", -2);
    N(XAdListView_Group_GetCount, "populated", h);
    T(XAdListView_Group_GetText, "front-value", h, 0, 0);
    T(XAdListView_Group_GetText, "shifted-value", h, 1, 0);
    T(XAdListView_Group_GetText, "named-value", h, 2, 1);
    T(XAdListView_Group_GetText, "case-value", h, 3, 3);
    for (int g = 0; g < 5; ++g) populate(h, g, 6);
    N(XAdListView_Item_AddItemText, "append", h, 1, L"a😀", -1);
    N(XAdListView_Item_AddItemTextEx, "named-append", h, 1, L"extra", L"b", -1);
    N(XAdListView_Item_AddItemText, "front", h, 1, L"first", 0);
    N(XAdListView_Item_AddItemTextEx, "at-end", h, 1, L"Name", L"last", 3);
    N(XAdListView_Item_AddItemText, "negative-appends", h, 1, L"tail", -2);
    N(XAdListView_Item_GetCount, "populated", h, 1);
    T(XAdListView_Item_GetText, "shifted-value", h, 1, 1, 0);
    T(XAdListView_Item_GetText, "unset-cell", h, 1, 1, 1);
    T(XAdListView_Item_GetTextEx, "named-value", h, 1, 2, L"extra");
    N(XAdListView_Group_SetText, "unicode", h, 1, 0, L"中文😀e\u0301");
    T(XAdListView_Group_GetText, "unicode", h, 1, 0);
    N(XAdListView_Group_SetTextEx, "duplicate-first", h, 1, L"name", L"first-name");
    T(XAdListView_Group_GetText, "duplicate-first", h, 1, 0);
    T(XAdListView_Group_GetText, "duplicate-second-preserved", h, 1, 2);
    N(XAdListView_Group_SetTextEx, "case-sensitive", h, 1, L"Name", L"case");
    T(XAdListView_Group_GetText, "case-sensitive", h, 1, 3);
    N(XAdListView_Group_SetTextEx, "empty-name", h, 1, L"", L"empty-name");
    T(XAdListView_Group_GetText, "empty-name", h, 1, 4);
    N(XAdListView_Group_SetTextEx, "unicode-name", h, 1, L"中文😀", L"值😀");
    T(XAdListView_Group_GetText, "unicode-name", h, 1, 5);
    N(XAdListView_Item_SetText, "unicode", h, 1, 1, 0, L"中文😀e\u0301");
    T(XAdListView_Item_GetText, "unicode", h, 1, 1, 0);
    N(XAdListView_Item_SetTextEx, "duplicate-first", h, 1, 1, L"name", L"first-name");
    T(XAdListView_Item_GetTextEx, "duplicate-first", h, 1, 1, L"name");
    T(XAdListView_Item_GetText, "duplicate-second-preserved", h, 1, 1, 2);
    N(XAdListView_Item_SetTextEx, "case-sensitive", h, 1, 1, L"Name", L"case");
    T(XAdListView_Item_GetTextEx, "case-sensitive", h, 1, 1, L"Name");
    N(XAdListView_Item_SetTextEx, "empty-name", h, 1, 1, L"", L"empty-name");
    T(XAdListView_Item_GetTextEx, "empty-name", h, 1, 1, L"");
    N(XAdListView_Item_SetTextEx, "unicode-name", h, 1, 1, L"中文😀", L"值😀");
    T(XAdListView_Item_GetTextEx, "unicode-name", h, 1, 1, L"中文😀");

    const auto before = snapshot(h, 6, 6);
    N(XAdListView_Group_AddItemTextEx, "missing-name", h, L"NAME", L"bad", -1);
    N(XAdListView_Item_AddItemTextEx, "missing-name", h, 1, L"NAME", L"bad", -1);
    N(XAdListView_Group_SetTextEx, "missing-name", h, 1, L"NAME", L"bad");
    N(XAdListView_Item_SetTextEx, "missing-name", h, 1, 1, L"NAME", L"bad");
    T(XAdListView_Item_GetTextEx, "missing-name", h, 1, 1, L"NAME");
    for (int bad : {-1, 99}) {
        const auto tag = std::to_string(bad);
        N(XAdListView_Item_AddItemText, "invalid-group" + tag, h, bad, L"bad", -1);
        N(XAdListView_Item_AddItemTextEx, "invalid-group" + tag, h, bad, L"name", L"bad", -1);
        N(XAdListView_Group_SetText, "invalid-group" + tag, h, bad, 0, L"bad");
        N(XAdListView_Group_SetText, "invalid-column" + tag, h, 1, bad, L"bad");
        N(XAdListView_Group_SetTextEx, "invalid-group" + tag, h, bad, L"name", L"bad");
        N(XAdListView_Item_SetText, "invalid-group" + tag, h, bad, 1, 0, L"bad");
        N(XAdListView_Item_SetText, "invalid-item" + tag, h, 1, bad, 0, L"bad");
        N(XAdListView_Item_SetText, "invalid-column" + tag, h, 1, 1, bad, L"bad");
        N(XAdListView_Item_SetTextEx, "invalid-group" + tag, h, bad, 1, L"name", L"bad");
        N(XAdListView_Item_SetTextEx, "invalid-item" + tag, h, 1, bad, L"name", L"bad");
        T(XAdListView_Group_GetText, "invalid-group" + tag, h, bad, 0);
        T(XAdListView_Group_GetText, "invalid-column" + tag, h, 1, bad);
        T(XAdListView_Item_GetText, "invalid-group" + tag, h, bad, 1, 0);
        T(XAdListView_Item_GetText, "invalid-item" + tag, h, 1, bad, 0);
        T(XAdListView_Item_GetText, "invalid-column" + tag, h, 1, 1, bad);
        T(XAdListView_Item_GetTextEx, "invalid-group" + tag, h, bad, 1, L"name");
        T(XAdListView_Item_GetTextEx, "invalid-item" + tag, h, 1, bad, L"name");
        N(XAdListView_Item_GetCount, "invalid-group" + tag, h, bad);
        N(XAdListView_Group_DeleteItem, "invalid-group" + tag, h, bad);
        N(XAdListView_Item_DeleteItem, "invalid-group" + tag, h, bad, 1);
        N(XAdListView_Item_DeleteItem, "invalid-item" + tag, h, 1, bad);
        api::XAdListView_Group_DeleteAllChildItem(h, bad);
        number("XAdListView_Group_DeleteAllChildItem", "failure-atomic" + tag, snapshot(h, 6, 6) == before);
        api::XAdListView_DeleteColumnGroup(h, bad);
        number("XAdListView_DeleteColumnGroup", "failure-atomic" + tag, snapshot(h, 6, 6) == before);
        api::XAdListView_DeleteColumnItem(h, bad);
        number("XAdListView_DeleteColumnItem", "failure-atomic" + tag, snapshot(h, 6, 6) == before);
    }
    require(snapshot(h, 6, 6) == before, "all failing writes preserve complete state");
    number("XAdListView_Group_SetText", "failure-atomic", snapshot(h, 6, 6) == before);
    number("XAdListView_Item_SetText", "failure-atomic", snapshot(h, 6, 6) == before);
    N(XAdListView_Group_SetText, "null-value", h, 1, 0, nullptr);
    T(XAdListView_Group_GetText, "null-is-empty", h, 1, 0);
    N(XAdListView_Group_SetTextEx, "null-value", h, 1, L"name", nullptr);
    N(XAdListView_Item_SetText, "null-value", h, 1, 1, 0, nullptr);
    T(XAdListView_Item_GetText, "null-is-empty", h, 1, 1, 0);
    N(XAdListView_Item_SetTextEx, "null-value", h, 1, 1, L"name", nullptr);
    N(XAdListView_Group_AddItemText, "null-value", h, nullptr, -1);
    T(XAdListView_Group_GetText, "added-null-is-empty", h, 5, 0);
    N(XAdListView_Group_AddItemTextEx, "null-value", h, L"extra", nullptr, -1);
    T(XAdListView_Group_GetText, "added-ex-null-is-empty", h, 6, 1);
    N(XAdListView_Item_AddItemText, "null-value", h, 1, nullptr, -1);
    N(XAdListView_Item_AddItemTextEx, "null-value", h, 1, L"extra", nullptr, -1);

    // Remove first duplicate columns: name lookup must now address the next one.
    api::XAdListView_DeleteColumnGroup(h, 0);
    text("XAdListView_DeleteColumnGroup", "shifted-value", api::XAdListView_Group_GetText(h, 1, 0));
    N(XAdListView_Group_SetTextEx, "duplicate-after-delete", h, 1, L"name", L"next-duplicate");
    T(XAdListView_Group_GetText, "next-duplicate", h, 1, 1);
    api::XAdListView_DeleteColumnItem(h, 0);
    text("XAdListView_DeleteColumnItem", "shifted-value", api::XAdListView_Item_GetText(h, 1, 2, 0));
    N(XAdListView_Item_SetTextEx, "duplicate-after-delete", h, 1, 1, L"name", L"next-duplicate");
    T(XAdListView_Item_GetTextEx, "next-duplicate", h, 1, 1, L"name");
    N(XAdListView_Group_DeleteItem, "delete-front", h, 0);
    T(XAdListView_Group_GetText, "group-moved", h, 0, 1);
    T(XAdListView_Item_GetTextEx, "children-moved-with-group", h, 0, 1, L"name");
    N(XAdListView_Item_DeleteItem, "delete-front", h, 0, 0);
    T(XAdListView_Item_GetTextEx, "item-moved", h, 0, 0, L"name");
    require(api::XAdListView_Item_AddItemText(h, 1, L"other-group", -1) == 0, "other group child");
    api::XAdListView_Group_DeleteAllChildItem(h, 0);
    number("XAdListView_Group_DeleteAllChildItem", "cleared", api::XAdListView_Item_GetCount(h, 0));
    number("XAdListView_Group_DeleteAllChildItem", "other-preserved", api::XAdListView_Item_GetCount(h, 1));
    api::XAdListView_DeleteAllItem(h);
    number("XAdListView_DeleteAllItem", "groups-preserved", api::XAdListView_Group_GetCount(h));
    for (int g = 0; g < 6; ++g) number("XAdListView_DeleteAllItem", "group-" + std::to_string(g), api::XAdListView_Item_GetCount(h, g));
    number("XAdListView_DeleteAllItem", "item-columns-preserved", api::XAdListView_Item_AddItemTextEx(h, 0, L"extra", L"again", -1));
    api::XAdListView_DeleteAllGroup(h);
    number("XAdListView_DeleteAllGroup", "cleared", api::XAdListView_Group_GetCount(h));
    number("XAdListView_DeleteAllGroup", "group-columns-preserved", api::XAdListView_Group_AddItemTextEx(h, L"extra", L"again", -1));
    number("XAdListView_DeleteAllGroup", "item-columns-preserved", api::XAdListView_Item_AddItemTextEx(h, 0, L"extra", L"again", -1));
    api::XAdListView_DeleteAll(h);
    number("XAdListView_DeleteAll", "cleared", api::XAdListView_Group_GetCount(h));
    number("XAdListView_DeleteAll", "group-columns-cleared", api::XAdListView_Group_AddItemText(h, L"fail", -1));
    number("XAdListView_DeleteAll", "new-group-column", api::XAdListView_Group_AddColumn(h, L"new"));
    require(api::XAdListView_Group_AddItemText(h, L"new", -1) == 0, "group reused");
    number("XAdListView_DeleteAll", "item-columns-cleared", api::XAdListView_Item_AddItemText(h, 0, L"fail", -1));
    api::XAd_Destroy(h);
    require(api::XC_GetHandleCount() == baseline, "data resources reclaimed");
}

void lifetime() {
    const auto h = api::XAdListView_Create();
    wchar_t name[] = L"owned";
    api::XAdListView_Group_AddColumn(h, name);
    api::XAdListView_Item_AddColumn(h, name);
    name[0] = L'!';
    for (int c = 1; c < 3; ++c) {
        api::XAdListView_Group_AddColumn(h, L"extra");
        api::XAdListView_Item_AddColumn(h, L"extra");
    }
    for (int g = 0; g < 12; ++g) {
        require(api::XAdListView_Group_AddItemText(h, L"start", -1) == g, "12 groups");
        populate(h, g, 3);
        for (int i = 0; i < 12; ++i) {
            const std::wstring value = L"子项😀" + std::to_wstring(g) + L":" + std::to_wstring(i);
            require(api::XAdListView_Item_AddItemText(h, g, value.c_str(), -1) == i, "12 children");
            for (int c = 1; c < 3; ++c) require(api::XAdListView_Item_SetText(h, g, i, c, value.c_str()) == TRUE, "3 child columns");
        }
    }
    wchar_t input[] = L"owned text 😀 with long storage";
    require(api::XAdListView_Group_SetTextEx(h, 4, L"owned", input) == TRUE, "owned group name");
    require(api::XAdListView_Item_SetTextEx(h, 4, 4, L"owned", input) == TRUE, "owned item name");
    input[0] = L'!';
    const wchar_t* group = api::XAdListView_Group_GetText(h, 4, 0);
    const wchar_t* item = api::XAdListView_Item_GetTextEx(h, 4, 4, L"owned");
    const wchar_t* short_group = api::XAdListView_Group_GetText(h, 4, 2);
    const wchar_t* short_item = api::XAdListView_Item_GetText(h, 4, 4, 2);
    const std::wstring owned = L"owned text 😀 with long storage";
    require(group && item && group == owned && item == owned, "input strings copied");
    for (int c = 3; c < 48; ++c) {
        require(api::XAdListView_Group_AddColumn(h, L"growth") == c, "late group column");
        require(api::XAdListView_Item_AddColumn(h, L"growth") == c, "late item column");
    }
    for (int g = 0; g < 12; ++g) {
        require(api::XAdListView_Group_SetText(h, g, 47, L"late group") == TRUE, "group row grows");
        require(std::wstring(api::XAdListView_Group_GetText(h, g, 47)) == L"late group", "new group column stored");
        for (int i = 0; i < 12; ++i) {
            require(api::XAdListView_Item_SetText(h, g, i, 47, L"late item") == TRUE, "all item rows grow");
            require(std::wstring(api::XAdListView_Item_GetText(h, g, i, 47)) == L"late item", "new item column stored");
        }
    }
    for (int g = 12; g < 48; ++g) api::XAdListView_Group_AddItemText(h, L"grow", -1);
    for (int i = 12; i < 48; ++i) api::XAdListView_Item_AddItemText(h, 4, L"grow", -1);
    require(api::XAdListView_Group_AddItemText(h, L"front", 0) == 0, "group insertion");
    require(api::XAdListView_Item_AddItemText(h, 5, L"front", 0) == 0, "child insertion");
    require(api::XAdListView_Group_DeleteItem(h, 0) == TRUE, "group deletion");
    require(api::XAdListView_Item_DeleteItem(h, 4, 0) == TRUE, "child deletion");
    api::XAdListView_DeleteColumnGroup(h, 1);
    api::XAdListView_DeleteColumnItem(h, 1);
    require(api::XAdListView_Group_SetText(h, 3, 0, L"changed other") == TRUE, "other group update");
    require(api::XAdListView_Item_SetText(h, 4, 3, 0, L"changed other") == TRUE, "other item update");
    require(api::XAdListView_Group_DeleteItem(h, 1) == TRUE, "preceding group deletion");
    require(api::XAdListView_Item_DeleteItem(h, 3, 1) == TRUE, "preceding item deletion");
    number("XAdListView_Group_GetText", "stable-pointer", api::XAdListView_Group_GetText(h, 3, 0) == group);
    number("XAdListView_Item_GetTextEx", "stable-pointer", api::XAdListView_Item_GetTextEx(h, 3, 3, L"owned") == item);
    number("XAdListView_Group_GetText", "short-stable-pointer", api::XAdListView_Group_GetText(h, 3, 1) == short_group);
    number("XAdListView_Item_GetText", "short-stable-pointer", api::XAdListView_Item_GetText(h, 3, 3, 1) == short_item);
    text("XAdListView_Group_GetText", "short-stable-value", short_group);
    text("XAdListView_Item_GetText", "short-stable-value", short_item);
    text("XAdListView_Group_GetText", "owned-stable-value", group);
    text("XAdListView_Item_GetText", "owned-stable-value", item);
    require(group == owned && item == owned, "text survives unrelated mutation");
    api::XAd_Destroy(h);
}

void references(int cycle) {
    const int baseline = api::XC_GetHandleCount();
    for (int i = 0; i < 32; ++i) {
        auto h = api::XAdListView_Create();
        require(h != nullptr && api::XAd_GetRefCount(h) == 0, "reference baseline");
        api::XAdListView_Group_AddColumn(h, L"group");
        api::XAdListView_Item_AddColumn(h, L"item");
        api::XAdListView_Group_AddItemText(h, L"repeat 😀", -1);
        api::XAdListView_Item_AddItemText(h, 0, L"repeat 😀", -1);
        require(api::XAd_AddRef(h) == 1 && api::XAd_AddRef(h) == 2, "shared AddRef");
        require(api::XAd_Release(h) == 1 && api::XAd_GetRefCount(h) == 1, "retained reference");
        require(api::XAd_Release(h) == 0 && api::XC_GetHandleCount() == baseline, "auto-destroy");
        h = api::XAdListView_Create();
        api::XAd_EnableAutoDestroy(h, FALSE);
        require(api::XAd_Release(h) == -1 && api::XAd_GetRefCount(h) == -1, "negative ref retained");
        require(api::XC_GetHandleCount() == baseline + 1, "disabled auto-destroy retains object");
        require(api::XAd_AddRef(h) == 0, "reference increments from negative");
        api::XAd_EnableAutoDestroy(h, TRUE);
        require(api::XAd_Release(h) == 0 && api::XC_GetHandleCount() == baseline, "re-enabled auto-destroy");
        h = api::XAdListView_Create();
        require(api::XAd_AddRef(h) == 1, "explicit destroy with ref");
        api::XAd_Destroy(h);
        require(api::XC_GetHandleCount() == baseline, "explicit destroy reclaims");
    }
    number("XAdListView_Create", "reference-cycle-" + std::to_string(cycle), api::XC_GetHandleCount() - baseline);
}

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    try {
        require(argc == 3, "mode and absolute DLL path required");
        const std::wstring mode(argv[1]);
        const std::filesystem::path path(argv[2]);
        require(path.is_absolute() && std::filesystem::is_regular_file(path), "absolute existing DLL");
#ifdef GROUPED_LINKED_CONSUMER
        require(mode == L"--linked", "linked consumer mode");
        const int cycles = 1;
#else
        require(mode == L"--original" || mode == L"--dll" || mode == L"--missing", "dynamic mode");
        require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "no XCGUI image before explicit load");
        if (mode == L"--original") {
            require(test_support::digest_file(path) == "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d", "fixed original SHA256 gate");
            std::puts("ORIGINAL_LOAD|sha256=fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d");
        } else {
            require(_wcsicmp(path.filename().c_str(), L"XCGUI_rebuilt.dll") == 0, "rebuilt DLL name");
        }
        const int cycles = mode == L"--missing" ? 1 : 9;
#endif
        for (int cycle = 0; cycle < cycles; ++cycle) {
            const HMODULE module = LoadLibraryW(path.c_str());
            require(module != nullptr, "explicit DLL load");
            wchar_t loaded[MAX_PATH * 8]{};
            require(GetModuleFileNameW(module, loaded, static_cast<DWORD>(std::size(loaded))) != 0, "loaded image path");
            require(std::filesystem::equivalent(path, loaded), "exact requested image loaded");
            int missing = 0;
#define LOAD(name, ordinal) \
            api::name.proc = reinterpret_cast<decltype(api::name.proc)>(GetProcAddress(module, #name)); \
            if (!api::name.proc) { ++missing; std::printf("MISSING|%s|%d\n", #name, ordinal); } \
            else { \
                require(reinterpret_cast<FARPROC>(api::name.proc) == GetProcAddress(module, MAKEINTRESOURCEA(ordinal)), "original ordinal: " #name); \
                if (cycle == 0) std::printf("ORDINAL|%s|%d\n", #name, ordinal); \
            }
            GROUPED_APIS(LOAD)
#undef LOAD
            if (mode == L"--missing") {
                require(FreeLibrary(module) != FALSE, "RED process unload");
                require(missing == 24, "all requested APIs missing in frozen DLL");
                std::puts("RESULT=RED|missing=24|unloaded=1");
                return 2;
            }
            require(missing == 0, "all requested APIs available");
#ifdef GROUPED_LINKED_CONSUMER
#define LINK(name, ordinal) require(api::name.proc == &::name, "LIB import matches loaded image: " #name); api::name.proc = &::name;
            GROUPED_APIS(LINK)
#undef LINK
#endif
#define LOAD_SUPPORT(name) api::name = reinterpret_cast<decltype(api::name)>(GetProcAddress(module, #name)); require(api::name != nullptr, #name);
            SUPPORT(LOAD_SUPPORT)
#undef LOAD_SUPPORT
            require(api::XInitXCGUI(FALSE) != FALSE, "initialize");
            const int baseline = api::XC_GetHandleCount();
            if (cycle == 0) { data(); lifetime(); }
            references(cycle);
            require(api::XC_GetHandleCount() == baseline, "all adapter objects reclaimed");
            api::XExitXCGUI();
            require(FreeLibrary(module) != FALSE, "FreeLibrary");
#ifndef GROUPED_LINKED_CONSUMER
            require(test_support::absent(L"XCGUI.dll") && test_support::absent(L"XCGUI_rebuilt.dll"), "actual image unload");
#else
            require(test_support::absent(L"XCGUI.dll"), "linked consumer never loads original");
#endif
        }
#define CALLS(name, ordinal) require(api::name.calls > 0, "positive actual call: " #name); std::printf("CALL|%s|%d\n", #name, api::name.calls);
        GROUPED_APIS(CALLS)
#undef CALLS
#ifdef GROUPED_LINKED_CONSUMER
        std::printf("RESULT=PASS|checks=%d|linked=1\n", test_support::checks);
#else
        std::printf("RESULT=PASS|checks=%d|unloaded=9\n", test_support::checks);
#endif
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL %s\n", error.what());
        return 1;
    }
}
