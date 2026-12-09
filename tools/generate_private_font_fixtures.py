"""Build a local-only, uninstalled TrueType witness using the Python standard library.

Never invokes font APIs, installs a font, or modifies the source. The cmap witness
makes a system-font fallback observably different even if it selects Arial.
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import struct

PROJECT_ROOT = Path(__file__).resolve().parent.parent
FAMILY = 'XCPriv_20261207_A'
WITNESS = dict(zip('ABCD', 'WiMl'))


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from('>H', data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from('>I', data, offset)[0]


def checksum(data: bytes) -> int:
    padded = data + bytes((-len(data)) % 4)
    return sum(struct.unpack(f'>{len(padded) // 4}I', padded)) & 0xffffffff


def tables_from(data: bytes) -> dict[bytes, bytes]:
    if data[:4] != b'\x00\x01\x00\x00':
        raise ValueError('Expected standalone TrueType outlines, not TTC/CFF')
    result = {}
    for i in range(u16(data, 4)):
        tag, _, offset, size = struct.unpack_from('>4sIII', data, 12 + 16 * i)
        if offset + size > len(data) or tag in result:
            raise ValueError('Invalid or duplicate SFNT table')
        result[tag] = data[offset:offset + size]
    return result


def read_names(data: bytes) -> list[dict]:
    count, storage = u16(data, 2), u16(data, 4)
    result = []
    for i in range(count):
        platform, encoding, language, name_id, size, offset = struct.unpack_from('>6H', data, 6 + 12 * i)
        payload = data[storage + offset:storage + offset + size]
        codec = 'utf-16-be' if platform in (0, 3) else 'mac_roman'
        result.append(dict(platform=platform, encoding=encoding, language=language,
                           name_id=name_id, value=payload.decode(codec)))
    return result


def renamed_names(data: bytes) -> bytes:
    if u16(data, 0) != 0:
        raise ValueError('Fixture source must use a format-0 name table')
    replacement = {1: FAMILY, 2: 'Regular', 3: FAMILY + ':local-witness',
                   4: FAMILY, 6: FAMILY, 16: FAMILY, 17: 'Regular',
                   18: FAMILY, 21: FAMILY, 22: 'Regular', 25: FAMILY}
    names = read_names(data)
    records, strings = bytearray(), bytearray()
    for record in names:
        value = replacement.get(record['name_id'], record['value'])
        codec = 'utf-16-be' if record['platform'] in (0, 3) else 'mac_roman'
        encoded = value.encode(codec)
        records.extend(struct.pack('>6H', record['platform'], record['encoding'],
                                   record['language'], record['name_id'], len(encoded), len(strings)))
        strings.extend(encoded)
    return struct.pack('>3H', 0, len(names), 6 + len(records)) + records + strings


def decode_cmap4(data: bytes) -> dict[int, int]:
    count = u16(data, 6) // 2
    ends, starts, deltas, offsets = 14, 16 + 2 * count, 16 + 4 * count, 16 + 6 * count
    result = {}
    for i in range(count):
        start, end = u16(data, starts + 2 * i), u16(data, ends + 2 * i)
        delta, rel = u16(data, deltas + 2 * i), u16(data, offsets + 2 * i)
        for cp in range(start, min(end, 0xfffe) + 1):
            if rel:
                at = offsets + 2 * i + rel + 2 * (cp - start)
                gid = u16(data, at)
                gid = (gid + delta) & 0xffff if gid else 0
            else:
                gid = (cp + delta) & 0xffff
            if gid:
                result[cp] = gid
    return result


def decode_cmap12(data: bytes) -> dict[int, int]:
    result = {}
    for i in range(u32(data, 12)):
        start, end, glyph = struct.unpack_from('>3I', data, 16 + 12 * i)
        if end > 0x10ffff or start > end:
            raise ValueError('Invalid cmap-12 group')
        for cp in range(start, end + 1):
            result[cp] = glyph + cp - start
    return result


def cmap_groups(mapping: dict[int, int]) -> list[tuple[int, int, int]]:
    groups = []
    for cp, gid in sorted(mapping.items()):
        if groups and cp == groups[-1][1] + 1 and gid == groups[-1][2] + cp - groups[-1][0]:
            first, _, glyph = groups[-1]
            groups[-1] = (first, cp, glyph)
        else:
            groups.append((cp, cp, gid))
    return groups


def encode_cmap4(mapping: dict[int, int], language: int) -> bytes:
    groups = cmap_groups({cp: gid for cp, gid in mapping.items() if cp < 0xffff})
    groups.append((0xffff, 0xffff, 0))
    count = len(groups)
    power = 1 << (count.bit_length() - 1)
    size = 16 + 8 * count
    if size > 0xffff:
        raise ValueError('Fixture source cmap too large for delta-only format 4')
    header = struct.pack('>7H', 4, size, language, 2 * count, 2 * power,
                         power.bit_length() - 1, 2 * count - 2 * power)
    ends = struct.pack(f'>{count}H', *(end for _, end, _ in groups))
    starts = struct.pack(f'>{count}H', *(start for start, _, _ in groups))
    deltas = struct.pack(f'>{count}H', *((glyph - start) & 0xffff for start, _, glyph in groups))
    return header + ends + b'\0\0' + starts + deltas + bytes(2 * count)


def encode_cmap12(mapping: dict[int, int], language: int) -> bytes:
    groups = cmap_groups(mapping)
    return struct.pack('>HHIII', 12, 0, 16 + 12 * len(groups), language, len(groups)) + b''.join(
        struct.pack('>III', *group) for group in groups)


def rewrite_cmap(data: bytes) -> tuple[bytes, dict[int, int], dict[int, int]]:
    records, subtables = [], bytearray()
    first_before, first_after = None, None
    count = u16(data, 2)
    for i in range(count):
        platform, encoding, offset = struct.unpack_from('>HHI', data, 4 + 8 * i)
        fmt = u16(data, offset)
        size = u32(data, offset + 4) if fmt in (8, 10, 12, 13) else u16(data, offset + 2)
        sub = data[offset:offset + size]
        if fmt in (4, 12):
            mapping = decode_cmap4(sub) if fmt == 4 else decode_cmap12(sub)
            before = dict(mapping)
            for char, witness in WITNESS.items():
                if ord(char) not in mapping or ord(witness) not in mapping:
                    raise ValueError('Required witness glyph missing')
                mapping[ord(char)] = before[ord(witness)]
            sub = encode_cmap4(mapping, u16(sub, 4)) if fmt == 4 else encode_cmap12(mapping, u32(sub, 8))
            if platform in (0, 3) and first_before is None:
                first_before, first_after = before, mapping
        elif fmt not in (0, 6):
            raise ValueError(f'Unsupported cmap format {fmt}; do not silently leave a fallback path')
        elif platform in (0, 3):
            raise ValueError('Unsupported Unicode cmap variant')
        records.append(struct.pack('>HHI', platform, encoding, 4 + 8 * count + len(subtables)))
        subtables.extend(sub)
    if first_before is None:
        raise ValueError('No supported Unicode cmap')
    return struct.pack('>HH', 0, count) + b''.join(records) + subtables, first_before, first_after


def sfnt(tables: dict[bytes, bytes]) -> bytes:
    tables = dict(tables)
    head = bytearray(tables[b'head'])
    head[8:12] = bytes(4)
    tables[b'head'] = bytes(head)
    count = len(tables)
    power = 1 << (count.bit_length() - 1)
    output = bytearray(struct.pack('>IHHHH', 0x10000, count, 16 * power,
                                   power.bit_length() - 1, 16 * count - 16 * power))
    directory, body = bytearray(), bytearray()
    head_offset = None
    for tag, data in sorted(tables.items()):
        offset = 12 + 16 * count + len(body)
        directory.extend(struct.pack('>4sIII', tag, checksum(data), offset, len(data)))
        if tag == b'head':
            head_offset = offset
        body.extend(data)
        body.extend(bytes((-len(data)) % 4))
    output.extend(directory)
    output.extend(body)
    struct.pack_into('>I', output, head_offset + 8, (0xb1b0afba - checksum(output)) & 0xffffffff)
    return bytes(output)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    font_path = args.source if args.source is not None else Path(os.environ['SystemRoot']) / 'Fonts' / 'arial.ttf'
    source = font_path.resolve(strict=True)
    tables = tables_from(source.read_bytes())
    original = dict(tables)
    original_names = read_names(tables[b'name'])
    tables[b'name'] = renamed_names(tables[b'name'])
    tables[b'cmap'], before, after = rewrite_cmap(tables[b'cmap'])
    # A stale digital signature cannot describe a deliberately modified font.
    tables.pop(b'DSIG', None)
    result = sfnt(tables)
    parsed = tables_from(result)
    metrics_count = u16(parsed[b'hhea'], 34)
    def advance(gid: int) -> int:
        return u16(parsed[b'hmtx'], 4 * min(gid, metrics_count - 1))
    witness = [dict(character=char, source_character=target, original_glyph=before[ord(char)],
                    witness_glyph=after[ord(char)], original_advance=advance(before[ord(char)]),
                    witness_advance=advance(after[ord(char)])) for char, target in WITNESS.items()]
    assert sum(v['original_advance'] for v in witness) != sum(v['witness_advance'] for v in witness)
    assert checksum(result) == 0xb1b0afba
    for tag in (b'glyf', b'loca', b'hmtx', b'hhea', b'maxp'):
        assert parsed[tag] == original[tag], tag
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    destination = out / 'private-witness.ttf'
    destination.write_bytes(result)
    (out / 'bad-font.bin').write_bytes(b'XC_PRIVATE_FONT_BAD\0\xff\0')
    (out / 'truncated-font.ttf').write_bytes(result[:80])
    report = dict(status='OFFLINE_FIXTURE_READY', family=FAMILY, source=str(source),
                  output=str(destination), source_names=[n for n in original_names if n['name_id'] in (1, 2, 4, 6)],
                  output_bytes=len(result), units_per_em=u16(parsed[b'head'], 18), witness=witness,
                  original_ABCD_advance=sum(v['original_advance'] for v in witness),
                  private_ABCD_advance=sum(v['witness_advance'] for v in witness),
                  preserved_tables=['glyf', 'loca', 'hmtx', 'hhea', 'maxp'],
                  native_loaded=False, installed=False, sfnt_checksum='0xb1b0afba')
    (out / 'fixture.json').write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({k: report[k] for k in ('status', 'family', 'output_bytes', 'original_ABCD_advance', 'private_ABCD_advance')}, ensure_ascii=False))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
