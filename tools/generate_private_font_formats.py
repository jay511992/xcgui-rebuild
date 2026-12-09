"""Legal SFNT and TTC inputs for the private-memory boundary, using local fonts."""
import argparse
import json
import os
from pathlib import Path
import struct

def collection(font, version):
    # TTC table offsets are absolute from the collection, not face-relative.
    header=20+(12 if version==0x20000 else 0)
    count=struct.unpack_from('>H',font,4)[0]
    result=bytearray(struct.pack('>5I',0x74746366,version,2,header,header+len(font)))
    if version==0x20000: result.extend(bytes(12)) # no optional DSIG
    for base in (header,header+len(font)):
        face=bytearray(font)
        for i in range(count):
            entry=12+16*i
            offset=struct.unpack_from('>I',font,entry+8)[0]
            struct.pack_into('>I',face,entry+8,base+offset)
            if font[entry:entry+4]==b'head': face[offset+8:offset+12]=bytes(4)
        result.extend(face)
    return bytes(result)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--witness',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    font=a.witness.read_bytes()
    inputs=[('sfnt.ttf',font,str(a.witness)),('ttc1.ttc',collection(font,0x10000),'generated TTC v1, two faces'),
            ('ttc2.ttc',collection(font,0x20000),'generated TTC v2, two faces, null DSIG')]
    fonts = Path(os.environ['SystemRoot']) / 'Fonts'
    installed=[path for path in fonts.glob('*.otf') if path.read_bytes()[:4]==b'OTTO']
    if installed: inputs.append(('cff.otf',installed[0].read_bytes(),str(installed[0])))
    rows=[];rc='#pragma code_page(65001)\n#include <windows.h>\n'
    for index,(name,data,source) in enumerate(inputs):
        path=a.output/name;path.write_bytes(data)
        rows.append(dict(id=301+index,name=name,source=source,bytes=len(data),tag=data[:4].hex()))
        rc+=f'{301+index} RCDATA "{path.resolve().as_posix()}"\n'
    bad=a.output/'bad.bin';bad.write_bytes(b'XC_PRIVATE_FONT_BAD\0\xff\0')
    rc+=f'399 RCDATA "{bad.resolve().as_posix()}"\n'
    (a.output/'fixture.rc').write_text(rc,encoding='utf-8')
    (a.output/'formats.json').write_text(json.dumps(dict(formats=rows,cff_available=bool(installed)),ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(dict(formats=rows,cff_available=bool(installed)),ensure_ascii=False))
    return 0
if __name__=='__main__':raise SystemExit(main())
