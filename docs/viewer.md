# Asset Viewer

A Vite app (`viewer.html`) that decodes every asset straight from the original game files in the browser. No converted files are committed.

## Running

```sh
npm install
npm run dev        # opens http://localhost:5173/viewer.html
npm run build      # static build in dist/
npm run preview    # serves dist/ and still serves ./game/*
```

The game files go in `./game/` (git-ignored). The dev server serves them at `/game/*`. If they are missing, the viewer shows a drop zone: drop the game folder or pick it with the file chooser. Nothing is uploaded.

## What it shows

| Section | Contents |
|---------|----------|
| Screens | The three title PCX files. Screen vs. full stored buffer, PCX-header vs. real EGA palette, all CGA palettes, Hercules phosphor colours, CRT aspect, pixel grid, scanlines, colour isolation, PNG export |
| Fonts & sprites | HGC.FNT, and the 8×14 and 8×8 custom glyph sets with a sprite-pair view, per-glyph bit view, and a type tester in the in-game font |
| Sound | Sound board and a detail page per effect: piano roll with playhead, PIT divisor / real-frequency table, nominal vs. tick-aligned timing, speaker-cone filter, WAV export |
| Maps | Interactive galaxy: spectral classes, debris hexes, nearest-neighbour distances, planet odds, alternative hex layouts, SVG export |
| Documents | Readmes rendered with HGC.FNT on a simulated monochrome screen, or as plain text |
| Data | All DGROUP strings (filterable), and an annotated RFTS.INI |
| Executables | MZ and EXEPACK headers, a virtualised hex view of the packed file or the unpacked image with annotated regions, and download of the unpacked image for Ghidra |

Keyboard: `/` search, `↑/↓` or `J/K` browse, `I` toggle inspector, `?` shows all shortcuts.

## Code layout

- `src/lib/exe.js`: MZ parsing, EXEPACK unpacker, string extraction
- `src/lib/pcx.js`: PCX decoder
- `src/lib/rfts.js`: everything known about RFTS.EXE: offsets, star map, glyph tables, sound-effect definitions
- `src/lib/speaker.js`: PC speaker synthesis (Web Audio) and WAV rendering
- `src/views/*`: one module per view; `src/main.js` is the shell, catalogue and routing
