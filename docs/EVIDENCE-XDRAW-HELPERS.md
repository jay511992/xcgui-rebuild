# XDraw coordinate helpers and color-fill evidence

All four helpers passed the 2026-12-03 [Release verification](VERIFICATION-218.md):
46 build and package steps and 41 CTest cases. That release covered 218 of 2,006
APIs, including 196 with separate comparison results.

## Coordinate conversion contract

```cpp
void WINAPI XDraw_ConvRect(HDRAW hDraw, const RECT* pRect);
void WINAPI XDraw_ConvXY(HDRAW hDraw, int x, int y);
```

The export ordinals are 487 and 488. At 96 DPI, conversion subtracts the canvas
offset using 32-bit arithmetic. `XDraw_ConvRect` writes the four edges in place,
so the caller must supply writable storage despite the declared `const RECT*`.
`XDraw_ConvXY` takes both coordinates by value and exposes no converted result.
The 96 DPI tests do not establish the non-96 DPI behavior.

## Conversion tests at 96 DPI

The C++17 test used MSVC 19.44.35227 and Windows SDK 10.0.26100.0, with `/W4 /WX`.

1. At offset `{3,4}`, `{12,16,28,30}` becomes `{9,12,25,26}`. The ten fixed inputs
   include zero, negative, and mixed values, 32-bit coordinate and offset extremes,
   and inverted and degenerate rectangles. Both 64-bit guards stay intact.
2. Thirteen observations and 63 artifacts matched across 377,952 compared bytes.
   Each process called each API ten times.
3. Every helper call checks full 16,384-byte BGRA preservation, offset, borrowed
   HDC/DC selections/modes/origins/current position, canvas/GDI/process handle
   counts. The caller really owns a physical64×64 top-down32bpp DIB and HDC;
   native row markers verify physical orientation. It draws after Destroy,
   withdraws/deletes its own DIB, and deletes its own DC. All63 artifacts include
   both RECT/XY guards/backing before/after and all full pixels.
4. This implementation also checks null, invalid, and wrong-type handles and a
   null rectangle. These cases are separate from the comparison results.

The comparison tool independently verifies expected artifact sets, complete
background buffers, guard widths/values, unchanged XY backing, exact observation
and call counts. It rejected deliberately altered pixels, guards, rectangles and
coordinate inputs.

## Focused regressions and integration limits

| Verification on staged 动态库 | Result |
| --- | --- |
|Exact sparse PE layout|216 names, base36, max1970,1935 slots,1719 zero unnamed holes; no forwarders/original imports/delay imports.|
|Dynamic name/export-ordinal lookup|216 checked,0 missing/mismatches/foreign addresses; actual unload; original absent.|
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
public package pass130 实现 checks; the original passes123. Guards, literal
boundaries, call counts and complete artifacts remain unchanged. These checks
measure helper operations after notification initialization. The fixture does
not alone establish first/last-token cold startup or shutdown; existing core,
GDI+ and actual unload tests retain their default startup path.

Causal regression ·
Independent incremental review

## Real-environment acceptance checklist

- [x] Real live Windows HWND, caller HDC and physical64×64 DIB exercised.
- [x] Exact SDK void signatures; original487/488 resolved and actually called.
- [x] Guarded backing, literal boundary values, full pixels/state/counts and
      caller cleanup pass original/实现 in isolated processes.
- [x] Focused old GDI+/DPI/nine-cycle unload smoke passes on staged 动态库.
- [x] Two-function diff integrated with the reviewed GDI repair.
- [x] Public Release/CTest/ABI/PE/preservation and repaired GDI resource checks
      pass on final source and matching packaged import LIB.
- [x] Actual dist helper coords smoke passes;216/1790/194 ledger published.
- [ ] W06 proves real non96 paint branches before final full2006 acceptance.

## Color fills preserve the supplied color and the resulting brush

`XDraw_FillRectColor(HDRAW, const RECT*, COLORREF)` and
`XDraw_FillRectColorF(HDRAW, const RECTF*, COLORREF)` return `void` and use
ordinals 539 and 540. Both preserve the input struct and pass the supplied color
to the persistent brush. Reversed bounds leave the brush unchanged; equal edges
still update it. Window transparency changes alpha 255 to 254. GDI+ receives
unshifted bounds, without the ordinary FillRect half-pixel adjustment.

Both entry implementations use the existing canvas mutex, `ReadBounds`, shared
internal `SetBrushColor` and `DrawPrimitive`. Reversed bounds preserve the old
brush. Zero-width/height and alpha0 calls still replace it. Subsequent ordinary
FillRect observes that persistent color, including alpha254 after disabling
window transparency. No locked public entry calls another public entry.

## Color-fill tests on the assembled package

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
Reference discovery additionally observed one lazily retained GDI object at the
first raster fill (GDI5→6, canvas/process counts unchanged). A direct native
GdipFillRectangle fixture reproduces that initialization before measurement;
it deletes its Graphics/brush and creates no additional startup token. All26
color-canvas calls and destruction resource assertions then require exact
equality. Existing tests exercise default startup and nine real unloads,
with repeat-cycle resource checks based on the end of cycle0. They do not
measure the first-raster object's identity, final release, or return to
the absolute pre-initialization resource baseline after the last token.
Those boundaries need separate evidence if a future acceptance requires
a complete cold-start-to-final-shutdown resource guarantee.

| Check | Verified result |
| --- | --- |
|Color-fill comparison|26 fixtures, 414 checks per process; each API called 13 times; 29 observations; 182 artifacts; 2,131,584 bytes; zero differences.|
|Unchanged coords contract|13 observations;63 artifacts;377,952 bytes;0 differences; each helper10 calls.|
|Existing GDI+ / real unload|17,141 checks/796 snapshots;537 checks/nine unload cycles;0 failures.|
|Existing GDI / canvas core|6,734 checks and13 checks;0 failures.|
|Exact name/ordinal package load|218 checked; zero missing or mismatched exports; actual unload passed.|
|PE and direct218 fixtures|218 names, base36,1935 slots,1717 zero holes; four command-line fixture tests pass.|

### Real-environment checks

- [x] Real Windows HWND/HDC/DIB, three-argument ABI539/540 and literal pixels.
- [x] Persistent brush, transparency, offset, fractional/reversed/zero bounds,
      full input guards, complete buffers and caller cleanup.
- [x] Actual216 missing-import RED followed by candidate218 focused package GREEN.
- [x] Existing coords, GDI+, GDI, core and real unload/ordinal regression paths.
- [x] Final public build/CTest/ABI/preservation and actual dist smoke passed;
      formal218/oracle196/remaining1788 published in [VERIFICATION-218](VERIFICATION-218.md).
- [ ] Non96 paint remains W06; these caller-HDC DPI96 results do not establish it.
