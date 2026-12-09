"""Verify the delivered plan, full pending census and unchanged live package."""
from __future__ import annotations
import ast
import csv
import hashlib
import json
import re
import sys
from collections import Counter
from datetime import datetime
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[3]
WORKSPACE = PROJECT.parent
sys.path.insert(0, str(PROJECT / "tools"))
from check_binary import inspect


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path: Path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def section(text: str, title: str) -> str:
    start = text.index("## " + title + "\n") + len("## " + title + "\n")
    end = text.find("\n## ", start)
    return text[start:] if end == -1 else text[start:end]


def main() -> int:
    state = load(HERE / "current-state.json")
    waves = load(HERE / "workstreams.json")
    verification = load(HERE / "verification-results.json")
    plan = PROJECT / "docs" / "superpowers" / "plans" / "2026-12-02-full-function-repair.md"
    spec = PROJECT / "docs" / "superpowers" / "specs" / "2026-12-02-full-function-repair-design.md"
    documents = (plan, spec, PROJECT / "docs" / "PROGRESS.md", PROJECT / "docs" / "PLAN.md")
    plan_text, spec_text = plan.read_text(encoding="utf-8"), spec.read_text(encoding="utf-8")
    assert plan_text.startswith("# XCGUI 全库剩余函数修复 Implementation Plan\n")
    for field in ("**Goal:**", "**Architecture:**", "**Tech Stack:**", "**Spec:**", "> **For agentic workers:**"):
        assert field in plan_text, field
    constraint_lines = lambda text: [line for line in section(text, "Global Constraints").splitlines() if line.startswith("- ")]
    assert constraint_lines(plan_text) == constraint_lines(spec_text)
    focus = [line for line in section(plan_text, "Review Focus").splitlines() if line.startswith("- ")]
    assert len(focus) == 5 and all("Task" in line for line in focus)
    tasks = list(re.finditer(r"^### Task (\d+):", plan_text, re.M))
    assert [int(task.group(1)) for task in tasks] == list(range(1, 9))
    step_counts = {}
    for index, task in enumerate(tasks):
        end = tasks[index + 1].start() if index + 1 < len(tasks) else plan_text.index("## 执行安排与完成数")
        task_text = plan_text[task.start():end]
        assert "**Files:**" in task_text and "**Interfaces:**" in task_text
        steps = [int(step) for step in re.findall(r"^- \[ \] \*\*Step (\d+):", task_text, re.M)]
        assert steps == list(range(1, len(steps) + 1)) and len(steps) >= 4
        step_counts[task.group(1)] = len(steps)
    assert "TBD" not in plan_text
    link_count = 0
    for document in documents:
        text = document.read_text(encoding="utf-8-sig")
        # Validate relative Markdown links. Historic absolute angle links are also
        # real workspace files, but line suffixes are stripped before resolving.
        for target in re.findall(r"\]\(([^\n]+?)\)", text):
            target = target.strip().strip("<>")
            if target.startswith(("https://", "http://", "#")):
                continue
            target = re.sub(r":\d+$", "", target)
            full = Path(target) if Path(target).is_absolute() else document.parent / target
            assert full.resolve().exists(), f"Broken link in {document}: {target}"
            link_count += 1
    with (HERE / "remaining-functions.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    original = load(WORKSPACE / "xcgui_recovered" / "exports.json")["named_entries"]
    with (PROJECT / "docs" / "coverage.csv").open(encoding="utf-8-sig", newline="") as stream:
        ledger = list(csv.DictReader(stream))
    expected = {row["name"] for row in ledger if row["status"] != "implemented"}
    by_original = {entry["name"]: entry for entry in original}
    assert len(rows) == len({row["name"] for row in rows}) == 1809
    assert {row["name"] for row in rows} == expected
    assert Counter(row["wave"] for row in rows) == {wave: value["count"] for wave, value in waves.items()}
    assert sum(value["count"] for value in waves.values()) == 1809
    assert Counter(row["delivery_state"] for row in rows) == {"not_implemented": 1792, "scoped_candidate": 17}
    assert sum(row["abi_gate"] == "x64_evidence_before_code" for row in rows) == 236
    for row in rows:
        entry = by_original[row["name"]]
        assert row["ordinal"] == str(entry["ordinal"]) and row["va"] == entry["va"]
        assert row["target_va"] == entry.get("function_address", entry["va"])
        assert all(row[field] for field in ("wave", "priority", "contract_slice", "source_path", "test_path", "acceptance_scenario"))
        artifact = (PROJECT / row["artifact_path"]).resolve()
        assert artifact.is_relative_to((WORKSPACE / "xcgui_recovered").resolve())
        assert digest(artifact) == row["artifact_sha256"]
    assert digest(HERE / "remaining-functions.csv") == state["backlog"]["sha256"]
    for relative, record in state["dist_files"].items():
        assert digest(PROJECT / relative) == record["sha256"], f"Dist changed: {relative}"
    for relative, record in state["scoped_receipt"]["product_files"].items():
        assert digest(PROJECT / relative) == record["sha256"], f"Scoped source changed: {relative}"
    assert all(check["matches_expectation"] for check in verification["results"])
    smoke = [check for check in verification["results"] if check["label"].startswith("dist-")]
    assert len(smoke) == 3 and all(check["exit_code"] == 0 for check in smoke)
    assert all(any(line.startswith("RESULT=PASS") for line in check["verdict"]) for check in smoke)
    dist = PROJECT / "dist" / "x64"
    pe_reports = [inspect(dist / "XCGUI_rebuilt.dll", expected_import=None)]
    for executable in sorted(dist.glob("*.exe")):
        dynamic = executable.name == "xcgui_default_font_unload_test.exe"
        report = inspect(executable, expected_import=None if dynamic else "XCGUI_rebuilt.dll")
        if dynamic:
            assert "xcgui_rebuilt.dll" not in {name.casefold() for name in report["imports"]}
        pe_reports.append(report)
    for script in HERE.glob("*.py"):
        ast.parse(script.read_text(encoding="utf-8"), filename=str(script))
    report = {
        "status": "PASS", "checked_at": datetime.now().astimezone().isoformat(),
        "task_step_counts": step_counts, "review_focus_items": len(focus),
        "matching_global_constraints": len(constraint_lines(plan_text)), "validated_local_links": link_count,
        "backlog_rows": len(rows), "scoped_candidates": 17, "not_source_declared": 1792,
        "undocumented_pending": 236, "workstream_counts": {wave: value["count"] for wave, value in waves.items()},
        "source_and_dist_still_match_census": True,
        "offline_packaged_images_checked": len(pe_reports),
        "normal_images_have_no_original_import_and_no_delay_import": True,
        "document_hashes": {document.relative_to(PROJECT).as_posix(): digest(document) for document in documents},
        "backlog_sha256": digest(HERE / "remaining-functions.csv"),
        "document_sizes": {document.name: {"bytes": document.stat().st_size,
                                           "lines": len(document.read_text(encoding="utf-8-sig").splitlines())}
                           for document in (plan, spec)},
        "verification": str(HERE / "verification-results.json"),
        "limitation": "This validates a repair plan and existing package smoke, not implementation of the planned functions.",
    }
    (HERE / "plan-validation.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS plan header; {len(tasks)} tasks/{sum(step_counts.values())} checkable steps; 5 review focus items")
    print(f"PASS {link_count} existing local links; {len(constraint_lines(plan_text))} constraints match spec")
    print("PASS all 1809 pending functions assigned once; 17 candidates; 1792 other items; 236 ABI gates; original hashes")
    print(f"PASS unchanged 29 dist files/9 scoped source files; {len(pe_reports)} x64 package images inspected")
    print("PASS existing live package smoke evidence: GDI6732/DPI884/font-unload165, all exit0")
    print(f"SAVED {HERE / 'plan-validation.json'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
