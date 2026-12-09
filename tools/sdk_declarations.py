"""Recognize SDK C declarations for the Windows x64 reconstruction."""
import re


def declaration_pattern(macro: str) -> re.Pattern[str]:
    # The SDK omits WINAPI on three public declarations. On our x64 target
    # they use the same native calling convention; retain their real types.
    return re.compile(
        rf"^[ \t]*{re.escape(macro)}\s+(.+?)\s+(?:WINAPI\s+)?(\w+)\s*\((.*?)\)\s*;",
        re.MULTILINE,
    )
