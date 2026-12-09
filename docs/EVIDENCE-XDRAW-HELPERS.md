# XDraw coordinate helpers and color-fill evidence

Status: accepted on 2026-12-03. Independent Task5 review PASS; final public Release
46/46 steps and CTest 41/41 passed. Formal218/2006, remaining1788, oracle196.
All four W01 entries are accepted. See [public acceptance](VERIFICATION-218.md).

The coordinate-helper sections below preserve their accepted216 evidence and earlier
candidate history. Evidence: [Task4](../.scratch/repair-20261202/task-4/task-4-report.md)
and [Task5](../.scratch/repair-20261203/task5/task-5-report.md).

## Original evidence and accurate ABI

Approved original `XCGUI.dll` version2026.4.13.0, SHA256
`fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d`.
SDK declarations (unchanged in the public header):

```cpp
void WINAPI XDraw_ConvRect(HDRAW hDraw, const RECT* pRect);
void WINAPI XDraw_ConvXY(HDRAW hDraw, int x, int y);
```

The exact original named ordinals are487 and488, export RVAs0x78D40 and0x78E10.
The saved original recovered code and fresh `dumpbin /DISASM:NOBYTES /RANGE`
instruction evidence were read **before** implementing either function:

| Original code | Proven behavior |
| --- | --- |
|0x78D40 → sub_18006FE20 at0x6FE20|Pass caller RECT backing, despite SDK const pointer.|
|0x6FE3F..0x6FE53|Read offset DWORDs at draw+0x50/+0x54 and SUB directly into RECT left/right/top/bottom.|
|0x78E10 → sub_180070630 at0x70630|Store input XY by value in stack locals; LEA `[rsp+0x38]` / `[rsp+0x40]` at0x78EC9/0x78ECE passes only local addresses.|
|0x70647..0x7064F|Subtract X/Y offsets from those local DWORDs; no public output pointer.|
|Both helpers' draw+0x5C branch|96.0 path is integer subtraction; separate non96 paint-origin/scale/rounding branches remain W06.|

Logs: `evidence/rect-helper-disassembly.log`, `xy-helper-disassembly.log`,
`helper-exports-disassembly.log`, and the four preserved recovered `.cpp` copies
inside task4. MSVC low32-bit offset subtraction reuses the existing
`SubtractOffset` under `g_draw_mutex` after `ResolveDraw`. No new object state,
product ABI, output pointer or invented return value. ConvXY constructs and
converts only local XY; optimizing away its unobservable local arithmetic is
consistent with this void/by-value contract. RECT backing supplied to the API
must be writable; tests never mutate an actually const C++ object.

## TDD and observed public behavior

The standalone C++17 probe used installed VS CMake3.31.6-msvc6, MSVC19.44.35227
and Windows SDK10.0.26100.0. `/W4 /WX` helper targets compile against the existing
public header. An initial test-only WORD fixture narrowing error was corrected
before the actual RED; it was not claimed as a missing-feature RED.

1. Hash-gated original passed10 literal fixtures before production code existed:
   `{12,16,28,30}` at offset`{3,4}` becomes`{9,12,25,26}`; zero, negative, mixed,
   INT32 coordinate/offset extremes, inverted and degenerate rectangles match
   independently hand-derived expected values. Both64-bit guards stay intact.
2. Normal target linking the actual Task3 sparse214 rebuilt LIB failed with
   exactly two missing symbols: `__imp_XDraw_ConvRect` and `__imp_XDraw_ConvXY`
   (`LNK2019`, `LNK1120:2`). See `evidence/normal-actual214-red.stdout.log`.
3. Only then were the two functions added to the staged full TU. Isolated copied
   project Release produced a matching rebuilt DLL/LIB and normal/original
   helper EXEs. Original has no rebuilt import; normal has no original import.
4. Final focused compare passed13 observations,63 complete artifacts and377952
   byte comparisons,0 differences. Each side actually invoked each API10 times.
   See [comparison](../.scratch/repair-20261202/task-4/evidence/coords-final/comparison.json).
5. Every helper call checks full16384-byte BGRA preservation, offset, borrowed
   HDC/DC selections/modes/origins/current position, canvas/GDI/process handle
   counts. The caller really owns a physical64×64 top-down32bpp DIB and HDC;
   native row markers verify physical orientation. It draws after Destroy,
   withdraws/deletes its own DIB, and deletes its own DC. All63 artifacts include
   both RECT/XY guards/backing before/after and all full pixels.
6. Rebuilt-only null/invalid/wrong-type handle and null RECT safety is separate
   from the original equivalence counts. Original fatal invalid paths untested.

The comparison tool independently verifies expected artifact sets, complete
background buffers, guard widths/values, unchanged XY backing, exact observation
and call counts. Real pixel/guard/RECT-value/XY-value corruptions were detected;
wrong original hash exited1 before spawning either probe.

## Focused regressions and integration limits

| Verification on staged DLL | Result |
| --- | --- |
|Exact sparse PE layout|216 names, base36, max1970,1935 slots,1719 zero unnamed holes; no forwarders/original imports/delay imports.|
|Dynamic name/original-ordinal lookup|216 checked,0 missing/mismatches/foreign addresses; actual unload; original absent.|
|Existing GDI+ full-buffer/native-state smoke|17141 checks,0 failures,796 snapshots.|
|Existing window-DPI smoke|884 checks,0 failures.|
|Existing GDI+ real unload smoke|537 checks,0 failures,nine actual load/unload cycles.|
|Task3 fixture-growth compatibility|Focused RED2/4, then GREEN4/4 after214→216 and1721→1719 fixture updates.|
|Unmodified strict full2006 gate|Expected exit1:216/2006 names,1935/2006 slots,1790 missing,0 extra,0 implemented ordinal mismatches. Copied still-public behavior ledger remains1792 pending.|

Integrated public build.ps1, full CTest, ABI/PE/preservation, repaired GDI
resource assertions and actual dist helper smoke passed. Both coordinate APIs
are included in formal216 and oracle194; remaining1790.

Non96 **paint canvas** creation/state remains unimplemented and unverified in
W06. Window manual DPI tests do not establish non96 canvas coverage. Full2006,
36 shared-address groups, original fatal invalid inputs and other Windows
versions remain outside the proven scope.

## Notification fixture and resource-count contract

The integrated helper test also reproduced the GDI+ startup race: a real
background palette and window DC disappeared after the first baseline,
changing GDI7 to5 and failing exactly two resource assertions. The test now
owns a separate GDI+ token and completes NotificationHook synchronously before
XInitXCGUI. The library retains its independent token. After window destruction
and XExitXCGUI, the fixture unhooks and shuts down its own token.

All21 resource checks still require exact equality. Controlled GREEN and the
public package pass130 rebuilt checks; the original passes123. Guards, literal
boundaries, call counts and complete artifacts remain unchanged. These checks
measure helper operations after notification initialization. The fixture does
not alone establish first/last-token cold startup or shutdown; existing core,
GDI+ and actual unload tests retain their default startup path.

[Causal regression](../.scratch/repair-20261203/task4-gdi-fix/report.md) ·
[Independent incremental review](../.scratch/repair-20261203/task4-gdi-review/review.md)

## Real-environment acceptance checklist

- [x] Real live Windows HWND, caller HDC and physical64×64 DIB exercised.
- [x] Exact SDK void signatures; original487/488 resolved and actually called.
- [x] Guarded backing, literal boundary values, full pixels/state/counts and
      caller cleanup pass original/rebuilt in isolated processes.
- [x] Focused old GDI+/DPI/nine-cycle unload smoke passes on staged DLL.
- [x] Two-function diff integrated with the reviewed GDI repair.
- [x] Public Release/CTest/ABI/PE/preservation and repaired GDI resource checks
      pass on final source and matching packaged import LIB.
- [x] Actual dist helper coords smoke passes;216/1790/194 ledger published.
- [ ] W06 proves real non96 paint branches before final full2006 acceptance.

## Color fills preserve the supplied color and the resulting brush

The unchanged SDK signatures are `void WINAPI XDraw_FillRectColor(HDRAW,
const RECT*, COLORREF)` and `void WINAPI XDraw_FillRectColorF(HDRAW,
const RECTF*, COLORREF)`, at original ordinals539/540 and RVAs0x7A140/0x7A260.
The approved original SHA256 above was checked before disassembly and before
each isolated original load. Fresh instruction bytes are saved under
`.scratch/repair-20261203/task5/static/`.

| Instruction address and bytes | Contract |
| --- | --- |
|0x18007A156 / 0x18007A276: `41 8B F0`|Save third parameter R8D in ESI.|
|0x18007A20F / 0x18007A32F: `44 8B C6`|Restore the exact color to R8D.|
|0x18007A244: `E8 57 6D FF FF`; 0x18007A360: `E8 3B 6C FF FF`|Both entries call0x180070FA0 after copying RECT/RECTF to local double bounds.|
|0x180070FC7: `0F 87 9B 01 00 00`; 0x180070FD7: `0F 87 8B 01 00 00`|Reversed bounds return before color mutation; equal edges proceed.|
|0x180071115: `E8 D6 16 01 00`|Call0x1800827F0 on the persistent brush.|
|0x180082804: `41 80 F8 FF`; 0x18008280B: `B9 FE 00 00 00`; 0x180082810: `0F 44 C1`|When window transparency is enabled, alpha255 becomes254.|
|0x180082831..0x180082865|Reorder RGBA COLORREF into ARGB and call GdipSetSolidFillColor.|
|0x18007113C: `FF 15 F6 DC 1F 00`|GdipFillRectangle uses unshifted float x/y and double-derived width/height. No ordinary FillRect `-0.5f` adjustment.|

Both entry implementations use the existing canvas mutex, `ReadBounds`, shared
internal `SetBrushColor` and `DrawPrimitive`. Reversed bounds preserve the old
brush. Zero-width/height and alpha0 calls still replace it. Subsequent ordinary
FillRect observes that persistent color, including alpha254 after disabling
window transparency. No locked public entry calls another public entry.

## Color-fill RED and focused real-package GREEN

The original passed the new `--case fill-color` contract before function bodies
were written. Linking that same normal test against the actual accepted216 LIB
then failed with exactly the two missing imports, LNK2019 and LNK1120:2.
See `original-contract-final.*.log`, `actual216-red.stdout.log` and
`red-verdict.json` in Task5.

Each API executes13 calls on a real64×64 gray caller DIB: alpha255/128/0 red,
positive offset, transparency255/128, asymmetric RGB channels, reversed X/Y,
zero width/height and quarter/three-quarter coordinates. Full RECT/RECTF bytes
and adjacent64-bit guards remain unchanged. Saved baseline, immediate draw,
GdiFlush, subsequent-brush and destroy buffers establish the complete sequence.
Literal expected gray-background interiors are `{0,0,255,255}` for opaque red,
`{64,64,192,255}` for alpha128 and `{1,1,255,255}` after the255→254 rule.
The latter is the observed GDI+ blend, including its rounding.

Offset`{3,4}` paints224 pixels in`[9,25)×[12,26)`. Both positive fractional RECTF
variants paint`[13,29)×[17,31)`; this distinguishes color fill from ordinary
FillRect's half-pixel shift. Reversed inputs leave a preexisting green brush;
zero edges paint nothing but leave red for the next FillRect. The comparator
checks literal full buffers, inputs, guards, artifact inventory, actual call
counts, ABI records and live module isolation before cross-process equality.

The accepted synchronous notification setup is retained once per process.
Original discovery additionally observed one lazily retained GDI object at the
first raster fill (GDI5→6, canvas/process counts unchanged). A direct native
GdipFillRectangle fixture reproduces that initialization before measurement;
it deletes its Graphics/brush and creates no additional startup token. All26
color-canvas calls and destruction resource assertions then require exact
equality. `original-diagnostic.stderr.log` and `FIXTURE|native-first-fill` record
this boundary. Existing tests exercise default startup and nine real unloads,
with repeat-cycle resource checks based on the end of cycle0. They do not
measure the first-raster object's identity, final release, or return to
the absolute pre-initialization resource baseline after the last token.
Those boundaries need separate evidence if a future acceptance requires
a complete cold-start-to-final-shutdown resource guarantee.

The scratch `package/` contains the matching candidate DLL/LIB and actual EXEs.
Every focused smoke ran against that copied package:

| Check | Verified result |
| --- | --- |
|Color-fill isolated original/rebuilt|26 fixtures,414 checks per side; each API13 calls;29 observations;182 artifacts;2,131,584 bytes;0 differences.|
|Unchanged coords contract|13 observations;63 artifacts;377,952 bytes;0 differences; each helper10 calls.|
|Existing GDI+ / real unload|17,141 checks/796 snapshots;537 checks/nine unload cycles;0 failures.|
|Existing GDI / canvas core|6,734 checks and13 checks;0 failures.|
|Exact name/ordinal package load|218 checked;0 missing/mismatches/foreign targets; no original loaded; real unload passes.|
|PE and direct218 fixtures|218 names, base36,1935 slots,1717 zero holes; four command-line fixture tests pass.|

### Task5 real-environment acceptance checklist

- [x] Real Windows HWND/HDC/DIB, three-argument ABI539/540 and literal pixels.
- [x] Persistent brush, transparency, offset, fractional/reversed/zero bounds,
      full input guards, complete buffers and caller cleanup.
- [x] Actual216 missing-import RED followed by candidate218 focused package GREEN.
- [x] Existing coords, GDI+, GDI, core and real unload/ordinal regression paths.
- [x] Final public build/CTest/ABI/preservation and actual dist smoke passed;
      formal218/oracle196/remaining1788 published in [VERIFICATION-218](VERIFICATION-218.md).
- [ ] Non96 paint remains W06; these caller-HDC DPI96 results do not establish it.
