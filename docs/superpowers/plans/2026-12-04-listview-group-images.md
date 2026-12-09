# ListView Group/Item Image and Named Text Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Complete the 13 SDK-declared XAdListView named-text/image adapter exports against the pinned original, including their real bound-ListView consumers and image-reference lifetime.

**Architecture:** Extend the accepted ListView adapter data model with the existing typed `Cell`/`ImageCell` storage and stable column lookup. Add named group text retrieval, group/item image insertion and get/set APIs, then close their ListView binding and actual-package consumers without changing accepted image source/copy contracts or the existing 24 grouped-text API behavior.

**Tech Stack:** Windows x64, C++17, MSVC, Win32, GDI+/WIC image objects, CMake, PowerShell and Python standard library.

**Spec:** [Full-function repair contract](../specs/2026-12-02-full-function-repair-design.md); [current accepted subset](../../VERIFICATION-332.md); [grouped adapter contract](2026-12-04-grouped-adapter.md); [image-cell contract](2026-12-04-adapter-images.md).

## Global Constraints

- Target the pinned `2026.4.13.0` original's 2006 named exports and original ordinal slots; preserve the 36 shared-export address groups.
- Keep the original DLL/LIB, official `module_xcgui.h`, `xcgui_recovered/`, and legacy test sources read-only.
- Use the installed x64 MSVC/Windows SDK and Visual Studio CMake; do not install dependencies or change global environment.
- The rebuilt DLL and normal tests must not load, link, or forward to the original DLL; only isolated original probes may load it after the existing integrity gate.
- A function is behavior-complete only after independent implementation, exact ABI/ordinal, real calls and observable results, regression tests, public Release, and actual `dist/x64` consumers. Header declarations or export presence alone do not count.
- Preserve `ImageCell` reference semantics, including same-frame replacement, NULL clearing, shared frames, and cleanup on every row/group/column/adapter destruction path.
- Keep exported candidates and behavior-verified coverage distinct; do not add the 44 pending ListView support APIs to the completed set.
- Use test-first RED→GREEN for behavior changes. During the public Release, freeze every source, test, tool, CMake and build input.

## Review Focus

- Same-image assignment with auto-destroy enabled: preserve the measured distinction between Group (retain incoming before releasing old) and Item (release old before attaching incoming; a sole-owner identical frame becomes invalid). Keep the shared ImageCell contract unchanged and test both indexed/named setters and a retained caller frame.
- Image replacement, NULL clearing, group/item deletion, column removal and adapter destruction: each path releases only the cell's hold; another cell or caller must retain readable pixels.
- Invalid group/item/column/name and insertion positions: return values, counts and existing references must match the original without partial mutation.
- Bound template reuse and refresh: an image-cell mutation must not leave a stale template instance or change the wrong group/item after insertion/deletion.
- Images originating from a retained WIC source and actual DLL unload: consumers must retain the same native source/frame contract already accepted for image-cell and image-copy operations.

**2026-12-05 contract correction:** Fixed-original runs in `listview-images/data/original-same-frame-04/` and the complete `original-expanded-08/` show that Group and Item same-frame replacement have different ownership order. The original Item setter destroys an otherwise unreferenced auto-destroy frame before reattaching, so the cell reads NULL. The original Group setter preserves it. The implementation must reproduce this at the ListView caller while retaining the existing generic ImageCell behavior; the earlier blanket retain-before-release assumption was incorrect for Item. This is a correction from original evidence, not a change to the original public contract.

---

## Task 1: Reproduce the 13 missing exports and pin the original contract

**Files:** Create `tests/listview_image_test.cpp`, `tests/listview_image_expected.json` and `docs/EVIDENCE-XAD-LISTVIEW-IMAGES.md`; modify `CMakeLists.txt` only to build the new dynamic probe.

**Interfaces:** Consume the already declared SDK prototypes in `include/xcgui_rebuild.h` and ordinals `90, 91, 97, 98, 100, 101, 102, 106, 107, 112, 113, 116, 117`. Produce a dynamic original/rebuilt probe that resolves names at runtime and records positive per-export calls, complete observations, check counts and real unload results.

- [x] Write the linked-consumer-independent probe first. It must report all 13 names absent from the current 387-export/332-behavior package and exercise, on the pinned original, named group text, duplicate/case-sensitive/unknown columns, group and item image insertion order, invalid positions, indexed/named get/set, NULL clearing, image type/refcounts, shared cells and cleanup.
- [x] Build and run against actual `dist/x64/XCGUI_rebuilt.dll`; expect exactly 13 missing exports and exit 1. Preserve the full failure receipt.
- [x] Run the same fixture in an isolated original process behind the existing original-DLL digest gate. Record complete expected observations, every export call count, item/group counts, image/source refs and actual unload. Exclude only original inputs that crash before producing an observation; record those crashes and do not claim parity for them.
- [x] Validate the comparator with real records and reject process failure, missing/duplicate/zero calls, missing/duplicate/unknown observations, zero checks and any value/refcount drift.

## Task 2: Implement the grouped/item image and named-text data contract

**Files:** Modify `src/adapters/xadlistview.cpp`, `tools/api_catalog.py`, `exports/XCGUI_rebuilt.def` through the established inventory generator, and `tools/generate_coverage.py`; extend `tests/listview_image_test.cpp`, its expected fixture, and `tests/test_listview_images_oracle.py`.

**Interfaces:** Export these official signatures without changing their ABI:

```cpp
int WINAPI XAdListView_Group_AddItemImage(HXCGUI hAdapter, HIMAGE hImage, int iPos=-1);                 // @90
int WINAPI XAdListView_Group_AddItemImageEx(HXCGUI hAdapter, const wchar_t* pName, HIMAGE hImage, int iPos=-1); // @91
HIMAGE WINAPI XAdListView_Group_GetImage(HXCGUI hAdapter, int iGroup, int iColumn);                    // @97
HIMAGE WINAPI XAdListView_Group_GetImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName);        // @98
const wchar_t* XAdListView_Group_GetTextEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName);          // @100
BOOL WINAPI XAdListView_Group_SetImage(HXCGUI hAdapter, int iGroup, int iColumn, HIMAGE hImage);        // @101
BOOL WINAPI XAdListView_Group_SetImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, HIMAGE hImage); // @102
int WINAPI XAdListView_Item_AddItemImage(HXCGUI hAdapter, int iGroup, HIMAGE hImage, int iPos=-1);      // @106
int WINAPI XAdListView_Item_AddItemImageEx(HXCGUI hAdapter, int iGroup, const wchar_t* pName, HIMAGE hImage, int iPos=-1); // @107
HIMAGE WINAPI XAdListView_Item_GetImage(HXCGUI hAdapter, int iGroup, int iItem, int iColumn);           // @112
HIMAGE WINAPI XAdListView_Item_GetImageEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName); // @113
BOOL WINAPI XAdListView_Item_SetImage(HXCGUI hAdapter, int iGroup, int iItem, int iColumn, HIMAGE hImage); // @116
BOOL WINAPI XAdListView_Item_SetImageEx(HXCGUI hAdapter, int iGroup, int iItem, const wchar_t* pName, HIMAGE hImage); // @117
```

- [x] Add the 13 exports to `ALL_APIS` and exact original `.def` ordinal mapping; this moves the candidate export set from 387 to 400. Leave `VERIFIED_APIS` unchanged until Tasks 3–4 pass.
- [x] Extend the test and run the complete direct original/rebuilt comparison to observe the intended mismatches on the rebuilt candidate before implementation.
- [x] Implement column lookup, insertion, retrieval and replacement using the existing `ListViewObject`, `Cell`, `ImageCell`, `find_group`, `find_item` and `bound_control` model. Follow measured original duplicate-name, empty-name, missing-name and position semantics; do not infer them from Table behavior.
- [x] Keep allocation failure atomic: allocate row/group/cell before acquiring image ownership or updating a bound controller; a failed insertion preserves caller refs and existing data.
- [x] Run the full grouped-data, adapter-image, image-copy, ListView binding and publication-failure CTests. Require exact original/updated candidate observations and positive calls for all 13 names.

## Task 3: Close real ListView template consumers and native lifetime

**Files:** Modify only the directly affected `src/widgets/listview_model.cpp`/`.h`, `src/adapters/xadlistview.cpp`, and the ListView binding/image probes, fixtures and comparators.

**Interfaces:** Consume the 13 data APIs above, `ListViewObject::bound_control`, the existing template-instance lifecycle and `ImageCell`. Produce a real bound-control path for every image/text mutation that the original performs; no synthetic controller or mock object may substitute for an HWND, template or image.

- [x] Use a real ListView, group/item templates and images from existing public XImage source APIs. Prove named group text and group/item image cells reach the correct template objects and survive row/group insertion/deletion, refresh, template reuse and adapter rebinding.
- [x] Inspect actual rendered screenshots/pixel buffers for the tested image template, including replacement and NULL clear. If the current renderer cannot display image-bound cells, implement the minimum real image-shape consumer needed by the original template contract and add its direct regression.
- [x] Exercise same-frame assignment, shared frame/source, invalid handles and default auto-destroy; test map/table/listview consumers together to catch shared `ImageCell` regressions.
- [x] Exercise cell/row/group/column deletion, DeleteAll variants, forced frame destruction, adapter Destroy/Release, window destruction and real module unload. Require exact handle/ref recovery and readable remaining pixels.
- [x] Validate the comparator rejects absent image/text observations, incorrect group/item indices, incorrect reference deltas, false PASS, missing calls, zero checks and missing unload.

## Task 4: Public package acceptance and behavior ledger

**Files:** Modify `CMakeLists.txt`, `build.ps1`, `tools/verify_completion_package.py`, `tools/check_coverage.py`/`tools/generate_coverage.py` as needed, plus `docs/EVIDENCE-XAD-LISTVIEW-IMAGES.md`, `docs/VERIFICATION-345.md`, `README.md`, `docs/HANDOFF.md`, `docs/PLAN.md`, `docs/PROGRESS.md`, and the current pending inventory.

**Interfaces:** Public build installs the new dynamic/linked consumers, fixtures and comparator inputs into `dist/x64`, tests those exact files and records exports separately from verified behavior.

- [x] Add required Python contract tests and CTests; verify malformed package records fail closed before the public build.
- [x] Run a fresh public Release with a unique absolute `PI_SCRATCH_DIR`; require unchanged source inputs, successful ABI/PE/original-ordinal checks, all CTests, the 13-API original comparison, and actual package link/dynamic/image/unload consumers.
- [x] Run the actual `dist/x64` consumer after copy. Inspect the image template render and its key interactions; preserve full command logs in the release evidence directory.
- [x] Generate and independently verify the behavior coverage ledger. Count only the 13 newly behavior-complete exports after all controller requirements pass; expected candidate totals then become 400 exports, 345 behavior-verified and the existing 55 pending behaviors (44 ListView support + 11 Table binding/destruction).
- [x] Record exact PE export and original ordinal results, CTest/public-step counts, full-gate result and all residual behaviors in `VERIFICATION-345.md`; refresh README/HANDOFF/PLAN/PROGRESS and the scratch checkpoint without overwriting prior evidence.

## Final acceptance

- [x] 13/13 prototypes and original ordinals are newly exported, linked and dynamically callable from the actual delivery package.
- [x] Original/candidate text, image identity, insertion positions, refs, cleanup and controller observations match on every valid comparable input.
- [x] Actual ListView template consumes and visibly renders the tested group/item images; all live controller, resource, handle and real-unload paths recover.
- [x] Public Release, CTest, ABI/PE/original-ordinal checks, actual dist consumers and behavior coverage pass.
- [x] The package explicitly remains a subset; remaining behavior and export counts are reported from the verified ledgers.

2026-12-05完成：13项经数据、真实模板、独立审查及公共包接受；正式332→345，400导出/55待行为，公共89步骤/113CTest/34实际包场景通过。边缘插值差异与其余控件支撑仍待完成，见[正式报告](../../VERIFICATION-345.md)。
