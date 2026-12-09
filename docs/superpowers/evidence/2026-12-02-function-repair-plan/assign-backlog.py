"""Attach a dependency, source boundary and acceptance scenario to every pending export."""
from __future__ import annotations
import csv
import hashlib
import json
import re
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[3]
STATE = json.loads((HERE / "current-state.json").read_text(encoding="utf-8"))
HELPERS = {"XDraw_ConvRect", "XDraw_ConvXY", "XDraw_FillRectColor", "XDraw_FillRectColorF"}

# Workstreams are contracts, not claims that all members can be written in parallel.
WAVES = {
    "W00": ("收口已有 GDI+ 17 项", "P0", "", "src/draw_core.cpp", "tests/draw_gdiplus_test.cpp",
            "64x64 BGRA; alpha 0/128/255; clip replace; offset; 17 actual calls; mixed GDI; 9 real unloads"),
    "W01": ("画布坐标与临时颜色 4 项", "P1", "W00", "src/draw_core.cpp", "tests/draw_helpers_test.cpp",
            "mutable RECT guarded bytes; signed offsets; by-value ConvXY; FillRectColor then FillRect brush state; full BGRA"),
    "W02": ("核心运行时、配置与事件入口", "P1", "W00; W07 for background defaults; W05 for default resources", "src/core_runtime.cpp", "tests/core_runtime_test.cpp",
            "init FALSE/TRUE; actual message loop; registered callback order; config read/write; auto-redraw off/on; clean exit"),
    "W03": ("窗口、对话框与浮动窗口", "P1", "W02 runtime; W07 background; W08 layout; numeric subset before W07/W08", "src/window_core.cpp", "tests/window_contract_test.cpp",
            "client 301x203; DPI 96/120/144/0/-96; border 1,2,3,4; padding 5,6,7,8; visible redraw; shadow/maximized; parent DPI"),
    "W04": ("资源目录、模板 ZIP 与 UI/XML 加载", "P1", "W02 config; W05 resource decode; W08/W10 before creating UI; source-only slice first", "src/resource_sources.cpp", "tests/resource_sources_test.cpp",
            "file/memory/RC/ZIP same content; Unicode path; missing/truncated/password errors; Ex output order; live loaded UI tree"),
    "W05": ("图像来源、解码与私有字体", "P1", "W00; W04 source container slice", "src/image_model.cpp", "tests/image_font_sources_test.cpp",
            "2x2 RGBA PNG; GIF frames; crop/resize; file/memory/RC/ZIP; caller buffer lifetime; private-font destroy/9 unloads"),
    "W06": ("其余绘图、D2D 目标与 SVG", "P1", "W00; W01; W05; W03 for window paint targets", "src/draw_core.cpp", "tests/draw_render_contract_test.cpp",
            "GDI+ and D2D actual targets; line/gradient/image/text/SVG 16x16; full buffer; lost target/recreate; alpha and DPI"),
    "W07": ("背景对象、背景管理器与形状", "P1", "W00; W05; W06 for advanced rendering", "src/background_model.cpp", "tests/background_shape_test.cpp",
            "real window-owned XBkM; handle delta 2; state selection; remove/clone; image/gradient/text shapes; WM_PAINT pixels"),
    "W08": ("Widget/Ele 对象、容器与布局基础", "P1", "W02; W03 window nucleus; W07; W04 source parser", "src/element_model.cpp", "tests/element_layout_test.cpp",
            "301x203 parent; nested element tree; logical/physical rectangles; reparent; focus/hit-test; padding/overlay; destroy tree"),
    "W09": ("数据适配器", "P1", "W02 object lifetime", "src/adapters/{family}.cpp", "tests/adapters/{family}_test.cpp",
            "12 rows x3 columns; Chinese strings and owned images; insert/delete/sort/bind; empty data; clone/ref/lifetime"),
    "W10": ("基础控件与通知", "P2", "W03; W08; W05 resources; W02 events", "src/widgets/{family}.cpp", "tests/widgets/{family}_test.cpp",
            "live window child at 10,20; text/value roundtrip; click/key/wheel; disabled/hidden; notification count; paint; destroy"),
    "W11": ("列表、树、组合框与表格", "P2", "W08; W09; W10 scrolling; W04 templates", "src/widgets/{family}.cpp", "tests/widgets/{family}_test.cpp",
            "12x3 data; multi-selection; tree expand/collapse; sorting/scrolling; virtualized item reuse; template bind; edits; events"),
    "W12": ("编辑器、属性表与文件编辑辅助", "P2", "W08; W10; W11 tables; W05 fonts", "src/editors/{family}.cpp", "tests/editors/{family}_test.cpp",
            "A中\r\n😀\tZ; text/range/selection/caret; undo/redo; IME; table spans; property values; file/memory; destroy"),
    "W13": ("菜单、工具面板与框架窗口", "P2", "W03; W08; W10; W11", "src/widgets/{family}.cpp", "tests/widgets/{family}_test.cpp",
            "nested menu; real command event; open/close; dock/float/resize; persisted pane geometry; focus; destroy during callback"),
    "W14": ("未公开桥接、CSS 与特殊导出", "P3", "owning W02-W13 contract; ABI gate first", "src/compat/{family}.cpp", "tests/compat/{family}_test.cpp",
            "x64 register/stack/return/ownership evidence; matching public operation; property mutation; CSS selectors; no guessed signatures"),
}

FAMILY_WAVES = {}
for wave, families in {
    "W02": "XUI_ XMsg_",
    "W03": "XWnd_ XModalWnd_ XFloatWnd_",
    "W04": "XRes_ XTemp_ XLayout_",
    "W05": "XImage_ XImgSrc_ XFont_ ImgFrame_",
    "W06": "XDraw_ Draw_ XSvg_ Svg_",
    "W07": "XBkM_ XBkObj_ BkObject_ XShape_ XShapeGroupBox_ XShapeText_ XShapeRect_ XShapeEllipse_ XShapeLine_ XShapePic_ XShapeGif_ Shape_ ShapeGroupBox_ ShapeText_",
    "W08": "XWidget_ XEle_ Ele_ XLayoutBox_ XLayoutFrame_",
    "W09": "XAd_ XAdTable_ XAdListView_ XAdTree_ XAdMap_",
    "W10": "XBtn_ XSBar_ XSView_ XProgBar_ XSliderBar_ XTabBar_ XToolBar_ XTextLink_ XDateTime_ XMonthCal_ XNotifyMsg_ XTrayIcon_",
    "W11": "XList_ XListBox_ XListView_ XTree_ XComboBox_ XTable_ XTableUI_ Table_",
    "W12": "XEdit_ XEditor_ XEditorTable_ EditorTable_ Edit_ XEditFile_ XEditFolder_ XEditColor_ XEditSet_ XPGrid_ XPropertyList_",
    "W13": "XMenu_ XMenuBar_ XPane_ XFrameWnd_",
    "W14": "OTHER CSS_ XCSS_ get_ set_",
}.items():
    for family in families.split():
        assert family not in FAMILY_WAVES
        FAMILY_WAVES[family] = wave


def classify(row: dict[str, str]) -> str:
    if row["delivery_state"] == "scoped_candidate":
        return "W00"
    if row["name"] in HELPERS:
        return "W01"
    if row["name"] == "XDraw_GetOffsetWnd":
        return "W14"
    if row["family"] == "XC_":
        return "W04" if row["name"].startswith("XC_Load") else "W02"
    return FAMILY_WAVES[row["family"]]


def slice_name(name: str) -> str:
    if re.search(r"(RegEvent|Event|Callback|Notify|SendMessage|PostMessage)", name):
        return "events"
    if re.search(r"(Load|FromMem|FromFile|FromRC|FromZip|FromRes)", name):
        return "sources"
    if re.search(r"(Create|Destroy|Release|AddRef|Clone)", name):
        return "lifetime"
    if re.search(r"(Draw|Paint|Fill|Redraw)", name):
        return "render"
    if re.search(r"(Insert|Add|Delete|Remove|Move|Sort|Expand|Bind)", name):
        return "data"
    return "properties"


with (HERE / "remaining-functions.csv").open(encoding="utf-8-sig", newline="") as stream:
    rows = list(csv.DictReader(stream))
counts, families_by_wave = Counter(), {}
for row in rows:
    wave = classify(row)
    title, priority, dependencies, source, test, scenario = WAVES[wave]
    family_stem = row["family"].rstrip("_").lower()
    signature = (f"{row['return_type']} WINAPI {row['name']}({row['parameters']})"
                 if row["return_type"] else "x64_contract_required")
    row.update(
        wave=wave, wave_title=title, priority=priority, dependencies=dependencies,
        contract_slice=f"{wave}/{row['family']}/{slice_name(row['name'])}",
        abi_gate="SDK_signature" if row["abi_source"] == "official_sdk" else "x64_evidence_before_code",
        api_signature=signature, source_path=source.replace("{family}", family_stem),
        test_path=test.replace("{family}", family_stem), acceptance_scenario=scenario,
    )
    counts[wave] += 1
    families_by_wave.setdefault(wave, Counter())[row["family"]] += 1
assert len(rows) == 1809 and sum(counts.values()) == 1809
with (HERE / "remaining-functions.csv").open("w", encoding="utf-8-sig", newline="") as stream:
    writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
STATE["backlog"]["sha256"] = hashlib.sha256((HERE / "remaining-functions.csv").read_bytes()).hexdigest()
(HERE / "current-state.json").write_text(json.dumps(STATE, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
summary = {wave: dict(title=WAVES[wave][0], priority=WAVES[wave][1], count=counts[wave],
                      dependencies=WAVES[wave][2], families=dict(families_by_wave[wave]),
                      undocumented=sum(row["abi_gate"] != "SDK_signature" for row in rows if row["wave"] == wave))
           for wave in WAVES}
(HERE / "workstreams.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
print("BACKLOG all 1809 pending deliveries assigned exactly once")
for wave, detail in summary.items():
    print(f"{wave} {detail['title']} count={detail['count']} undocumented={detail['undocumented']} "
          f"families={','.join(detail['families'])}")
print(f"ALIASES shared_groups={STATE['shared_address_groups']} unique_addresses={STATE['unique_original_addresses']}")
for row in rows:
    if row["wave"] == "W01" or row["name"] in {"XWnd_GetBorderSize", "XWnd_GetPadding", "XWnd_SetBorderSize", "XWnd_SetPadding", "XWnd_GetBodyRect", "XWnd_GetLayoutRect", "XWnd_EnableLayoutOverlayBorder"}:
        print(f"NEXT {row['api_signature']} ordinal={row['ordinal']} evidence={row['artifact_path']}")
