# RFTS.EXE Source Reconstruction

The goal is to rebuild C source for *Reach for the Stars* v3.01 (SSG, 1988) from the shipped executable. This folder has a pilot: the sound-effects module, complete, plus the timing and speaker routines it calls.

## Microsoft C 4.0 in a nutshell

Microsoft C 4.0 (1986) is a DOS command-line compiler (`CL.EXE` driving the passes `C1`, `C2`, `C3`), linked with `LINK.EXE` 3.x. EXEPACK came with it. Things that matter for reconstruction:

- **One `.C` file becomes one code segment** in the medium/large memory models. Functions call each other with far calls (`call SSSS:OOOO`), so the segment numbers in the binary roughly mark the original source files. RFTS.EXE has about 27 of them.
- **Recognisable function shape.** Each function starts with `push bp / mov bp,sp / mov ax,<bytes of locals> / call far __chkstk` and ends with `mov sp,bp / pop bp / retf`. The `__chkstk` argument gives the exact size of the local variables.
- **Simple code generation.** Locals live in stack slots (`[bp-2]`, `[bp-4]`…), only `si`/`di` are used as register variables, there is little optimisation, and `long` arithmetic goes through runtime helpers (`_aFldiv`, `_aFlmul`…). This makes it practical to translate the machine code back into C almost line by line.
- **Calling convention: cdecl.** Arguments are pushed right to left and the caller removes them (`add sp,N`). Integers return in `AX`, longs in `DX:AX`.
- **K&R C dialect.** Old-style parameter declarations. MSC 4.0 predates the ANSI standard, so we don't rely on prototypes.
- **Data.** All initialised globals, strings and tables are in one data segment, DGROUP (image +0x233C0). Globals here are named by their DGROUP offset (`g_sound_on` = DGROUP:2998) until we know their purpose.

## Three possible levels

| Level | What you get | Verification | Effort |
|---|---|---|---|
| **1. Annotated decompile** | Ghidra project with named functions, structures and comments; exported pseudo-C | Reading | Small–medium |
| **2. Functional source** (pilot uses this) | Readable K&R C per original module that behaves the same; compiles with OpenWatcom (or MSC) and could run in DOSBox | Comparing behaviour, side-by-side review | Large (~300 functions) |
| **3. Matching source** | C that MSC 4.0 compiles to **identical bytes** | Automatic: compile each function, diff against the original | Very large; requires MSC 4.0 and LINK |

**Chosen: level 3, matching source.**

## Toolchain

`compiler/msc40/` (git-ignored) holds the MSC 4.0 distribution, unpacked from the eight floppy images: `CL`/`MSC`/`C1`/`C2`/`C3`, `LINK` 3.51, `EXEPACK` 4.03, headers and libraries. It has been verified as the toolchain RFTS.EXE was built with: 55 runtime library modules match the game's runtime byte for byte (see `maps/runtime.txt` and `docs/compiler.md`).

Build target: **medium model** (`CL /AM /c`), floating-point emulator. The optimisation flags are still to be determined: compile the pilot with a few settings and keep whichever produces identical bytes.

## Matching workflow

1. Write or refine `src/<module>.c`.
2. Compile it with MSC 4.0 under a DOS emulator: `CL /AM /c /Ox? src\sfx.c`.
3. Compare the result: `python3 tools/omf.py verify rfts.unpacked.bin SFX.OBJ 12A10 -v`. Linker-filled bytes are masked; every other byte must match. The tool reports per function which ones are `ok` and which are `BAD`.
4. Adjust the source (statement order, expression shape, types, register variables) until everything is `ok`.

`tools/omf.py match` finds any module's code in the image without a known address. It is how the runtime map was made, and it works on reconstructed modules too.

**Status: blocked on a DOS emulator.** Compiling needs DOS. The shared DOSBox instance belongs to another project, and building `emu2` from GitHub was blocked by the sandbox. Once one of them is available, step 2 is just running a command.

## Code segment map

Segments are found as far-call targets; "C functions" counts `__chkstk` prologues. Hand-written assembly routines have no prologue and are not counted.

| Segment | Image range | Size | C functions | Far calls into it | Notes |
|---|---|---|---|---|---|
| 0000 | 0x00000–0x0006F | 112 | 1 | 99 | |
| 0007 | 0x00070–0x0015F | 240 | 0 | 7 | |
| 0016 | 0x00160–0x0019F | 64 | 0 | 1 | |
| 001A | 0x001A0–0x001DF | 64 | 1 | 1 | |
| 001E | 0x001E0–0x030DF | 12,032 | 30 | 1 | turn display, player setup |
| 030E | 0x030E0–0x0376F | 1,680 | 3 | 18 | star-system report |
| 0377 | 0x03770–0x03C4F | 1,248 | 3 | 4 | |
| 03C5 | 0x03C50–0x043CF | 1,920 | 4 | 5 | |
| 043D | 0x043D0–0x0574F | 4,992 | 25 | 178 | |
| 0575 | 0x05750–0x0575F | 16 | 0 | 1 | |
| 0576 | 0x05760–0x071FF | 6,816 | 10 | 1 | combat |
| 0720 | 0x07200–0x0773F | 1,344 | 2 | 31 | galaxy init (copies the star table) |
| 0774 | 0x07740–0x0875F | 4,128 | 6 | 2 | random map, planet generation |
| 0876 | 0x08760–0x09B6F | 5,136 | 17 | 1 | |
| 09B7 | 0x09B70–0x0A4BF | 2,384 | 4 | 9 | |
| 0A4C | 0x0A4C0–0x0AB7F | 1,728 | 3 | 46 | |
| 0AB8 | 0x0AB80–0x0F74F | 19,408 | 20 | 1 | largest module |
| 0F75 | 0x0F750–0x0F95F | 528 | 2 | 1 | |
| 0F96 | 0x0F960–0x12A0F | 12,464 | 42 | 1442 | shared library: windows, input, timer, speaker (C + asm) |
| **12A1** | 0x12A10–0x12DCF | 960 | 25 | 59 | **sound effects: reconstructed (`src/sfx.c`)** |
| 12DD | 0x12DD0–0x141FF | 5,168 | 15 | 82 | |
| 1420 | 0x14200–0x16B7F | 10,624 | 15 | 77 | |
| 16B8 | 0x16B80–0x1827F | 5,888 | 11 | 1 | |
| 1828 | 0x18280–0x1A7BF | 9,536 | 22 | 69 | |
| 1A7C | 0x1A7C0–0x1BFCF | 6,160 | 22 | 54 | |
| 1BFD | 0x1BFD0–0x1CCCF | 3,328 | 11 | 25 | |
| 1CCD | 0x1CCD0–0x233BF | 26,352 | (12) | 525 | Microsoft C runtime + 8087 emulator: library, not reconstructed |

The notes in the right-hand column are first impressions from string references, not conclusions.

## Pilot contents

| File | Original | Status |
|---|---|---|
| `src/sfx.c` | segment 12A1, all 25 functions | Functional; local sizes match `__chkstk` |
| `src/timer.c` | `delay` 0F96:1BBD, `tone` 0F96:1C08 | Functional |
| `src/speaker.asm` | 0F96:29BA–29E0 | Same instructions as the original |
| `include/rfts.h` | shared declarations | Names are ours |

Things the pilot established:

- Sound is gated by DGROUP:2998. With it off, tones are silent, but `delay()` still runs, so game pacing doesn't change.
- `delay()` calls an idle hook (12DD:05C1) while it waits, when DGROUP:2960 is set. That's probably the "Star Twinkle" animation.
- The title screen waits 108 ticks (~5.9 s) or until a key or mouse event, unless bit 1 of DGROUP:0F5C is set.
- `bios_ticks()` corrects for midnight rollover.

## Conventions

- Each function has a header comment `SSSS:OOOO` (segment:offset as called) and the image offset where useful.
- Local variables carry their stack slot (`/* [bp-4] */`), so they can be checked against the disassembly.
- Status per file: **exact** (instruction-identical), **functional** (same behaviour, not byte-verified) or **sketch**.
- The original source is not known: no symbols, no debug info. All names are invented and should read like reasonable 1988 C.

## Suggested next steps

1. Import `rfts.unpacked.bin` (download it from the viewer's RFTS.EXE page) into Ghidra as raw x86 real mode at base 0000:0000. Apply the 2,860 EXEPACK relocations and FLIRT/FID signatures for the MSC 4.0 runtime, so library functions get named automatically.
2. Reconstruct segment 0F96 next, since everything calls it: the window/dialog/input library. Then work through the game modules, from leaf modules to callers.
3. If an MSC 4.0 copy turns up: add a `Makefile` that compiles each `.c` with the original flags (probably `/AL /Od` or the defaults) and a script that diffs each function's bytes against the original image.

## A note on rights

This reconstruction is for preservation and research. *Reach for the Stars* is still under copyright. Treat the reconstructed source like the game files: keep it private unless you have permission to publish it.
