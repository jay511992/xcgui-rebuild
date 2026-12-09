"""Read-only final-contract PE gate. A verified subset must still fail this gate."""
from __future__ import annotations
import argparse
import csv
import json
from pathlib import Path
from check_binary import PEImage


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dll", type=Path, required=True)
    args = parser.parse_args()
    project = Path(__file__).resolve().parents[1]
    entries = json.loads((project.parent / "xcgui_recovered/exports.json").read_text(encoding="utf-8-sig"))["named_entries"]
    expected = {e["name"]: e["ordinal"] for e in entries}
    image = PEImage(args.dll)
    names = image.export_names()
    with (project / "docs/coverage.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    missing = sorted(set(expected) - set(names))
    extra = sorted(set(names) - set(expected))
    wrong = [n for n in names if n in expected and image.export_ordinals[n] != expected[n]]
    remaining = [r["name"] for r in rows if r["status"] != "implemented"]
    met = (image.machine == 0x8664 and image.format == "PE32+" and len(names) == 2006
           and image.export_slots == 2006 and not missing and not extra and not wrong
           and len(rows) == 2006 and not remaining)
    print(f"{'PASS' if met else 'UNMET'} final PE: names={len(names)}/2006; slots={image.export_slots}/2006; "
          f"missing={len(missing)}; extra={len(extra)}; original-ordinal mismatches={len(wrong)}")
    print(f"{'PASS' if not remaining else 'UNMET'} final behavior ledger: remaining={len(remaining)}")
    if missing:
        print("Missing examples: " + ", ".join(missing[:8]))
    if wrong:
        print("Ordinal examples: " + ", ".join(f"{n}({image.export_ordinals[n]} != {expected[n]})" for n in wrong[:5]))
    return 0 if met else 1


if __name__ == "__main__":
    raise SystemExit(main())
