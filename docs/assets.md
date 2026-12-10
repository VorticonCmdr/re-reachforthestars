# Game Assets: Formats and Locations

Everything here was found by inspecting the v3.01 files and the EXEPACK-unpacked load image of `RFTS.EXE`. The viewer (`npm run dev`, see [viewer.md](viewer.md)) decodes all of it live from the original files.

Notation: *image +0xNNNNN* is an offset into the unpacked load image (file offset minus the 512-byte MZ header, after decompression). `SSSS:OOOO` is a real-mode segment:offset (linear = SSSS·16 + OOOO). *DGROUP:XXXX* is an offset from the data segment base, which is image +0x233C0.

## EXEPACK

- Both EXEs: the EXEPACK header sits at `CS:0000` of the stub (file 0x23E40 for RFTS.EXE), with the signature `RB` at +0x0E.
- RFTS.EXE header: real CS:IP `1CCD:0960`, SS:SP `295E:0800`, destination length 0x252B paragraphs (152,240 bytes), 2,860 relocations.
- Decompression runs backwards: `B0` = fill, `B2` = copy, bit 0 = last block. Implemented in `src/lib/exe.js`.
- The program entry at image +0x1D630 runs MSC 4.0 startup (`mov ah,30h / int 21h`, then `mov di,233Ch`). That gives DGROUP = paragraph 0x233C.

## Title screens: `EGA.PCX`, `CGA.PCX`, `HGC.PCX`

| File | PCX ver | Stored | Shown | Layout |
|------|---------|--------|-------|--------|
| EGA.PCX | 5 (3.0) | 640×700 | 640×350 | 4 planes × 1 bit |
| CGA.PCX | 5 (3.0) | 320×400 | 320×200 | 1 plane × 2 bit |
| HGC.PCX | 2 (2.8) | 720×696 | 720×348 | 1 plane × 1 bit |

- **All three are stored at twice the screen height.** The lower half is not part of the picture: EGA has a solid magenta block, Hercules a faint diagonal pattern. It looks like whatever the paint program had in off-screen memory. The game loads them by name (strings `EGA.PCX`, `CGA.PCX`, `HGC.PCX` at DGROUP ~0x08C0, with a 7-entry table that maps display modes to files).
- EGA header palette: colour 6 is `AA AA 00` (dark yellow). A real EGA card shows brown `AA 55 00`.
- CGA header palette byte 19 = 0x40, which means palette 1 at low intensity (cyan / magenta / light grey) on black.

## Fonts and glyphs

- **`HGC.FNT`**: 1,792 bytes = 128 glyphs × 14 rows, 8 px wide, no header. Characters 0x00–0x7F for Hercules graphics mode (Hercules has no graphics character ROM). Loaded by name (DGROUP string `HGC.FNT`, error "Error when opening font file").
- **Custom glyphs, 8×14**: image +0x227E0, 124 glyphs, chars 0x80–0xFB.
- **Custom glyphs, 8×8**: image +0x22EA8, 124 glyphs, chars 0x80–0xFB (CGA/Tandy/EGA; there chars 0x00–0x7F come from the BIOS ROM font).
- Both custom sets hold the same shapes. Most are 16-pixel sprites split into two characters (star symbols, ships and fleets facing several ways), plus double-line frame pieces, planet boxes, dot patterns, and `√` at 0xFB.
- How it was found: the 8×14 `║` glyph is 14 bytes of `36`, at index 58 in both sets. Both sets end with CP437 `·` `√`.

## Sound: PC speaker

Low-level routines (segment 0F96 code, image +0x1231A): speaker on (`in 61h; or 3; out 61h`), speaker off, `set_freq(f)` (`1234DCh / f` → port 42h, after `out 43h, B6h`), and read ticks (`int 1Ah`).

`tone(f, ticks)` is at 0F96:1C08 (image +0x11568). It checks a global flag at DGROUP:2998 (probably the Sound option) before switching the speaker on. The wait then runs either way.

The effects are in segment 12A1 (image +0x12A10). Durations are BIOS ticks (54.9 ms). `1305480/n` is a long division done through the C runtime.

| Entry | Name (descriptive) | Tones (Hz/ticks) | Calls |
|-------|--------------------|------------------|-------|
| 12A1:0048 | Double warble | 440/1 220/1 440/1 220/1 | 1 |
| 12A1:009B | Turn fanfare | 440/6 586/18 | 1 (turn-counter routine) |
| 12A1:00CA | High trill | 3000/1 2000/1 3000/1 | 1 |
| 12A1:010B | Falling growl | i=0..9: 1305480/(15i²+7913), i/2+1 ticks | 1 |
| 12A1:0161 | Two-note call | 586/1 879/6 586/1 879/9 | 1 |
| 12A1:01B4 | Descending steps | i=0..4: 1305480/(50i+742), 2 ticks | 1 + alias 12A1:0241 |
| 12A1:01F9 | Double buzz | buzz(2) | 1 |
| 12A1:0210 | Combat blip | 2000/1 2400/1 | 1 (planet attack screen) |
| 12A1:0254 | Zap | 3518/2, then i=1..9: 1305480/(50i²+371), 0 ticks | 5 |
| 12A1:02AD | Ping | 879/4 | 1 |
| 12A1:02CB | High ping | 1759/3 | 1 |
| 12A1:0366 | Error buzz `buzz(n)` | n × (440/2 220/2) | 11 (10× n=1, 1× n=5) |

Eleven more entries in the segment are **empty functions** (0x02E8–0x0358, 0x03A4, 0x03B2; the empty function right after them is 12DD:0000, the first function of the next module) that the game still calls at real events, e.g. 12A1:032E from 10 places. These look like sound hooks that were never filled in. The names in the table are mine. Matching each effect to its in-game event needs more call-site analysis.

## Built-in galaxy map (DGROUP)

| Data | Location | Format |
|------|----------|--------|
| Star names | DGROUP:00B7–021A | 54 C strings (Castor … Tarazed) |
| Name pointers | DGROUP:038C | 54 × near ptr |
| Coordinates | DGROUP:08C4 | 54 × (x word, y word); x 0–22, y 0–33 |
| Spectral class | DGROUP:099C | 54 × word, 0–4 = M Red, K Orange, G Yellow, F Green, B Blue (names via ptrs at DGROUP:035A) |
| Debris hexes | DGROUP:0A08 | 35 × (x, y) |
| Debris type | DGROUP:0A94 | 35 × word (all 1) |
| Planet roll thresholds | DGROUP:0ADA | 5 classes × 3 words |

- Code at image +0x7201 copies the coordinates into the live star table (30-byte records at DGROUP:5166). The live grid at DGROUP:5BB6 is indexed `y*46 + x*2`, so the map is 23 cells across in x and 34 in y.
- With the random map, each star is moved and stepped past debris hexes (`y++`, wrapping at 34). See image +0x8718.
- Planet rolls (image +0x85EE): `r = random(100)`. The result is the first k where `threshold[class][k] ≥ r`, otherwise 3. The four results probably match the labels `Primary / Sec / Tert'ry / Hostile`. G (yellow) stars give the best odds (56% primary).
- **Open:** which columns of the hex layout are offset (the viewer can show both), and whether star 0 (Castor at 0,0) is really placed at the map corner.

## RFTS.INI (31 bytes)

`02 0A 06 00 00 00 01 00 01 00 01 00 00 ":\20WARGMS\RFS" 00 00 0D 0A`. Only the saved-game directory is certain. Byte 0 = 2 would be HGC in SETUP's display-card list (CGA, TandyCGA, HGC, EGA, MCGA, VGA). The other SETUP options are: monitor type, resolution, vertical-retrace switching, composite monitor, alternate CGA colours, sound, star twinkle, and save directory.

## Text files

`README.DOC` (full text) and `README1–3.DOC` (the same text split into three screens) are CRLF text. `README.BAT` TYPEs them with PAUSE between, and is padded with 0x1A after the ^Z. `SOUND.BAT` only runs `setup`.
