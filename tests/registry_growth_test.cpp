// Compile the real object_model.cpp into this executable. Only operator new's
// next allocation is faulted, so vector growth rollback is exercised without OOM.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "../src/object_model.h"
#include <cstdlib>
#include <cstdio>
#include <new>
#include <vector>

static bool fail_next_allocation = false;
void* operator new(std::size_t size) {
    if (fail_next_allocation) { fail_next_allocation = false; throw std::bad_alloc(); }
    if (void* value = std::malloc(size ? size : 1)) { return value; }
    throw std::bad_alloc();
}
void operator delete(void* value) noexcept { std::free(value); }
void operator delete(void* value, std::size_t) noexcept { std::free(value); }
static int checks = 0;
static void check(bool good, const char* reason) {
    ++checks; if (!good) { std::fprintf(stderr, "FAIL registry growth: %s\n", reason); std::exit(1); }
}
int main() {
    std::vector<xcgui::ObjectHeader> objects(4001);
    std::vector<std::uint32_t> handles;
    handles.reserve(objects.size());
    for (int i = 0; i < 1000; ++i) {
        objects[i] = {xcgui::Kind::image_frame, 88, 88, i, nullptr, 0};
        handles.push_back(xcgui::RegisterObject(&objects[i]));
        check(handles.back() != 0, "initial 1000 slots");
    }
    objects[1000] = {xcgui::Kind::image_frame, 88, 88, 1000, nullptr, 0};
    fail_next_allocation = true;
    const auto failed = xcgui::RegisterObject(&objects[1000]);
    const bool allocation_was_attempted = !fail_next_allocation;
    fail_next_allocation = false;
    check(failed == 0 && allocation_was_attempted, "growth performs real allocation and returns zero on bad_alloc");
    check(xcgui::LiveObjectCount() == 1000, "failed growth preserves live count");
    for (std::size_t i = 0; i < handles.size(); ++i) {
        check(xcgui::LookupObject(handles[i]) == &objects[i], "failed growth preserves existing pointers");
    }
    for (std::size_t i = 1000; i < objects.size(); ++i) {
        objects[i] = {xcgui::Kind::image_frame, 88, 88, static_cast<int>(i), nullptr, 0};
        handles.push_back(xcgui::RegisterObject(&objects[i]));
        check(handles.back() != 0 && xcgui::LookupObject(handles.back()) == &objects[i], "recovery grows and resolves high handle");
    }
    struct Visit { int count = 0; int limit = 0; bool found_high = false; } visit;
    auto visitor = [](xcgui::ObjectHeader* object, void* context) {
        auto& state = *static_cast<Visit*>(context);
        ++state.count; if (object->ext_type == 4000) { state.found_high = true; }
        return state.limit == 0 || state.count < state.limit;
    };
    xcgui::ForEachObject(visitor, &visit);
    check(visit.count == 4001 && visit.found_high, "ForEach covers every expanded slot");
    visit = {0, 3, false}; xcgui::ForEachObject(visitor, &visit);
    check(visit.count == 3, "ForEach still stops on false");
    for (const auto handle : handles) {
        check(xcgui::UnregisterObject(handle) && !xcgui::UnregisterObject(handle) &&
              xcgui::LookupObject(handle) == nullptr, "all low/high slots unregister once");
    }
    check(xcgui::LiveObjectCount() == 0, "cleanup empty count");
    check(xcgui::RegisterObject(nullptr) == 0 && xcgui::LookupObject(0) == nullptr &&
          xcgui::LookupObject(0xffffffffu) == nullptr && !xcgui::UnregisterObject(0xffffffffu), "invalid boundaries remain invalid");
    auto reused = xcgui::RegisterObject(&objects.front());
    check(reused && xcgui::LookupObject(reused) == &objects.front(), "capacity reused after total cleanup");
    xcgui::UnregisterObject(reused);
    std::printf("RESULT=PASS checks=%d failures=0 allocation_failure=1 foreach_high=1\n", checks);
}
