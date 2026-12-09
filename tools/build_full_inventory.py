"""Create the original-PE ABI inventory and SDK-derived public header.

The SDK and recovery artifacts are read-only. Declarations and .def entries are
never treated as proof of implementation; only later actual call tests count.
"""
from __future__ import annotations

import csv
import hashlib
import json
import re
import sys
from collections import Counter
from pathlib import Path
from sdk_declarations import declaration_pattern

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / "xcgui_rebuild"
OFFICIAL = ROOT.parent / "module_xcgui.h"
EXPORTS = ROOT / "xcgui_recovered" / "exports.json"
EXPECTED_HEADER = "08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e"
NOT_EXPORTED_SDK = {"XFrameWnd_GetDock", "XUI_EnableCssEx"}
DECLARATION = declaration_pattern("XC_API")


def normalize(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


def main() -> int:
    source_bytes = OFFICIAL.read_bytes()
    if hashlib.sha256(source_bytes).hexdigest() != EXPECTED_HEADER:
        raise SystemExit("Official module_xcgui.h differs from the approved baseline")
    source = source_bytes.decode("utf-8-sig")
    export_data = json.loads(EXPORTS.read_text(encoding="utf-8-sig"))
    entries = export_data["named_entries"]
    names = [entry["name"] for entry in entries]
    if len(entries) != len(set(names)) or len(entries) != 2006 or export_data["export_slots"] != 2006:
        raise SystemExit("Expected exactly 2006 unique original PE exports/slots")
    declarations = {}
    for match in DECLARATION.finditer(source):
        ret, name, params = match.groups()
        if name in declarations:
            raise SystemExit(f"duplicate official declaration: {name}")
        declarations[name] = {"return": normalize(ret), "parameters": normalize(params),
                              "line": source.count("\n", 0, match.start()) + 1}
    present = declarations.keys() & set(names)
    absent = set(names) - declarations.keys()
    extras = declarations.keys() - set(names)
    if len(present) != 1761 or len(absent) != 245 or extras != NOT_EXPORTED_SDK:
        raise SystemExit(f"Unexpected ABI census: official={len(present)}, undocumented={len(absent)}, extras={extras}")

    # Current .def describes the existing, tested development subset only.
    # The reference full ordinal map is never substituted for real definitions.
    implemented = set()
    current_def = (PROJECT / "src" / "exports.def").read_text(encoding="utf-8-sig")
    for match in re.finditer(r"^\s*(\w+)(?:\s+@\d+)?(?:\s+NONAME)?\s*$", current_def, re.M):
        if match.group(1) not in {"LIBRARY", "EXPORTS"}:
            implemented.add(match.group(1))
    if not implemented <= set(names):
        raise SystemExit("Current .def contains names outside the original PE")
    reference_text = "; Original PE ordinal map, not an implementation allow-list.\nLIBRARY XCGUI_rebuilt\nEXPORTS\n"
    for entry in sorted(entries, key=lambda item: item["ordinal"]):
        marker = "CURRENT" if entry["name"] in implemented else "PENDING"
        reference_text += f"    {entry['name']} @{entry['ordinal']} ; {marker}\n"
    docs = PROJECT / "docs"
    docs.mkdir(exist_ok=True)
    (docs / "original-export-map.def").write_text(reference_text, encoding="utf-8-sig")

    rows = []
    for entry in entries:
        name = entry["name"]
        declaration = declarations.get(name)
        rows.append({
            "name": name, "ordinal": entry["ordinal"], "va": entry["va"],
            "target_va": entry.get("function_address", entry["va"]),
            "artifact_path": entry["artifact_path"],
            "family": name[:name.find("_") + 1] if name.find("_") > 0 else "OTHER",
            "abi_source": "official_sdk" if declaration else "undocumented_requires_x64_evidence",
            "official_header": "../module_xcgui.h",
            "official_line": declaration["line"] if declaration else "",
            "return_type": declaration["return"] if declaration else "",
            "parameters": declaration["parameters"] if declaration else "",
            "abi_status": "signature_known" if declaration else "evidence_pending",
            "implementation_status": "exported" if name in implemented else "not_implemented",
        })
    with (docs / "abi-inventory.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    machine = {
        "schema_version": 1, "original_exports": len(rows),
        "official_declarations_in_pe": len(present), "undocumented_exports": len(absent),
        "official_not_exported": sorted(extras),
        "sdk_comment_only_LoadDll": "documentation callback example, not an API declaration",
        "currently_exported": sorted(implemented),
        "note": "Known signatures are not implementation evidence; undocumented items require x64/call-site analysis.",
    }
    (docs / "abi-inventory.json").write_text(json.dumps(machine, ensure_ascii=False, indent=2) + "\n", encoding="utf-8-sig")

    header = source.replace("XCGUI_H", "XCGUI_REBUILD_FULL_H")
    header = header.replace('#include "xcgui_event.h"', "#include <windows.h>\n#include <shellapi.h>")
    header = header.replace("#define  XC_API extern \"C\"", """#ifdef XCGUI_REBUILD_IMPLEMENTATION
#define XC_API extern "C"
#else
#define XC_API extern "C" __declspec(dllimport)
#endif""")
    # Two declarations exist in the SDK but not in the original PE. The string
    # LoadDll occurs only in a documentation callback example, not a declaration.
    for match in reversed(list(DECLARATION.finditer(source))):
        if match.group(2) in NOT_EXPORTED_SDK:
            text = match.group(0)
            wrapped = "#if defined(XCGUI_REBUILD_DECLARE_UNEXPORTED_SDK_COMPAT)\n" + text + "\n#endif"
            header = header.replace(text, wrapped, 1)
    optional_wrapper = "static HIMAGE XImage_LoadBytes(CXBytes& bytes){\n\treturn XImage_LoadMemory((void*)bytes.getPtr(), (int)bytes.getSize());\n}"
    if optional_wrapper not in header:
        raise SystemExit("Expected optional CXBytes convenience wrapper not found")
    # This inline helper is not a PE export. Do not require module_base's class
    # merely to compile the independently reconstructed C ABI declarations.
    header = header.replace(optional_wrapper, "// Optional non-exported CXBytes helper is outside the PE ABI.", 1)
    header = header.replace("#include <shellapi.h>", "#include <shellapi.h>\n#pragma warning(push)\n#pragma warning(disable:4100 5205)", 1)
    header += "\n#pragma warning(pop)\n#include \"xcgui_undocumented.h\"\n"
    public = PROJECT / "include" / "xcgui_rebuild.h"
    public.write_text(header, encoding="utf-8-sig")
    print(json.dumps({
        "unique_exports": len(rows), "export_slots": export_data["export_slots"],
        "official_in_pe": len(present), "undocumented": len(absent),
        "currently_exported": len(implemented), "pending": len(rows) - len(implemented),
        "families": len({row["family"] for row in rows}),
        "alias_groups": sum(1 for count in Counter(entry["va"] for entry in entries).values() if count > 1),
        "inventory": str(docs / "abi-inventory.csv"), "public_header": str(public),
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    sys.dont_write_bytecode = True
    raise SystemExit(main())
