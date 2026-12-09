"""Byte-exact paired text measurement output checker; reads session scratch only."""
from __future__ import annotations
import hashlib
import json
import os
from pathlib import Path


def main() -> int:
    value=os.environ.get("PI_SCRATCH_DIR")
    if not value or not Path(value).is_absolute():
        print("FAIL text records: absolute PI_SCRATCH_DIR required")
        return 1
    root=Path(value)
    try:
        a=(root/"text-measure-oracle.bin").read_bytes()
        b=(root/"text-measure-rebuilt.bin").read_bytes()
        # 8 fonts x (41 basic cases x 4 + 64 flag cases x 2 + 7 widths),
        # plus 4 explicit protected-page measurements; each SIZE is 8 bytes.
        count=8*(41*4+64*2+7)+4
        if len(a)!=count*8 or a!=b:
            raise ValueError(f"size/difference: original={len(a)}, rebuilt={len(b)}, expected={count*8}")
        if not any(a):
            raise ValueError("all-zero record stream")
        report={"size_pairs":count,"bytes":len(a),"differences":0,"sha256":hashlib.sha256(a).hexdigest()}
        (root/"text-measure-record-report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        print(f"PASS text records: {count} SIZE pairs; {len(a)} identical bytes; zero differences")
        return 0
    except (OSError,ValueError) as error:
        print(f"FAIL text records: {error}")
        return 1


if __name__=="__main__":
    raise SystemExit(main())
