"""Independent offline validator. Reads the installed source, never loads a font."""
import argparse
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parent.parent


def read_sfnt(path):
    data = path.read_bytes()
    count = int.from_bytes(data[4:6], 'big')
    tables = {}
    for n in range(count):
        tag, declared, start, size = struct.unpack_from('>4sIII', data, 12 + 16 * n)
        payload = data[start:start + size]
        assert len(payload) == size and tag not in tables
        checksum_payload = bytearray(payload)
        if tag == b'head':
            checksum_payload[8:12] = b'\0' * 4
        checksum_payload.extend(b'\0' * (-len(checksum_payload) % 4))
        actual = sum(int.from_bytes(checksum_payload[i:i + 4], 'big') for i in range(0, len(checksum_payload), 4)) & 0xffffffff
        assert actual == declared, (tag, hex(actual), hex(declared))
        tables[tag] = payload
    return data, tables


def glyphs(tables):
    cmap = tables[b'cmap']
    result = []
    for n in range(int.from_bytes(cmap[2:4], 'big')):
        platform, encoding, offset = struct.unpack_from('>HHI', cmap, 4 + 8 * n)
        if platform not in (0, 3):
            continue
        sub = cmap[offset:]
        fmt = int.from_bytes(sub[:2], 'big')
        found = {}
        for char in 'ABCDWiMl':
            cp = ord(char)
            if fmt == 4:
                segments = int.from_bytes(sub[6:8], 'big') // 2
                for index in range(segments):
                    end = int.from_bytes(sub[14 + 2 * index:16 + 2 * index], 'big')
                    first = int.from_bytes(sub[16 + 2 * segments + 2 * index:18 + 2 * segments + 2 * index], 'big')
                    if first <= cp <= end:
                        delta = int.from_bytes(sub[16 + 4 * segments + 2 * index:18 + 4 * segments + 2 * index], 'big')
                        at = 16 + 6 * segments + 2 * index
                        relative = int.from_bytes(sub[at:at + 2], 'big')
                        if relative:
                            at += relative + 2 * (cp - first)
                            gid = int.from_bytes(sub[at:at + 2], 'big')
                            found[char] = (gid + delta) & 0xffff if gid else 0
                        else:
                            found[char] = (cp + delta) & 0xffff
                        break
            elif fmt == 12:
                for index in range(int.from_bytes(sub[12:16], 'big')):
                    first, last, gid = struct.unpack_from('>III', sub, 16 + 12 * index)
                    if first <= cp <= last:
                        found[char] = gid + cp - first
                        break
            else:
                raise AssertionError((platform, encoding, fmt))
        assert len(found) == 8
        result.append(found)
    assert result and all(item == result[0] for item in result)
    return result[0]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--fixtures', type=Path, required=True)
    parser.add_argument('--receipt', type=Path, required=True)
    args = parser.parse_args()
    report = json.loads((args.fixtures / 'fixture.json').read_text(encoding='utf-8'))
    _, source = read_sfnt(Path(report['source']))
    data, private = read_sfnt(args.fixtures / 'private-witness.ttf')
    original_glyphs, private_glyphs = glyphs(source), glyphs(private)
    for char, target in zip('ABCD', 'WiMl'):
        assert private_glyphs[char] == original_glyphs[target]
        assert private_glyphs[char] != original_glyphs[char]
    for tag in (b'glyf', b'loca', b'hmtx', b'hhea', b'maxp'):
        assert source[tag] == private[tag]
    name = private[b'name']
    storage = int.from_bytes(name[4:6], 'big')
    for n in range(int.from_bytes(name[2:4], 'big')):
        platform, _, _, name_id, size, offset = struct.unpack_from('>6H', name, 6 + 12 * n)
        if name_id in (1, 4, 6, 16, 18, 21, 25):
            value = name[storage + offset:storage + offset + size].decode('utf-16-be' if platform in (0, 3) else 'mac_roman')
            assert value == 'XCPriv_20261207_A', (name_id, value)
    whole = data + b'\0' * (-len(data) % 4)
    assert sum(int.from_bytes(whole[i:i + 4], 'big') for i in range(0, len(whole), 4)) & 0xffffffff == 0xb1b0afba
    assert len(data) == report['output_bytes']
    result = dict(status='PASS', method='independent SFNT/name/cmap parsing; no native APIs',
                  family='XCPriv_20261207_A', glyphs=private_glyphs,
                  checks=['all SFNT table checksums', 'whole SFNT checksum', 'all Unicode cmap variants',
                          'family aliases', 'unchanged outlines and horizontal metrics', 'ABCD maps to WiMl'])
    args.receipt.parent.mkdir(parents=True, exist_ok=True)
    args.receipt.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result, ensure_ascii=False))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
