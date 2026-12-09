"""Original ordinal contract for a verified subset; zero holes are not APIs."""
from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path

API_ORDINALS = Path(__file__).with_name("api_ordinals.json")


@dataclass(frozen=True)
class ExportLayout:
    base: int
    slot_count: int
    ordinals: dict[str, int]
    empty_ordinals: tuple[int, ...]


def _validate_original(original_ordinals: dict[str, int]) -> None:
    if not original_ordinals:
        raise ValueError("original export table is empty")
    seen = set()
    for name, ordinal in original_ordinals.items():
        if not isinstance(name, str) or not name.strip():
            raise ValueError("original export name must be nonempty")
        if type(ordinal) is not int or not 1 <= ordinal <= 65535:
            raise ValueError(f"original ordinal is outside GetProcAddress range: {name}={ordinal!r}")
        if ordinal in seen:
            raise ValueError(f"duplicate original ordinal: {ordinal}")
        seen.add(ordinal)


def expected_subset_layout(original_ordinals: dict[str, int], implemented_names: set[str]) -> ExportLayout:
    _validate_original(original_ordinals)
    if not implemented_names:
        raise ValueError("implemented subset is empty")
    if any(not isinstance(name, str) or not name.strip() for name in implemented_names):
        raise ValueError("implemented export name must be nonempty")
    unknown = implemented_names - original_ordinals.keys()
    if unknown:
        raise ValueError(f"unknown implemented export names: {sorted(unknown)}")
    ordinals = {name: original_ordinals[name] for name in sorted(implemented_names)}
    occupied = set(ordinals.values())
    base, last = min(occupied), max(occupied)
    return ExportLayout(base, last - base + 1, ordinals,
                        tuple(ordinal for ordinal in range(base, last + 1) if ordinal not in occupied))


def load_original_ordinals(path: Path) -> dict[str, int]:
    """Read named_entries without allowing duplicate names to be overwritten."""
    try:
        entries = json.loads(path.read_text(encoding="utf-8-sig"))["named_entries"]
        if not isinstance(entries, list):
            raise ValueError("named_entries must be a list")
        original = {}
        for entry in entries:
            name, ordinal = entry["name"], entry["ordinal"]
            if not isinstance(name, str) or not name.strip():
                raise ValueError("original export name must be nonempty")
            if name in original:
                raise ValueError(f"duplicate original export name: {name}")
            original[name] = ordinal
        _validate_original(original)
        return original
    except (KeyError, TypeError) as error:
        raise ValueError(f"malformed original export metadata: {error}") from error
