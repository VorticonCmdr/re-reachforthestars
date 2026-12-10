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

## Open questions / next steps

- [ ] Confirm in Ghidra by matching the startup code (`_astart`, `_cinit`) and library routines against MSC 4.0.
- [x] Memory model: large-ish. Code makes far calls between many segments (e.g. `lcall 0F96:1C08`), and DGROUP is at paragraph 233C.
- [x] Unpack EXEPACK (`src/lib/exe.js`).
- [ ] Check for hand-written assembly modules (graphics drivers for CGA/EGA/HGC).
