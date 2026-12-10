# Compiler Identification

**Conclusion:** `RFTS.EXE` and `SETUP.EXE` were built with **Microsoft C 4.0** (1986).

Confidence: high. The evidence comes from runtime-library strings. Code signatures have not been checked yet.

## Files examined

| File | Size | Notes |
|------|------|-------|
| `game/RFTS.EXE` | 153,055 bytes | Main game, MZ executable, **Microsoft EXEPACK** |
| `game/SETUP.EXE` | 26,971 bytes | Setup utility, MZ executable, **Microsoft EXEPACK** |

## Evidence

Strings from the C runtime, present in both executables:

```
C Library - (C)Copyright Microsoft Corp 1986
error 2001: Null pointer assignment
error 2002: Floating point not loaded   (SETUP.EXE)
error 2003: Integer divide by 0
error 2100: Floating point error: ...   (RFTS.EXE)
```

Reasoning:

- **Copyright year 1986.** The Microsoft C 3.0 (1985) runtime has a 1985 notice. The 1986 notice matches Microsoft C 4.0.
- **`error 20xx:` message format.** Microsoft C 5.0 (1987) and QuickC replaced this with the `R6xxx` form (e.g. `R6001 - null pointer assignment`) and changed the banner to "MS Run-Time Library - Copyright (c) 1987".
- **No other compiler signatures.** There are no Borland/Turbo, Lattice, Aztec, Watcom or Microsoft Pascal/FORTRAN runtime strings.
- **EXEPACK, not PKLITE.** *Correction:* an earlier version of this note said the files were not packed. Both are packed with Microsoft EXEPACK (the "RB" signature at CS:000E, the stub message `Packed file is corrupt`, 0 MZ relocations). EXEPACK came with the Microsoft linker, so it fits the MSC toolchain. See [assets.md](assets.md#exepack).

## Version / dating context

- `SETUP.EXE` contains: `Reach For The Stars   Ver 3.01     Copyright (C) SSG 1988`.
- So this is the 1988 PC release (v3.01), built with the 1986 MSC 4.0 toolchain even though MSC 5.0 was already available.
- The 1996 file timestamps come from a later repackaging, not from the build.
- `README.DOC` says the game runs in 256K, "but it is a tight fit".

## Confirmed against the original toolchain (2026-12-10)

The MSC 4.0 distribution (8 × 360K disks, files dated 1986-06-27; LINK 3.51, EXEPACK 4.03) was checked against RFTS.EXE:

- `reconstruction/tools/omf.py` parsed the library objects and compared them to the unpacked image, masking only linker-filled bytes. **55 runtime modules match exactly**, in link order, from `__fcmp` (image +0x1CCE5) to the 8087 emulator (`EM.LIB`, ends near +0x217D0). The full list is in `reconstruction/maps/runtime.txt`.
- They match the **medium-model** libraries (`MLIBC.LIB`, `MLIBFP.LIB`, `EM.LIB`), not large. The code also passes data pointers as 16-bit near pointers. RFTS.EXE was built with `/AM` and the floating-point emulator (`/FPi`, the default).
- The runtime uses `srand`/`rand`, `sprintf`, `open`/`read`/`write`, `getcwd`/`chdir`, `malloc`, and `atof`, which pulls in floating point.

- **Compiler flags confirmed by recompiling: `CL /AM /J`.** Medium model, `char` unsigned by default (`/J`), default optimisation. MSC 4.0 run under emu2 with these flags reproduces 292 game functions byte for byte, all references and data segments included: segments 0F96 (C part), 12A1, 030E, 03C5, 043D, 0720, 09B7, 0A4C, 12DD, 1420, 1828, 1A7C and 1BFD, and 30 of the 32 in segment 0000. Floating point uses the 8087 emulator (`FIxRQQ` fixups). See `reconstruction/`.

## Open questions / next steps

- [ ] Confirm in Ghidra by matching the startup code (`_astart`, `_cinit`) and library routines against MSC 4.0.
- [x] Memory model: large-ish. Code makes far calls between many segments (e.g. `lcall 0F96:1C08`), and DGROUP is at paragraph 233C.
- [x] Unpack EXEPACK (`src/lib/exe.js`).
- [ ] Check for hand-written assembly modules (graphics drivers for CGA/EGA/HGC).
