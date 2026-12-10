# re-reachforthestars

Gaming-history research on the MS-DOS game *Reach for the Stars: The Conquest of the Galaxy* v3.01 (Strategic Studies Group, 1988).

- **[Source reconstruction](reconstruction/README.md):** C and assembly source that Microsoft C 4.0, LINK 3.05 and EXEPACK turn back into a file byte-identical to the shipped `RFTS.EXE` (153,055 bytes).
- **[Game rules from the code](docs/rules.md):** every mechanic as the program implements it, with the bugs found, and a comparison with the shipped README and the 1988 manual.
- **[Research notes](docs/README.md):** compiler identification, asset formats, the viewer.
- **[Asset viewer](https://www.decompile.tools/re-reachforthestars/):** a browser tool that shows the title screens, fonts, glyphs, sounds, strings and the annotated executable. It reads the original game files from your own copy (drag the folder onto the page); nothing is uploaded.
- **[HTML/JS port](port/PORTING.md) (`port/play.html`):** a faithful, playable browser port built from the reconstructed source — the authentic text-mode screen (original fonts and EGA colours), the galaxy map, production, fleets, combat, the computer players, save/load and sound. Like the viewer, it reads the original game files from your own copy; nothing is uploaded. Run it locally with `npm run dev` and open `/port/play.html`.

The original game files are **not** included. To build the reconstruction or run the viewer locally (`npm install && npm run dev`), put your own copy of the game in `game/`.
