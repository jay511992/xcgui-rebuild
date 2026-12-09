"""Shared input inventory and short evidence paths; importing runs no native code."""
from pathlib import Path

BACKENDS = ('gdi', 'dwrite')
BACKEND_DIRS = {'gdi': 'g', 'dwrite': 'd'}
PROBES = {'dynamic': 'fpd.exe', 'original': 'fpo.exe', 'linked': 'fpl.exe'}
PUBLIC_PROBES = {'dynamic': 'fpd.exe', 'linked': 'fpl.exe'}
FIXTURES = ('private-witness.ttf', 'bad-font.bin', 'truncated-font.ttf', 'fixture.json')
ORDER_TEXT_LENGTHS = {'short': 11, 'words': 3000, 'unbroken': 2400}
ORDER_FLAGS = (('reset', 0), ('nowrap', 0x2a), ('trim', 0x8005))
CLONE_LIFETIMES = ('clone-source-first', 'clone-copy-first')
CLONE_CANVASES = ('source.bgra', 'clone-before.bgra', 'clone-after.bgra', 'source-after.bgra')


def format_order_inputs():
    return [dict(lifetime=f'order-{primer}-{target}-{mode}', primer=primer, target=target,
                 flags=flags, width=37 if primer == 'rectangle' else 10000)
            for primer in ('aligned', 'rectangle') for target in ('plain', 'show')
            for mode, flags in ORDER_FLAGS]


def format_order_input(lifetime):
    for row in format_order_inputs():
        if row['lifetime'] == lifetime:
            return row
    if lifetime.startswith('order-'):
        raise ValueError('unknown format-order input: ' + lifetime)
    return None


def scene_cases():
    return [dict(id=f'{backend}.{source}.scene{dpi}', backend=backend, source=source,
                 lifetime=f'scene{dpi}', size=12, style=0, number=number)
            for backend in BACKENDS
            for number, (source, dpi) in enumerate(
                (source, dpi) for source in ('file', 'memory', 'res-int') for dpi in (96, 144))]


def contract_cases():
    rows = []
    for backend in BACKENDS:
        inputs = [(source, 'destroy', 12, 0) for source in (
            'file', 'memory', 'res-int', 'res-string', 'res-null', 'res-high-id',
            'missing', 'bad-file', 'bad-memory', 'truncated-memory', 'empty-memory', 'res-missing', 'res-bad')]
        inputs += [(source, lifetime, 12, 0) for source in ('file', 'memory', 'res-int')
                   for lifetime in ('release', 'auto-disabled', 'after-xexit', 'exit-live', 'unload-live')]
        inputs += [(source, 'destroy', size, style) for source in ('file', 'memory', 'res-int')
                   for size, style in ((0, 0), (-12, 0), (19, 1), (19, 2), (19, 3), (12, 4), (12, 8))]
        if backend == 'dwrite':
            inputs += [(source, 'copied-input', 12, 0) for source in ('memory', 'res-int')]
        inputs += [(source, row['lifetime'], 12, 0) for source in ('file', 'memory', 'res-int')
                   for row in format_order_inputs()]
        inputs += [(source, lifetime, 12, 0) for source in ('file', 'memory', 'res-int')
                   for lifetime in CLONE_LIFETIMES]
        for number, (source, lifetime, size, style) in enumerate(inputs):
            rows.append(dict(id=f'{backend}.{source}.{lifetime}.{size}.{style}', backend=backend,
                             source=source, lifetime=lifetime, size=size, style=style, number=number))
    return rows


def case_output(root: Path, case: dict, side: str) -> Path:
    """Suite names stay in receipts instead of the executable/output path."""
    return root / BACKEND_DIRS[case['backend']] / str(case['number']) / side


def collection_cases():
    return [dict(number=number, mode=mode, source=source, level=level, order=order)
            for number, (mode, source, level, order) in enumerate(
                (mode, source, level, order) for mode in ('thread', 'hook')
                for source in ('file', 'memory') for level in range(4)
                for order in ('safe', 'original-order'))]
