"""Fingerprint protected inputs without loading any DLL.

Capture/check snapshots are kept only in the current PI session scratch.
The build uses a fresh before/after snapshot; the task also keeps its initial
snapshot to verify that implementation work did not alter protected files.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
EXPECTED_ORIGINALS = {
    "XCGUI.dll": "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d",
    "XCGUI.lib": "332f408af7f34c9369c2c6414e9e560e12578678001de040579a53a3de71a8ca",
    "module_xcgui.h": "08a1e357904cfdc0c802776e9781df1b1c7f62316434e3f8aa81e4b4c844882e",
}


def digest(path: Path) -> str:
    hasher = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            hasher.update(block)
    return hasher.hexdigest()


def snapshot() -> dict:
    original_paths = {
        "XCGUI.dll": ROOT / "XCGUI.dll",
        "XCGUI.lib": ROOT / "XCGUI.lib",
        "module_xcgui.h": ROOT.parent / "module_xcgui.h",
    }
    originals = {name: digest(path) for name, path in original_paths.items()}
    for name, expected in EXPECTED_ORIGINALS.items():
        if originals[name] != expected:
            raise ValueError(f"approved original SHA-256 mismatch: {name}")
    recovered_root = ROOT / "xcgui_recovered"
    recovered = {}
    for path in sorted(recovered_root.rglob("*")):
        if path.is_file():
            if not path.resolve().is_relative_to(recovered_root.resolve()):
                raise ValueError(f"recovered file escapes protected directory: {path}")
            recovered[path.relative_to(recovered_root).as_posix()] = digest(path)
    if not recovered:
        raise ValueError("protected recovery directory is empty")
    legacy_path = ROOT / "xcgui_rebuild" / "tests" / "temp_api_test.cpp"
    return {
        "schema_version": 1,
        "workspace": str(ROOT),
        "originals": originals,
        "recovered": recovered,
        "legacy_test_sha256": digest(legacy_path),
    }


def scratch_path(path: Path) -> Path:
    scratch = os.environ.get("PI_SCRATCH_DIR")
    if not scratch:
        raise ValueError("PI_SCRATCH_DIR is required")
    target = path.resolve()
    if not target.is_relative_to(Path(scratch).resolve()):
        raise ValueError("protection snapshots must be inside the current session scratch")
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--capture", type=Path)
    mode.add_argument("--check", type=Path)
    args = parser.parse_args()
    try:
        target = scratch_path(args.capture or args.check)
        current = snapshot()
        if args.capture:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(json.dumps(current, ensure_ascii=True, indent=2) + "\n", encoding="utf-8")
            print(f"PASS protection baseline captured: {target}")
        else:
            before = json.loads(target.read_text(encoding="utf-8"))
            if before != current:
                changed = []
                for name in set(before.get("recovered", {})) | set(current["recovered"]):
                    if before.get("recovered", {}).get(name) != current["recovered"].get(name):
                        changed.append(name)
                raise ValueError(
                    f"protected inputs changed; recovered differences={sorted(changed)[:10]}; "
                    f"originals_equal={before.get('originals') == current['originals']}; "
                    f"legacy_test_equal={before.get('legacy_test_sha256') == current['legacy_test_sha256']}"
                )
            print("PASS protected inputs and original 265-check test source unchanged")
        tree_hash = hashlib.sha256(
            json.dumps(current["recovered"], sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        print(json.dumps({
            "originals": current["originals"],
            "recovered_files": len(current["recovered"]),
            "recovered_tree_sha256": tree_hash,
            "legacy_test_sha256": current["legacy_test_sha256"],
        }, ensure_ascii=True, indent=2))
        return 0
    except (OSError, ValueError) as error:
        print(f"FAIL preservation: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
