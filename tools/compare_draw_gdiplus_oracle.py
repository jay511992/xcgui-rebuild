"""Compare complete GDI+ BGRA buffers in isolated original/rebuilt/native processes.

No DLL is loaded by this Python tool. The original is SHA-gated here and pinned
again by its dedicated C++ process. This entry point preserves raw logs, actual
buffers, per-export invocation counts and byte comparisons for later acceptance.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
ORIGINAL_SHA256 = "fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d"
APIS = (
    "XDraw_SetBrushColor", "XDraw_SetLineWidth", "XDraw_SetLineWidthF",
    "XDraw_SetClipRect", "XDraw_ClearClip", "XDraw_EnableSmoothingMode",
    "XDraw_EnableWndTransparent", "XDraw_FillRect", "XDraw_FillRectF",
    "XDraw_DrawRect", "XDraw_DrawRectF", "XDraw_DrawLine", "XDraw_DrawLineF",
    "XDraw_FillEllipse", "XDraw_FillEllipseF", "XDraw_DrawEllipse", "XDraw_DrawEllipseF",
)
BYTE_COUNT = 64 * 64 * 4
BACKGROUND = struct.pack("<I", 0xFF808080) * (64 * 64)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(role: str, executable: Path, root: Path, extra_args: tuple[str, ...] = ()) -> dict:
    directory = root / role
    directory.mkdir()
    pixels = directory / "pixels"
    command = [str(executable), "--evidence-dir", str(pixels), *extra_args]
    env = os.environ.copy()
    env.update(PYTHONIOENCODING="utf-8", PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1")
    stdout_path, stderr_path = directory / "stdout.log", directory / "stderr.log"
    with stdout_path.open("wb") as out, stderr_path.open("wb") as err:
        process = subprocess.Popen(command, cwd=executable.parent, env=env, stdout=out, stderr=err)
        try:
            code = process.wait(timeout=60)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=10)
            code = 124
    text = stdout_path.read_text(encoding="utf-8", errors="replace")
    counts = {name: int(count) for name, count in re.findall(r"^CALL\|(\w+)\|count=(\d+)$", text, re.M)}
    native_counts = {name: int(count) for name, count in re.findall(r"^NATIVE_CONTROL_CALL\|(\w+)\|count=(\d+)$", text, re.M)}
    return dict(role=role, pid=process.pid, executable=str(executable), executableSha256=sha256(executable),
                command=command, exitCode=code, stdout=str(stdout_path), stderr=str(stderr_path),
                stdoutSha256=sha256(stdout_path), stderrSha256=sha256(stderr_path),
                verdicts=[line for line in text.splitlines() if line.startswith("RESULT=")],
                imageRecords=[line for line in text.splitlines() if line.startswith(("IMAGE|", "ORIGINAL_LOAD|", "GDIPLUS_IMAGE|", "REBUILT_IMAGE|"))],
                calls=counts, nativeControlCalls=native_counts, pixels=str(pixels))


def byte_comparison(left: Path, right: Path) -> dict:
    a, b = left.read_bytes(), right.read_bytes()
    if len(a) != BYTE_COUNT or len(b) != BYTE_COUNT:
        raise ValueError(f"wrong full-buffer length: {left}={len(a)}, {right}={len(b)}")
    differences = [i for i, (x, y) in enumerate(zip(a, b)) if x != y]
    first = differences[0] if differences else None
    return dict(left=str(left), right=str(right), bytesCompared=BYTE_COUNT,
                leftSha256=hashlib.sha256(a).hexdigest(), rightSha256=hashlib.sha256(b).hexdigest(),
                differingBytes=len(differences), firstDifference=(None if first is None else
                    dict(byte=first, x=(first // 4) % 64, y=(first // 4) // 64,
                         channel="BGRA"[first % 4], left=a[first], right=b[first])))


def actual_buffers(directory: Path) -> dict[str, Path]:
    return {path.name: path for path in directory.glob("*.bgra") if not path.name.endswith(".native.bgra")}


def basic_expected(name: str) -> bytes:
    interior = {"basic-alpha0-red": 0xFF808080, "basic-alpha255-red": 0xFFFF0000,
                "basic-alpha128-red": 0xFFC04040, "basic-alpha255-blue": 0xFF0000FF,
                "basic-alpha255-red-offset": 0xFFFF0000}[name]
    ox, oy = (3, 4) if name.endswith("-offset") else (0, 0)
    return b"".join(struct.pack("<I", interior if 12 - ox <= x < 28 - ox and
                                16 - oy <= y < 30 - oy else 0xFF808080)
                    for y in range(64) for x in range(64))


def related(name: str, filenames: list[str]) -> list[str]:
    prefixes = {
        "XDraw_SetBrushColor": ("basic-", "transparent-", "initial-"),
        "XDraw_SetLineWidth": ("integer-width",), "XDraw_SetLineWidthF": ("float-width", "fractional-smooth"),
        "XDraw_SetClipRect": ("clip-",), "XDraw_ClearClip": ("clip-replace-clear",),
        "XDraw_EnableSmoothingMode": ("smooth-", "smoothing-", "fractional-smooth"),
        "XDraw_EnableWndTransparent": ("transparent-",),
        "XDraw_FillRect": ("fill-rect-", "basic-", "clip-", "transparent-"),
        "XDraw_FillRectF": ("fill-rect-f-", "mixed-"), "XDraw_DrawRect": ("draw-rect-", "initial-"),
        "XDraw_DrawRectF": ("draw-rect-f-",), "XDraw_DrawLine": ("line-", "smoothing-line-"),
        "XDraw_DrawLineF": ("line-f-", "smoothing-line-f-"),
        "XDraw_FillEllipse": ("fill-ellipse-",), "XDraw_FillEllipseF": ("fill-ellipse-f-", "smoothing-"),
        "XDraw_DrawEllipse": ("draw-ellipse-",), "XDraw_DrawEllipseF": ("draw-ellipse-f-", "mixed-"),
    }[name]
    return [filename for filename in filenames if any(token in filename for token in prefixes)]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("oracle", "rebuilt", "native", "original-dll", "evidence-dir"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--package-smoke", type=Path)
    args = parser.parse_args()
    if not args.original_dll.is_absolute():
        parser.error("--original-dll must be an absolute approved path")
    scratch = os.environ.get("PI_SCRATCH_DIR")
    if not scratch or not Path(scratch).is_absolute():
        parser.error("absolute PI_SCRATCH_DIR is required")
    root = args.evidence_dir.resolve()
    root.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    run_root = root / f"run-{stamp}-{os.getpid()}"
    run_root.mkdir()
    problems: list[str] = []
    original = args.original_dll.resolve()
    original_hash = sha256(original)
    if original_hash != ORIGINAL_SHA256:
        problems.append(f"approved original SHA256 mismatch: {original_hash}")
    inputs = [("oracle", args.oracle), ("rebuilt", args.rebuilt), ("native", args.native)]
    if args.package_smoke:
        inputs.append(("package", args.package_smoke))
    # Offline import audit; normal test must use its matching rebuilt import LIB.
    from check_binary import PEImage
    for role, executable in inputs:
        if not executable.is_file():
            problems.append(f"missing {role} executable: {executable}")
            continue
        image = PEImage(executable)
        imports = {name.casefold() for name in image.import_dlls()}
        if "xcgui.dll" in imports:
            problems.append(f"{role} has an original import")
        if role in {"oracle", "native"} and "xcgui_rebuilt.dll" in imports:
            problems.append(f"{role} has a rebuilt import")
        if role in {"rebuilt", "package"} and "xcgui_rebuilt.dll" not in imports:
            problems.append(f"{role} lacks the public rebuilt LIB import")
    results, comparisons, baselines, api_evidence = [], [], [], {}
    d2d_results, d2d_comparisons = [], []
    if not problems:
        for role, executable in inputs:
            result = run(role, executable.resolve(), run_root)
            results.append(result)
            if result["exitCode"] or not result["verdicts"] or not result["verdicts"][-1].startswith("RESULT=PASS"):
                problems.append(f"{role} did not exit0 with RESULT=PASS")
            counts = result["nativeControlCalls"] if role == "native" else result["calls"]
            for name in APIS:
                if counts.get(name, 0) <= 0:
                    problems.append(f"{role} did not actually invoke/control {name}")
        by_role = {item["role"]: item for item in results}
        buffers = {role: actual_buffers(Path(item["pixels"])) for role, item in by_role.items()}
        original_names = sorted(buffers["oracle"])
        if not original_names or buffers["oracle"].keys() != buffers["rebuilt"].keys():
            problems.append("original/rebuilt complete-buffer checkpoint sets differ or are empty")
        if by_role["oracle"]["calls"] != by_role["rebuilt"]["calls"]:
            problems.append("original/rebuilt per-export actual call counts differ")
        for role, items in buffers.items():
            groups: dict[str, set[str]] = {}
            for filename, path in sorted(items.items()):
                case, stage = filename[:-5].rsplit(".", 1)
                groups.setdefault(case, set()).add(stage)
                if stage == "baseline":
                    ok = path.read_bytes() == BACKGROUND
                    baselines.append(dict(role=role, file=str(path), all4096GrayBGRA=ok))
                    if not ok:
                        problems.append(f"{role}/{filename}: baseline is not complete prescribed gray BGRA")
                reference = path.with_name(filename[:-5] + ".native.bgra")
                if not reference.is_file():
                    problems.append(f"{role}/{filename}: missing complete native reference")
                else:
                    comparison = byte_comparison(path, reference)
                    comparison.update(kind="in-process-native-reference", role=role, checkpoint=filename)
                    comparisons.append(comparison)
                if case.startswith("basic-") and stage in {"draw", "gdi-flush", "destroy"}:
                    if path.read_bytes() != basic_expected(case):
                        problems.append(f"{role}/{filename}: independent literal full basic pixels differ")
            for case, stages in groups.items():
                if not {"baseline", "draw", "gdi-flush", "destroy"} <= stages:
                    problems.append(f"{role}/{case}: missing one of the four required stages")
                for stage in ("gdi-flush", "destroy"):
                    left, right = items.get(case + ".draw.bgra"), items.get(case + "." + stage + ".bgra")
                    if left and right and left.read_bytes() != right.read_bytes():
                        problems.append(f"{role}/{case}: full pixels changed from draw to {stage}")
        for filename in original_names:
            for role in ("rebuilt", "native", "package"):
                if role not in buffers or filename not in buffers[role]:
                    continue
                comparison = byte_comparison(buffers["oracle"][filename], buffers[role][filename])
                comparison.update(kind="isolated-original-" + role, checkpoint=filename)
                comparisons.append(comparison)
        if args.package_smoke and buffers["package"].keys() != buffers["rebuilt"].keys():
            problems.append("scoped/package full-buffer checkpoint sets differ")
        if not buffers["native"] or not buffers["native"].keys() <= buffers["oracle"].keys():
            problems.append("independent native checkpoint set is empty or lacks corresponding oracle rows")
        for name in APIS:
            api_evidence[name] = dict(originalCalls=by_role["oracle"]["calls"].get(name, 0),
                                     rebuiltCalls=by_role["rebuilt"]["calls"].get(name, 0),
                                     nativeControlCalls=by_role["native"]["nativeControlCalls"].get(name, 0),
                                     relatedCheckpoints=related(name, original_names),
                                     originalStdout=by_role["oracle"]["stdout"], rebuiltStdout=by_role["rebuilt"]["stdout"])
        for mode, flags in (("no-startup", ("--d2d-probe",)),
                            ("caller-startup", ("--d2d-probe", "--caller-gdiplus"))):
            mode_results = {}
            for role, executable in inputs:
                if role == "native":
                    continue
                result = run(f"d2d-{mode}-{role}", executable.resolve(), run_root, flags)
                d2d_results.append(result)
                mode_results[role] = result
                if result["exitCode"] or not result["verdicts"] or not result["verdicts"][-1].startswith("RESULT=PASS"):
                    problems.append(f"D2D {mode}/{role} did not exit0 with RESULT=PASS")
            for stage in ("baseline", "draw", "gdi-flush", "destroy"):
                filename = "d2d." + stage + ".bgra"
                oracle_pixels = Path(mode_results["oracle"]["pixels"]) / filename
                for role in ("rebuilt", "package"):
                    if role not in mode_results:
                        continue
                    other = Path(mode_results[role]["pixels"]) / filename
                    comparison = byte_comparison(oracle_pixels, other)
                    comparison.update(kind=f"d2d-{mode}-original-{role}", checkpoint=filename)
                    d2d_comparisons.append(comparison)
                    if comparison["differingBytes"]:
                        problems.append(f"D2D {mode}/{role}/{stage} full pixels differ")
    different = [item for item in comparisons if item["differingBytes"]]
    if different:
        problems.append(f"{len(different)} complete-buffer comparisons have differing bytes")
    if sha256(original) != original_hash:
        problems.append("original changed during isolated execution")
    report = dict(schema="xcgui-draw-gdiplus-full-buffer-v1", createdUtc=datetime.now(timezone.utc).isoformat(),
                  originalDll=str(original), originalDllSha256=original_hash, expectedOriginalDllSha256=ORIGINAL_SHA256,
                  independentSequentialProcesses=True, results=results, apiEvidence=api_evidence,
                  d2dResults=d2d_results, d2dComparisons=d2d_comparisons,
                  baselines=baselines, comparisons=comparisons, fullBufferComparisons=len(comparisons),
                  bytesCompared=sum(item["bytesCompared"] for item in comparisons),
                  differingComparisons=len(different), problems=problems)
    text = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    (run_root / "comparison.json").write_text(text, encoding="utf-8")
    report_path = root / "comparison.json"
    report_path.write_text(text, encoding="utf-8")
    if problems:
        for problem in problems:
            print("FAIL " + problem, file=sys.stderr)
        print("Evidence: " + str(report_path), file=sys.stderr)
        return 1
    print(f"PASS isolated GDI+ 17 exports: {len(comparisons)} full-buffer comparisons, "
          f"{report['bytesCompared']} bytes, 0 differences; D2D focused comparisons={len(d2d_comparisons)}; "
          f"actual per-export calls; evidence {report_path}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL GDI+ full-buffer comparison: {error}", file=sys.stderr)
        raise SystemExit(1)
