# RFTS.EXE Source Reconstruction

The goal is to rebuild C source for *Reach for the Stars* v3.01 (SSG, 1988) from the shipped executable, so that the original compiler turns it back into **byte-identical** code.

**Progress:** all 294 game C functions and the hand-written assembly byte-exact, with every call, global and string reference checked and each module's data segment compared whole, including pointers stored in it. Done so far:

- segment 0F96: the window, menu and dialog library and file chooser in C, and the assembly part (screen output for every display card, video modes, fonts, keyboard, speaker, PCX pictures);
- segment 12A1 (sound effects);
- segment 030E (star-system report window);
- segment 09B7 (start-up: colours, menus, map window, ship speeds);
- segment 1BFD (save / restore, RFTS.INI, disk prompts);
- segment 03C5 (colonise / invade dialog);
- segment 043D (fleets, hex-map movement and the fleet window);
- segment 12DD (drawing the hex map, star twinkle, map cursor);
- segment 1A7C (Victory Points, Exploration Report, Task Report, Full Map, cursor keys);
- segment 1828 (space combat, planet attacks, invasions, bombardment);
- segment 1420 (production orders, RP budget, planet growth and events);
- segment 0A4C (the computer players);
- segment 0720 (new game: set-up screen, galaxy generation, cost and victory-point dialogs);
- segment 0000 (main loop, turn sequence, end of turn, novas, xenophobes, end of game).

Every C module of the game is reconstructed. **Linked with MSC 4.0's LINK and library, and EXEPACKed, the sources give a file identical to the shipped `RFTS.EXE`, all 153,055 bytes** (`tools/link.sh`; see "Building the whole EXE"). Nothing in that link is copied from the original except the Microsoft C library.

Run `tools/verify.sh` to recheck the modules, `tools/link.sh` for the whole file.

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

Build flags: **`CL /AM /J /c`**: medium model, `char` unsigned by default, default optimisation, nothing else. Byte-identical output confirmed them. `/J` shows in the binary as zero `cbw` instructions after byte loads anywhere in the game code; every `/O` variant breaks functions that otherwise match.

### Setup (one-time)

```sh
# 1. toolchain: unpack the MSC 4.0 disk images into compiler/msc40 (already done)
# 2. DOS emulator: emu2 (https://github.com/dmsc/emu2), built into compiler/bin
git clone --depth 1 https://github.com/dmsc/emu2.git /tmp/emu2 && make -C /tmp/emu2 && cp /tmp/emu2/emu2 compiler/bin/
# 3. original image: the viewer's RFTS.EXE page → "Unpacked .bin", saved as compiler/rfts.unpacked.bin
# 4. MASM (for src/asm.asm): unpack MASM 4.0, 5.0 or 5.1 into compiler/masm40, masm50 or masm51
```

## Matching workflow

```sh
cd reconstruction
tools/verify.sh            # compile every module in manifest.txt and compare
tools/verify.sh sfx        # one module, with per-function diff output
tools/mscc.sh sfx          # just compile → build/sfx.obj (~0.1 s)
```

1. Write or refine `src/<module>.c` and add it to `manifest.txt` with its image offset.
2. Run `tools/verify.sh <module>`. Linker-filled bytes are masked; every other byte must match. The output lists each function as `ok` or `BAD`, with the first differing bytes.
3. Adjust the source until everything is `ok`.

`verify.sh` checks two things. The **bytes** must be identical, with linker-filled addresses masked. Every **reference** must also resolve: each far call must point to the function of that name in `maps/symbols.txt`, each global to its `DGROUP:xxxx` address in `include/rfts.h`, and each string literal must match the text in the original data segment. So a call to the wrong function, or a misspelled string, fails even though its bytes are masked.

Other tools:

| Tool | Use |
|---|---|
| `tools/fcheck.sh mod [-v]` | per-function compare while a module is incomplete or out of order (addresses by name) |
| `tools/fdiff.py obj func [--loose] [--full]` | disassembly diff of one function (run with `compiler/venv/bin/python`). `--loose` hides address operands that are fixups in the OBJ; `--full` prints both listings side by side |
| `tools/annotate.py SEG:OFF` / `--seg SEG END` | disassembly of the original with symbol names, emulator calls decoded as 8087 instructions |
| `tools/slots.py type:name ...` | predicts the stack-frame layout of a function's locals |
| `tools/names.py name ...` | the reverse: given the wanted slot order (nearest BP first), picks names close to yours and prints the declaration order |
| `tools/variants.py obj IMG len` | which of several candidate functions in a test file matches |
| `tools/rename.py MAP [--dry]` | renames globals, functions and macros (lines `old new`) as whole words in the headers, sources, `maps/symbols.txt` and the asm. Then run `tools/commons.py`, `verify.sh` and `link.sh` |
| `tools/fieldren.py MAP [--dry]` | renames struct fields (lines `STRUCT.old new`). Each use is assigned to a struct by what it is accessed through, so fields that several structs share (`_02` …) can be renamed one struct at a time; comments change only where they say `STRUCT.old` |
| `tools/localren.py MAP [--dry]` | renames local variables and parameters (lines `file.c function old new`) only where the stack frame stays the same: it applies the slot rule below and reorders declarations if needed, or refuses the function. Comments are not touched |

`tools/omf.py match` finds any module's code in the image without a known address. It is how the runtime map was made, and it works on reconstructed modules too.

### MSC 4.0 quirks learned so far

- **Unused locals still take stack space.** The `mov ax,N` before `__chkstk` counts every declared local, used or not (`sfx_ping` declares an unused `int`).
- **Stack slots follow the symbol-table hash, not declaration order.** Renaming a local can swap its slot with another, and that is the only difference in the code. If two locals are swapped, try other names (`t`, `a`, `start`…). A side effect: the layout reveals a little about the original names.
- Constants passed to `long` parameters are written `1L` (the compiler emits `mov ax,1 / cwd`).
- **Frame layout rule (exact):** bucket = (sum of the name's characters) mod 11. Buckets are walked in ascending order, the later declaration first within a bucket, and each variable gets the next slot below BP. `register` variables take part in the walk and get a slot even though they live in SI/DI. The first declared `register` variable gets SI. Variables in nested blocks get slots of their own; sibling blocks do not share.
- **Cross-jumping:** C2 merges identical statement tails, so a jump into the middle of other code usually means the source repeated those statements, not that it used `goto`. Keep both copies; the compiler removes one (see `win_dialog`). Cross-jumping also leaves a dead byte test when both arms of an `if` are identical (`win_select`).
- **Common subexpressions** are kept in SI only when both uses are in one block: `if (a[i]) { a[i] = k; }`, not `if (!a[i]) break; a[i] = k;`.
- **Evaluation order shows:** `if (++i >= top + 8)` loads `top` first, while `i++; if (i >= top + 8)` increments first. `a[--n & 0x7f]` keeps the pointer in BX, while `n--; a[n & 0x7f]` reloads it.
- **Returns:** `return k == -1 ? k : k & ~0x2000;` and `if (k != -1) k &= ~0x2000; return k;` compile differently.
- With `/J`, character constants such as `'0'` are unsigned, so comparisons against them become unsigned jumps (`jb`/`ja`). Code with signed `jl`/`jg` was written with numbers (`0x30`).
- **Loop shapes.** The front end emits `for` as `init; jmp test; body; next; test: cond`. C2 then optimises:
  - **Entry threading.** The entry jump is threaded when the most recent assignment makes the first condition term known. After `c = 0; s = 0;` the `s < 54` test is skipped on entry; after `s = 0; c = 0;` it is not.
  - **Rotation.** C2 rotates loops whose test sits at the top, moving the test to the bottom, unless the loop is inside a `switch` case or a `continue` jumps to the increment. A loop that keeps a top test plus `jmp top` therefore points to one of those.
- **Blocks that end in a jump move.** In `if (c) { x; continue; } y;`, the `x` block is placed after the loop's back jump and the branch is inverted. Write the source in the order the *unmoved* code would have.
- **Lost common subexpressions.** Sometimes C2 recomputes `i*22` for the last of a run of `g_fleets[i].f += …` statements, though the same code compiled alone keeps it in SI. A label just before that statement reproduces the recompute. The real cause is not known yet (`fleet_list_draw`, `fleet_command`).
- **Data order.** String literals go into `_DATA` as soon as they are parsed, including those in initialisers. Initialised variables are held back and written after the strings of the next function definition: `char *p = "x"; void f() { puts("y"); }` gives `"x"`, `"y"`, then `p`. So data that comes before the first function's strings must be a string literal, not an array (`g_savename` in `save.c`).
- **`x = f(); if (x == -1)`** compiles to `cmp ax,0xffff`; **`if ((x = f()) == -1)`** and `if (f() == -1)` compile to `inc ax`. A test against −1 tells you whether the assignment was a separate statement.
- **`do … while (++i < n)`** is the loop shape with no test before the first pass and `inc; cmp; jl` at the bottom, when a `for` with an `if … break` at its end would be laid out differently.
- **`if (c == ' ') continue; break;`** keeps a `for` in its plain shape (`jmp test` at entry, `jne exit` in the body, `dec; cmp; jge` at the bottom). `if (c != ' ') break;` as the last statement instead gets an entry test and an inverted branch (`star_label`).
- **`continue; } break;`, again.** In `task_draw` the loop `for (…) { if (row > 13) break; … }` gets the row test merged into the loop test. The original layout comes from `for (…) { if (row <= 13) { …; continue; } break; }`.
- **A postfix increment in a comma expression keeps its value.** `xx = 0, row++, pl++` as a `for` increment emits `mov ax,si` before `inc si`; `++row` does not (`exp_draw`). Moving statements into the increment changed where C2 placed the loop.
- **Register variables.** The first `register` declared gets SI, the second DI, whatever their frame slots.
- **Bitfields are unsigned**, even when declared `int`: `w * x` with a bitfield `w` compiles to `mul`. The original's `imul` needs `(int)w * x` (`vp_draw`).
- **Unused locals still take frame slots.** Frames larger than the variables used (`cursor_key` 8 bytes, none used; `fullmap_open`) are kept by declaring dummies.
- **Dead tests come from empty statements.** A `test` with no jump after it is what `if (x) ;` compiles to (`sys_draw`).
- **`a == 2 || a == 4` versus `else if` chains.** An `||` of two tests on the same field keeps the field in SI; the original reloads it for each test, which an `else if (a == 2) x; else if (a == 4) x;` chain reproduces, the repeated `x` being merged by cross-jumping (`combat_buttons`, `combat_more`). Likewise `if (a) return 1; if (b) return 1; return 0;` gives a different layout than `return a || b;`.
- **A jump into the middle of a call sequence** means the source has a shorter statement there, not a longer one: in `fleet_modal` a `win_getkey` jumps to the `add sp,4` after another branch's `gotoxy`, because the second branch had no `gotoxy` at all.
- **`if (x < 1) { … }` versus `if (x >= 1) break; …`** inside a `switch` case decides whether the planet pointer stays in SI for the rest of the case (`planet_attack`).
- **Bottom-tested search loops.** A search loop entered by a jump to its test at the bottom (`jmp test; body: …; jl exit; inc di; test: cmp di,3; jl body`) is not what MSC 4.0 makes of `for` or `while`, which both test at the top. Only `goto t; do { if (…) break; lev++; t:; } while (lev < 3);` reproduces it (`plan_rpshow`). The original may have used a different construct that gives the same code.
- **Fixups hide field mistakes.** The byte comparison masks relocated words, so a wrong struct field on a global array (`g_planets[pl]._0a` for `_0c`) can pass `fcheck` and is caught only by the reference check in `verify.sh`.
- **Very large functions are not optimised.** `ai_fleet_local` (2,821 bytes) comes out with jumps over jumps, `mov ax,0` pushes, word-wide bitfield updates and `cmp si,0`, unlike everything else in its module. Our compiler does the same with plain C, so this is C2 giving up on size, not a different flag or pragma.
- **Bitfield compares cannot stay in place.** `tech_d < 1` on a 2-bit field compiles to `shr`/`and`. The original's `and ax,0xc000; cmp ax,0x4000` needs the raw word, `(((unsigned *)&g_players[o])[9] & 0xc000) < 0x4000`; the byte form `and al,0xc0; cmp al,0x40` likewise (`ai_attack`).
- **Operand order of `==`/`!=` decides what is loaded.** `g_fleets[f].star != g_ai[o].base` loads the star into a register and compares the AI field in memory; the reverse order does the opposite (`ai_fleet_attack`, `ai_colonize`).
- **An `else` that ends in `return`** lets cross-jumping merge it with an identical statement further down; without the `return` the block stays separate (`ai_retreat`). Similarly `if (a || b) f();` gives a different layout from `if (a) f(); else if (b) f();`, whose second `f()` is merged (`ai_combat`, `ai_turn`).
- **Module context changes code.** How C1 reuses temporary stack slots, and some of what C2 keeps in SI, depends on how many global symbols the module has *defined* before the function: new names only, not externs or redefinitions. With our header, `game_new` used one temporary more than the original and `vp_edit` too; `planet_new` and `setup_screen` kept the wrong value in SI. The original module evidently defined more communal globals than the code shows. `newgame.c` therefore defines ten real globals and `main.c` sixteen (for `page_toggle` and `map_goto`); the count matters, not the position. They must be globals that the module's own code does not use: defining a global the code uses does not have the same effect. The *length* of the names matters too: renaming `newgame.c`'s 23 globals to random names of the same length keeps it exact, while 24 more characters in total still match and 28 do not (`game_new` and `vp_edit` change). That is why its globals have short names (`g_nppop`, `g_shp_s`, `g_ftop`, …); a longer name for one of them must be paid for by a shorter one elsewhere. Local names can count too: longer names for five locals of `vp_edit` (14 more characters) change its code, though its frame stays the same, so they were left short.
- **A cast changes evaluation order.** In `(a ? 0x200 : 0) + (b ? 0 : 0x100) + 0x1000` C1 evaluates the second ternary first, whatever the operand order; `(unsigned)` on that term makes it come second, as in the original (`opt_items`).
- **Constants are forwarded from locals just stored.** After `lo = 5; hi = 50;` the next call pushes the constants. The original reloads the locals, which a label between the stores and the call reproduces (`costs_window`).
- **AX remembers the first address only.** After `a = b; c = b;`, the next `d = c` reloads `c`, but `d = b` reuses AX (`costs_read`).
- **`ok = 0; while (!ok)` loses its first test** (entry threading). The original kept it; a label and `if`/`goto` loop does too (`stars_scatter`).
- **Unoptimised functions show their source shape**: a `break` at the end of the last `switch` case leaves one more jump; work done in a `for` increment (`buf[j++] = 0, j++`) sits before the body's jump (`setup_screen`).
- **`x = x;`** compiles to a dead load: C2 drops the store but keeps the load (`ai_home_score`).
- **"Too large for post-optimizer"** (warning 63) is not about code size. `turn_end` (1,605 bytes unoptimised) was compiled without optimisation in the original; our text of it gives the same code but C2 optimises it. Unused labels push it over the limit (about 90 are needed), empty `{}` count once per line, blank lines and empty statements not at all, and splitting an expression over lines changes nothing. Our `turn_end` ends with 100 unused labels; what made the original larger is unknown. Below the post-optimizer limit there is a second one: "procedure too large, skipping loop inversion".
- **One call with a ternary argument versus two calls.** `item_setflags(w, 2, a && b ? x : y)` and `if (a && b) item_setflags(w, 2, x); else item_setflags(w, 2, y);` differ only in that cross-jumping merges the two calls, but the second keeps the player pointer in SI across the `&&` tests, as the original does (`turn_begin`).
- **Where a loop's tail lands.** In `human_turn` the statement after the `switch` (`idle_hook()`, the loop's last) is placed after the first branch that leaves the `switch`. Only a `break` in the first `if` of the key chain, with the rest an `else if` chain, puts it where the original has it.
- **`{ …; continue; }` in a loop body** keeps a `for` in its plain top-tested shape (`xeno_move`). A `for` whose body starts with `if (found) break;` instead needed `goto test; do { … test:; } while (…)` (`star_select`).
- **Register variables take frame slots** in the same walk order as the other locals, though they live in SI/DI (`star_select`, `turn_end`).
- **Operand order of `==` is invisible to `fcheck`.** `g_mapwin == g_curwin` and `g_curwin == g_mapwin` differ only in which global is loaded, and both addresses are relocated, so only the reference check in `verify.sh` tells them apart (`key_other`, `arrow_key`).
- **Dead code ends a common subexpression.** In `turn_begin` the original computes `g_cur_player * 22` into SI for two statements and then again for the third. Only a statement that compiles to nothing between them (`if (0) i = 0;`) reproduces that, together with the plain bit-field test `tech_b == 3` instead of the byte cast used elsewhere. The original presumably had a disabled debug line or an empty macro there. `fcheck` masks operands, so it is worth confirming first that a recomputed value really uses the same global.
- **`break` out of a loop moves the statement after it out of line.** In a loop, `if (c) { A; break; } B; break;` (or `continue` with B last in the body) has C2 place B after the next unconditional jump further down, with a jump back. An `if`/`else`, a `goto` to the same place, or `do … while (0)` leave B inline. `novas` needed exactly this: a `for (;;)` around the calm-or-decrement choice, left by `break` either way. Moving `g_nova_timer--` away also decides cross-jumping: the copy of `g_nova_timer = 0` that now falls through is kept, and the nova branch jumps to it. Found by scanning the matched modules for such moved blocks (`fleet_key` has one, from a `continue`) and shrinking that code to a test case.
- **A loop before a `for` can stop its inversion.** After the `for (;;)` in `novas`, the last `for` loop stayed top-tested; `goto test; do { if (!c2) break; … test:; } while (c1);` writes out the inverted shape by hand.
- **Floating point** uses the emulator. Each 8087 instruction is emitted as `FWAIT`+ESC with an `FIxRQQ` fixup, which LINK turns into `INT 34h`–`3Dh`. Double constants go in `CONST`.


## Code segment map

Segments are found as far-call targets; "C functions" counts `__chkstk` prologues. Hand-written assembly routines have no prologue and are not counted. Some far-call targets inside a module were mistaken for segment starts, so rows other than the verified ones may still be merged: a module ends where the next frame's first prologue begins.

| Segment | Image range | Size | C functions | Far calls into it | Notes |
|---|---|---|---|---|---|
| **0000** | 0x00000–0x030EB | 12,524 | 32 | 109 | **main loop, turns, end of turn, end of game: byte-exact (`src/main.c`)**. The earlier rows "0007", "0016", "001A" and "001E" were parts of this module |
| **030E** | 0x030EC–0x03C50 | 2,917 | 6 | 18 | **star-system report: byte-exact (`src/sysrep.c`)**. The earlier row "0377" was part of this module |
| **03C5** | 0x03C51–0x043D9 | 1,929 | 4 | 5 | **colonise / invade dialog: byte-exact (`src/colony.c`)** |
| **043D** | 0x043DA–0x07200 | 11,815 | 35 | 178 | **fleets, hex movement, fleet window: byte-exact (`src/fleet.c`)**. Earlier rows "0575"/"0576" were parts of this module |
| **0720** | 0x07201–0x09B76 | 10,614 | 25 | 34 | **new game, set-up screen, galaxy generation: byte-exact (`src/newgame.c`)**. The earlier rows "0774" and "0876" were parts of this module |
| **09B7** | 0x09B77–0x0A4CC | 2,390 | 4 | 9 | **start-up, menus, map window: byte-exact (`src/setup.c`)** |
| **0A4C** | 0x0A4CD–0x0F95F | 21,651 | 25 | 48 | **computer players: byte-exact (`src/ai.c`)**. The earlier rows "0AB8" and "0F75" were parts of this module |
| **0F96** | 0x0F960–0x12A0F | 12,464 | 42 | 1442 | shared library. **Byte-exact**: C part `src/win.c`, assembly 0x115C3–0x12A0F `src/asm.asm` |
| **12A1** | 0x12A10–0x12DCF | 960 | 25 | 59 | **sound effects: byte-exact (`src/sfx.c`)** |
| **12DD** | 0x12DD0–0x14200 | 5,169 | 15 | 82 | **map drawing: byte-exact (`src/map.c`)** |
| **1420** | 0x14201–0x18286 | 16,518 | 26 | 78 | **production orders, planet turn: byte-exact (`src/prod.c`)**. The earlier row "16B8" was part of this module |
| **1828** | 0x18287–0x1A7C8 | 9,538 | 22 | 69 | **combat: byte-exact (`src/combat.c`)** |
| **1A7C** | 0x1A7C9–0x1BFD6 | 6,158 | 22 | 54 | **reports and full map: byte-exact (`src/report.c`)** |
| **1BFD** | 0x1BFD7–0x1CCD4 | 3,326 | 11 | 25 | **save / restore, RFTS.INI: byte-exact (`src/save.c`)** |
| 1CCD | 0x1CCD0–0x233BF | 26,352 | (12) | 525 | Microsoft C runtime + 8087 emulator: library, not reconstructed |

The notes in the right-hand column are first impressions from string references, not conclusions.

## Pilot contents

| File | Original | Status |
|---|---|---|
| `src/sfx.c` | segment 12A1, all 25 functions, and `map_nop` (12DD:0000) | **Exact**: 974/974 bytes, 57/57 refs |
| `src/win.c` | 0F96:0000–1C62, 42 functions: windows, items, dialogs, events, file chooser, `delay`, `tone`, `str_len2` | **Exact**: 7267/7267 bytes, 360/360 refs |
| `src/map.c` | segment 12DD from 12DD:000E, 14 functions: hexes, stars with fleet markers, star names, twinkle, full redraws, cursor | **Exact**: 5155/5155 bytes, 318/318 refs, no data |
| `src/prod.c` | segment 1420, all 26 functions: the Prod Orders window, field limits, RP charging, the RP summary, per-planet growth and events | **Exact**: 16518/16518 bytes, 1872/1872 refs, `_DATA` 719 bytes |
| `src/ai.c` | segment 0A4C, all 25 functions: the computer players' strategy, production wishes, attack and colony targets, fleet orders, retreat from battle | **Exact**: 21651/21651 bytes, 1320/1320 refs, no data |
| `src/newgame.c` | segment 0720, all 25 functions: new game, the set-up screen, standard and random galaxy, planets, home stars, Options, Production Costs, Movement Points and Victory Point Multipliers dialogs, the set-up picture | **Exact**: 10614/10614 bytes, 834/834 refs, `_DATA` 1356 bytes |
| `src/main.c` | segment 0000, all 32 functions: `main`, the menus and command bar, a player's turn and its keys, map cursor and scrolling, the end of a turn, novas, xenophobes, variable victory points, the end of the game | **Exact**: 12524/12524 bytes, 1095/1095 refs, `_DATA` 1299 bytes |
| `src/combat.c` | segment 1828, all 22 functions: space battles, planet attacks, invasions, bombardment, the battle window, Withdraw | **Exact**: 9538/9538 bytes, 749/749 refs, `_DATA` 199 bytes, `CONST` 8 bytes |
| `src/report.c` | segment 1A7C, all 22 functions: Victory Points, Exploration and Task Reports, Full Map, cursor keys, window centring | **Exact**: 6158/6158 bytes, 603/603 refs, `_DATA` 459 bytes |
| `src/save.c` | segment 1BFD, all 11 functions: save and restore, the error box, RFTS.INI, HGC.FNT, disk prompts | **Exact**: 3326/3326 bytes, 289/289 refs, `_DATA` 583 bytes |
| `src/setup.c` | segment 09B7, all 4 functions: colour scheme per adapter, File/Status/Quit menus, command bar, Options dialog, map window, ship speeds | **Exact**: 2390/2390 bytes, 267/267 refs, `_DATA` 339 bytes |
| `src/sysrep.c` | segment 030E, all 6 functions: the star-system report window | **Exact**: 2917/2917 bytes, 283/283 refs, `_DATA` 416 bytes (pointer table relocated) |
| `src/colony.c` | segment 03C5, all 4 functions: the colonise / invade dialog and the check that opens it | **Exact**: 1929/1929 bytes, 189/189 refs, `_DATA` 112 bytes |
| `src/fleet.c` | segment 043D, all 35 functions: fleet table, movement on the 23×34 hex torus, ranges, fleet window and its keys | **Exact**: 11815/11815 bytes, 1090/1090 refs, `_DATA` 305 bytes, `CONST` 8 bytes |
| `src/asm.asm` | 0F96:1C63–30AF, 30 public and 14 internal routines, `_DATA` (DGROUP 0FD2–10BD), the shadow screen and font segments | **Exact** with MASM 4.0, 5.0 and 5.1: 5197/5197 bytes, 219/219 refs, `_DATA` 236 bytes |
| `include/rfts.h` | shared declarations | Names are ours |

Things the pilot established:

- Sound is gated by DGROUP:2998. With it off, tones are silent, but `delay()` still runs, so game pacing doesn't change.
- `delay()` calls an idle hook (12DD:05C1) while it waits, when DGROUP:2960 is set. It is the "Star Twinkle" animation: each call advances one star (of 54) to its next of three glyph frames.
- The title screen waits 108 ticks (~5.9 s) or until a key or mouse event, unless bit 1 of DGROUP:0F5C is set.
- `bios_ticks()` corrects for midnight rollover.
- **The map** is a 23 × 34 hex grid that wraps on both axes (`hex_step`, `star_dist`). Odd and even rows step differently, and `hex_dir` picks a direction with a 1.5 slope test.
- **Saved games** (version 8) are raw dumps of the game tables in a fixed order, followed by the four player names. Loading reads the word that saving took from the current player (DGROUP:2DAA) into DGROUP:58DC instead. `game_restore` compares an uninitialised local with DGROUP:5162 to decide whether to rebuild the windows. On a floppy system (program and saves both on drive A: or B:) every save or load asks for the disks to be swapped.
- **Start-up** (`game_setup`) seeds `rand()` from the BIOS tick count. The map window shows at most 34 × 23 hexes, sized to the screen. Ship speeds by type are 10, 5, 5, 8, 12, 17 (`speeds_init`). Option 10 (DGROUP:5162) greys out options 6 and 7.
- **The star-system report** shows each planet's number, class (Primary, Sec, Tert'ry, Hostile), owner and original owner, population, industry, environment, defence and current event (riots, rebels, quakes, pollution, plague). Where the player has no presence, population, industry and environment are rounded down to multiples of 5 and owner and defence are hidden. Unstable stars and nova remnants get a warning line instead of the spectral class.
- **Colonising** pools all transports at the star, lets the player spread them over its planets (at most 50 per planet unless DGROUP:5162 is set), and either sends them as fleets with destination −1…−3 (colonise) or lands them at once (invade). The "Invade" button label is computed but never used: the button always says "Done".
- **Map drawing**: each hex is 2 × 2 characters, odd columns half a hex lower. A star's four corners can be replaced by player markers (glyphs 0xC4–0xC7, white) showing whose fleets are there; colonised stars use glyph 0xCE and blocked ones 0xDE. The full redraw also prints star names, skipping any that would overlap (in every game, standard or advanced), and with option 10 dims stars out of the player's range. The cursor inverts the hex (blinking on monochrome) and remembers the colours underneath, also in the full-map window.
- **Victory points** come in four categories per player (develop, battles, conquest, destruction, DGROUP:5092+). The ranking uses their plain sum; the weighted total adds each category times a 3-bit weight, halved. The weights and the weighted total are shown only for the current player, unless DGROUP:44C6 is set, which also ranks by the weighted total.
- **Exploration Report** lists stars by number with each known planet's class, owner (only if the player has a presence there), population, industry and environment rounded down to a multiple of 5. **Task Report** lists the player's fleets 13 at a time and totals the idle ships at the current star. **Full Map** shows the whole 34 × 23 galaxy at one character per hex. On the two-page displays (cards 1 and 3) it switches to a single page and redraws the screen.
- **Space combat** (`combat_space`, `combat_round`) is fought star by star in rounds. Each side's ships fire by type, type 0 using a per-player accuracy and the others hitting on a d100 roll above 90, 92, 94 or 96. Firepower is split evenly between the other active sides, and it is 1.5 times stronger at a marked star. Every kill adds 10, 5, 8, 12 or 20 points (by type) to the losing side's tally. The battle goes on while two sides can still fight (`combat_more`), and the last side standing earns all the losers' points as "battles" victory points (`combat_end`). Human players watch in a window, with a Withdraw button for each human player whose side is a fleet with ships left, while at least two sides remain. A human who withdraws gets the fleet window in a modal event loop (`fleet_modal`); a computer player's ships simply leave as a new fleet.
- **Planet attacks** (`planet_attack`): a defended planet fights back with its defence value as ship type 1, 2 or 3, according to a 2-bit field of the owner (PLAYER +0x12 bits 14–15). An undefended planet is bombarded. The fleet's bombardment strength is 4, 6, 10 and 20 per warship of types 2 to 5. It runs down in steps of 10, 5 or 1, and each step has a 10% chance of a hit. A hit is worth 4 destruction points and costs the planet industry, population, environment or (with option 10 only) troops. A planet whose population or environment reaches zero is wiped out, which earns 4 points per remaining population and industry; when its troops run out it returns to its original owner. Human players are asked first ("Bombard Planet n"). **Invasions** (`invade`) pit transports against troops, and the planet changes hands if any transports survive.
- **Production** (`plan_open`, `plan_calc`, `plan_charge`): each planet has a 42-byte order record (DGROUP:32D6) for industry, social and planet environment, service population, PDB maintenance and new PDBs, army maintenance and new armies, colonists, scouts, Mark 1–4 warships and ship, nav and industry tech. Orders are paid from the planet's RPs first, then from the player's global pool (at most 25,000 counts), and refunds go back the same way. With option 10, a planet held by anyone other than its original owner costs double (`mult` = 2). `plan_calc` caps every field by what the planet can afford and by physical limits: ships by population/8 minus ships already ordered (option 10), warship types by the defence-tech level, techs at 100 and at the next level's cost (`g_costs`, DGROUP:2F48). End Production is greyed until every planet has been looked at. With option 10 the cost of service population rises with the social environment (1 to 4 RPs) and nav/industry tech can be bought.
- **Planet turn** (`planet_turn`) applies the orders and runs growth and the five planet events (riots, rebels, quakes, pollution, plague); `planet_kill` wipes out a dead colony. The RP summary shows global and planet RPs, GPP (industry × social environment / 16 + 2 × population, the population capped at its maximum without option 10, plus 25 % per industry-tech level with option 10) and for each tech the RPs spent, the level and the RPs needed for the next level.
- **Computer players** (`ai_turn`, once per turn each) keep a 26-byte record (DGROUP:3206): a 2-bit mode (build up, colonise, attack), wait counters, defence/range/industry tech ambitions, an attack target star, the base it gathers at, its home base and a grudge per rival. `ai_assess` sums up the empire (weak, growing and grown planets, enemy strength nearby, the best attack and colony targets). `ai_want` turns this into a wish list per planet, which `ai_produce` writes into the production orders. Each fleet then gets orders: gather at the base (`ai_fleet_attack`), attack when its strength reaches the record's threshold (`_02`) and half the strength of all other fleets at the target (`ai_attack`, preferring planets with high industry and weak defence), colonise free planets (`ai_colonize`, `ai_settle`, 15 colonists per good planet), and escort colony fleets with one warship per ten colonists (`ai_escort`). In battle (`ai_combat`) a computer side facing more strength than its own retreats to its base, its home or the nearest safe star (`ai_retreat`, `ai_refuge`), or at least sends its scouts away. Players with the best tech_b level never retreat. Attacks raise the victim's grudge (`ai_hit`).
- **A new game** (`setup_screen`) shows a picture behind the set-up screen (EGA.PCX, CGA.PCX or HGC.PCX by adapter; CGA switches to 40 columns) and falls back to the title screen when it is missing (`pcx_show`). Each of the four players is Human, Beginner, Experienced or Veteran (the 2-bit `PLAYER.level`: 3, 0, 1, 2); player 1 starts as Human. Game Length is 40–150 turns. "Change Param" opens Production Costs, Victory Conditions, Movement Points and Optional Rules. A human player's four victory-point multipliers range 1–4 and must total 8 before Done is enabled (`vp_callback`). With option 11, computer players get random multipliers, adjusted to total 8. Option 0 seeds `rand()` with 23, so the galaxy is the same every time. The standard map has 54 fixed star positions and 35 nebula hexes (`g_star_pos`, `g_neb`); option 5 scatters the stars at random instead, off the nebulae and at least 2 hexes apart (`stars_scatter`). Option 6 puts each home at a random star at least 6 hexes from the earlier ones, removes that star's planets and gives the player 4 scouts, 40 transports and 2 Mark 1s; Initial RPs of 200 are then doubled (`homes_random`).
- **A turn** (`main`): players 1–4 each move once. While a human player has not moved, a dialog asks which one moves next (`player_pick`); computer players move after a two-second banner, "Movement and Production" or "Movement Only" (`ai_announce`). Turns alternate between the two kinds (DGROUP:5B78). A human player's turn is an event loop over the windows (`human_turn`): F10 switches display pages, `-` cycles the focus, Del closes a window, `+`/`=` raises one, and the cursor keys go to whichever window has the focus.
- **The end of a turn** (`turn_end`) moves the fleets, runs every planet (`planet_turn`), fights (`combat_space`, `combat_planets`), then novas and xenophobes. Each planet still held by its original owner adds (population + industry) / 16 to development points; a conquered one adds population / 4 + industry / 8 + defence / 16 to conquest points. With option 9, Veteran computer players get 200 RPs a turn; with option 10, Experienced and Veteran ones get 50; without option 10 every player earns 1/16 interest on unspent RPs. The game ends at the set length, or from turn 16 (26 with option 10) when one player's weighted score exceeds the others' together and DGROUP:587C is set ("Overwhelming victory"). "Continue Play" adds 100 turns (`game_over`).
- **The tutorial** (option 0) scripts turns 4–8: player 2's fleets bound for star 34 are redirected to 35, player 1 gets 21 RPs on turn 4 and 14 on turn 6, two fleets are created on turn 5 (`fleet_add`), the fleets recorded at DGROUP:5A5E and 5A36 are freed on turns 6 and 8, player 2's planets get defence 20 on turn 6, and on turn 7 player 2's fleet at each of its planets' stars gets 4 ships of type 2.
- **Novas** (option 1, `novas`): one star at a time is unstable. Each turn it explodes with a chance of turn/10 + 5 × (6 − DGROUP:1EE4) + 8 percent, the counter starting at 5 and dropping each turn, destroying its planets and the fleets there. Otherwise it may calm down, but the statement meant to reset it is `g_stars[cand]._1c == 0;`, a comparison, so an unstable star stays unstable until it explodes. Then another random star may become unstable, more likely when its planets belong to players with a planet-defence level (`tech_d`) above 1.
- **Xenophobes** (option 3, `xeno_turn`, `xeno_move`): two roaming hostile fleets (DGROUP:2E56) each appear or vanish with 15% chance a turn and wander towards stars that are near and have many owned planets, avoiding each other.
- **Variable victory points** (option 11, `vp_vary`): at the end of the game, if the leader is human, the current player's multipliers are reset to the combination totalling 8 that maximises their score. The variable meant to pick a combination at random is never set.
- **Fleets** are 108 slots of 22 bytes at DGROUP:200E: star, a 3-bit owner and 5-bit state (idle/ordered/moving), position, destination (star, or −1…−3 for planets of the current star), and six ship counts. The fleet's speed is that of its slowest ship type (DGROUP:2D68). The range from a colony depends on a 2-bit tech level: 3, 4, 5 or 7 hexes (`g_range`).

## The assembly part

`src/asm.asm` is the hand-written part of segment 0F96: the screen output under the window library, for every display card. `tools/masm.sh asm` assembles it with MASM 5.1 (`MASMVER=40` or `50` for the others) under emu2, with `/MX` so that names keep their case; `tools/verify.sh asm` checks it like a C module.

- **How it was made.** `tools/asmgen.py` disassembled the original bytes with capstone into a first MASM draft: labels for every jump and call target, the names of `maps/symbols.txt` for public routines, the C globals' names for DGROUP addresses, and its data and far segments as `db`. Writing a forward `jmp` without `SHORT` gives MASM's `EB xx 90` exactly where the original has it, and `xchg` needs its operands the other way round to MASM's choice. Beyond that the draft assembled to the original bytes. Then it was named and commented by hand.
- **Which assembler.** MASM 4.0, 5.0 and 5.1 all give the same code, and the whole linked EXE is identical with any of them. Nothing in the binary tells them apart. The source uses `PROC FAR`/`NEAR` with plain `ret`, which MASM 4.0 also accepts (it has no `RETF`).
- **What it does.** A window is drawn cell by cell: `put_cell` checks the windows in front, then calls the writer for the display card (`put_tab`: text, CGA, Hercules, Tandy, the BIOS, EGA mode 10h). In graphics modes, characters 80h and up come from its own 8-line font; in EGA/VGA text the 14-line font is loaded into the character generator. Pictures are PCX files unpacked straight to video memory. The four instructions at 0F96:1DB4 (and 2038) are never executed: a `jmp` skips a choice between the window lists of the two pages.

## Building the whole EXE

```sh
tools/link.sh     # compile all modules into build/link, link, EXEPACK, compare
```

The modules are linked in the order of their code segments (`main sysrep colony fleet newgame setup ai win asm sfx map prod combat report save globals`) with the MSC 4.0 library (`MLIBC`, `MLIBFP`, `EM`), as `LINK @RFTS.LNK`. Then `EXEPACK` compresses the result, and it must equal `game/RFTS.EXE`. Getting there needed:

- **Code segment 0F96.** `win.c` is compiled with `/NT UTIL_TEXT`, so it shares one segment with `asm.asm`, which follows it. (`tools/asmblob.py` can still make a stand-in object for the assembly part from the original bytes; `link.sh` uses it only if `src/asm.asm` is missing.)
- **The uninitialised globals.** They are communals (`COMDEF`), and LINK 3.05 places them in `c_common` by walking a 256-entry hash table of their names, newest first within a bucket. The hash is `len + Σ (c | 0x20) << (i & 3)` over the name with its underscore, and the bucket is the low byte. The original names are lost, so `tools/commons.py` gives each global a link name that lands in the right bucket: the readable name if it fits, otherwise the name with a one- to three-letter suffix (`maps/linknames.txt`). `tools/objren.py` renames them in the object files just before linking; the C sources keep the readable names. Bytes that no code names become `g_XXXX` arrays. They are defined in `src/globals.c`, which is generated and linked last, along with every other global not defined in `main.c` or `newgame.c`.
- **Static data in `_BSS`.** `main.c` has one `static int` (DGROUP:1EE4) and `idle_hook` two local statics (1EE6, 1EE8). As file-level statics, the `long` would have come first.
- **Record boundaries.** MSC splits code into data records of about 950 bytes, each followed by its fixups in descending order. LINK writes relocations in that order, and EXEPACK keeps it, so the module boundaries show in the packed file. Two things did not match until the sources were regrouped: `delay`, `tone` and `str_len2` (once `timer.c`) belong in `win.c`, and `map_nop` (12DD:0000, the first function of the map segment) is the last function of `sfx.c`.

`tools/execmp.py` compares two EXE files (entry point, stack, image, relocations). `tools/exe.py` loads and un-EXEPACKs an EXE.

## Conventions

- Each function has a header comment `SSSS:OOOO` (segment:offset as called) and the image offset where useful.
- Local variables carry their stack slot (`/* [bp-4] */`), so they can be checked against the disassembly.
- Status per file: **exact** (byte-identical after compiling, checked by `tools/verify.sh`), **functional** (same behaviour, not yet matching) or **sketch**.
- The original source is not known: no symbols, no debug info. All names are invented and should read like reasonable 1988 C.

## Suggested next steps

1. ~~Set up byte-matching~~: done (`tools/verify.sh`, default `CL /AM`).
2. ~~Reconstruct the game's C modules~~: done, all 294 functions.
3. ~~The hand-written assembly in segment 0F96~~: done, `src/asm.asm` (see "The assembly part").
4. ~~Link a whole RFTS.EXE and compare it~~: done, identical after EXEPACK (`tools/link.sh`).

## A note on rights

This reconstruction is for preservation and research. *Reach for the Stars* is still under copyright. Treat the reconstructed source like the game files: keep it private unless you have permission to publish it.
