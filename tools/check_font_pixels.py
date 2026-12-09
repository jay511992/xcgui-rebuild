"""Compare native-font pixel evidence in this session scratch, byte for byte."""
from __future__ import annotations
import hashlib
import json
import os
from pathlib import Path


def main() -> int:
    scratch = os.environ.get("PI_SCRATCH_DIR")
    if not scratch or not Path(scratch).is_absolute():
        print("FAIL pixels: absolute PI_SCRATCH_DIR required")
        return 1
    root = Path(scratch)
    expected = [f"style-{s}-unit-{u}-{role}.bgra"
                for s in (0, 1, 2, 3, 4, 8) for u in (2, 3) for role in ("source", "clone")]
    expected.append("hfont-after-delete.bgra")
    rows = []
    try:
        for name in expected:
            original = (root / "font-native-oracle" / name).read_bytes()
            rebuilt = (root / "font-native-rebuilt" / name).read_bytes()
            if len(original) != 128 * 64 * 4 or original != rebuilt:
                raise ValueError(f"different pixel canvas: {name}")
            if original == bytes([255]) * len(original):
                raise ValueError(f"blank canvas: {name}")
            rows.append({"file": name, "bytes": len(original), "sha256": hashlib.sha256(original).hexdigest()})
        report = {"canvases": len(rows), "compared_bytes": sum(r["bytes"] for r in rows), "differences": 0, "files": rows}
        (root / "font-native-pixel-report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(f"PASS font pixels: {len(rows)} paired 128x64 BGRA canvases; {report['compared_bytes']} identical bytes; zero differences")
        return 0
    except (OSError, ValueError) as error:
        print(f"FAIL font pixels: {error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
