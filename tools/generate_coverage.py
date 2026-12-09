"""Generate the 2006-export ledger after the build's actual tests pass.

Reads only the API name and ordinal inventory. The shared allow-list is explicit;
source/declarations/empty stubs alone never establish an implemented API.
build.ps1 invokes this only after ABI, PE, behavior and preservation checks.
"""
from __future__ import annotations

import csv
import io
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.dont_write_bytecode = True
from api_catalog import (ALL_APIS, ANIMA_ALL_APIS, ANIMA_APIS, ANIMA_GROUP_APIS,
                         ANIMA_ITEM_APIS, ANIMA_ITEM_CONFIG_APIS, ANIMA_ITEM_STATE_APIS,
                         ANIMA_LIFECYCLE_APIS, D2D_BACKEND_APIS, DEBUG_APIS, EASE_APIS, FONT_APIS,
                         INIT_APIS, LOAD_DLL_APIS, LOADER_APIS, OBJECT_APIS, PHASE1_APIS, WINDOW_CORE_APIS, DRAW_CORE_APIS,
                         DRAW_GDI_APIS, DRAW_GDIPLUS_APIS, DRAW_HELPERS_APIS, DRAW_FILL_COLOR_APIS,
                         TEXT_APIS, UTILITY_APIS, WINDOW_DPI_APIS, XML_APIS, CORE_MESSAGES_APIS, WINDOW_TIMERS_APIS, WINDOW_STATE_APIS, ADAPTER_DATA_APIS, WINDOW_OPS_APIS, IMAGE_DATA_APIS, IMAGE_INPUT_APIS)
from api_catalog import (VERIFIED_APIS, PENDING_BEHAVIOR_APIS, TABLE_BINDING_PENDING_APIS,
                         LISTVIEW_BINDING_APIS, LISTVIEW_IMAGE_APIS, GROUPED_DATA_APIS, ADAPTER_IMAGE_APIS, IMAGE_COPY_APIS,
                         IMAGE_CENTER_APIS, IMAGE_DRAW_MODE_APIS, IMAGE_ADAPTIVE_INPUT_APIS, IMAGE_EXTRACT_ICON_APIS,
                         IMAGE_SIZE_SPLIT_APIS, IMAGE_ROTATION_APIS, IMAGE_TRANSPARENT_COLOR_APIS, IMAGE_FILE_INPUT_APIS,
                         IMAGE_FRAME_ATTACH_APIS, FONT_PRIVATE_INPUT_APIS)

from export_contract import API_ORDINALS, load_original_ordinals

COVERAGE_INPUT = API_ORDINALS
DOCS = Path(__file__).resolve().parents[1] / "docs"
COVERAGE_CSV = API_ORDINALS.with_name("api_coverage.csv")
IMPLEMENTED = VERIFIED_APIS

PHASE_1 = "phase 1 (delivered)"
PHASE_2 = "phase 2 (template XML/resource loading)"
PHASE_3 = "phase 3 (object model, windows, widgets)"
PHASE_4 = "phase 4 (rendering, images, SVG)"
PHASE_5 = "phase 5 (remaining utilities and formats)"

RENDERING = {
    "XDraw_", "XImage_", "XImgSrc_", "XSvg_", "XBkInfo_", "XBkObject_",
    "XBkM_", "XColor_", "XFont_", "XShape_", "XCare_", "XPath_",
}
WINDOW = {
    "XWnd_", "XModalWnd_", "XFloatWnd_", "XMsg_", "XTrayWnd_",
    "XMenu_", "XPopWnd_", "XComboBox_",
}
WIDGET = {
    "XEle_", "XBtn_", "XEdit_", "XList_", "XListView_", "XListBox_",
    "XTree_", "XEditor_", "XAdTable_", "XAdListView_", "XTabBar_",
    "XScroll_", "XSBar_", "XProgressBar_", "XSliderBar_", "XGroupBox_",
    "XLabel_", "XLayout_", "XPane_", "XPropertyList_", "XRichEdit_",
    "XDateTime_", "XCalendar_", "XColorPanel_", "XComboBox_",
}
RESOURCE = {"XRes_", "XLayout_"}
CORE = {
    "XC_", "XObj_", "XWidget_", "XUI_", "XAdapter_", "XBean_", "XData_",
    "XFunc_", "XThread_", "XTimer_", "XAnimation_",
}


def family_of(name: str) -> str:
    index = name.find("_")
    return name[:index + 1] if index > 0 else "OTHER"


def classify_phase(family: str, name: str) -> tuple[str, str]:
    if name in PHASE1_APIS:
        return PHASE_1, "implemented: template/node/attribute/list base"
    if name in XML_APIS:
        return PHASE_2, "implemented: bounded UTF-8 XML/template loading; resources remain opaque text"
    if name in EASE_APIS:
        return PHASE_5, "implemented: bit-exact against the isolated reference (12/12 easing exports)"
    if name in OBJECT_APIS:
        return PHASE_3, "implemented: handle table + type queries, measured against the isolated reference"
    if name in FONT_APIS:
        return PHASE_4, "implemented: native GDI+ normal-family fonts; exact field/pixel/ownership tests against isolated reference"
    if name in FONT_PRIVATE_INPUT_APIS:
        return PHASE_4, ("implemented: GDI+/DirectWrite private File/Mem/Res fonts; getters, four measurements, "
                         "format order and full RGB scenes against the isolated reference; native failure "
                         "boundaries recorded separately; lifetime, recovery and fresh dynamic/linked package PASS; "
                         "see EVIDENCE-FONT-PRIVATE-INPUTS.md")
    if name in TEXT_APIS:
        return PHASE_3, "implemented: GDI+ text/default-font helpers; exact sizes and ownership against isolated reference"
    if name in ANIMA_LIFECYCLE_APIS:
        return PHASE_5, ("implemented: monotonic-clock start/stop/pause/run/callback/release scheduler; "
                         "running-list counts measured against the isolated reference")
    if name in ANIMA_GROUP_APIS:
        return PHASE_5, ("implemented: type-132 animation group with ordered members, "
                         "measured against the isolated reference")
    if name in ANIMA_ITEM_STATE_APIS:
        return PHASE_5, ("implemented: animation item user data/callback/lifecycle flags, "
                         "measured against the isolated reference")
    if name in ANIMA_ITEM_CONFIG_APIS:
        return PHASE_5, ("implemented: typed item configuration with observable interpolation, "
                         "measured against the isolated reference")
    if name in ANIMA_ITEM_APIS:
        return PHASE_5, "implemented: animation item, measured against the isolated reference"
    if name in ANIMA_APIS:
        return PHASE_5, "implemented: animation object, measured against the isolated reference"
    if name in DEBUG_APIS:
        return PHASE_5, ("implemented: debug-output family; DBWIN-captured bytes are identical to the "
                         "isolated reference")
    if name in LOADER_APIS:
        return PHASE_3, "implemented: verified against the isolated reference (loader/path subset)"
    if name in INIT_APIS:
        return PHASE_3, ("implemented: real COM/GDI+/D2D/WIC/DWrite initialisation plus the init state "
                         "machine and window-class registry; the full state machine is measured against the "
                         "isolated reference, including the process-terminating re-entry paths")
    if name in D2D_BACKEND_APIS:
        return PHASE_3, ("implemented: returns the real ID2D1Factory/IWICImagingFactory/IDWriteFactory "
                         "created by XInitXCGUI and the backend flag set at init; uninitialised and "
                         "post-init/post-exit values are measured against the isolated reference")
    if name in LOAD_DLL_APIS:
        return PHASE_3, ("implemented: LoadLibraryW plus the optional plug-in module entry point, "
                         "measured against the isolated reference")
    if name in CORE_MESSAGES_APIS:
        return PHASE_3, ("implemented: native HWND send/post and calling-thread quit; exact64 payload/results, "
                         "ordered async delivery, owner-thread callbacks, nested send and handler destruction "
                         "match isolated reference; invalid-window safe no-op is a deliberate divergence; "
                         "see EVIDENCE-XC-MESSAGES.md")
    if name in IMAGE_INPUT_APIS:
        return PHASE_4, ("implemented: real encoded-memory, resource and native bitmap/icon sources; "
                         "source-owned provenance, backend pixel/alpha and input lifetime match isolated reference; "
                         "actual package consumers, publication rollback and unload verified; "
                         "see EVIDENCE-XIMAGE-INPUTS.md")
    if name in IMAGE_DATA_APIS:
        return PHASE_4, ("implemented: real GDI+ BGRA / WIC PBGRA image sources and frames; "
                         "input copies, shared replacement, native pointers and reference ownership "
                         "match isolated reference; actual package calls and native unload verified; "
                         "see EVIDENCE-XIMAGE-DATA.md")
    if name in ADAPTER_DATA_APIS:
        # Preserve the historical phase taxonomy while assigning actual evidence.
        phase = PHASE_3 if name.startswith("XAdTable_") else PHASE_5
        return phase, ("implemented: typed Map/Table text/numeric data and adapter lifetime; "
                       "actual calls, export ordinals, ownership and native unload match isolated reference; "
                       "see EVIDENCE-XAD-DATA.md")
    if name in WINDOW_OPS_APIS:
        return PHASE_3, ("implemented: native positioning/cursor/size/close operations; "
                         "real window messages, ownership and package calls match isolated reference; "
                         "see EVIDENCE-XWND-OPS.md")
    if name in WINDOW_STATE_APIS:
        return PHASE_3, ("implemented: native maximum/raw IsZoomed/topmost; monitor workarea and manual DPI minTrack; "
                         "real owner messages, external ShowWindow, reentry/destruction and package tests match isolated reference; "
                         "invalid handles safe no-op/FALSE diverge deliberately; see EVIDENCE-XWND-STATE.md")
    if name in WINDOW_TIMERS_APIS:
        return PHASE_3, ("implemented: native HWND timers; UINT IDs including zero/high bits, replacement, "
                         "independent windows/IDs, queued-message cancellation and callback destruction "
                         "match isolated reference; invalid-window safe no-op is a deliberate divergence; "
                         "see EVIDENCE-XWND-TIMERS.md")
    if name in WINDOW_CORE_APIS:
        return PHASE_3, ("implemented: real Win32 window object (class XCGUI, WS_POPUP, hidden on "
                         "create) with stored id/name/title, Win32 geometry and ShowWindow "
                         "forwarding; 17 observations are identical to the isolated reference")
    if name in WINDOW_DPI_APIS:
        return PHASE_3, ("implemented: per-window signed manual DPI state and stepwise single-precision "
                         "point/rect conversion with 96 identity and x64 overflow semantics; "
                         "reviewer probes of the isolated reference and library matched 1128 Point/Rect input groups "
                         "and 9 geometry scenarios (family totals, not per-export coverage); "
                         "see EVIDENCE-XWND-DPI.md; "
                         "automatic DPI creation/inheritance and WM_DPICHANGED updates remain unimplemented")
    if name in DRAW_CORE_APIS:
        return PHASE_4, ("implemented: HDRAW canvas object bound to a caller-supplied DC (type 83) with "
                         "brush offset state and the canvas factory getters; 13 observations are "
                         "identical to the isolated reference")
    if name in DRAW_GDI_APIS:
        return PHASE_4, ("implemented: native Win32 GDI pixels/state/ownership on caller DCs; "
                         "937 observations across the 20-export family match the isolated reference "
                         "(family total, not per-export coverage); full BGRA buffers and owned "
                         "brush/pen/region cleanup verified; see EVIDENCE-XDRAW-GDI.md")
    if name in DRAW_FILL_COLOR_APIS:
        return PHASE_4, ("implemented: caller-HDC DPI96 three-argument color fills; RGBA, transparency, "
                         "unshifted fractional rectangles and persistent brush/reversed-bound ordering "
                         "match isolated reference full buffers; non96 paint canvas remains W06; "
                         "see EVIDENCE-XDRAW-HELPERS.md")
    if name in DRAW_HELPERS_APIS:
        return PHASE_4, ("implemented: caller-HDC DPI96 coordinate helpers; mutable RECT backing, "
                         "by-value XY, guards, complete BGRA buffers and caller ownership match "
                         "the isolated reference; non96 paint canvas remains W06; see EVIDENCE-XDRAW-HELPERS.md")
    if name in DRAW_GDIPLUS_APIS:
        return PHASE_4, ("implemented: native GDI+ state and primitives on caller HDCs; "
                         "full BGRA buffers match the isolated reference and native controls; "
                         "see EVIDENCE-XDRAW-GDIPLUS.md for per-export calls and tested inputs")
    if name in UTILITY_APIS:
        return PHASE_3, "implemented: verified against the isolated reference (utility subset)"
    if family == "XTemp_":
        return PHASE_2, "needs ZIP/RC resource loading or built-in template cache; ordinary UTF-8 XML delivered"
    if family in RESOURCE or name.startswith("XC_Load"):
        return PHASE_2, "needs resource/XML/asset loader and corresponding object/layout model"
    if family in RENDERING:
        return PHASE_4, "needs D2D/GDI rendering backend, image/font model and resource pipeline"
    if family in WINDOW:
        return PHASE_3, "needs Win32 window/message-loop, layout, event and widget core"
    if family in WIDGET:
        return PHASE_3, "needs object model, layout, event dispatch and rendering"
    if family in CORE:
        return PHASE_3, "needs core object/handle registry and base-class model"
    return PHASE_5, "not yet assessed; behavior not yet verified"


def classify(family: str, name: str) -> tuple[str, str]:
    phase, evidence = classify_phase(family, name)
    if name in IMAGE_FRAME_ATTACH_APIS:
        if name in PENDING_BEHAVIOR_APIS:
            return phase, ("exported candidate: target-bound two-parameter void ABI verified; "
                           "slot/ref/source lifetime and actual package acceptance remain pending; "
                           "see EVIDENCE-IMAGE-FRAME-ATTACH.md")
        return phase, ("implemented: raw64 slot equality/storage, low32 frame lookup and release-before-validation "
                       "match isolated reference; guarded slots, references, shared sources, all native pixels, "
                       "external native lifetime and fresh header/LIB consumers verified; "
                       "see EVIDENCE-IMAGE-FRAME-ATTACH.md")
    if name in IMAGE_FILE_INPUT_APIS:
        return phase, ("implemented: shared file search/delay/callback, GDI/WIC decode/lock lifetime, "
                       "independent native/size/paint consumers and both ModifyData paths match isolated reference fixed-gate measurements; "
                       "fresh public package consumers and failure recovery verified; "
                       "legacy template pre-Init relative-file success retained explicitly; see EVIDENCE-XIMAGE-FILE-INPUTS.md")
    if name in IMAGE_TRANSPARENT_COLOR_APIS:
        return phase, ("implemented: per-frame enable and source ARGB matching agree with isolated reference; "
                       "setters do not enable filtering, ordinary color matches alpha255, and Ex matches its source alpha; "
                       "all six GDI+ modes consume the filter while hardware D2D retains no-filter behavior; "
                       "complete-client RGB, parent clip, shared-source ModifyData, native ImageAttributes failure recovery "
                       "and fresh public-header/LIB package consumers verified; see EVIDENCE-XIMAGE-TRANSPARENT-COLOR.md")
    if name in IMAGE_ROTATION_APIS:
        return phase, ("implemented: exact old-float return and independent per-frame angles match isolated reference; "
                       "native GDI+ rotation in six modes and hardware D2D natural/adaptive/tile/border rotation, "
                       "including installed D2D stretch/fixed-ratio angle non-consumption, match complete-client RGB; "
                       "parent clipping, following draws, source lifetime and fresh public-header/LIB package verified; "
                       "nonfinite angles are state-only; see EVIDENCE-XIMAGE-ROTATION.md")
    if name in IMAGE_SIZE_SPLIT_APIS:
        return phase, ("implemented: signed per-frame scale and valid-only split state, effective getters and all six native "
                       "draw modes match isolated reference; shared-source ModifyData, independent peer state and real "
                       "parent clipping verified at 96/144 DPI and even/odd origins; fresh public-header/LIB package "
                       "consumers pass fixed complete RGB and actual unload; see EVIDENCE-XIMAGE-SIZE-SPLIT.md")
    if name in IMAGE_EXTRACT_ICON_APIS:
        return phase, ("implemented: ExtractIconW first-group and native GDI+/WIC icon pixels match isolated reference; "
                       "temporary HICON cleanup, file deletion, refs and type63 parent clipping verified; "
                       "fresh public-header/LIB consumers and actual package unload pass; "
                       "see EVIDENCE-XIMAGE-EXTRACT-ICON.md")
    if name in IMAGE_ADAPTIVE_INPUT_APIS:
        return phase, ("implemented: encoded-memory/resource adaptive frames match isolated reference signed margins, "
                       "default state, native pixels and references; real type63 pictures including parent clip, "
                       "failure rollback and fresh public-header/LIB package consumers verified; "
                       "reference WIC resource modules remain loaded through final native reads; "
                       "see EVIDENCE-XIMAGE-ADAPTIVE-INPUTS.md")
    if name in IMAGE_DRAW_MODE_APIS:
        return phase, ("implemented: six per-frame draw modes are consumed by real type63 pictures through native "
                       "GDI+ and hardware D2D; exact isolated reference RGB, signed margins, rejected enums, ownership and "
                       "fresh package consumers are verified; see EVIDENCE-XIMAGE-DRAW-MODES.md")
    if name in IMAGE_CENTER_APIS:
        if name in PENDING_BEHAVIOR_APIS:
            return phase, ("exported candidate: per-frame center state and real picture consumption require "
                           "integrated public package acceptance")
        return phase, ("implemented: raw per-frame BOOL, independent defaults and real natural-size picture "
                       "position/clipping match isolated reference; refresh/reuse and package lifetime verified; "
                       "144-DPI renderer sampling remains pending; see EVIDENCE-XIMAGE-CENTER.md")
    if name in TABLE_BINDING_PENDING_APIS:
        return phase, ("exported, incomplete: List/ListBox/ComboBox binding synchronization and "
                       "bound Table destruction remain to be implemented; retained data-only tests do not close this obligation")
    if name in LISTVIEW_BINDING_APIS:
        return phase, ("exported, scoped: real ListView text-template binding is exercised; "
                       "remaining element/event/template/rendering contracts require completion")
    if name in LISTVIEW_IMAGE_APIS:
        if name in PENDING_BEHAVIOR_APIS:
            return phase, ("exported candidate: ListView image cells and named group text require "
                           "isolated reference comparison, real image-template consumers and public package acceptance")
        return phase, ("implemented: ListView group/item image cells and named group text match isolated reference; "
                       "image references, template refresh/reuse, rendered pixels and actual package unload exercised; "
                       "see EVIDENCE-XAD-LISTVIEW-IMAGES.md")
    if name in GROUPED_DATA_APIS:
        return phase, ("implemented: grouped text data and ten live-controller mutations match isolated reference; "
                       "deletion FALSE propagation, template instances, binding lifetime and actual package exercised")
    if name in ADAPTER_IMAGE_APIS:
        return phase, ("implemented: Map/Table image cells match isolated reference pixel and reference semantics; "
                       "allocation rollback, caller ownership and actual package unload exercised")
    if name in IMAGE_COPY_APIS:
        return phase, ("implemented: encoded-memory crop and native GDI+ copy match isolated reference; "
                       "backend bounds, pixel formats, independent storage and publication rollback exercised")
    return phase, evidence


def phase2_category(name: str) -> str:
    if name.startswith("XC_Load"):
        return "XC_Load*"
    return family_of(name) + "*"


def coverage_label(name: str, ordinal: int) -> str:
    if name in LOAD_DLL_APIS:
        return f"模块加载入口（序号 {ordinal}）"
    return f"`{name}`"


def main() -> int:
    ordinals = load_original_ordinals(COVERAGE_INPUT)
    if len(ordinals) != 2006:
        raise SystemExit(f"unexpected API inventory: {len(ordinals)} unique names")
    if IMPLEMENTED - ordinals.keys():
        raise SystemExit(f"implemented names missing from inventory: {sorted(IMPLEMENTED - ordinals.keys())}")

    rows = []
    for order, (name, ordinal) in enumerate(ordinals.items(), 1):
        family = family_of(name)
        phase, blocker = classify(family, name)
        rows.append({
            "order": order, "name": name, "ordinal": ordinal,
            "family": family, "status": "implemented" if name in IMPLEMENTED else "not_implemented",
            "phase": phase, "dependency_or_blocker": blocker,
        })
    phase_counts = Counter(row["phase"] for row in rows)
    phase_done = Counter(row["phase"] for row in rows if row["status"] == "implemented")
    phase2 = [row for row in rows if row["phase"] == PHASE_2]
    phase2_categories = Counter(phase2_category(row["name"]) for row in phase2)
    pending_temp = [row["name"] for row in rows if row["family"] == "XTemp_" and row["status"] == "not_implemented"]
    # XInitXCGUI/XExitXCGUI carry no "_" family prefix, so without an explicit INIT_APIS branch
    # they fell into the phase-5 default; classifying the four core-init exports explicitly moves
    # those two into phase 3 (XC_IsInit/XC_RegisterWindowClassName were already there).
    if phase_counts != {PHASE_1: 16, PHASE_2: 55, PHASE_3: 1185, PHASE_4: 301, PHASE_5: 449}:
        raise SystemExit(f"phase taxonomy changed unexpectedly: {dict(phase_counts)}")
    if phase2_categories != {"XTemp_*": 13, "XC_Load*": 27, "XLayout_*": 7, "XRes_*": 8} or len(pending_temp) != 7:
        raise SystemExit("phase-2 categories or the seven remaining XTemp_* do not match the approved baseline")

    DOCS.mkdir(parents=True, exist_ok=True)
    csv_buffer = io.StringIO()
    writer = csv.DictWriter(csv_buffer, fieldnames=list(rows[0]), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    COVERAGE_CSV.write_text(csv_buffer.getvalue(), encoding="utf-8-sig")
    implemented = sum(row["status"] == "implemented" for row in rows)
    remaining = len(rows) - implemented
    families = defaultdict(list)
    for row in rows:
        families[row["family"]].append(row)

    lines = [
        "# XCGUI 2006 导出覆盖台账", "",
        f"在 **{len(rows)}** 个目标入口中，**{implemented}** 项已通过行为验收，**{remaining}** 项待完成。", "",
        f"当前动态库导出 {len(ALL_APIS)} 项，其中 {len(PENDING_BEHAVIOR_APIS)} 项已导出但行为待补；"
        f"另有 {len(rows) - len(ALL_APIS)} 项尚未导出。准确的函数名和序号见 [CSV 清单](../tools/api_coverage.csv)。", "",
        "窗口手动 DPI 的指令证据、实测范围和限制见 [EVIDENCE-XWND-DPI.md](EVIDENCE-XWND-DPI.md)；"
        "自动 DPI 创建/父窗继承与 WM_DPICHANGED 字段更新仍未实现，不计入这4项手动路径的等价范围。",
        "GDI+ 的整缓冲像素对照、每个导出的调用与适用范围见 [EVIDENCE-XDRAW-GDIPLUS.md](EVIDENCE-XDRAW-GDIPLUS.md)。",
        "`implemented` 表示已通过对应输入范围的行为验收。仅声明、仅导出或仅能编译的入口不计入。", "",
        "## 阶段汇总", "", "| 阶段 | 分类总数 | 已实现 | 未实现 |", "|---|---:|---:|---:|",
    ]
    for phase, total in sorted(phase_counts.items()):
        done = phase_done[phase]
        lines.append(f"| {phase} | {total} | {done} | {total - done} |")
    lines += [
        "", "阶段 2 的 **55** 项 = `XTemp_*` **13** 项（6 已实现、7 未实现）"
        " + `XC_Load*` **27** 项 + `XLayout_*` **7** 项 + `XRes_*` **8** 项；"
        f"共 **{len(phase2) - phase_done[PHASE_2]}** 项仍未实现。",
        "两个动态模块加载入口归入阶段 3。",
        "剩余 7 个 `XTemp_*`：" + "、".join(f"`{name}`" for name in sorted(pending_temp)) + "。", "",
        f"## 已交付 {implemented} 项", "", "| 导出 | 序号 | 家族 | 阶段 |", "|---|---:|---|---|",
    ]
    for row in rows:
        if row["status"] == "implemented":
            lines.append(f"| {coverage_label(row['name'], row['ordinal'])} | {row['ordinal']} | {row['family']} | {row['phase']} |")
    lines += [
        "", "## 家族汇总", "",
        "| 家族 | 总数 | 已实现 | 未实现 | 后续阶段 | 依赖/主要阻碍 |", "|---|---:|---:|---:|---|---|",
    ]
    for family, group in sorted(families.items(), key=lambda item: (-len(item[1]), item[0])):
        pending = [row for row in group if row["status"] == "not_implemented"]
        done = len(group) - len(pending)
        # Only unfinished rows describe future work; an implemented first row is not a blocker.
        phase = "、".join(sorted({row["phase"] for row in pending})) if pending else "—"
        blocker = "；".join(dict.fromkeys(row["dependency_or_blocker"] for row in pending)) if pending else "已交付"
        lines.append(f"| {family} | {len(group)} | {done} | {len(pending)} | {phase} | {blocker} |")
    lines += [
        "", "## 全部 2006 个导出逐项台账", "",
        "| # | 导出 | 家族 | 状态 | 阶段 | 依赖/主要阻碍 |", "|---:|---|---|---|---|---|",
    ]
    for row in rows:
        lines.append(f"| {row['order']} | {coverage_label(row['name'], row['ordinal'])} | {row['family']} | {row['status']} | "
                     f"{row['phase']} | {row['dependency_or_blocker']} |")
    (DOCS / "COVERAGE.md").write_text("\n".join(lines) + "\n", encoding="utf-8-sig")
    print(json.dumps({
        "total": len(rows), "implemented": implemented, "not_implemented": remaining,
        "exported": len(ALL_APIS), "exported_pending_behavior": len(PENDING_BEHAVIOR_APIS),
        "remaining_XTemp": len(pending_temp), "families": len(families),
        "phase2": {"total": len(phase2), "implemented": phase_done[PHASE_2],
                   "not_implemented": len(phase2) - phase_done[PHASE_2], "categories": dict(phase2_categories)},
        "coverage_csv": str(COVERAGE_CSV), "coverage_md": str(DOCS / "COVERAGE.md"),
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())



