# The rules of Reach for the Stars v3.01, from its code

This document describes how *Reach for the Stars* v3.01 (SSG, 1988, MS-DOS) works, taken from the reconstructed source in `reconstruction/src/`. That source compiles to the shipped `RFTS.EXE` byte for byte, so what is described here is what the game does, including its bugs. Where the code disagrees with the manual or with a plausible intention, both are noted.

Conventions:

- Each rule names the function that implements it, as `function` (file.c), or inside parentheses as (`function`, file.c). Function, global and field names are those of the reconstruction (`reconstruction/include/rfts.h`); they are our own names, not SSG's. Where a section names its main source file (prod.c for Production, ai.c for the computer players), a function cited without a file is in that file.
- `rnd(n)` is the game's random number from 1 to n, computed as `rand() * n / 32768 + 1` (`rnd`, asm.asm), so `rnd(0)` returns 1. `rand()` is the Microsoft C library's (0 to 32767). "d100" means `rnd(100)`, and "chance *k*/*n*" means the code compares `rnd(n)` with a threshold.
- All arithmetic is 16-bit integer arithmetic: divisions truncate, and the order of operations matters. Formulas are given in the order the code computes them; where the code divides term by term, each term is truncated separately.
- "Bug:" marks code that evidently does not do what was meant; the intended behaviour is given where the code or the manual shows it. "(open: …)" marks what neither the code nor the manual settles.
- "The manual" is the MS-DOS Third Edition manual of January 1988 (sections cited as §n); see [The 1988 manual and the code](#appendix-the-1988-manual-and-the-code).
- Player levels: each player has a 2-bit field `PLAYER.level`: 0 Beginner, 1 Experienced, 2 Veteran, 3 Human. Beginner, Experienced and Veteran are computer players. Rules are written in terms of this value: "level < 3" means every computer player, "level > 0" means Experienced, Veteran *and* Human. Most rules that differ by level are collected in "The computer players".
- **Standard** means the game without option 10, **Advanced** the game with option 10, "Advanced Rules".
- Players are numbered 1 to 4, stars 0 to 53, planets 0 to 107 and fleet slots 0 to 107 (planet slot 0 and fleet slot 0 are never used).
- Each fact is stated in full in the section that owns the system; other sections refer to it.

Contents:

1. [The galaxy and a new game](#the-galaxy-and-a-new-game): set-up screen, options, default costs and speeds, the star map, planets, home worlds
2. [A game: turns, events and victory](#a-game-turns-events-and-victory): main loop, order of play, end of turn, victory points, novas, xenophobes, tutorial, reports, file formats
3. [Production and the economy](#production-and-the-economy): planet RPs, production orders and limits, tech levels, planet growth and events
4. [Fleets, the map and movement](#fleets-the-map-and-movement): hex coordinates and distances, task forces, speed, range, the Task Force Control window, movement, exploration, map display
5. [Combat, invasion and bombardment](#combat-invasion-and-bombardment): space battles, planet attacks, bombardment, invasion
6. [The computer players](#the-computer-players): when the computer moves, level differences, grudges, plans, production, exploration, fleet orders, attacks, retreat
7. [Appendix: the shipped README files and the code](#appendix-the-shipped-readme-files-and-the-code): every statement of README.DOC checked against the code
8. [Appendix: the 1988 manual and the code](#appendix-the-1988-manual-and-the-code): every rule and number of the DOS manual checked against the code


## The galaxy and a new game

This section covers everything from the start-up of the program to the first turn: the set-up screen and its option dialogs, the default production costs and movement points, the generation of the galaxy (standard or random star map, planets), the placement of the home worlds and what each player starts with.

### Program start and the order of events

At program start the game loads RFTS.INI, seeds `rand()` from the BIOS tick counter, builds the menus and the map window, and sets the default movement points and the standard production costs (`game_setup`, `speeds_init`, `costs_std`, setup.c). Every new game then runs, in this order (`main`, main.c):

1. **Reset** of the game state (`game_new`, newgame.c).
2. **The set-up screen**, where players, levels, game length and options are chosen (`setup_screen`, newgame.c).
3. When the player picks *Start*, and no saved game was restored from the set-up screen's File menu:
   1. with *Variable victory points* on, the computer players' victory-point multipliers are drawn;
   2. with *Tutorial Game* on, `rand()` is re-seeded with the constant 23;
   3. with *Random star map* on, the stars are scattered;
   4. the planets are created;
   5. the home worlds are placed, by `homes_random` if *Task Force set up* is on, otherwise by `homes_place`
   (`setup_screen`, newgame.c).
4. The hex grid is filled with the stars and debris hexes (`grid_init`, newgame.c) and the first turn begins.

If a game was restored from the set-up screen's File menu, step 3 is skipped entirely and the restored galaxy is used (`setup_screen`, newgame.c; the flag is set by `game_load`, save.c).

### Reset for a new game

`game_new` (newgame.c) puts every new game into the same starting state:

- All 54 stars are put back to the standard map positions (see below). Every star is marked unexplored for all four players, and its instability counter (used by the Novas option) is cleared.
- For each of the four players: 200 RPs in the global pool; the accumulated RPs for ship, navigation (range) and industry technology are 0; the ship, range and industry tech levels are 0; all four victory-point totals (development, battles, destruction, conquest) are 0; all four victory-point multipliers are 2; and the "has moved this turn" flag is cleared.
- Player levels are reset to: Player One **Human**, Players Two to Four **Veteran**.
- The option *Variable victory points* (option 11) is switched off. No other option is reset: options, production costs and movement points chosen for an earlier game stay in force for the next game of the same session.
- All 108 planet slots are emptied (no owner, no star). All fleets and the computer players' internal state are cleared (`fleets_init`, fleet.c; `ai_init`, ai.c). The two xenophobe fleets are switched off.
- The turn counter is set to 1, the first turn is a "Movement and Production" turn (turns then alternate with "Movement Only" turns, see [Production turns and movement-only turns](#production-turns-and-movement-only-turns)), and the "overwhelming victory" check is enabled.
- The map view is scrolled to the top-left corner and the map cursor placed in the middle of the visible area.

### The set-up screen

The set-up screen is drawn over a picture (EGA.PCX, CGA.PCX or HGC.PCX according to the display adapter; on CGA the screen switches to 40 columns; if the picture file is missing the title screen is shown instead) (`pcx_show`, newgame.c).

For each of the four players it shows the player's name ("Player One" ... "Player Four", in a text field) and four mutually exclusive choices: **Human, Beginner, Experienced, Veteran**, stored in `PLAYER.level` (see [Player types](#player-types)) (`setup_screen`, `player_items`, newgame.c). On screens wider than 50 columns the four players are shown in two columns.

Below the players is **Game Length**, a number field with range 40-150 turns, default 40. If the stored length is above 150 when the set-up screen opens (which happens after "Continue Play" has added 100 turns to an earlier game), it is reset to 40 (`setup_screen`, newgame.c).

The bottom line offers **File**, **Option** and **Start**. At this point the File menu only allows *Restore Game..* and *Quit*; *Save Game*, *Save Game As..* and *End Game* are disabled (`setup_screen`, newgame.c). **Option** opens the *Change Param* menu with four entries:

| Entry | Dialog | Function |
|---|---|---|
| Production Costs | edit the cost table and the initial RPs | `costs_edit` (newgame.c) |
| Victory Conditions | edit a human player's victory-point multipliers; **only enabled while *Variable victory points* is ticked** | `vp_select`, `vp_edit` (newgame.c) |
| Movement Points | edit the speed of each ship type | `moves_edit` (newgame.c) |
| Optional Rules | the twelve options | `opt_dialog` (newgame.c) |

### Optional rules

The *Optional Rules* dialog has twelve check boxes, all off at program start (the option array is zero-initialised and is not loaded from RFTS.INI) (`game_setup`, setup.c; `opt_dialog`, newgame.c). Saved games store the options with the game (`game_save`, save.c).

| # | Name in the game | Effect at set-up (this section) |
|--:|---|---|
| 0 | Tutorial Game | `rand()` seeded with 23 before the galaxy is made, so the galaxy is the same every time; player 2's home is forced to star 38 (Megrez); player 1's home world gets fixed values (see Home worlds). Later turns are scripted (see [The tutorial game](#the-tutorial-game-option-tutorial-game)). |
| 1 | Novas | none at set-up |
| 2 | Natural Disasters | none at set-up |
| 3 | Xenophobes | none at set-up |
| 4 | Solar Debris effects | none at set-up; in play, a fleet that enters one of the 35 debris hexes stops for the turn (see [Movement](#movement)) |
| 5 | Random star map | stars scattered at random (`stars_scatter`) |
| 6 | Task Force set up | players start with a task force at an empty star instead of a home planet (`homes_random`) |
| 7 | Automatic explorer move | none at set-up |
| 8 | Hidden victory points | none at set-up |
| 9 | Enhanced Veterans | none at set-up |
| 10 | Advanced Rules | different cost table and cost dialog (`costs_opt10`), extra home-placement condition for computer players, 6 armies on each home world, Scouts removed from the Production Costs and Movement Points dialogs |
| 11 | Variable victory points | enables the *Victory Conditions* dialog; computer players get random multipliers (see [Victory-point multipliers](#victory-point-multipliers)). Switched off at every new game by `game_new`. |

Interactions in the dialog (`opt_callback`, `opt_items`, newgame.c):

- While *Advanced Rules* is ticked, options 6 (*Task Force set up*) and 7 (*Automatic explorer move*) are greyed. Ticking *Advanced Rules* in the dialog also clears their ticks; un-ticking it makes them available again, unticked.
- Pressing **Done** reloads the complete default cost table, the advanced one (`costs_opt10`) if *Advanced Rules* is ticked, otherwise the standard one (`costs_std`). This happens on every Done, so any custom Production Costs entered earlier are lost whenever the Optional Rules dialog is confirmed (`opt_dialog`, newgame.c). Cancel changes nothing.

### Production costs

The game keeps one table of 31 cost values, saved with the game. Its default contents (`costs_std`, `costs_opt10`, newgame.c) and the limits of the Production Costs dialog (`costs_window`, `costs_read`, newgame.c) are:

| Item | Standard default | Dialog range | Advanced (option 10) default | Dialog range |
|---|--:|--:|--:|--:|
| Industry (per point) | 10 | 5-50 | 10 | 5-50 |
| Social Env (per point) | 4 | 3-10 | 4 | 3-10 |
| Planet Env (per point) | 8 | 6-25 | 10 | 6-25 |
| Scouts | 3 | 2-10 | 3 | not shown |
| Transports | 5 | 2-15 | 25 | 15-40 |
| Mark 1s | 14 | 10-20 | 40 | 20-70 |
| Mark 2s | 30 | 10-50 | 90 | 50-140 |
| Mark 3s | 80 | 30-100 | 200 | 120-350 |
| Mark 4s | 120 | 50-200 | 500 | 300-900 |
| new PDB, Mk 1 | 4 | 1-10 | 50 | 30-120 |
| new PDB, Mk 2 | 8 | 4-16 | 50 | (= Mk 1) |
| new PDB, Mk 3 | 16 | 10-20 | 50 | (= Mk 1) |
| new PDB, Mk 4 | 16 | (= Mk 3) | 50 | (= Mk 1) |
| PDB maintenance, levels 1-4 | 1, 2, 2, 2 | not editable | 0, 0, 0, 0 | not editable |
| Army (new) | 12 | not shown | 12 | 8-20 |
| Army maintenance | 4 | not editable | 4 | not editable |
| Ship tech: accumulated RPs needed for Mk 1 / Mk 2 / Mk 3 / Mk 4 (dialog: "Mk 2/3/4 Tech") | 0 / 400 / 1000 / 2000 | Mk 1 fixed; 100-9700 / 200-9800 / 300-9900 | 0 / 700 / 2000 / 5000 | same |
| Nav tech: RPs needed for Nav 1 / 2 / 3 / 4 (dialog: "Nav 2/3/4 Tech") | not set | not shown | 0 / 400 / 1500 / 4000 | same as ship tech |
| Industry tech: RPs needed for Ind 1 / 2 / 3 / 4 (dialog: "Ind 2/3/4 Tech") | not set | not shown | 0 / 500 / 1800 / 6500 | same as ship tech |
| Initial RPs (all players) | 200 | 200-3000 | 200 | 200-3000 |

Notes on the table:

- Tech thresholds and Initial RPs are shown and entered in hundreds (e.g. "Mk 2 Tech 4" = 400 RPs); entries are multiplied by 100 when read back (`costs_window`, `costs_read`). The three tech fields are edited independently; nothing forces them to increase.
- With Advanced Rules the dialog has only one PDB field; its value is copied to all four PDB levels. In the standard game the Mk 4 PDB cost is always set equal to the Mk 3 cost when the dialog is confirmed (`costs_read`).
- The standard defaults do not touch the navigation- and industry-tech thresholds; they keep whatever values they had (zero at program start, or the advanced values if Advanced Rules was switched on and off again) (`costs_std`). This has no effect: every use of these thresholds (`costs_window`, `costs_read`, newgame.c; `plan_endturn`, `plan_limits`, `plan_rpshow`, prod.c) is under Advanced Rules only, and in a Standard game no Nav or Ind Tech can be ordered (see [Production and the economy](#production-and-the-economy)).
- How the costs are charged (per-planet multipliers, maintenance) is described in [The production orders and their costs](#the-production-orders-and-their-costs); the item names above are those of the dialog and of the production window (`plan_charge`, `plan_limits`, prod.c).
- Initial RPs: the dialog shows the RP pool of player 1 at the moment the set-up screen opened, which after `game_new` is always 200. On Done the value is given to all four players, unless a saved game has been restored (`setup_screen`, `costs_read`). With *Task Force set up* an Initial RPs value of exactly 200 is doubled to 400 (see below).

### Movement points

The *Movement Points* dialog edits the speed of each ship type, 1-30 each (`moves_window`, `moves_edit`, newgame.c). The defaults (Scouts 10, Transports 5, Mark 1 5, Mark 2 8, Mark 3 12, Mark 4 17) and the rules for speed are in [Speed](#speed). The defaults are set once at program start (`speeds_init`, setup.c); they are not reset by a new game or by the Optional Rules dialog.

### Victory-point multipliers

Each player has four multipliers, one per victory-point category, default 2 each (`game_new`).

- **Human players** (only while *Variable victory points* is ticked): *Victory Conditions* first asks for a player (*Player Select*; only human players can be chosen), then shows **Colony Development, Starship Battles, Planetary Conquest, Colony Destruction**, each 1-4. **Done** is enabled only while the four add up to exactly 8 (`vp_select`, `vp_callback`, `vp_edit`, newgame.c).
- **Computer players** (`PLAYER.level` < 3) with *Variable victory points* on, at Start (`setup_screen`, newgame.c): development, battles and conquest are each `rnd(3)` (1-3). If their sum is above 7, conquest is set to 1; else if the sum is below 4, conquest is set to 3. Destruction is then 8 minus the (adjusted) sum of the other three. The result always totals 8 and destruction ranges 1-4. These draws happen before the tutorial re-seeding, so they do not change the tutorial galaxy. Not done when a saved game was restored from the set-up screen.

How the multipliers weight the score, and what the option does at the end of the game, is in [Victory points](#victory-points).

### The map

The galaxy is a hex map of 23 rows by 34 columns that wraps around at both edges (a torus); all distances below are hex distances measured across the wrap, taking the shortest way (`star_dist`, `hex_dist`, fleet.c; see [The map and its coordinates](#the-map-and-its-coordinates)). The map has 54 stars, always with the same names and the same spectral classes by star number, and 35 fixed **debris hexes** (`g_star_pos`, `g_starclass`, `g_neb`, newgame.c). These are the hexes of the option *Solar Debris effects*, which the manual calls "navigational hazards" that end a task force's move (§10). The map draws them as a 2×2 block of scattered dots, glyphs E2h–E5h (`map_draw`, `map_cell`, map.c). (The reconstruction's names `g_neb`/`g_nebtype` and the word "nebula" are not from the game.)

Each hex of the grid holds a star number, 55 for a debris hex, or -1 for empty space. Debris hexes are written first and stars over them (`grid_init`, newgame.c).

**Spectral classes.** Stars have one of five classes; the counts on the map are fixed (`g_starclass`; names `g_specnames`, main.c):

| Class | Name shown | Stars |
|---|---|---|
| 0 | M Red | 8: Castor, Antares, Diphda, Etamin, Wolf, Furud, Aludra, Ross |
| 1 | K Orange | 14: Nihal, Schedar, Rastaban, Izar, Ascella, Dubhe, Gemma, Enif, Pollux, Hamal, Rigel, Gienah, Almak, Tarazed |
| 2 | G Yellow | 16: Vega, Mirzam, Alioth, Sirius, Phaeda, Altair, Sabik, Mizar, Megrez, Regulus, Nath, Capella, Thuban, Deneb, Alhena, Zosma |
| 3 | F Green | 8: Procyon, Kochab, Wesen, Arneb, Canopus, Shedir, Polaris, Caph |
| 4 | B Blue | 8: Adara, Agena, Saiph, Algol, Nunki, Spica, Mintaka, Acrux |

**Standard map.** The positions of the stars on the standard map (row 0-22, column 0-33) (`g_star_pos`, used by `game_new`):

| # | Star | Class | Row | Col | # | Star | Class | Row | Col |
|--:|---|---|--:|--:|--:|---|---|--:|--:|
| 0 | Castor | M Red | 0 | 0 | 27 | Shedir | F Green | 11 | 19 |
| 1 | Antares | M Red | 14 | 2 | 28 | Mintaka | B Blue | 16 | 19 |
| 2 | Diphda | M Red | 5 | 3 | 29 | Phaeda | G Yellow | 0 | 20 |
| 3 | Procyon | F Green | 9 | 4 | 30 | Altair | G Yellow | 8 | 20 |
| 4 | Kochab | F Green | 13 | 5 | 31 | Sabik | G Yellow | 5 | 21 |
| 5 | Adara | B Blue | 17 | 5 | 32 | Mizar | G Yellow | 13 | 21 |
| 6 | Agena | B Blue | 21 | 5 | 33 | Enif | K Orange | 4 | 22 |
| 7 | Saiph | B Blue | 2 | 6 | 34 | Furud | M Red | 21 | 23 |
| 8 | Vega | G Yellow | 6 | 6 | 35 | Polaris | F Green | 18 | 24 |
| 9 | Nihal | K Orange | 11 | 6 | 36 | Pollux | K Orange | 1 | 25 |
| 10 | Algol | B Blue | 5 | 9 | 37 | Aludra | M Red | 0 | 26 |
| 11 | Schedar | K Orange | 9 | 9 | 38 | Megrez | G Yellow | 4 | 26 |
| 12 | Rastaban | K Orange | 14 | 10 | 39 | Regulus | G Yellow | 10 | 26 |
| 13 | Izar | K Orange | 18 | 10 | 40 | Nath | G Yellow | 14 | 26 |
| 14 | Mirzam | G Yellow | 3 | 12 | 41 | Hamal | K Orange | 7 | 27 |
| 15 | Alioth | G Yellow | 11 | 12 | 42 | Capella | G Yellow | 21 | 27 |
| 16 | Etamin | M Red | 14 | 12 | 43 | Thuban | G Yellow | 13 | 29 |
| 17 | Wesen | F Green | 8 | 13 | 44 | Caph | F Green | 15 | 29 |
| 18 | Nunki | B Blue | 16 | 13 | 45 | Rigel | K Orange | 4 | 30 |
| 19 | Sirius | G Yellow | 18 | 14 | 46 | Gienah | K Orange | 6 | 30 |
| 20 | Ascella | K Orange | 1 | 15 | 47 | Deneb | G Yellow | 11 | 30 |
| 21 | Spica | B Blue | 4 | 16 | 48 | Almak | K Orange | 20 | 30 |
| 22 | Dubhe | K Orange | 12 | 16 | 49 | Alhena | G Yellow | 17 | 31 |
| 23 | Arneb | F Green | 14 | 16 | 50 | Zosma | G Yellow | 21 | 31 |
| 24 | Gemma | K Orange | 7 | 17 | 51 | Acrux | B Blue | 2 | 32 |
| 25 | Wolf | M Red | 0 | 18 | 52 | Ross | M Red | 10 | 32 |
| 26 | Canopus | F Green | 10 | 18 | 53 | Tarazed | K Orange | 13 | 32 |

The stars occupy rows 0-21 and columns 0-32; no star lies on a debris hex.

The 35 debris hexes (row, column) form six short chains: (19,8) (18,8) (17,8) (16,9) (16,10); (12,13) (12,14) (11,14) (10,15) (10,16); (16,15) (16,16) (15,17) (15,18) (14,18); (6,16) (5,17) (5,18) (4,18) (3,19); (13,20) (12,20) (11,21) (10,21) (10,22); (17,21) (17,22) (16,22) (15,23) (15,24); (6,23) (6,24) (6,25) (6,26) (5,27) (`g_neb`). They are the same on the standard and the random map.

**Random star map** (option 5) (`stars_scatter`, newgame.c). The stars keep their names and spectral classes but get new positions, placed one after the other in star-number order:

1. Row = `rnd(22) - 1` (0-21), column = `rnd(34) - 1` (0-33).
2. If the hex is a debris hex, the star moves one column to the right (column 33 wraps to 0), and the check is repeated.
3. If the star is less than 2 hexes from any star already placed (i.e. on the same or an adjacent hex), it moves one column to the right; past column 33 it goes to column 0 of the next row, and past row 22 back to row 0. The checks then start again from step 2.

So on a random map no two stars are adjacent and none lies on a debris hex. Only the shifting in step 3 can put a star into row 22.

### Planets

**Number of planets** (`planets_make`, newgame.c). Each star, in star-number order, gets `(rnd(4) + rnd(4) - 1) / 2` planets, i.e.

| Planets | 0 | 1 | 2 | 3 |
|---|--:|--:|--:|--:|
| Probability | 1/16 | 5/16 | 7/16 | 3/16 |

an average of 1.75 per star, about 94 per galaxy. There are 107 usable planet slots (numbered 1-107); a star whose planets would not fit gets none.

**Planet class.** Each planet's class is drawn with a d100 against limits that depend on the star's spectral class (`g_classprob`): class 0 if the roll is at most the first limit, class 1 if at most the second, class 2 if at most the third, otherwise class 3. The classes are shown as **Primary, Sec, Tert'ry, Hostile** (`g_planet_class`, sysrep.c). Resulting chances:

| Star | Primary | Sec | Tert'ry | Hostile |
|---|--:|--:|--:|--:|
| M Red | 7 % | 19 % | 37 % | 37 % |
| K Orange | 13 % | 31 % | 19 % | 37 % |
| G Yellow | 55 % | 13 % | 13 % | 19 % |
| F Green | 19 % | 25 % | 13 % | 43 % |
| B Blue | 0 % | 13 % | 37 % | 50 % |

A star can have at most one Primary and at most one Secondary planet: a second Primary becomes a Secondary, and a Secondary (drawn or demoted) when the star already has one becomes a Tertiary (`planets_make`). The percentages above are therefore the chances before this correction.

**Planet number.** Each planet carries a number from 0 to 9, shown as "# n" in the star-system report (the colonisation window heads the column "Planet ID") and usable as a destination key. The first planet of a star gets `rnd(4) - 1` (0-3); each further planet gets the previous number plus `rnd(3)`, so the numbers increase strictly within a star (`planet_new`, newgame.c). It is only an identifier: no rule uses it.

**Planet values** (`planet_new`, newgame.c). A new planet is unowned, has no event, zero current population, industry, social environment, PDBs and armies, and three values drawn by class: maximum population, maximum industry and planet environment, each a base plus 5 × `rnd(n)`:

| Class | Max population | Max industry | Planet environment |
|---|---|---|---|
| Primary | 65 + 5·rnd(7) = 70-100 | 20 + 5·rnd(8) = 25-60 | 50 + 5·rnd(10) = 55-100 |
| Sec | 35 + 5·rnd(9) = 40-80 | 20 + 5·rnd(10) = 25-70 | 25 + 5·rnd(11) = 30-80 |
| Tert'ry | 5 + 5·rnd(9) = 10-50 | 20 + 5·rnd(11) = 25-75 | 5 + 5·rnd(10) = 10-55 |
| Hostile | 5 + 5·rnd(5) = 10-30 | 20 + 5·rnd(15) = 25-95 | 0 + 5·rnd(4) = 5-20 |

All these values are multiples of 5. In the star-system report the three figures appear as the second number of the "Pop", "Ind" and "Env" columns (current / maximum population, current / maximum industry, social / planet environment) (`sys_draw`, sysrep.c).

### Home worlds (standard start)

Without *Task Force set up*, players 1 to 4 in turn get a home star (`homes_place`, newgame.c). A star is drawn with `rnd(54) - 1` and redrawn until:

- it has at least one planet;
- it is at least 6 hexes from every home star already chosen;
- with *Advanced Rules*, for a computer player only (`PLAYER.level` < 3): some other star (with or without planets) lies within 3 hexes of it (`star_dist` < 4).

In the tutorial, player 2's draw is always replaced by star 38 (Megrez). If Megrez failed the conditions the search would never end, but with the fixed seed this cannot happen: player 1 always draws star 34 (Furud) first, and Megrez then qualifies on the standard map (1 planet, 7 hexes from Furud, another star 3 hexes away) and on the random map (3 planets, 8 hexes from Furud, another star 2 hexes away), with or without Advanced Rules. (Derived by replaying the seeded draws outside the game; with *Task Force set up* `homes_random` is used and Megrez is not forced.)

The chosen star is then reduced to a single planet, its first one: the maximum population, maximum industry and planet environment of its other planets are set to 0 and the star's planet count to 1, so those planets disappear from the game, as the manual's "one and only one planet" requires (§13.2). The emptied slots still record the star. Only one routine sees them: the colonisation search of `ai_assess` (ai.c), which scans all planet slots. Under the standard rules such a slot at a computer player's own home star can score 1–2 (always for a Beginner, from turn 40 for the others); when nothing better is found, the computer can then pick colonise mode with its own home star as target, where there is nothing to settle. Under Advanced Rules such a slot never scores above 0.

The remaining planet becomes the player's home world: owned by the player, with the player as original owner, class Primary whatever class it was drawn as, and these values:

| Value | Home world |
|---|---|
| Max population | 80 + b₁ |
| Max industry | 30 + b₂ |
| Planet environment | 65 + b₃, at most 75 |
| Population | 50 |
| Industry | 15 |
| Social environment | 52 |
| PDBs (defence) | 12 |
| Armies | 6 with Advanced Rules, otherwise 0 |

The bonuses come from three `rnd(8)` rolls: a roll of 1 sets the bonus to 5, a roll of 8 sets it to 15, and any other roll leaves the bonus as it was, starting at 10 for b₁. Because the bonus is not reset between the rolls, b₂ and b₃ inherit the previous bonus on a roll of 2-7 (`homes_place`). The resulting values:

| | 5 below normal | normal | 5 above normal |
|---|---|---|---|
| Max population | 85 (1/8) | 90 (6/8) | 95 (1/8) |
| Max industry | 35 (14/64) | 40 (36/64) | 45 (14/64) |
| Planet environment | 70 (148/512, about 29 %) | 75 (rest; a bonus of 15 is capped to 75) | – |

In the tutorial, player 1's home world always has max population 90, max industry 40 and planet environment 75.

Each player's home star is marked as explored by that player. In this standard start the set-up code creates no ships: each player begins with the home world and the Initial RPs (default 200).

### Task Force set up (option 6)

With *Task Force set up* (only selectable without Advanced Rules), `homes_random` (newgame.c) is used instead:

- Each player in turn gets a star drawn with `rnd(54) - 1`, redrawn until it is at least 6 hexes from the earlier players' stars. It need not have planets, and the tutorial and Advanced-Rules conditions do not apply.
- All planets of that star are removed (their maximum population, maximum industry and planet environment set to 0, the star's planet count to 0). The player owns no planet at all.
- The player gets one task force at that star: **4 scouts, 40 transports and 2 Mark 1s** (`fleet_new`, fleet.c). The star is the player's home star and marked as explored by the player.
- If the player's RPs are exactly 200 (the default Initial RPs), they are doubled to 400.

The manual (§10) promises "4 Mark 1s, 4 scouts and 60 transports" and 400 Global RPs; the code gives 2 Mark 1s and 40 transports, and 400 RPs only for the default Initial RPs (see [The 1988 manual and the code](#appendix-the-1988-manual-and-the-code)). The pool also earns the Standard interest every turn before the first colony is founded.

### After Start

When the set-up screen closes, the Optional Rules ticks are refreshed, the hex grid is filled (`grid_init`), the Save Game, Save Game As and End Game entries of the File menu become available (Save Game only if a file name is known), the Production Costs and Movement Points windows are built for viewing from the Status menu, and the production and fleet windows are created (`setup_screen`, newgame.c).


## A game: turns, events and victory

This section describes how a game of *Reach for the Stars* v3.01 is driven: the main loop, the order in which players act within a turn, what happens at the end of each turn (movement, combat, planets, novas, xenophobes, victory points), how the game ends, what each report shows, and the formats of RFTS.INI and the saved-game file.

### Player types

Each player has a two-bit field `PLAYER.level`. The set-up screen gives it these values (`setup_screen`, `player_items`, newgame.c):

| value | type |
|---|---|
| 0 | Beginner (computer) |
| 1 | Experienced (computer) |
| 2 | Veteran (computer) |
| 3 | Human |

By default player 1 is Human and the other three are Veteran (`game_new`, `setup_screen`, newgame.c). Any number of players can be human. The game then becomes a hot-seat game in which humans take turns at the same keyboard (see [Order of play](#order-of-play-within-a-turn-hot-seat)).

### The main loop

The program loops over whole games until the player chooses Quit on the set-up screen (`main`, main.c):

1. `game_new` resets the galaxy, and `setup_screen` lets the players choose the player types, game length and options, and generates the galaxy (newgame.c).
2. Turns are played (see below) until the game-over flag is set.
3. All windows are closed (`wins_end`, main.c), and the program returns to step 1 for a new game.

At the start of each turn's pass the production markers are cleared (`plan_unmark`, prod.c). Then up to four player segments run, one per player. Each segment works like this (`main`, main.c):

- `turn_begin` picks the player who moves next (see [Order of play](#order-of-play-within-a-turn-hot-seat)).
- If that player is human, `human_turn` runs the interactive turn until the player ends it. With Advanced Rules on, the map is then redrawn with nobody's fleet markers (`map_draw_adv(0, 0)`).
- If that player is a computer (level < 3), then on a production turn the computer first gives its production orders (`ai_production`, ai.c), and they are **carried out at once** (`plan_endturn`, prod.c). After that come the computer's strategic assessment (`ai_turn`), the automatic scout moves (`ai_scouts`), merging of fleets at the same star (`fleets_merge`), the fleet orders (`ai_fleets`) and a second merge (ai.c, fleet.c). What these routines do is described in [The computer players](#the-computer-players).
- The player is then marked as having moved this turn (`PLAYER.has_moved = 1`).

When all four segments are done, `turn_end` (main.c) carries out the end-of-turn sequence for everybody.

A consequence: **production takes effect during the producing player's own segment**, before the later players act. Movement, combat and planet growth happen for everybody together in `turn_end`. A human's production is also carried out immediately, when the player presses End Production in the Prod Orders window (`plan_button` → `plan_endturn`, prod.c). If the player has not done so, it is carried out on End Turn or AutoTurn (`cmd_key`, main.c).

### Production turns and movement-only turns

A flag (`g_prod_turn`) is set to 1 for turn 1 and flipped at the end of every turn (`game_new`, newgame.c; `turn_end`, main.c). So **odd turns are "Movement and Production" turns and even turns are "Movement Only" turns**. These are the words shown in the player-selection box and the computer-turn announcement (`player_pick`, `ai_announce`, main.c). On a production turn, each player's "may still produce" bit (`PLAYER.may_produce`) is set when that player's segment begins (`turn_begin`, main.c). Ending production clears it.

### Order of play within a turn (hot seat)

`turn_begin` (main.c) chooses the next player as follows:

- If any human player has not yet moved this turn, a small box lists all four player names, the turn number, and "Movement and Production" or "Movement Only". Only humans who have not moved yet can be chosen (`player_pick`, main.c). **The humans therefore choose among themselves who goes next, and all humans move before any computer player.**
- Otherwise the computer player with the lowest number that has not yet moved goes next. A box "*name* Turn *n*" with the phase text is shown for 36 timer ticks (about two seconds) or until a key is pressed (`ai_announce`, main.c).

Then `turn_begin` checks whether the chosen player is still in the game. A player is in the game while they own a planet, *or* are the original owner of a planet now held by someone else (`PLANET.orig_owner`), *or* own a fleet. A player with none of these is turned into a Beginner computer player (level 0). If that player was human, a fanfare is played first (`sfx_fanfare`). A defeated human thus drops out of the hot-seat rotation. (The fleet test scans fleet slots 1 to 107 only, and the planet test all 108 planets.)

For a human who is still in the game, `turn_begin` also decides where the view starts:

- **On a production turn**, the map centres on the player's home star. If the player owns no planet there, it centres on the star with the best score: 2 for an owned planet, plus 1 for a fleet. If the best score is below 2 (the player owns no planet anywhere), the production step is skipped for this turn (`PLAYER.may_produce` is cleared). The Prod Orders window then opens on the first owned planet at that star (`star_select` → `plan_begin`).
- **On a movement-only turn** the automatic explorer move is done first when option "Automatic explorer move" is on (`ai_scouts`, ai.c). The map then centres on the star scoring highest: 2 for a fleet, plus 1 for an owned planet. A score above 1 is needed, otherwise the home star is used.

Menu availability for a human player (`turn_begin`, `human_turn`, main.c):

- **Full Map** (Status menu) is disabled while the player still has production to do.
- **VP Report** (Status menu) is disabled for the whole game when option "Hidden victory points" is on.
- **AutoExp** (command bar) is enabled only on a movement step without Advanced Rules and without "Automatic explorer move". It moves the scouts once and then disables itself (`cmd_key`, main.c).

### A human player's turn

`human_turn` (main.c) is an event loop that runs until the game ends or the player ends the turn. When production is finished (End Production), the loop does the following:

1. It runs the computer-player assessment `ai_turn` for the human player as well. Its result is the human's computer record `g_ai[p]` (mode, target, timers, tech goals). It is used by the production **Advice** button and by **AutoTurn**: `ai_produce` reads it for production orders, and `ai_fleets` reads it for moves after AutoTurn's own `ai_turn` (`plan_button`, prod.c; `cmd_key`, main.c). It is also how a human can become the early attacker (see [Humans and the computer routines](#humans-and-the-computer-routines)).
2. It re-enables the Full Map.
3. If "Automatic explorer move" is on (and Advanced Rules are off), it moves the scouts automatically. If the option is off, it enables AutoExp.
4. It moves the map to a star where the player has a fleet, preferring the current star and then the home star.

The command-bar buttons are File, Status, AutoExp, EndTurn and AutoTurn (`game_setup`, setup.c; `cmd_key`, main.c):

- **EndTurn** ends the turn. If production has not been finished, the current orders are carried out (`plan_endturn`). With "Automatic explorer move" (and no Advanced Rules) the scouts are then moved. Fleets at the same star are merged.
- **AutoTurn** lets the computer play the rest of this player's turn. If production is still open, `ai_production` gives the orders and they are carried out. Then `ai_turn`, `ai_scouts` and `ai_fleets` run, and the fleets are merged.

The File menu offers Save Game, Save Game As.., Restore Game.., End Game and Quit (`game_setup`, setup.c; `menu_run`, main.c). Save Game is enabled only after a name has been chosen with Save Game As or Restore Game (`g_have_savename`).

### The end of a turn

`turn_end` (main.c) runs once per turn, after all four players have moved, in this order:

1. **Tutorial redirection.** In the tutorial game, on turns 1–3, any fleet of player 2 headed for star 34 (Furud) is redirected to star 35 (Polaris).
2. **Movement** of all fleets (`fleets_move`, fleet.c), then each player's fleets at the same star are merged (`fleets_merge`).
3. **Planets.** `planet_turn` (prod.c) runs for every planet with population above 0: growth, environment and events. Tutorial events attached to this step are listed under "The tutorial game".
4. **Tutorial events** for the turn (see below).
5. **Space combat** (`combat_space`, combat.c), followed by a merge.
6. **Exploration.** Every star where a player has a primary (idle) task force after combat becomes explored for that player (`stars_update_seen`, fleet.c; see [Exploration](#exploration)).
7. **Planet combat:** attacks, invasions and bombardment (`combat_planets`, combat.c), followed by a merge.
8. **Novas**, if the "Novas" option is on (`novas`).
9. **Xenophobes**, if the "Xenophobes" option is on (`xeno_turn`).
10. **Victory points** for planets held (see [Victory points](#victory-points)).
11. For each player: the "moved" bit is cleared, fleets are merged, and the player's weighted score is added to a grand total. Then the RP adjustments are applied:
    - With option 9, "Enhanced Veterans", each Veteran (level 2) player gets **+200 RP**.
    - With Advanced Rules, each Experienced or Veteran player (level 1 or 2) gets **+50 RP**.
    - Without Advanced Rules, every player's RP pool grows by **one sixteenth**: `RP = RP + RP/16`, truncated. This applies to human players too.
12. **End-of-game checks** (see [End of the game and victory](#end-of-the-game-and-victory)).
13. The production/movement flag is flipped, and the turn number goes up by 1.

Note that the RP additions in step 11 happen every turn, including movement-only turns; the manual gives the interest "per production phase" (§5.1). None of them is capped, so a large pool can overflow (see [Planet RPs and the global pool](#planet-rps-and-the-global-pool)). (The RP pool is `PLAYER.rps`; how it is spent is described in [Production and the economy](#production-and-the-economy).)

### Victory points

Each player has four victory-point categories. Their names in the Victory Point Multipliers dialog are Colony Development, Starship Battles, Planetary Conquest and Colony Destruction (`vp_edit`, newgame.c). The VP Report heads them Develop, Battles, Conq'st and Destr'n. Each category has a weight (multiplier) from 0 to 7, stored in 3 bits. The weights default to 2 (`game_new`, newgame.c).

**How points are earned**

- **Develop**, every turn, for each planet whose owner is also its original owner (`PLANET.orig_owner`, set when the planet is colonised): `(population + industry) / 16` (`turn_end`, main.c).
- **Conquest**, every turn, for each planet held by someone other than its original owner: `population/4 + industry/8 + defence/16`, each term truncated separately (`turn_end`, main.c). "Population" is the current population (`PLANET.pop_cur`), "industry" the current industry (`PLANET.industry`) and "defence" the number of PDBs (`PLANET.pdbs`).
- **Battles:** when a space battle ends, the last side still fighting scores the "losses" value accumulated by all the eliminated sides (`combat_end`, combat.c; see [End of a space battle and battle points](#end-of-a-space-battle-and-battle-points)).
- **Destruction:** bombardment scores 4 per hit, plus 4 × industry when it wipes out the population, or 4 × (population + industry) when it wipes out the environment (`planet_attack`, combat.c; see [Bombardment](#bombardment-undefended-planets)).

**The score** of a player is

    score = w_bat*battles/2 + w_con*conquest/2 + w_des*destruct/2 + w_dev*develop/2

Each product is halved and truncated separately. With the default weights of 2, the score equals the plain sum of the four categories. This formula appears identically in `turn_end`, `menu_run` (End Game), `vp_vary` and `vp_draw` (main.c, report.c).

**Variable victory points** (option 11). When a new game starts with this option, each computer player (level < 3) gets random weights that add up to 8 (`setup_screen`, newgame.c; the draw is described in [Victory-point multipliers](#victory-point-multipliers)).

The "Victory Conditions" item of the Change Param menu, which lets players set the multipliers, is enabled only when this option is on (`setup_screen`, `vp_select`, `vp_callback`, newgame.c). The dialog requires the four multipliers to add up to 8. `game_new` clears the option at the start of every new game.

When the game reaches its length with this option on, `turn_end` calls `vp_vary` (main.c), which is meant to re-weight a player. It first finds the player with the highest score. If that player is human, it tries every set of weights 1–4 that adds up to 8 and keeps the set giving the highest score. However, it applies this to `g_players[g_cur_player]`, and `turn_end` calls it right after its end-of-turn player loop (`for (g_cur_player = 1; g_cur_player < 5; …)`), which leaves `g_cur_player` at 5. `g_players` has only five entries (0 to 4), so entry 5 lies past the end of the player table: the routine reads and writes the variables that follow the table in memory and changes **no player's weights**. In v3.01 this end-of-game re-weighting therefore has no effect on any player; the option's only effects are the random computer weights at Start and the Victory Conditions dialog. (If no player has a score above 0, the "human leader" flag is also used without being set.) Bug: the routine has two more defects. Its outer loop `for (px = 1; px < 5; px++)` never uses `px`, and its flag `found` is never set, so its random-choice test is always true. The body was evidently meant to work on `g_players[px]`, re-weighting each player in turn when a human leads. Entry 5 overlays `g_winlist2`, `g_col_sv` and the start of the Explored Systems window record `g_expwin_s`; the only possible write lands in that window's frame, which is rebuilt whenever the report is opened. (open: the intended rule, for example whether it was meant for the computer players only. The manual does not mention an end-of-game re-weighting.)

**The VP Report** (`vp_open`, `vp_draw`, report.c) lists the players in descending order. During play they are sorted by the *unweighted* sum. At the end of the game they are sorted by the *weighted* score. Players with equal scores are listed in increasing player number. Each line shows the four category totals. The Total column shows the unweighted sum, and is left blank at the end of the game. A second line shows the weights as "(w)" and the weighted score, but during play only for the current player. At the end of the game this line is shown for every player. **So during play a player sees the others' raw points, but not their weights or weighted scores.** With "Hidden victory points" the report is not available to human players during play. It is still opened at the end of the game (`turn_begin`, `turn_end`, main.c).

### End of the game and victory

`turn_end` (main.c) checks two conditions after the victory points have been added:

- **Game length.** If the turn number is at least the game length, the game ends. Game length is set on the set-up screen, from 40 to 150 with a default of 40 (`setup_screen`, newgame.c). So a 40-turn game ends after turn 40.
- **Overwhelming victory.** This is checked only after turn 15 without Advanced Rules, or after turn 25 with them (the manual says "at any time", §6), and only while the "overwhelming victory still possible" flag (`g_ovw_check`) is set. The flag is set at the start of every new game. If some player's weighted score is greater than the combined scores of all three other players (`total − score < score`), the game ends at once as an overwhelming victory.

The **winner** is the player with the highest weighted score, using strict comparison, so a tie goes to the lower-numbered player. When the game ends, the VP Report is opened with all weights shown. A box then announces "End of game on turn *n*" and "Victory for *name*" or "Overwhelming victory for *name*", with two buttons (`game_over`, main.c):

- **End Game** finishes the game, and the program returns to the set-up screen.
- **Continue Play** resumes the game. If the turn number equals the game length, the game length grows by 100. The overwhelming-victory flag is cleared, so no further overwhelming victory can happen in this game. The game then continues until the (new) game length is reached. (A game length above 150 is reset to 40 on the next set-up screen.)

**End Game** in the File menu ends the game at any time (`menu_run`, main.c). The leader is computed the same way, with player 1 as the default when all scores are 0, and announced as a normal (not overwhelming) victory. Continue Play is offered here too.

The game cannot end on elimination alone. A player who has lost everything becomes a Beginner computer player (see [Order of play](#order-of-play-within-a-turn-hot-seat)) and the game runs on until one of the conditions above is met.

### Novas (option "Novas")

Each star has a state (`STAR.nova`): 0 normal, 1 unstable, 2 nova remnant. A countdown value `g_nova_timer` belongs to the unstable star. It is a static variable that is **not saved** with the game. Each turn `novas` (main.c) does the following:

**1. The unstable star may explode.** `cand` is the highest-numbered star in state 1, if there is one. Its explosion chance is

    chance = turn/10 + (6 − countdown)*5 + 8

and the star explodes if `rnd(100) < chance`, that is with probability (chance − 1)%.

When it explodes, the following happens. The map centres on the star, a growl sounds, and the star becomes a **nova remnant** (state 2). Every planet of the star is wiped out (`planet_kill`, prod.c): owner, original owner, population, industry, social environment, defence, armies and event are all set to 0. The planets' maximum population, maximum industry and environment are also set to 0, and the star's planet count is set to 0. The fleets of all four players at the star (as recorded in the star's fleet table) are removed. The countdown is reset to 0.

If the star does not explode, a second roll is made: if `rnd(100) < (6 − countdown)*5 + 10`, the countdown is set to 0. Otherwise the countdown goes down by 1. The second roll was evidently meant to calm the star (the manual: a chance that the star will "restabilise", §10), but the statement is written `g_stars[cand].nova == 0` (a comparison, not an assignment), so **an unstable star never becomes stable again**. Each turn the countdown either drops by 1 or jumps to 0, so the explosion chance only grows. For example, on turn 30 with countdown 5 the chance is 3 + 5 + 8 = 16, so the star explodes with probability 15%. With countdown 0 it is 3 + 30 + 8 = 41 (40%).

**2. A star may become unstable.** Every turn, whether or not a star is already unstable, a random star `s` that is not a nova remnant is picked (`rnd(54) − 1`, repeated until it is not a remnant). Its chance starts at `turn/10`. For each planet of `s` whose owner's ship-technology level (`PLAYER.tech_ship`, see [Carrying out the orders](#carrying-out-the-orders)) is 2 or more, the chance grows by `turn/10 + 10`. Unowned planets look up player slot 0, which the game never sets, so its level is normally 0. The planet loop stops early if the star's first planet is planet 0. If `rnd(100) < chance`, the star becomes unstable (state 1), and the countdown is set to 5. This can replace or reset a star that is already unstable.

Consequences:

- Since `rnd(100) ≥ 1`, a star cannot become unstable before turn 20 (chance = turn/10 ≤ 1) unless its planets belong to a player with ship technology 2 or more. **High technology near a star makes it more likely to go nova.**
- With several unstable stars at once, only the highest-numbered one is rolled for explosion.

Effects of these states elsewhere:

- The star-system report shows "WARNING: Unstable Star" or "Nova Remnant" in place of the spectral class, to every player, explored or not (`sys_draw`, sysrep.c).
- Ships added at a nova remnant are destroyed with a "zap", whether they are built there or merged into a fleet there (`fleet_add`, fleet.c).
- At an unstable star, the production limit for colonists is set to population − 1 (`plan_calc`, prod.c; see [Limits on each order](#limits-on-each-order)).
- The computer players avoid unstable stars and remnants (ai.c).
- The map draws remnants with a special glyph (`map_draw`, map.c).

### Xenophobes (option "Xenophobes")

There are two xenophobe fleets. Each has a map position (column 0–33, row 0–22) and an "on map" flag (`g_xeno[0..1]`). Both are off at the start of a game (`game_new`, newgame.c) and are saved with the game. Each turn `xeno_turn` (main.c) treats each fleet in turn:

- **If the fleet is on the map:**
  - With `rnd(100) < 15` (14%) it vanishes.
  - Otherwise, it moves (`xeno_move`) if it is not on a star hex, or if `rnd(10) > 6` (40%).
- **If the fleet is off the map:** with `rnd(100) < 15` (14%) it appears on a random hex: row `rnd(23) − 1`, column `rnd(34) − 1`. The hex may be empty space.

**Choosing a destination** (`xeno_move`, main.c). Every star other than the one the fleet is on gets the score

    score = rnd(5) − distance/3 + 2  (+2 for each owned planet of the star)

The score is set to 0 if a xenophobe fleet is at that star. This check also counts the other fleet's last position when that fleet is off the map, because the code tests the moving fleet's flag instead of the other fleet's. The highest score above 0 wins, and ties go to the lower star number. If no star scores above 0, a star picked at random beforehand (`rnd(54) − 1`) is used. **Xenophobes are drawn to nearby stars with many owned planets.**

**Moving.** The fleet takes up to 12 hex steps towards the destination (`star_dir`, `hex_step`, fleet.c). It stops at the **first star hex it enters**, which may be a star on the way rather than the destination. If no star is reached within 12 steps, it stays in open space and, by the first rule above, moves again next turn unless it vanishes.

**Effects.** The xenophobes never fight on their own. The code gives them two effects:

- In every combat round at a star where a xenophobe fleet sits, every side's firepower is multiplied by 1.5 (truncated): space battles and planet attacks, but not invasions (`combat_round`, combat.c; see [A combat round](#a-combat-round)).
- Every planet at such a star is *interdicted* for production: it can spend only its own RPs, not the player's pool (`plan_init`, prod.c; see [Planet RPs and the global pool](#planet-rps-and-the-global-pool)).

### The tutorial game (option "Tutorial Game")

With the tutorial option on, the random generator is seeded with 23 so that the galaxy is always the same, and player 2's home is star 38, Megrez (`setup_screen`, `homes_place`, newgame.c). Some computer behaviour differs too (ai.c). The scripted events in `turn_end` (main.c) are:

| turn | event |
|---|---|
| 1–3 | Player 2's fleets bound for star 34 (Furud) are redirected to star 35 (Polaris) |
| 4 | Player 1 gets +21 RP |
| 5 | Player 3 gets 1 scout and player 4 gets 1 Mark 1 ship, both at star 4 (Kochab) |
| 6 | For each populated planet of player 2: its defence figure is set to 20 |
| 6 | Player 1 gets +14 RP; player 2's fleet at star 38 (Megrez) is removed |
| 7 | For each populated planet of player 2: player 2's fleet at that star gets exactly 4 Mark 1 ships (if there is no such fleet, the unused fleet slot 0 is written instead) |
| 8 | Player 2's fleet at star 34 (Furud) is removed |

The turn-6 and turn-7 planet events happen right after that planet's `planet_turn`. The other events happen after all planets.

### What a player can see: the star-system report

The star-system report (`sys_open`, `sys_draw`, sysrep.c) opens for the star under the map cursor (`star_select`, main.c). Its first line shows "WARNING: Unstable Star", "Nova Remnant" or "Spectral Class : *class*" (M Red, K Orange, G Yellow, F Green, B Blue). This line is shown for every star, explored or not. The rest of the report depends on what the player knows:

- **Not explored** by this player (`STAR.seen[player]` is 0): "UNEXPLORED".
- **Explored, without planets:** "NO USEFUL PLANETS".
- **Explored, with planets:** one column per planet (at most three fit). The rows are Planet, Class, Owner, Pop, Ind, Env, Def, and an unlabelled event row. The detail depends on **presence**: the player owns a planet there, or has a fleet there that is not in flight (`player_at2`, main.c).

With presence, the report shows exact figures:

| row | shows |
|---|---|
| Planet | "# n": the planet's orbit number (`PLANET.num`) |
| Class | Primary, Sec, Tert'ry or Hostile |
| Owner | "o/  *" when the owner is also the original owner, "o/ (f)" when f is the original owner, "*/  *" when unowned |
| Pop | current / maximum population |
| Ind | current / maximum industry |
| Env | social environment / planet environment (`soc_env` / `planet_env`) |
| Def | defence (PDBs); with Advanced Rules, PDBs / armies (`pdbs` / `armies`) |
| (event) | Riots, Rebels, Quakes, Pollut'n or Plague (planet event 1–5) |

Without presence (explored only), the report shows the orbit number and class. Owner and Def show "......". Pop, Ind and Env show only the *maximum* population, maximum industry and planet environment, each rounded down to a multiple of 5 (`x/5*5`). No event is shown.

**When a star becomes explored for a player:**

- The player's home star at the start (newgame.c).
- At the end of every turn, every star where the player has a primary (idle) task force after space combat (`stars_update_seen`, fleet.c).
- When an Experienced or Veteran computer player's scouts are destroyed at a star by enemy warships, that player gets the star explored with chance `rnd(4) == 1` (25%) (`combat_scouts`, combat.c).
- When a computer player in a space battle faces more strength than it has (whether or not it then retreats) (`ai_combat`, ai.c; see [Retreat from battle](#retreat-from-battle)).

See also [Exploration](#exploration).

Once explored, a star stays explored, so its planets' maximum figures remain visible even after the player leaves.

### Exploration Report

"Explored Systems" in the Status menu opens the *Exploration Report* (`exp_open`, `exp_draw`, `exp_key`, report.c). It lists all 54 stars in number order as "NN Name". For each star it shows either "Unexplored", "No Habitable Planets" (explored, no planets), or one line per planet. Each planet line shows:

- the class;
- the owner as "(n)" or "(*)" if unowned. The owner is shown only when the player has an owned planet or a fleet recorded at the star (`player_at`, main.c); otherwise the field is blank;
- three figures: maximum population (`pop_max`) under "Pop", maximum industry (`ind_max`) under "Ind", and planet environment (`planet_env`) rounded down to a multiple of 5 under the heading "Soc". Like the other two columns this is the planet's potential: each turn the social environment `soc_env` moves by `rnd(5)` towards `planet_env` (`planet_turn`), so `planet_env` is the level the social environment will settle at. (Seen in the running game: Sabik planet 1 with Env 52/75 is listed as 90 40 75.)

Unlike the star-system report, this report shows the maximum population and industry **unrounded**, even for stars where the player has no presence.

### Task Force Report

"Task Force Report" in the Status menu (`task_open`, `task_draw`, `task_key`, report.c) lists the current player's fleets that contain ships, in fleet-slot order, 13 lines to a page. Each line starts with the fleet's star, or "In Flight" for a fleet in flight. The rest of the line is drawn by the fleet window's row routine (`fleet_row`, fleet.c) under the headings Dest, ETA, Hex, Trn, Mk1, Mk2, Mk3, Mk4, and also Sct without Advanced Rules. If the player has no ships, the report shows "No Ships". `task_draw` also totals the player's idle ships (fleets not ordered to move) at the current star, by type. The fleet window uses these totals to decide which columns to show.

### Full Map

"Full Map" (`fullmap_open`, `fullmap_draw`, `fullmap_cell`, report.c) shows the whole 34 × 23 galaxy in a 68 × 23 window. On CGA and Tandy displays in two-page mode, the screen is first switched to a single 80-column page. Each star is drawn as one glyph:

- At stars where the viewing player has a planet or fleet, the glyph encodes which of the four players have fleets there, as a 4-bit mask (glyphs 0xE6–0xF5), always including the viewer's own fleet.
- At such stars with no fleet at all, the glyph is 0xF6.
- Other stars are drawn as the plain glyph 0xE6.

Then the star names are written. With Advanced Rules, stars out of the player's range (`in_range`, fleet.c) are named in a dimmer colour. **Other players' fleets are therefore revealed only at stars where the viewer is present.** The main map follows the same rule (`map_draw`, map.c).

### File formats

#### RFTS.INI

RFTS.INI is written by SETUP.EXE and read at start-up by `config_load` (save.c). All integers are 16-bit little-endian.

| offset | size | content |
|---|---|---|
| 0 | 2 | version, must be 0x0A02 (bytes 02 0A) |
| 2 | 1 | display card: 0 EGA, 1 CGA, 2 Hercules, 3 Tandy, 4 CGA-type through the BIOS, 5/6 text with loaded font (6 = 350 lines), 7 EGA mode 10h (asm.asm notes) |
| 3 | 1 | high-resolution flag (`g_hires`; CGA 640-wide mode per asm.asm) |
| 4 | 1 | monochrome flag (`g_mono`; 1 turns all highlight colours into inverse/blink attributes) |
| 5 | 1 | video flags (`g_video_flags`), the three Setup items README.DOC describes: bit 0 set = do *not* wait for vertical retrace when switching screens (Setup's "Switch screens during vertical retrace", stored inverted); bit 1 "Composite Video Monitor" (composite CRTC tables); bit 2 "Alternate CGA Colors" (sets bit 2 of the CGA mode register, port 3D8h). See [The shipped README files](#appendix-the-shipped-readme-files-and-the-code) |
| 6 | 2 | sound on |
| 8 | 2 | star-twinkle animation on the map (`g_twinkle_on`, tested in `idle_hook`, map.c) |
| 10 | 2 | length L of the following string, including its terminating NUL |
| 12 | L | directory for saved games, e.g. "A:\" |

Error handling: if the file is missing, has another version, or cannot be read, a message is printed ("Error when opening setup file", "Setup file created by incompatible version of RFTS" or "Error when reading Setup file"), followed by "Please run SETUP", and the program exits. If the save directory and the program directory are on the same drive, and that drive is A: or B:, the game treats the system as floppy-based. It then asks for the "saved game disk" before each save or restore and for the "program disk" afterwards, and checks that RFTS.EXE can be opened (`disk_prompt`, save.c).

The copy in `game/` reads: version 0x0A02, card 6, flags 0, 0, 0, sound 1, twinkle 1, string length 1 (an empty directory name). The 16 bytes of the directory field hold a NUL followed by ":\20WARGMS\RFS": a 15-character path whose drive letter has been overwritten, with the length cut to 1. The file ends in CR LF, so it was evidently edited by hand. With an empty directory, every Save and Restore first calls `set_drive` with an invalid drive, which DOS ignores, and `chdir("")` (`disk_prompt`, save.c). In the running game (DOSBox) this gives no error: the file box shows "Current Directory C:\", the program's directory, and Save Game As writes the .RFS file there. So an empty save directory means the current directory.

For Hercules cards, a separate file HGC.FNT supplies 0x700 bytes of font (`hgc_font`, save.c).

#### The saved game (*name*.RFS)

Saved games are written to the save directory as `XXXXXXXX.RFS`. The first eight characters are the name chosen in the file box, padded with blanks to 8 (`save_name_set`, save.c; `file_choose`, win.c). The file is opened read/write in binary mode with create, but *without* truncation (`open(name, 0x8102, 0x180)`), so an older, longer file keeps its tail. The tail is never read. The file is a raw dump of the game's arrays (`game_save`, `game_load`, save.c). Its layout is fixed except for the names at the end (checked against a save written by the game: 11,796 bytes, game length 40 at 11696, the four names ending the file):

| offset | size | content |
|---|---|---|
| 0 | 2 | file version, 8 (only 8 is accepted when loading) |
| 2 | 1620 | stars: 54 × 30 bytes (STAR) |
| 1622 | 2808 | planets: 108 × 26 bytes (PLANET) |
| 4430 | 4536 | production orders: 108 × 42 bytes (PLAN), one per planet |
| 8966 | 110 | players: 5 × 22 bytes (PLAYER); slot 0 unused |
| 9076 | 130 | computer-player state: 5 × 26 bytes (AI) |
| 9206 | 2376 | fleets: 108 × 22 bytes (FLEET); slot 0 unused |
| 11582 | 12 | the two xenophobe fleets: 2 × (row, column, on-map flag) |
| 11594 | 24 | the 12 option flags, in the order of the Optional Rules list |
| 11618 | 62 | the 31 production-cost values (see [Production costs](#production-costs)) |
| 11680 | 12 | movement points of the 6 ship types: scouts, transports, Mark 1–4 (defaults 10, 5, 5, 8, 12, 17) |
| 11692 | 2 | turn number |
| 11694 | 2 | initial RPs (the set-up value, `g_init_rps`) |
| 11696 | 2 | game length |
| 11698 | 2 | production-turn flag (1 = Movement and Production) |
| 11700 | 2 | the player whose turn it was |
| 11702 | 2 | overwhelming victory still possible |
| 11704 | … | for players 1–4: a 2-byte length L (including the NUL), then L bytes of the player's name |

Record layouts (byte offsets; bit fields are allocated from the low bit up, as MSC does):

- **STAR (30 bytes).** +0 row, +2 column, +4 `seen[0..4]` (explored, per player), +0E..+16 five words not yet understood, +18 number of planets, +1A index of the first planet, +1C nova state (0/1/2).
- **PLANET (26 bytes).** +0 star, +2 orbit number. +4 bit field: class (2 bits: Primary, Secondary, Tertiary, Hostile), "orders given" flag (1 bit), event (3 bits). +6 owner, +8 original owner, +0A maximum population, +0C population, +0E maximum industry, +10 industry, +12 social environment, +14 planet environment, +16 defence, +18 armies (Advanced Rules).
- **PLAYER (22 bytes).** +0 home star, +2 RP pool, +4/+6/+8 RPs spent on ship, industry and range technology, +0A develop, +0C battles, +0E conquest, +10 destruction. +12 bit field: develop weight (3 bits), battles weight (3), player level (2), conquest weight (3), destruction weight (3), ship-technology level (2). +14 bit field: industry-technology level (2), range-technology level (2), "has moved this turn" (1), "may still produce this turn" (1).
- **FLEET (22 bytes).** +0 star, +2 bit field: owner (3 bits) and state (5 bits; 0 idle, 1 ordered, 2 in flight). +4 hex position, +8 destination (a star, or −(planet+1)), +0A six ship counts: scouts, transports, Mark 1, Mark 2, Mark 3, Mark 4.
- **PLAN** (42 bytes, `g_plans`): one planet's production orders, see [Production and the economy](#production-and-the-economy). **AI** (26 bytes, `g_ai`): see [The computer player's record](#the-computer-players-record).

**Loading** (`game_load`, `game_restore`, save.c):

- The file version is checked. Any other version gives "Unable to read file / File created by incompatible version of RFTS" (and the file is left open).
- The arrays are read back. The saved "player whose turn it was" is read into a separate variable (`g_resume_player`), not into the current player.
- The star grid and the per-star fleet table are rebuilt (`grid_init`, newgame.c; `fleets_reindex`, fleet.c).
- The current turn is then broken off. In the main loop, every player's `ai_turn` is run, and the turn restarts **without** the end-of-turn sequence. Players who had already moved keep their "has moved" bit and are skipped.
- The player who was moving when the game was saved keeps their saved "may still produce" bit, instead of having it set from the production-turn flag (`turn_begin`, main.c). So they resume at the same step: production or movement.

A game restored from the set-up screen returns there. The player types can still be changed before Start, which allows humans and computers to swap seats. The galaxy is not regenerated when a game has been restored (`setup_screen`, newgame.c).

**Not saved:**

- The nova countdown `g_nova_timer`.
- The game-over flag.
- Two computer-player variables outside the AI table: the early-attack marker `g_early_attacker` (main.c) and the per-player colonist count `g_ai_col_ordered` (ai.c). Loading does not reset them either. After a restore the marker keeps the value of the session (0 after program start), so before turn 10 a restored game may allow, or block, an early computer attack differently from the saved game. For the colonist count see [Production](#production).

Everything else the computer players read is saved or recomputed (`g_starfleet` is rebuilt by `fleets_reindex`).

After a restore within one run of the program, the nova countdown keeps its last value. After a fresh start it is 0, which makes a pending unstable star more likely to explode.

Restoring inside a running game also rebuilds the option, cost and movement windows, and always the production and fleet windows too. Bug: the code compares an uninitialised local with the Advanced Rules flag; it was evidently meant to hold the flag from before the load, so that the windows are rebuilt only when the flag changes (`game_restore`, save.c). Its stack slot always holds a window-list address left there by `win_unlink`, called just before from `menu_run` (main.c), so the test is always true. Rebuilding is correct in either case, so there is no visible effect.


## Production and the economy

This section describes how *Reach for the Stars* v3.01 turns planets into Resource Points (RPs), how RPs are spent in the **Prod Orders** window, how tech levels rise, and how each planet's population, environment and industry change from turn to turn, including the five planet events. The main source is `prod.c`. The cost table is set up in `newgame.c`, and the end-of-turn income is added in `main.c`.

Two option switches change the economy a great deal. Both are set in the Optional Rules dialog:

- **Advanced Rules** (option 10), called *Advanced* below; the game without it is *Standard*.
- **Natural Disasters** (option 2). It turns on earthquakes, pollution and plague.

Rules that differ by player level use `PLAYER.level` (0 Beginner, 1 Experienced, 2 Veteran, 3 Human). Functions cited without a file are in prod.c.

### Planet figures

Each planet stores the following figures. The star-system report shows them in pairs: population current/maximum, industry current/maximum, environment social/planet, and defence PDBs/armies. "Defence" here means Planetary Defence Bases (PDBs) and, under Advanced only, armies.

| Figure | Field (`PLANET`) | Meaning in the code |
|---|---|---|
| Population | `pop_cur`; `pop_max` | current; maximum |
| Industry | `industry`; `ind_max` | current; maximum |
| Social environment | `soc_env` | 0..100. It drifts towards the planet environment. |
| Planet environment | `planet_env` | 0..100 |
| PDBs | `pdbs` | planetary defence bases |
| Armies | `armies` | used only under Advanced |
| Owner, original owner | `owner`, `orig_owner` | A planet whose owner is not its original owner counts as *conquered*. |

Planet slot 0 is never used. Production loops run over planets 1..107.

### When production happens

- **Production is every other turn**: odd turns are "Movement and Production" turns, even turns "Movement Only" (`g_prod_turn`; see [Production turns and movement-only turns](#production-turns-and-movement-only-turns)). On a production turn each player gets a "may produce" bit (`PLAYER.may_produce`).
- A human player opens the Prod Orders window by selecting a star where he owns a planet (`star_select`, main.c; `plan_begin`). A computer player's orders are written by `ai_production` (ai.c), and `plan_endturn` then carries them out at once, in that player's own segment of the turn.
- A human ends production in one of three ways (`plan_button`; `cmd_key`, main.c):
  - **End Production** button;
  - **EndTurn** on the command bar: if production was not ended, `plan_endturn` runs anyway;
  - **AutoTurn**: the computer's `ai_production` fills in the orders first.
- **Planet growth and events run on every turn**, production turn or not. They run for every planet with population > 0, in the end-of-turn sequence after fleet movement and before combat (`turn_end`, main.c; `planet_turn`; see [The end of a turn](#the-end-of-a-turn)).

### Planet RPs and the global pool

The first time a planet is looked at in a turn, its order record is reset and the planet's own RP income for the turn is computed. This is also done at the end of production for any planet that was not looked at. `plan_init`

- **Planet RPs (shown as GPP):**
  `RP = industry × social_env / 16 + 2 × pop`
  - In Standard, `pop` is the current population capped at the maximum population. In Advanced it is the current population, uncapped.
  - Under Advanced, the industry-tech level *L* (0..3, with 3 counting as 4) adds `L × RP / 4`. So the four levels give +0 %, +25 %, +50 % and +100 %.
  - `plan_init`. The RP summary recomputes the same figure as "GPP" in `plan_rpshow`.
  - Checked in the running game (standard rules, turn 1, Sabik planet 1: Pop 50/90, Ind 15/40, Env 52/75): 15 × 52 / 16 + 2 × 50 = 48 + 100 = 148, the GPP shown.
- **Cost multiplier.** Under Advanced, a conquered planet has a cost multiplier of 2 for most items (the items marked "mult" in the table below); every other planet has 1. In the Standard game the multiplier is always 1. `plan_init`
- **Interdiction.** A planet is *interdicted* if either:
  - another player has a fleet at its star containing transports or Mark 1–4 warships (scouts alone do not count), or
  - one of the two Xenophobe fleets is on its hex.

  An interdicted planet can spend only its own RPs, and the RP summary shows "INTDCT" instead of the global RPs. `plan_init`, `plan_calc`, `plan_rpshow`
- **Budget.** The budget of a planet that is not interdicted is its own remaining RPs plus the player's global RPs, but at most 25,000 of the global RPs count. `plan_calc`
- **Paying for an order:** `plan_charge`
  - A cost is taken from the planet's RPs first. Any shortfall is taken from the player's global RPs, and the planet records how much it borrowed.
  - A refund (an order lowered) first repays the borrowed amount to the global pool. The rest goes back to the planet's RPs.
- **Automatic upkeep.** When a planet's orders are reset, three items are immediately set to the most the budget allows, and paid for, in this order:
  1. Service Population (up to the whole population)
  2. PDB Maintenance (up to all existing PDBs)
  3. Army Maintenance (up to all existing armies)

  `plan_init`
- **Leftover RPs.** At the end of production, a planet's unspent RPs are added to the owner's global RPs. This happens only while the pool is below 28,000, or while it is below 30,000 and the leftover is at most 2,000. Otherwise the pool is set to exactly 30,000. A pool just under 28,000 can therefore still be pushed above 30,000 by a large leftover. `plan_produce`
- **Other income at the end of every turn** (`turn_end`, main.c): interest of 1/16 of the pool for every player in Standard, +200 RPs for Veterans with option 9, +50 RPs for Experienced and Veteran players under Advanced. The exact rules are in step 11 of [The end of a turn](#the-end-of-a-turn). The manual gives the interest (6.25 %) "per production phase" (§5.1); the code pays it every turn, movement-only turns included, so twice per production cycle.
- **Overflow.** The pool is a signed 16-bit number. The cap above evidently keeps it inside 16 bits, but the interest (and the +200 and +50) is not capped. In Standard a pool of about 29,000 or more at the end of a production turn overflows to a large negative value after the next one or two interest payments: 30,000 → 31,875 → 33,867, stored as −31,669. Bug: the cap is missing in `turn_end`. A negative pool makes the budget of every planet negative (`plan_calc`); since the service, PDB-maintenance and army-maintenance limits are not clamped at 0, `plan_init` then enters negative upkeep orders (from reading the code, not tested). Interest on a negative pool is negative and can wrap the pool back to a large positive value.
- **Starting RPs** default to 200 per player. The Production Costs dialog can set them from 200 to 3,000 in steps of 100 (`game_new`, `costs_window`, `costs_read`, newgame.c; see [Production costs](#production-costs)).

### The production orders and their costs

The Prod Orders window lists the following order fields. Some appear only in Standard or only in Advanced. For each field the window shows the limit "(Max)", the units ordered and their RP cost. `plan_labels`, `plan_draw`, `plan_limits`

The unit cost of each field is (`plan_set`):

| # | Field | Shown in | Cost per unit |
|---|---|---|---|
| 1 | Industry | both | mult × Industry cost |
| 2 | Social Env | both | mult × Social Env cost |
| 3 | Planet Env | both | mult × Planet Env cost |
| 4 | Service Pop | both | service cost (see below), no multiplier |
| 5 | PDB Maint | Standard | mult × PDB maintenance[ship-tech level] |
| 6 | PDB New | both | mult × PDB price[ship-tech level] |
| 7 | Army Maint | Advanced | mult × 4 |
| 8 | Army New | Advanced | Army cost, no multiplier |
| 9 | Colonists | both | Transport cost, no multiplier |
| 10 | Scouts | Standard | mult × Scout cost |
| 11–14 | Mark 1 – Mark 4 | both | mult × Mark *n* cost |
| 15 | Ship Tech | both | 1 RP per point |
| 16 | Nav Tech | Advanced | 1 RP per point |
| 17 | Ind Tech | Advanced | 1 RP per point |

**Service population cost** (`plan_svcost`):

- Under Advanced, on a planet that is not conquered, the cost depends on the social environment:

  | Social environment | Cost |
  |---|---|
  | above 90 | 4 |
  | above 75 | 3 |
  | above 60 | 2 |
  | otherwise | 1 |

- Otherwise the cost is 1.
- A computer player's planet (owner level < 3) pays 1 less whenever the cost is above 1.

**Default costs and the ranges allowed in the Production Costs dialog** are listed in [Production costs](#production-costs) (`costs_std`, `costs_opt10`, `costs_window`, `costs_read`, newgame.c). Prices are in RPs; tech figures are cumulative RP totals, edited in hundreds. "Transports" in that table is the price of a colonist. The PDB price and PDB maintenance are picked by the owner's *ship*-tech level (`PLAYER.tech_ship`): the same 2-bit level that unlocks Mark 2–4.

The cost table is set to the Standard defaults at program start (`speeds_init`, setup.c) and replaced by the Standard or Advanced defaults whenever the Optional Rules dialog is closed with Done (`opt_dialog`, newgame.c), which discards earlier edits. It is changed otherwise only by the Production Costs dialog (`costs_read`) and by loading a game, which reads all 31 values from the file (`game_load`, save.c). `game_new` does not reset it, so a new game started in the same session keeps the previous game's costs, including loaded ones, unless the Optional Rules dialog is confirmed again.

### Limits on each order

Every time an order changes, `plan_calc` recomputes each field's limit. Most limits combine a physical cap with what the budget can pay: `budget / unit cost + amount already ordered`.

The physical caps use a **shipyard capacity**:

- Standard: `industry − (Mark 1–4 already ordered)`
- Advanced: `industry / 8 − (colonists + Mark 1–4 already ordered)`

The field limits are:

1. **Industry.**
   - Cap: maximum industry − current industry.
   - Advanced: also at most population / 2.
   - Then limited by the budget.
2. **Social Env.** The smallest of:
   - 100 − current social environment
   - what the budget pays for
   - `100 / (mult × cost)`

   So at most about 100 RPs can go into it per turn. With the Standard cost of 4, that is +25 a turn.
3. **Planet Env.** The same rule with the Planet Env cost. That is +12 a turn at the Standard cost of 8, and +10 at the Advanced cost of 10.
4. **Service Pop.** The smaller of the population and what the budget pays for.
5. **PDB Maint** (Standard). The smaller of the existing PDBs and what the budget pays for.
6. **PDB New.**
   - Advanced: `min(industry / 8, 2 × armies − PDBs)`, not below 0.
   - Standard, on a planet still held by its original owner: `min(50 − PDBs, 5)`, not below 0. So a planet adds at most 5 PDBs a turn, and only while it has fewer than 50.
   - Standard, on a conquered planet: 0.
   - Then limited by the budget.
7. **Army Maint.** The smaller of the existing armies and what the budget pays for.
8. **Army New** (Advanced, original owner only). `population / 8 − colonists ordered`, limited by the budget, not below 0.
9. **Colonists.**
   - Advanced: 0 on a conquered planet. Otherwise `population / 8 − new armies ordered`, but at most `colonists already ordered + shipyard capacity`.
   - Standard: `population / 4`. If the population is above its maximum: `max / 4 + (pop − max)`. A conquered planet is capped at 5.
   - If the star is **unstable** (the nova warning), the limit becomes `population − 1` instead, so the planet can be evacuated.
   - Finally limited by the budget, not below 0.
10. **Scouts** (Standard). At most 5 a turn, limited by the budget.
11. **Mark 1.** Limited by the budget and by `amount ordered + shipyard capacity`.
12. **Mark 2–4** (fields 12–14). The same as Mark 1, but each is allowed only at ship-tech level ≥ 1, ≥ 2 and ≥ 3 respectively. That is, the levels shown as 2, 3 and 4.
15. **Ship Tech.**
    - 0 once the player has the top level.
    - Otherwise: the RPs still missing to the top threshold, minus what the player's other planets have already put into ship tech this turn.
    - Also limited by `budget / mult` (note: divided by the multiplier although the cost is 1 RP per point).
    - At most 100 per planet per turn.
16. **Nav Tech** (Advanced). Analogous to Ship Tech, against the top nav-tech threshold.
17. **Ind Tech** (Advanced). Analogous to Ship Tech, against the top industry-tech threshold. It is always 0 on a conquered planet.

A field whose limit before the budget is applied is 0 or less is drawn blank. The cursor skips fields whose current limit is 0. `plan_calc`, `plan_draw`, `plan_key`

### Entering orders

- **Moving between fields:**
  - Right, Down, Enter and Tab move to the next field.
  - Left and Up move to the previous field. So does Backspace, when no number is being typed.
- **Typing a number:**
  - Digits type a new value. A digit that would make the value exceed the field's limit is refused with a buzz.
  - While typing, Backspace removes the last digit.
- **Committing a value.** A value takes effect when the cursor leaves the field. The difference from the old value is charged or refunded through `plan_set` and `plan_charge`, and all limits are then recomputed. `plan_key`, `plan_set`
- **Buttons** (`plan_button`, `plan_buttons`):
  - **Advice** fills in the current planet's orders with the computer players' own production routine (`ai_produce`).
  - **Next Planet** and **Prev Planet** cycle through the player's planets. They are enabled only when the player has more than one planet.
  - **End Production** is greyed out until every planet of the player has been looked at this turn.
- **RP summary** (`plan_rpshow`). Beside the orders the window shows:
  - Global RPs (or INTDCT)
  - Planet RPs
  - GPP
  - for each tech (Ship; plus Nav and Ind under Advanced): the RPs accumulated, *including the amounts ordered so far this turn on planets already looked at*; the level these RPs would reach (shown 1–4); and the cumulative RPs needed for the next level (blank at level 4).

### Carrying out the orders

At the end of a player's production, every owned planet with population > 0 is processed in index order. Planets not looked at get the automatic orders described above. `plan_endturn` calls `plan_produce` for each planet:

- **Industry, social environment and planet environment** each increase by the amounts ordered.
- **Armies** (`armies` is the current armies figure):
  - Armies that were not maintained return to the population: `pop += armies − army_maint`.
  - The planet's armies become `army_maint + army_new`.
  - New armies are taken from the population.
- **PDBs:**
  - Advanced: PDBs += new PDBs, but never more than 2 × armies.
  - Standard: PDBs = PDB_maint + PDB_new. Unmaintained PDBs are lost.
- **Tech RPs.** The Ship, Nav and Ind tech RPs ordered are added to the player's accumulated tech RPs.
- **Ships.** All ships ordered join the player's fleet at the planet's star, or form a new fleet there (`fleet_add`, fleet.c).
  - If the star is a **nova remnant**, the ships are not created.
  - Colonists are taken from the population either way.
- **Population and service.** Population and the service-population order are both reduced by `colonists + new armies − disbanded armies`.
- **Leftover RPs** go to the global pool as described above.

Then, for each tech (`plan_endturn`):

- **Ship-tech level** (`PLAYER.tech_ship`) = the highest *t* (0..3) whose threshold is ≤ the accumulated ship-tech RPs.
- **Advanced only:**
  - Nav-tech (range) level (`PLAYER.tech_r`) is raised (never lowered) to the highest level reached. A flag (`g_nav_up`) is set so the range display is updated.
  - Industry-tech level (`PLAYER.tech_i`) is set like the ship-tech level.
- Levels therefore change only at the end of production. A new Mark type becomes available on the next production turn.

### Planet growth (every turn)

`planet_turn` runs these steps in order:

1. **Overpopulation.** If population > maximum population:
   - Advanced: the population is cut to the maximum.
   - Standard: the planet environment drops by 5. If it would go below 0, the planet dies (see below).
2. **Social drift.**
   - If the social environment is below the planet environment, it rises by `rnd(5)`. If it is above, it falls by `rnd(5)`.
   - It is then clamped to 0..100. It can overshoot the planet environment.
3. **Advanced improvements.** If social ≥ 80 and planet environment ≥ 80, two independent rolls are made. Each succeeds if `rnd(7) − class + 4 > 7`, which is a chance of 4/7, 3/7, 2/7 and 1/7 for Primary, Secondary, Tertiary and Hostile planets.
   - First roll: maximum population +5 (cap 100).
   - Second roll: maximum industry +5 (cap 200).
4. **Population change.** If population > 0:
   - Base change by social environment:

     | Social environment | Base change |
     |---|---|
     | below 40 | −1 |
     | 40–60 | 0 |
     | 61–80 | +1 |
     | above 80 | +2 |

   - On a planet held by its **original owner**, two more terms apply:
     - Let `n = social × 4 / 40 − 4`, that is `social/10 − 4`, from −4 to +6. If `n < 0`: `n += rnd(−n)`, giving a value from n+1 to 0. If `n > 1`: `n −= rnd(n/2)`. Add n.
     - If service population < population, subtract `(pop − service) / 8 × 3 + 3`.
   - Conquered planets get only the base change.
   - Population and the service figure both change by the result. Service is clamped to 0..population.
   - A planet whose population falls below 1 dies.
   - Population growth itself is not capped by the maximum. Overpopulation is dealt with on the following turn (step 1).
5. **Death of a colony** (`planet_kill`):
   - Owner, original owner, population, industry, social environment, PDBs, armies and the current event are all cleared.
   - The maximum population is capped at 90 and the maximum industry at 100.
   - The planet environment is kept.

Planets whose owner is not their original owner are also subject to rebellion (below). `planet_turn`, `planet_kill`

### Planet events

A planet has one current event: 1 riots, 2 rebels, 3 quakes, 4 pollution, 5 plague. At the start of the event step, riots, rebels and quakes are cleared, and so is any event on a planet with no population. Pollution and plague persist until they end. `planet_turn`

**Riots.** If population > 0 and the service population is below the population:

- A riot breaks out with a chance that depends on the owner:

  | Owner's level | Chance (`rnd(100) ≤ n`) |
  |---|---|
  | Veteran (2) | 0 % |
  | Experienced (1) | 25 % |
  | Beginner (0) or Human (3) | 50 % |

- Let `n = (pop − service) / 8 + 1`.
- If `rnd(33) < n`, the industry is wiped out. Otherwise industry falls by `n/2 + 1` (not below 0).
- If population ≥ 6, the social environment is divided by 4.
- Riots never touch the planet environment, although the manual lists "pollution of the environment" among the effects of underservicing (§5.1).

**Rebels.** These apply to conquered planets only:

- Standard: rebels rise when `2 × PDBs < population`.
  - Let `m = pop − 2×PDBs`. PDBs fall by `rnd(m/4) + m/4 + 1`. Since `rnd(0) = 1`, the loss is at least 2.
  - If PDBs fall below 1, they are set to 0, the planet **reverts to its original owner**, and the event is cleared.
- Advanced: the same with `4 × armies` in place of `2 × PDBs`, armies losing the amount. Afterwards PDBs are capped at 2 × armies.

**Natural Disasters** (option 2). These apply to planets with population > 0:

- **Endings:**
  - Pollution ends when `industry < rnd(90)+10`. Under Advanced it ends when `rnd(150)+50 > industry`.
  - Plague ends when `pop < rnd(60)+10`. Under Advanced it ends when `rnd(140)+60 > pop`.
- **New disasters.** Otherwise there is a 2 % chance (`rnd(100) < 3`) of a new disaster. This can replace a riot or rebellion set in the same turn.
  1. It starts as a **quake**.
  2. It becomes **plague** if `pop > rnd(60)+10` (Advanced: `rnd(100)+50`).
  3. It then becomes **pollution** if `industry > rnd(90)+10` (Advanced: `rnd(140)+70`). Pollution takes precedence over plague.
- **Effects** apply in the same turn, including the turn a disaster starts. Population never falls below 1 from these effects.

  | Event | Population | Other effects |
  |---|---|---|
  | Quake | −rnd(10) | industry −(rnd(3)−1); PDBs (Advanced: armies) −(rnd(3)−1) |
  | Pollution | −rnd(5) | planet environment −rnd(5); industry −1; Advanced: armies −rnd(5), then PDBs capped at 2 × armies |
  | Plague | −rnd(10) | social environment −rnd(10); Advanced: armies −rnd(5), then PDBs capped at 2 × armies |

  - Every other figure has a floor of 0.
  - If a quake, pollution or plague drives the PDBs or armies below 0, a conquered planet reverts to its original owner.

### Notes and uncertainties

- Costs are doubled only for *conquered* planets, and only under Advanced Rules (`plan_init`); a computer player's own planets pay the same prices as a human's. The only discount for computer players is the 1-RP reduction in service cost.
- Each limit is computed from the budget at the moment the field is edited, and every charge recomputes all limits (`plan_charge` → `plan_calc`), so orders can never overdraw the global pool. This holds for human and computer orders alike (`ai_produce`, ai.c): the budget is read from `g_cur_player`'s pool and charged to the planet owner's, which are the same player on every path. The pool can still become negative, but only through the overflow of the uncapped end-of-turn income (see [Planet RPs and the global pool](#planet-rps-and-the-global-pool)).
- In `plan_endturn` the ship-tech level is updated for the player passed in, but the nav and industry levels for `g_cur_player`. The two are the same at every call site.
- The service order is a standing state, not a per-turn order. `planet_turn` adds each turn's growth to it, landing colonists are added to it (`fleets_move`, fleet.c), a new colony starts fully serviced, emigrants and recruits are taken off it (`plan_produce`), and it is saved with the game. The number of unserviced people set at the last production turn therefore keeps causing riots and growth penalties on the movement-only turn that follows.


## Fleets, the map and movement

This section covers task forces (the code's fleet table), the hex map they move on, distances and ranges, the Task Force Control window, movement at the end of the turn, and exploration. The game calls a fleet a "Task Force" (TF), and the fleet window is titled "TFC:" followed by the star's name. Two options change movement: **Solar Debris effects** (option 4) and **Advanced Rules** (option 10).

### The map and its coordinates

The galaxy is a grid of **34 columns by 23 rows** of hexes, and it **wraps in both directions**, so it is a torus. Columns run 0–33 and rows 0–22. The grid has a cell for every hex (`g_grid[34][23]`). A cell holds −1 for empty space, 0–53 for a star (its index), or 54 + a type for a debris hex (`grid_init`, newgame.c; the code's tables are `g_neb` and `g_nebtype`, and the map draws these hexes as nebulae). The map has 35 debris hexes, all of type 1, so their code is 55 (see [The map](#the-map) for their positions). The movement code treats any code of 55 or more as debris (`fleets_move`, fleet.c).

The hexes are laid out in vertical columns. **Odd-numbered columns sit half a hex lower** than even ones (`odd_col`, map.c). Each hex is drawn as 2 × 2 characters (`hex_putc`, map.c).

A note for readers of the source: in the position structures (stars, fleets), the field called `x` holds the **row** and `y` holds the **column**. For example, `g_grid[fleet.y][fleet.x]` reads a fleet's own hex.

#### The six directions

Movement goes one hex at a time in one of six directions. What a step does to row and column depends on whether the current column is even or odd (`hex_step`, fleet.c):

| Dir | Heading | Even column (row, col) | Odd column (row, col) |
|---|---|---|---|
| 1 | north | (−1, 0) | (−1, 0) |
| 2 | north-east | (−1, +1) | (0, +1) |
| 3 | south-east | (0, +1) | (+1, +1) |
| 4 | south | (+1, 0) | (+1, 0) |
| 5 | south-west | (0, −1) | (+1, −1) |
| 6 | north-west | (−1, −1) | (0, −1) |

After the step, a column of −1 becomes 33 and 34 becomes 0. A row of −1 becomes 22 and 23 becomes 0 (`hex_step`). Direction 0 means "stay".

#### Distance

The distance between two hexes is the number of hex steps between them (`hex_dist`, fleet.c). With column difference *dc* and row difference *dr*:

- let *h* = 1 if the target lies in the direction in which the starting column is "behind". That is, *h* = 1 when the target is above (smaller row) and the starting column is even, or when it is not above and the starting column is odd. Otherwise *h* = 0.
- distance = |dc| + |dr| − min(⌊(|dc| + *h*) / 2⌋, |dr|).

Distances on the torus (`star_dist`, fleet.c) try the target at four positions: as it is, shifted by ±34 columns, and shifted by ±23 rows. The side of each shift is chosen by which half of the map the starting hex is in: shift columns by −34 if the start's column is below 17 (else +34), and rows by −23 if its row is below 11 (else +23). The smallest of the four `hex_dist` values is the distance. `star_dist` is used for every distance in the game: ranges, the fleet window's ETA, the computer players' choices, home placement, xenophobes.

I checked the formulas outside the game by re-implementing `hex_dist`, `star_dist`, `star_dir` and `hex_step` exactly. Over all 782 × 781 pairs of hexes, `star_dist` equals the true shortest number of `hex_step` moves on the wrapping grid, and it is symmetric. The largest distance on the map is **20 hexes**.

#### Heading toward a target

`hex_dir` (fleet.c) picks the direction from one hex toward another. Let *dc* be the target's column minus the start's, *dr* the start's row minus the target's (positive when the target is "north"), *a* = |dc| and *b* = |dr|. The comparison is done in floating point: `a * 1.5`.

- **Odd start column.** If *dr* ≥ 0: north when 1.5·*a* ≤ *b*, otherwise north-east (*dc* ≥ 0) or north-west. If *dr* < 0: south when 1.5·*a* < *b*, otherwise south-west (*dc* < 0) or south-east.
- **Even start column.** If *dr* > 0: north when 1.5·*a* < *b*, otherwise north-west (*dc* < 0) or north-east. If *dr* ≤ 0: south when 1.5·*a* ≤ *b*, otherwise south-west (*dc* < 0) or south-east.

`star_dir` (fleet.c) applies this toward whichever wrapped copy of the target `star_dist` found nearest. In the same exhaustive check, repeating `star_dir` + `hex_step` always reached the target in exactly `star_dist` steps. **Fleets therefore always fly a shortest path**, and the ETA shown in the window is exact unless debris stops the fleet.

### Task forces (the fleet table)

There are 108 fleet slots. Slot 0 is never used, so **at most 107 task forces** can exist at once (`fleets_init`, `fleet_new`, fleet.c). Each slot holds:

- the star it is at;
- its owner (1–4; 0 marks a free slot);
- a state: **0 idle**, **1 ordered** (given a destination this turn, still at the star), **2 in flight**;
- its current hex;
- its destination: a star number 0–53, or −1, −2, −3 for the first, second or third planet of its own star;
- six ship counts.

The six ship counts, in the order they are stored (`fleet_row`, `fleet_init`, fleet.c; `plan_produce`, prod.c):

| Slot | Ship type | Column in the TFC window |
|---|---|---|
| 0 | Scouts | Sct (not shown with Advanced Rules) |
| 1 | Transports | Trn |
| 2 | Mark 1 | Mk1 |
| 3 | Mark 2 | Mk2 |
| 4 | Mark 3 | Mk3 |
| 5 | Mark 4 | Mk4 |

The production orders list colonists first and scouts second. `plan_produce` swaps them when it hands new ships to `fleet_add`.

For each star and player, a table keeps one **primary idle task force** (`g_starfleet[54][5]`). New ships, arriving fleets and merged fleets all go into it. Combat looks only at this table (`combat_check`, combat.c). So **fleets in flight never fight and are never stopped** by enemies on their way, and only idle ships at a star take part in a battle there.

#### Creating and adding ships

`fleet_add(star, player, …)` (fleet.c) adds ships to the player's primary task force at the star, creating one if needed. A new task force starts idle, with its destination set to its own star and its position on the star's hex (`fleet_new`). If no slot is free, `fleet_new` returns 0. All 107 slots are shared by the four players. They can fill up, for example by pressing New TF repeatedly, since empty task forces are removed only by `fleets_merge` at the end of the player's turn. Arriving and merging fleets free their own slot first, so they are always placed, and most computer-player splits check the result and keep the ships. Ships produced at a star without a primary task force (`plan_produce`, prod.c), retreating ships (`combat_retreat`, combat.c), transports in the colonise dialog (`colonise`, colony.c) and ships moved into a new task force in the fleet window (`fleet_transfer`) are then lost.

**Ships added at a star that has gone nova are lost.** If the star's nova state (`STAR.nova`, +1C) is 2 or more, `fleet_add` does not store the ships. It only centres the map on the star, flashes the player's marker there and plays a "zap" sound (`fleet_add`). This covers newly built ships and fleets arriving at an exploded star.

#### Merging (end of each player's turn and of each phase)

`fleets_merge(p)` (fleet.c) runs after each player's turn, after movement, after space combat, after planet combat and at the very end of the turn (`main`, `cmd_key`, `turn_end`, main.c). It does three things:

1. It clears the primary-task-force entry for every star whose primary task force is no longer idle.
2. It frees every task force of the player whose six ship counts are all zero.
3. It folds every other idle task force (destination equal to its own star) into the primary one at its star.

So **splits made with "New TF" only last if the new task force is given a destination**. Anything left idle is merged back by the next merge pass.

`fleets_reindex` (fleet.c) rebuilds the primary table from scratch when a game is loaded: for each star and player, the idle task force in the highest-numbered slot becomes primary (`game_load`, save.c).

### Speed

A task force moves as fast as its **slowest ship type present** (`fleet_speed`, fleet.c). Types with zero ships do not count, and an empty task force gets 999.

Default speeds, in hexes per turn (movement points) (`speeds_init`, setup.c):

| Scouts | Transports | Mark 1 | Mark 2 | Mark 3 | Mark 4 |
|---|---|---|---|---|---|
| 10 | 5 | 5 | 8 | 12 | 17 |

The player can change these before a game in the **Movement Points** dialog: each value 1–30, and the Scouts line is left out with Advanced Rules (`moves_window`, `moves_edit`, newgame.c). The defaults are set once at program start, and neither a new game nor the Optional Rules dialog resets them. The speeds are saved with the game (`game_save`, save.c). Nothing else in the code changes them. In particular, **speed does not depend on technology**: navigation technology affects only range (see below).

The window shows **ETA = (distance − 1) / speed + 1** turns, in integer division (`fleet_row`, fleet.c). That is distance ÷ speed rounded up. The distance is measured from the task force's current hex to the destination star. "---" is shown instead when the task force has no ships. The Task Force Report also prints the distance in hexes: `fleet_row` called with its "wide" flag from `task_draw` (report.c). The fleet window itself does not print it (the game's README.DOC says so too).

### Range (Advanced Rules only)

With Advanced Rules, a player can only send fleets to stars **within range** (`fleet_order`, fleet.c). `in_range(star, player)` (fleet.c) is true when either:

- the player owns a planet at that star; or
- the star is at most *R* hexes (`star_dist`) from any star where the player owns a planet.

*R* comes from the player's range (nav) technology level `PLAYER.tech_r`, through the table `g_range`:

| Range level | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| R (human player) | 3 | 4 | 5 | 7 |
| R (computer player) | 3 | 5 | 6 | 7 |

The extra hex for levels 1 and 2 applies to every computer player (`PLAYER.level` < 3) (`in_range`). The manual gives the bonus "at each Nav Tech level except level four" (§12), which would include the starting level (shown as Nav 1, code level 0); the code gives none there.

Range counts only from **owned planets**. Fleets give no range, and neither do planets the player once owned (only the current owner counts).

The range level rises only with Advanced Rules, when the player's accumulated Nav Tech RPs reach a threshold. The default thresholds are 0, 400, 1500 and 4000 RPs for levels 0–3. The level never goes down (`plan_endturn`, prod.c; `costs_opt10`, newgame.c). Every player starts at level 0 (`game_new`, newgame.c).

Without Advanced Rules, human orders are never range-checked. The computer players still call `in_range` when picking a base star (`ai_pick_base`, ai.c). With the level fixed at 0, that gives them a 3-hex radius around their colonies.

Where range is used:
- `fleet_order` rejects an out-of-range destination (double buzz) and **resets the task force to idle at its star**, which also cancels any earlier order.
- Typing a star name in the destination field ignores stars out of range, as if their names did not match (`fleet_key`).
- On the map, names of stars out of range are drawn in a dim colour (`map_draw_adv`, map.c), and the same happens in the Full Map (`fullmap_cell`, report.c).

(Bug: in the planet-attack phase, typing a planet number calls `fleet_order` with the planet code −1…−3. README.DOC documents typing the number, and without Advanced Rules the code is accepted unconditionally, so it was meant to be accepted. With Advanced Rules the code goes through `in_range`, which reads `g_stars[−1…−3]`, that is, the variables just before the star table: the production window's field rectangle, option flags, a map-drawn flag and the Exploration Report window record. For orbit 1, for example, the "star" lies at hex (row of the last production field + 1, 22), and with Enhanced Veterans on the order is also accepted if the attacker owns planet 1. If the test fails, the task force is reset to idle with a double buzz, although the window still shows "Planet n ATK". The fleet sent into the attack phase is normally already ordered against a planet by `combat_planets`, combat.c, so this matters only for task forces whose target is retyped.)

### Giving orders: the Task Force Control window

The window (`fleet_init`, `fleet_open`, fleet.c) is 38 × 10 characters. It has a header row:

```
Dest      ETA Trn Mk1 Mk2 Mk3 Mk4 Sct
```

The Sct column is left out with Advanced Rules. Up to 8 rows of task forces follow, and a row of buttons. It lists the current player's task forces at the current star that are not in flight, in slot order (`fleet_list_draw`, fleet.c).

If other players have task forces at the star, a first row labelled **"Enemy"** shows their ships, all opponents added together. A ship column is printed only if the row has ships of that type, or if the player's own idle task forces here have that type (`fleet_row`).

Each own row shows its destination:

| Row text | Meaning |
|---|---|
| `........  ---` | idle |
| star name, then the ETA | ordered to a star |
| `Colonise  ---` | ordered to land on a planet. "Planet #n" replaces the warship columns. |
| `Planet n  ATK` | planet-attack phase: ordered against planet *n* |

When there are more than 8 rows, the window scrolls (`fleet_list_fit`).

The window has three button sets, chosen by the phase in which it is opened (`fleet_open`, `fleet_command`). F1–F9 press the n-th enabled button (`win_input`, win.c):

| Phase | Buttons |
|---|---|
| Player's own turn | New TF, Next Star, Prev Star, Reform, Col |
| Space combat, "Withdraw" (`combat_withdraw`, combat.c) | New TF, Reform, Cancel, Done |
| Planet attack (`combat_planets`, combat.c) | New TF, Reform, Next Plt, Cancel, Attack |

The buttons do the following (`fleet_command`):

- **New TF** creates an empty idle task force at the star and selects it. Ships are then moved into it by typing numbers (below).
- **Reform** first cancels the selected task force's order (makes it idle). It then merges every idle task force of the player at this star into the primary one. Task forces already ordered elsewhere stay as they are.
- **Next Star / Prev Star** jump to the next higher or lower star number (wrapping at 54) that has a task force not in flight and either belonging to the player or sitting at a star where the player owns a planet. The map is centred there and the window reopened.

  Both buttons are enabled only if the player has a task force (not in flight) at some *other* star (`fleet_buttons`).
- **Col** opens the colonise dialog (`colonise`, colony.c). It is enabled only if a non-moving task force of the player here carries transports and the star has a planet that is unowned or the player's own, with a maximum population above 0 (`fleet_buttons`).
- **Cancel** cancels all orders given at this star in this window and closes it (`fleets_cancel`): every ordered task force here goes back into the primary idle one. **Done** closes the window (withdrawal only).
- **Next Plt** selects the next planet at the star owned by another player, and enters its number as the destination (planet attack only).

  (Bug: the wrap-around test is `first_planet + nplanets < g_cur_planet` where `<=` was meant, so the search also looks at the planet just past the star's last one, which belongs to the next star. If that planet has an owner other than the current player, its number within *its* star is "typed", which selects the planet with that number at the current star. `fleet_key`, fleet.c)
- **Attack** goes through the task forces ordered against planets. Those aimed at the same planet are combined into one task force, which is set back to idle at the star. Then, for each targeted planet, it calls either `bombard_ask` (when the planet's defence is below 1) or `planet_attack` (combat.c).

#### Keys in the window

These are handled by `fleet_key` (fleet.c). The selected cell is one task force row and one column: Dest, or a ship type.

- **Left / Shift-Tab / Backspace** (when not typing) and **Right / Tab / Enter** move to the previous or next column. Ship columns with nothing available are skipped (see "available" below).
- **Up / Down** select the previous or next task force. **PgUp / PgDn** move 8 rows and return to the Dest column. **Home** scrolls back to the top and selects the first task force in the Dest column. In a ship column, Up/Down skip task forces that cannot take that ship type, which are those ordered to land on a planet.
- In the **Dest** column:
  - **Space** cancels the selected task force's order. It becomes idle again; the code does this by "ordering" it to its own star, which is refused with a double buzz.
  - **Letters** type up to 4 letters of a star name, matched case-insensitively against the start of the 54 names. With Advanced Rules, stars out of range are skipped.

    As soon as exactly one star matches, the task force is ordered there (with a blip if accepted). If none match, the game buzzes and the typing is dropped. Backspace deletes a typed letter. Letters do nothing in the planet-attack phase.
  - **Digits** work only in the planet-attack phase: they order the task force against the enemy planet with that orbit number at this star. They buzz if there is none.
- In a **ship column**, digits type a number: the first digit starts a new number and each further digit appends. Backspace divides the number by 10.

  The number may not exceed the **available** ships of that type: the total in all the player's idle task forces at the star, plus the selected task force's own. A larger number buzzes and restores the old count.

  The number is applied when the selection moves or a button is pressed (`fleet_transfer`):
  - If the count went down, the difference goes to the first other idle task force at the star in slot order, or to a new one if there is none.
  - If it went up, the difference is taken from the other idle task forces at the star, in slot order.

  Ships are thus only ever moved between task forces at the same star, never created. Ships are never taken from a task force that has been given an order.

  A task force ordered to land on a planet cannot have its ship counts edited, except in the planet-attack phase (`fleet_ship_info`).

#### Ordering with the map cursor

While the window's Dest column is selected and a task force is chosen, **moving the map cursor onto a star orders the task force there**. This works with the cursor keys, Ins on the map, or the Full Map's cursor (`star_select`, `map_key`, `ins_key`, main.c; `cursor_key`, report.c). Putting the cursor back on the task force's own star cancels the order.

A refused order makes the task force idle (`fleet_order`). In addition to the range rule, an order to the star the task force is at is always refused. In the space-combat phase, so is an order to the star the task force is recorded at (`fleet_order`).

Orders are only possible for task forces still at a star. **Once a task force is in flight, its destination can no longer be changed**: the window does not list it. The Task Force Report shows it as "In Flight" (`task_draw`, report.c).

#### Withdrawing from battle

When a human player withdraws in space combat, the window opens in its combat mode and the player orders ships away (`combat_withdraw`, `fleet_modal`, combat.c). Afterwards, `fleets_gather` (fleet.c) folds every idle task force back into the primary one, which stays in the fight. It also **puts every ordered task force straight into flight**, so those ships leave the battle and move at the next movement phase.

### Movement

All movement happens near the start of the end-of-turn sequence (after only the tutorial redirection), before planet growth, combat and novas (`turn_end`, main.c, which calls `fleets_move`, fleet.c; see [The end of a turn](#the-end-of-a-turn)). Production is not part of this sequence: each player's production is carried out during that player's own segment of the turn. Players move in order 1 to 4, each moving all of their task forces in slot order. After each player, the game waits 33 BIOS ticks (about 1.8 s) and redraws all stars without fleet markers. While a player's fleets move, each arrival briefly shows that player's marker on the destination star.

For each task force of the moving player:

1. An **ordered** task force (state 1) becomes **in flight** (state 2).
2. A task force in flight bound for a **star** takes up to *speed* steps (`fleet_speed`), each one hex in the direction `star_dir` gives from its current hex to the destination. The direction is recalculated every step. After each step:
   - With **Solar Debris effects** on (option 4), if the new hex is a debris hex (grid code ≥ 55), the task force **stops for this turn**. It stays in that hex and continues next turn. Each debris hex entered therefore ends that turn's movement.
   - If the new hex is the destination star, the task force **arrives**. Its slot is freed and its ships are added to the player's primary idle task force there, or form a new one (`fleet_add`). Ships arriving at a star that has gone nova are lost (see above).

   A task force never stops at other stars it passes through.

   The task force's star field stays the star it left until it arrives, but it is not counted as present there because it is in flight.
3. A task force bound for a **planet** (destination −1…−3, transports ordered with Col) lands on that planet of its star at once, whatever its speed:
   - If the planet's original owner (`PLANET.orig_owner`) is the moving player, the transports are added to its population and to its service population.
   - Otherwise, if the planet has no population, the transports become its population and service population, and the player becomes its owner and original owner.
   - Otherwise, the transports are added to the planet's troops (Advanced Rules) or to its defence (without them), and the player becomes its owner.

   In the last two cases the player's "home" star (`PLAYER.home`) is set to this star. The task force is freed.

   (What the colonise dialog allows to be sent is described in [Invasion and capture](#invasion-and-capture); this is only what happens on landing.)

Nothing in movement checks range again. The range rule applies only when an order is given.

### Exploration

After space combat each turn, every star where a player has an idle primary task force becomes **explored** for that player (`stars_update_seen`, fleet.c, called from `turn_end`, main.c). Only explored stars show their planets in the star-system report and the Exploration Report (`sys_draw`, sysrep.c; `exp_draw`, report.c).

Because this happens after combat, ships destroyed in the battle, or scouts removed for meeting enemy warships, explore nothing. Two exceptions: an Experienced or Veteran computer player whose scouts are removed this way still explores the star with a 1-in-4 chance (`combat_scouts`, combat.c), and a computer player that finds itself outnumbered in a space battle marks the star explored (`ai_combat`, ai.c). The full list of ways a star becomes explored is in [What a player can see](#what-a-player-can-see-the-star-system-report). Home stars are explored at the start of the game (`homes_place`, `homes_random`, newgame.c).

The **AutoExp** command and the "Automatic explorer move" option send scouts out automatically (`ai_scouts`, ai.c):
- Without Advanced Rules, each idle scout becomes a one-ship task force sent to the best-scoring unexplored star.
- With Advanced Rules, there are no scouts and `ai_scouts10` (ai.c) sends Mark 1 ships instead.

### What the map shows

- **Stars** are drawn with a glyph and colour for their spectral class, in one of three animation frames (`star_draw`, map.c). A star where the viewing player owns a planet uses the colony glyph instead (0xCE + 4 × frame). An exploded star uses glyph 0xDE (`map_draw`, `map_draw_adv`).
- **Debris hexes** are drawn as nebulae, with glyphs 0xE2–0xE5 (`map_draw_adv`, `map_cell`).
- **Fleet markers.** Each of a star's four corner characters can be replaced by a player's marker (white glyphs 0xC4–0xC7): player 1 top-left, player 2 top-right, player 3 bottom-right, player 4 bottom-left (`star_draw`, `star_mark`, map.c).

  During a human player's turn, markers are shown only at stars where that player has a task force (including ordered ones) or owns a planet. There, the markers of all players present are shown (`map_draw`, `map_draw_adv` with the display flag set by `turn_begin`, main.c; `player_at2`, main.c).
- **Star names** are written beside the stars in every game, standard or advanced (seen in a standard game). A name is left out if it would run into text already on the screen (`star_label`, map.c). With Advanced Rules, names of stars out of range are dimmed.

  The names are written by the full redraw `map_draw_adv`, which is used for every scroll in both rule sets; `map_draw` without Advanced Rules redraws only the stars. (The manual says out-of-range names are "blanked out" on the strategic map, §12; the code dims them.)
- **Star twinkle**: while the game waits (`delay`, win.c), `idle_hook` (map.c) advances one star at a time to its next animation frame, cycling 0 → 1 → 2. It changes only characters that still show the expected glyph, so markers and the cursor are left alone. It runs only when the flag read from RFTS.INI (written by SETUP) is set (`config_load`, save.c). Initially star *i* is in frame *i* mod 3 (`view_init`, setup.c).
- **The view**: the map window shows at most 34 × 23 hexes, fewer on narrow screens: half the screen width in columns, and (height − 2) / 2 in rows (`view_init`, setup.c). The cursor keys move the map cursor one hex, wrapping around the galaxy. The view scrolls when the cursor gets within one hex of an edge, and it is re-centred when the cursor would sit under the fleet window (`map_key`, main.c).


## Combat, invasion and bombardment

Conflict is resolved at the end of each turn, after fleets have moved (and after transports ordered to land on planets have landed). It runs in two passes over the 54 stars, each in star order 0..53:

1. **Space combat** at every star where opposing task forces meet (`combat_space`, combat.c).
2. **Planet attacks**: at every star where a task force faces an enemy-owned planet it can attack, that player attacks planets, bombards them and/or invades them (`combat_planets`, combat.c).

Between the passes each player's task forces at a star are merged again and every star holding one of a player's fleets is marked as seen by that player (`turn_end`, main.c; see [The end of a turn](#the-end-of-a-turn)).

### Ship types in combat

A fleet holds six ship types: scouts, transports, Mark 1, Mark 2, Mark 3 and Mark 4. Scouts never fight. The other five enter a battle as five "combat slots", which the battle window labels **T, 1, 2, 3, 4** (`combat_side`, combat.c). Planetary defences and (with Advanced Rules) invading transports and defending armies are also placed in these slots, so they fight with the strength of the slot they occupy.

| Slot | Normally holds | Firepower per unit | Chance a "hit" destroys one unit | Loss value (battle VP) |
|---|---|---|---|---|
| T | transports | 0 | (100 − A)%, see below | 10 |
| 1 | Mark 1 | 4 | 10% (d100 > 90) | 5 |
| 2 | Mark 2 | 6 | 8% (d100 > 92) | 8 |
| 3 | Mark 3 | 10 | 6% (d100 > 94) | 12 |
| 4 | Mark 4 | 20 | 4% (d100 > 96) | 20 |

`combat_round` (combat.c)

**Transport protection (A).** Each side has a protection value A that depends on the best warship type it has in the fight: 60 with no warships, 90 if its best is Mark 1, 92 Mark 2, 94 Mark 3, 96 Mark 4. A hit on a transport destroys it if d100 > A, so unescorted transports are lost at 40% per hit, transports escorted by a Mark 4 at only 4%. (The code assigns A while adding up firepower; because the checks run Mark 1 to Mark 4, the highest type present wins.) `combat_round` (combat.c)

The same firepower figures (4, 6, 10, 20 for Mark 1–4) are used for bombardment strength (`planet_attack`, combat.c) and by the computer players to judge strength (`ai_combat`, `ai_attack`, ai.c).

### When a space battle happens

At a star a battle occurs when, counting only each player's task force at that star (the fleet the game keeps per star and player):

- two or more players have warships (any Mark 1–4), or
- exactly one player has warships and at least one other player has any fleet there (scouts or transports only).

Players whose fleets carry no warships do not fight each other. `combat_check` (combat.c)

**Scouts are lost first.** Before the battle, every player whose fleet contains scouts, at a star where *another* player has warships, loses all those scouts. If the player is an Experienced or Veteran computer player (level 1 or 2), the star is marked as explored for that player with chance 1 in 4 (`rnd(4) == 1`); human and Beginner players get nothing. A fleet left with no ships is removed. The battle check is then repeated; if it no longer holds (for example the other fleet consisted only of scouts) there is no battle. `combat_scouts` (combat.c)

Each side's transports and Mark 1–4 ships are copied into the combat slots, its loss tally is set to 0, and the battle is fought in rounds as long as the battle condition above still holds. `combat_space` (combat.c)

### A combat round

All sides fire simultaneously; firepower is computed from the ships present at the start of the round. `combat_round` (combat.c)

1. **Firepower.** Each side's firepower is 4 × Mark 1 + 6 × Mark 2 + 10 × Mark 3 + 20 × Mark 4 (slots 1–4; transports add nothing).
2. **Xenophobe bonus.** If one of the two xenophobe markers (option "Xenophobes") stands on the battle star's hex, *every* side's firepower is multiplied by 1.5 (computed in floating point and truncated). The star is taken from a fleet side, so the bonus applies in space battles and planet attacks but never in invasions. This is the manual's "battle frenzy" in which "losses from combat are greatly increased" (§10). Since all sides are scaled alike, the balance of the battle is unchanged; only the losses rise.
3. **Sharing fire.** With N sides still in the fight (sides that have not been eliminated, including sides with only transports), each side's firepower is divided by N − 1 (integer division) and that share is added to the "hits" H received by each of the other sides. Unarmed sides therefore draw fire away from armed ones.
4. **Distributing hits.** For each side, its received hits H are turned into a pool of shots that is worked through the slots in a fixed order, going up and coming back down:

   T → 1 → 2 → 3 → 4 → 3 → 2 → 1 → T

   - The pool starts at H / 5 (but if that is 0 and H is 1–4, the pool is H).
   - On the way up, H / 5 more is added before slots 1, 2, 3 and 4. Nothing is added on the way down: whatever was not used on the way up cascades back down. In total about H shots are available (exactly 5 × ⌊H/5⌋ when H ≥ 5; the remainder H mod 5 is lost).
   - Within a slot, shots are taken one at a time as long as the pool is positive and the slot still has units. Each shot is one roll against the slot's kill chance (table above) and destroys one unit on success.
   - Each shot reduces the pool by **10 if the pool is above 100, by 5 if it is above 50, otherwise by 1**. Large pools therefore yield far fewer rolls than their size: a pool of 50 gives 50 rolls, 60 gives 52, 100 gives 60, 200 gives 70, 500 gives 100.
   - When a slot runs out of units, the remaining pool carries to the next slot in the order.

   Each unit destroyed is recorded as a loss this round and adds its loss value (10, 5, 8, 12, 20 for T, 1, 2, 3, 4) to the side's running loss tally for the battle.

5. **Results** are copied back to the fleets (`combat_apply`, combat.c): a fleet with no transports or warships left is removed and its side drops out of the battle.

Between steps 4 and 5 in space battles, computer players decide whether to retreat (`ai_combat`, ai.c, see below).

### Withdrawing and retreat

**Human players.** If a human player takes part, the battle is shown in the "Space Combat" window, round by round. After each round the player presses Continue or a "Withdraw n" button. A Withdraw button is enabled only for a human side that is a fleet (not a planet or defending armies) with units left, and only while at least two sides with units remain. `combat_buttons` (combat.c)

In a space battle, Withdraw opens the task force window for the battle star. Ships the player orders elsewhere there leave the fight: the fleets left idle at the star are merged back, and only that merged fleet fights on (if it is empty, the side drops out). Ships ordered away are set moving and are no longer part of the battle. `combat_withdraw`, `combat_wait` (combat.c); `fleets_gather` (fleet.c)

When no human side is left in a battle, the window closes and the rest of the battle is fought without display. `combat_space` (combat.c)

In a planet attack or invasion, Withdraw instead takes the whole attacking fleet out of the battle at once: its surviving ships become a new idle task force at the same star, and the side drops out. `combat_retreat` (combat.c)

**Computer players** decide after each space-combat round, before losses are applied, whether to retreat or to send their transports away (`ai_combat`, ai.c); they never retreat from planet attacks or invasions, where `ai_combat` is not called. Human players never trigger this logic. The rule, and where retreating ships go, is in [Retreat from battle](#retreat-from-battle).

### End of a space battle and battle points

A space battle ends when the battle condition no longer holds. The side still active (if several are still active, the highest-numbered player) receives, as *battle* victory points, the sum of the loss tallies of all sides that dropped out (destroyed or withdrawn). Losses of the winner itself and of other sides still present earn nothing. Only space battles award these points; planet attacks and invasions do not call this. `combat_end` (combat.c). (The manual lists a Mark 1 at 4 points, App. A.2; the code counts 5.)

### Which player attacks planets

In the planet-attack pass, a star qualifies if some player's task force there has

- warships, and some planet at the star is owned by another player, or
- transports but no warships, and some planet at the star owned by another player has no planetary defence bases (PDBs) left.

`planet_attackable` (combat.c)

Only one player acts per qualifying star: the highest-numbered player whose task force there has any transports or warships. (After space combat normally only one such player remains; when several transport-only fleets share a star, lower-numbered players do not get to act.) `combat_planets` (combat.c)

- A **computer player** runs its attack logic (`ai_attack`, ai.c).
- A **human player** gets the star-system report and the task force window in attack mode (buttons New TF, Reform, Next Plt, Cancel, Attack). The task force is pre-ordered against the first enemy-owned planet. The player can split it with New TF and point each part at a planet (Next Plt cycles through enemy-owned planets, or the planet number can be typed; see README.DOC). Cancel aborts all attacks. Attack merges all fleets ordered against the same planet and, planet by planet (up to three), either asks to bombard (if the planet has no PDBs) or fights a planet attack. Afterwards any fleets still under orders return to the star's task force, and the Invade dialog may open (see below). `combat_planets` (combat.c); `fleet_key` (fleet.c)

### Planet attack (defended planets)

A planet with PDBs fights back. The defending planet enters the battle as a side whose PDBs occupy one slot, chosen by its owner's ship-technology level (`PLAYER.tech_ship`, the "Ship Tech" of the Prod Orders window, which also limits which warship types can be built and sets the PDB price):

| Owner's ship-tech level | PDBs fight as | Firepower per PDB | Chance a hit destroys one PDB |
|---|---|---|---|
| 0 | Mark 1 | 4 | 10% |
| 1 | Mark 2 | 6 | 8% |
| 2 or 3 | Mark 3 | 10 | 6% |

The attacking fleet's transports and Mark 1–4 ships fight as in space combat (its scouts take no part). Rounds use the same rules as space combat (`combat_round`). The battle goes on while two sides can fight, or while one side can fight and another is still present: so a planet with PDBs keeps firing at an attacker that has lost all its warships until its transports are destroyed too. `planet_attack`, `combat_more` (combat.c)

After each round the planet's PDB count becomes the surviving slot value. When it reaches 0:

- in the standard rules the planet's owner is set back to its **original owner** (the player who colonised it). For a planet still held by its coloniser nothing changes; a conquered planet reverts to the coloniser, which may be the attacker or a third player;
- with Advanced Rules ownership does not change here.

`combat_apply` (combat.c)

If the planet ends with no PDBs, still belongs to someone other than the attacker, and the attacking fleet still has warships, the attacker may bombard it: a human is asked ("Bombard Planet n", Bombard / Cancel; `bombard_ask`, combat.c), a computer player's attack logic is told it may go on (return value 1 to `ai_attack`, ai.c). `planet_attack` (combat.c)

A planet attack is shown in a "Planet Attack" window only when the attacker or the defender is human.

### Bombardment (undefended planets)

Attacking a planet with no PDBs is a bombardment; there is no battle. The fleet's bombardment strength B is its firepower, 4 × Mark 1 + 6 × Mark 2 + 10 × Mark 3 + 20 × Mark 4 (no xenophobe bonus, transports and scouts add nothing). `planet_attack` (combat.c)

B is worked down like the shot pool of a combat round: each step reduces B by 10 if B > 100, by 5 if B > 50, else by 1, until B reaches 0. Each step is one roll, a hit on d100 > 90 (10%). Each hit:

- gives the attacking player **4 destruction victory points**, and
- strikes one target, chosen in the standard rules with `rnd(3)` (each 1/3), with Advanced Rules with `rnd(10)`: 1–3 industry, 4–6 population, 7–9 environment, 10 armies (30/30/30/10%).

| Target | Effect |
|---|---|
| Industry | industry − 1; if it was already 0, the hit falls through to population instead |
| Population | population − 1; if population drops below 1, the colony is wiped out and the attacker gets 4 × industry more destruction points |
| Environment | planet environment − 1; if it drops below 1 it is set to 0, the colony is wiped out and the attacker gets 4 × (population + industry) more destruction points |
| Armies (Advanced Rules only) | armies − 1; if that goes below 0, armies are set to 0 and the planet reverts to its original owner |

`planet_attack` (combat.c)

**Wiping out a colony** (`planet_kill`, prod.c) leaves the planet unowned and empty, as described under "Death of a colony" in [Planet growth](#planet-growth-every-turn); the planet environment is not reset.

The bombardment does not stop when the colony dies: the remaining rolls continue against the now empty planet, each hit still earning 4 destruction points and possibly lowering the planet environment further. Bug: the manual awards destruction points only "for the destruction of each unit of enemy population, industry and occupying garrison" (App. A.2); `planet_attack` pays 4 per hit before choosing the target, so environment hits on a living colony also score, and its loop has no exit once the colony is dead.

Human players are always asked before bombarding (`bombard_ask`, combat.c). The computer player's choice of whether to bombard is in `ai_attack` (ai.c).

### Invasion and capture

Transports capture enemy planets that have no PDBs left. How depends on the Advanced Rules option.

**When the Invade dialog opens.** After a human player's planet attacks, the "Invade Planets" dialog opens if the star has an enemy-owned planet without PDBs and the player has idle transports at the star. `colonise_check` (colony.c)

**The dialog** ("Colonise Planets" in the normal turn, "Invade Planets" here) pools all the player's transports at the star, both idle ones and those already ordered to a planet, and shows one number field per planet of the star ("Planet ID # n", a "Maximum" row in brackets, and a "Landing" / "Invading" row). Each planet's maximum is the pool minus what is assigned to the other planets, limited as follows (`colon_update`, colony.c):

- *Invading*: 0 for the player's own planets, unowned planets and planets that still have PDBs.
- *Colonising*: 0 for planets owned by another player. For an unowned planet or one the player colonised himself, at most (maximum population − current population), not below 0. A planet the player conquered has no population limit.
- In both modes at most 50 per planet, unless Advanced Rules are on.

On Done the transports are handed out; Cancel changes nothing. `colonise` (colony.c)

- **Standard rules, invading:** the planet changes hands at once. Its PDB count is set to the number of transports landed, its owner becomes the invader; population and industry are untouched, and the original owner stays recorded, so it counts as a conquered planet. `colonise` (colony.c)
- **Advanced Rules, invading:** the transports form a fleet that fights an **Invasion** battle (`invade`, combat.c):
  - If the planet has no armies, it is taken without a fight and its armies are set to the number of transports.
  - Otherwise the invading transports and the defending armies fight with the standard round rules, *both placed in the Mark 2 slot*: 6 firepower per unit, 8% chance per hit to lose one. The battle continues until one side has no units left (or a human invader withdraws). If any transports survive, the planet's owner becomes the invader and its armies are set to the surviving transports. If the armies are destroyed, the planet first reverts to its original owner; if the transports are destroyed in the same round, it stays with the original owner. `invade`, `combat_apply`, `combat_more` (combat.c)
  - An "Invasion" window is shown if the invader or the defender is human.
- **Colonising:** each planet's transports become a new task force ordered to land on that planet; landing happens at the next end of turn during fleet movement (`fleets_move`, fleet.c; what landing transports do is described in step 3 of [Movement](#movement)). `colonise` (colony.c)

The transports used are taken from the player's idle task forces at the star. Whenever a planet is captured (any of the ways above), the game notes the victim's grudge against the attacker (`ai_hit`, ai.c) and records the star in the capturing player's `PLAYER.home` field. Founding a colony sets it too, so `home` is the star of the player's most recently gained planet (at the start, the home star). On a human's production turn the map opens there if the player still owns a planet at that star (`turn_begin`, main.c); computer players use it as a fallback home base (`ai_turn`, ai.c). Computer players invade through the same rules from `ai_attack` (ai.c): under the standard rules by setting the PDBs directly, under Advanced Rules through `invade`.

### Summary of planet-related outcomes

| Event | Rule set | Result |
|---|---|---|
| PDBs destroyed in a planet attack | standard | planet reverts to its original owner |
| PDBs destroyed in a planet attack | Advanced | no ownership change |
| Bombardment hit on armies with armies already 0 | Advanced | planet reverts to original owner |
| Population or environment bombed below 1 | both | colony wiped out, planet unowned |
| Transports land on an enemy planet with 0 PDBs | standard | captured, transports become PDBs |
| Transports land on an enemy planet with 0 PDBs | Advanced | captured if no armies, else Invasion battle; survivors become armies |


## The computer players

This section describes how the computer players of *Reach for the Stars* v3.01 decide what to do. Nearly all of it is in `ai.c`; functions cited without a file are there. A few rules that favour computer players are in other modules, and these are cited where they occur.

Conventions:

- The **Tutorial** is option 0, "Tutorial Game".
- **Level** is `PLAYER.level` (0 Beginner, 1 Experienced, 2 Veteran, 3 Human; see [Player types](#player-types)). Many rules test "level > 0" or "level < 3". "Level > 0" covers Experienced, Veteran *and* Human. "Level < 3" covers every computer player.
- **Strength** of a group of warships is 4 per Mark 1, 6 per Mark 2, 10 per Mark 3 and 20 per Mark 4. The code uses this measure throughout. A planet's **defence strength** is its number of PDBs times 4, 6 or 10, for an owner whose ship-tech level (`PLAYER.tech_ship`) is 0, 1, or 2 and up (the slot its PDBs fight in, see [Planet attack](#planet-attack-defended-planets)).
- Fleet ship types are 0 scouts, 1 transports and 2–5 Mark 1–4. Under Advanced there are no scouts, and the computer uses single Mark 1s as explorers instead.
- **Conquered** planet: a planet whose owner is not its original owner. **Own-founded** planet: one whose owner is also its original owner.
- **Unstable** star: a star marked as about to go nova (state 1) or already exploded (state 2). The computer treats both alike almost everywhere: such a star is never a target, a base or a refuge.

### When the computer moves

A computer player's segment of the turn (see [The main loop](#the-main-loop); `main`, main.c) runs, in this order: **production** on production turns only (`ai_production`, then `plan_endturn`, prod.c, which carries out the orders); **strategy** (`ai_turn`: updates grudges, counts explorers and picks or continues a plan); **exploration** (`ai_scouts`); a merge of the player's fleets at each star (`fleets_merge`, fleet.c); **fleet orders** (`ai_fleets`), followed by a second merge.

Production comes **before** strategy within a turn. The production wishes therefore always use the plan, and the tech goals, from the player's previous turn.

Computer players also act outside their own turn:

- **In space combat**, after every round (`ai_combat`). They may retreat; see below.
- **At the end of the turn.** A computer fleet with warships at a star with enemy planets attacks them at once, through `ai_attack`, called from `combat_planets` (combat.c). A human gets a window instead.

### Player levels

The level affects many separate rules. It does not change the strategy procedure itself. The table collects every difference found in the code.

| Rule | Beginner | Experienced | Veteran | Where |
|---|---|---|---|---|
| Grudges fade each turn (see Grudges) | −1 against everyone except the VP leader | −1 against Beginners and Humans, −2 against Experienced and Veterans | −1 against Humans, −2 against Beginners and Experienced, −4 against Veterans | `ai_grudge` |
| Grudge against the VP leader grows each turn | +2 | +2 | +4 | `ai_grudge` |
| Will attack a computer-held planet that was taken from a human | yes | yes | no (score set to 0) | `ai_assess` |
| Ignores poor colony sites (maximum industry < 35) before turn 40 | no | yes | yes | `ai_assess` |
| Needs industry > 10 on a planet before spending its RPs on tech | no | yes | yes | `ai_want` |
| Production cut back on planets with social environment < 35 | no | yes | yes | `ai_want` |
| Saves RPs when short of money (the "thrift" rule) | no | yes | yes | `ai_want` |
| Random extra warship and colonist when idle (chance 4/200 per planet) | yes | no | no | `ai_want` |
| Under Advanced, strips a restless conquered planet's development | no | yes | yes | `ai_want` |
| Leaves a picket, or stays, at a star with enemy planets | no | yes | yes | `ai_fleet_local` |
| Population limit below which an undefended planet is not invaded | `rnd(5)−1` (0–4) | `rnd(5)+5` (6–10) | `rnd(5)+6` (7–11) if the planet's social environment < 40, else `rnd(6)` (1–6) | `ai_attack` |
| A scout destroyed by enemy warships still marks the star explored | no | chance 1/4 | chance 1/4 | `combat_scouts` (combat.c) |
| Chance of riots on a planet whose service population is below its population | 50% (as for humans) | 25% | never | `planet_turn` (prod.c) |
| Extra RPs per turn with option 9, "Enhanced Veterans" (see [The end of a turn](#the-end-of-a-turn)) | – | – | +200 | `turn_end` (main.c) |
| Extra RPs per turn under Advanced | – | +50 | +50 | `turn_end` (main.c) |

Every computer player, whatever its level, may retreat from space combat (`ai_combat`) and gets the bonuses listed below under "Advantages of the computer players". Humans never retreat automatically.

### Advantages of the computer players

The computer gets these advantages, besides the level bonuses in the table above:

- **Range.** A computer player with range (nav) tech level 1 or 2 counts its range as one hex more: 5 or 6 hexes instead of 4 or 5 (`in_range`, fleet.c; see [Range](#range-advanced-rules-only)).
- **Service population.** Under Advanced, a computer player pays one RP less per unit of service population whenever the cost is above 1 (`plan_svcost`, prod.c; see [The production orders and their costs](#the-production-orders-and-their-costs)).
- **Home placement.** Under Advanced, a computer player's home star must lie within 3 hexes of another star (`homes_place`, newgame.c; see [Home worlds](#home-worlds-standard-start)).
- **Information.** The decision routines read the exact state of the game, including data a human does not see on screen:
  - the owner, industry and PDBs of every planet in an explored system (`ai_assess`, `ai_attack`);
  - the fleets of all players at any explored star (`ai_pick_base`), and at the attack target (`ai_fleet_attack`);
  - all players' victory-point totals, even with option 8, "Hidden victory points" (`ai_grudge`).

  A human sees none of this without presence. The owner, current industry and defence of a planet are shown only where the player has a planet or an idle fleet (system report and Exploration Report). Other players' fleets are marked only at such stars (map and Full Map). With "Hidden victory points" the VP Report is closed to humans until the game ends. See [What a player can see](#what-a-player-can-see-the-star-system-report).

The computer does **not** get extra RPs or cheaper production in the Standard game, apart from the Veteran bonus with option 9. It pays the same costs as a human (`plan_set`, prod.c). The computer also never looks at its own victory-point weights: `ai.c` does not read them.

### The computer player's record

Each player has a 26-byte record (`AI`, in the table `g_ai`) that is kept in saved games. It is reset at the start of a new game (`ai_init`).

| Field | Meaning | Initial value |
|---|---|---|
| `mode` | The current plan: 0 none (consolidate), 1 colonise, 2 attack | 0 |
| `wait` | Turns left in the attack plan | 0 |
| `wait2` | Turns left in the colonise plan | 0 |
| `target` | Star to attack or colonise | 0 |
| `atk_need` | Strength needed to launch the attack: the target planet's defence strength | 0 |
| `base` | Star where the attack force gathers | 0 |
| `homebase` | Home base: the star where idle fleets gather | 0 |
| `grudge[1..4]` | Grudge against each player | 0 |
| `ships` | Number of explorers: scouts in Standard, Mark 1s in Advanced | 0 |
| `lv_ship`, `lv_r`, `lv_i` | Tech levels aimed for: ship, range, industry | 0 |
| `tech_focus` | Tech focus, used under Advanced only: 1 ship, 2 range, 3 industry | `rnd(3)` |
| `thrift` | Thrift flag: set when the economy is mostly still developing | 0 |

A global value (`g_early_attacker`) records which computer player has begun an **early attack** (before turn 10). While it is set, no other player may start an attack before turn 10. `ai_init` clears it, and the player who set it clears it again when that player next makes a fresh decision (`ai_turn`).

### Grudges

At the start of every computer player's turn, `ai_grudge` updates its grudges. It adds up the four victory-point categories, unweighted, for every player, and finds the leader and the runner-up. It then sets a **cap**:

- 14, or 4 if the leader and the runner-up are tied, or if nobody has any points. The code computes 14 − (runner-up ÷ leader) × 10 with integer division, which is why only these two values occur.
- 2 less if the leader is a computer player.

Then:

- **Beginner.** Grudges against all non-leaders fall by 1, but not below 0. The grudge against the leader rises by 2 while it is below the cap.
- **Experienced.** Every positive grudge falls by 1, against Beginners and Humans, or by 2, against Experienced and Veteran players. The grudge against the leader then rises by 2 while it is below the cap.
- **Veteran.** Every positive grudge against another player falls by 1, against Humans, by 2, against Beginners and Experienced players, or by 4, against Veterans. The grudge against the leader rises by 4 while it is below the cap.
- **Human players.** Nothing changes.

The Beginner and Experienced loops do not skip the player itself, so a leading computer player can hold a grudge against itself. It has no effect, because grudges are only read for planets that other players own.

**Being attacked.** When a player takes a planet from another by landing transports in the Colonise/Invade window or by `ai_attack` (Standard), or by an Advanced invasion, `ai_hit` is called. The victim's grudge against the attacker then rises by the planet's industry/10 + maximum industry/25, plus 2 if the attacker is human. The victim's plan is also cancelled: wait counters 0, mode "attack". The attack mode lasts until the victim's next strategy step, so the victim's next production run is made in war mode (see [Production](#production)). After that, `ai_turn` makes a fresh decision. `ai_hit` is called from `invade` (combat.c), `colonise` (colony.c) and `ai_attack`. It is not called when bombardment returns a planet to its original owner, nor when transports simply arrive at an enemy planet by ordinary movement (`fleets_move`, fleet.c).

### Sizing up the empire and the galaxy

When the computer is free to choose a new plan, `ai_assess` goes through all planets. While a plan is still running, `ai_home_score` only rescores the player's own planets as home bases.

**Own planets** are sorted into four counts:

| Count | Condition |
|---|---|
| *conquered* | not founded by this player |
| *weak* | own-founded, and industry < 10 or social environment < 40 |
| *growing* | own-founded, not weak, current industry more than 5 below its maximum, and industry < 50 |
| *grown* | every other own-founded planet |

Each own planet also gets a **home-base score**:

- maximum industry/10 + `rnd(3)`;
- under Advanced, + (3 − class) × 2, which is 6 for a Primary planet and 0 for a Hostile one;
- for each other player with a planet at the same star, + `rnd(5)+5`;
- for each other player with a fleet at the same star, + `rnd(10)+5`;
- if conquered and its PDBs × 2 < its population, + PDBs + `rnd(5)` + 10. `ai_home_score` uses armies × 2 under Advanced; `ai_assess` always uses PDBs;
- if conquered and at the current target star, + `rnd(5)+2`;
- if weak with a population of 6–19, + maximum industry/2 + `rnd(5)`;
- 0 if the star is unstable.

The highest score wins. The comparison is strict, so the first planet wins a tie. The code then subtracts the score of the **last** own planet in the table from the winning score. That planet is usually not the current home base. The statement that apparently should have stored the current base's score is dead code in the original. Bug: `ai_assess` sets the same variable to 0 when the current base's star is unstable, so it was meant to hold the current base's score, making the move chance in `ai_turn` depend on the improvement over the current base. In `ai_home_score` the result is 999 at the player's home star if the player owns no planet at a stable star (every such planet scores at least 1). The code then overwrites the chosen planet with the *star* of the last of the player's fleets that is not under way, and `ai_turn` reads that star number as a planet number. The home base therefore moves for certain to the star of planet number *s*, where *s* is that fleet's star, or to the home star if *s* is 0: an unrelated star, not even checked for stability. Bug: the field holds planet numbers everywhere else. `ai_assess`, `ai_home_score`, `ai_turn`

Stars the player has explored are scored as targets, both **enemy planets** and **free planets**. Under Advanced only stars within range count.

**Attack score** of a planet owned by another player:

- (industry − PDBs)/10 + `rnd(5)` + *g*, where *g* is the grudge against the owner, capped at 10 (8 in the Tutorial). Under Advanced, add (3 − class) × 2;
- the player's own lost planet, now held by someone else: + *g* + 2, and + 2 more if a human holds it;
- otherwise, a planet held by a human: + 4. In the Tutorial this applies only if the human took it from a computer player;
- a Veteran gives score 0 to a computer-held planet that originally belonged to a human;
- + 2 if the player also has a planet at that star;
- − 10 for each other player whose attack plan (more than 1 turn left) targets this star. Not in the Tutorial;
- 0 if the star is unstable.

The best planet becomes the attack candidate, with its **defence strength** (PDBs × 4/6/10, by the owner's ship tech level). `ai_assess`

**Colony score** of an unowned planet:

- Standard: maximum industry/10 + maximum population/16 + environment/20 + `rnd(5)`, − 5 if the environment is < 30.
- Advanced: maximum industry/20 + environment/20 + `rnd(5)` + (3 − class) × 2. Then − 5 if the environment is < 20, − 6 more if it is < 35, and + 3 if the maximum population is > 50, + 6 if it is 11–50, or − 1 otherwise.
- + 2 if the player already has a planet at the star.
- Set to 0 before turn 40 if the planet's maximum industry is < 35, unless the player is a Beginner.
- − 5 if the star is the current target.
- Set to 0 if the star is unstable, or if another player owns a planet there. The latter rule does not apply in the Tutorial.
- Distance penalty, applied only to a planet that would otherwise be the new best:
  - Standard: − (distance in hexes to the player's nearest planet)/5;
  - Advanced: − (distance to the nearest **human-owned** planet)/5 − (distance to the nearest own planet)/8 − 2.

  Distances are capped at 50.

The Advanced penalty makes sites close to a human player *more* attractive. `ai_assess`, `ai_near_own`, `ai_near_human`

### Choosing a plan

`ai_turn` runs every turn for every computer player.

1. It updates grudges and counts the player's explorers.
2. If the current target star has become unstable, the plan is dropped.
3. **Attack plan running** (`wait` > 0): `wait` goes down by 1 and home bases are rescored. Outside the Tutorial, the enemy strength at the attack base is also checked. If it exceeds 12, or the base has become unstable, a new base is chosen (`ai_pick_base`).
4. **Colonise plan running** (`wait2` > 0): `wait2` goes down by 1 and home bases are rescored.
5. **Otherwise a new decision.** The player runs `ai_assess` and then adjusts the two best scores.

   First, two flags:

   - If the colony score is < 2 and the turn is before 10, the tech focus becomes 2 (range). Under Advanced, a colony score ≤ 1 at any time also sets the focus to 2.
   - The thrift flag is set when *weak* + *growing*/2 ≥ *grown*. It is never set in the Tutorial.

   **Colony score adjustments**, made only if the score is > 1:

   | Condition | Change |
   |---|---|
   | Turn < 10 | − 10. Instead + 10 if option 6, "Task Force set up", is on and the player has no *grown* planet |
   | Turn 10–20 | + 5 |
   | Turn > 20 and fewer than 5 own-founded planets | + `rnd(5)+5` |
   | No *weak* or *growing* planets | + `rnd(5)+5` |
   | otherwise, *weak* + *growing* ≥ *grown* | − (`rnd(5)` + *weak* + *growing*) |
   | Advanced and fewer than 100 RPs in the treasury | − 5 |

   **Attack score adjustments**, made only if the score is > 1:

   | Condition | Change |
   |---|---|
   | Turn > 20 | + 5 |
   | *weak* + *growing* ≥ *grown* | − (`rnd(5)` + 2) |
   | own-founded planets ≤ *conquered* | − `rnd(5)`, and − 5 more under Advanced |
   | more than 5,000 RPs in the treasury | + 15 |

   **Decision:**

   - **Attack** with chance (attack score)/30. This is tested only from turn 10 on, or while no other player has an early attack under way. The attack plan lasts `rnd(3)+4` turns (5–7). The target is the candidate's star, the strength needed is its defence strength, and a base is chosen. If the turn is before 10, this player becomes the early attacker.
   - **Otherwise, colonise** with chance (colony score)/30. The target is the candidate's star, for `rnd(3)+2` turns (3–5).
   - **Otherwise, no plan** (mode 0).
6. **Home base.** With chance (home score − 1)/10 (certain from 11 up), the home base moves to the star of the best-scoring own planet. It also moves there if the player has no fleet at the current home base. If that star number is out of range, the player's home star is used instead.
7. **Tech goals**, aimed for by later production:
   - Ship tech: at least the current level; at least 1 after turn 15, 2 after turn 40 and 3 after turn 80.
   - Range and industry tech: the current levels. Under Advanced the minimums are:

     | Turn | Range | Industry |
     |---|---|---|
     | ≤ 15 | – | 1 |
     | 16–40 | 1 | 2 |
     | 41–80 | 2 | 2 |
     | > 80 | 3 | 3 |

   - Under Advanced only, with chance 1/3 each turn, the tech focus overrides these goals. The focused tech is set to level 3 and the other two are lowered by 1. Because the fields are 2-bit, lowering a goal of 0 gives 3. This can happen only in turns 1–15, for ship or range tech still at level 0, because the minimums above keep every other goal at 1 or more. The computer then puts as much as it can into the tech it meant to drop. Bug: the decrement has no guard against 0 (unlike `wait--`), and the effect is the opposite of the override's purpose.

   Range and industry tech can only be bought under Advanced, so their goals matter only there.

`ai_turn`

### Choosing the attack base

`ai_pick_base` scores every explored star that is neither the target nor unstable:

- *s* = for each other player's fleet at the star, its strength/16 (a player whose own stored base is this star is not counted);
- score = 10 − *s* − ((distance to target ÷ transport speed) × 2 + 2 × the star's planet count − `rnd(2)`).

Transport speed is the "Transports" entry of the Movement Points dialog, 5 by default.

- A star that is any other player's stored attack base is skipped, unless *s* > 8. The stored base is never cleared when a plan ends, so a player's last base keeps blocking its star.
- The star must be within the player's range.
- The best score above 0 wins.
- If no star qualifies, the target itself becomes the base.

Every record starts with base 0 (`ai_init`), so star 0 (Castor) is blocked until each other player, humans included, has picked a base; a human's record gets one only through the simulated `ai_turn` (see [Humans and the computer routines](#humans-and-the-computer-routines)). (open: whether stale and initial bases were meant to block stars. `ai_pick_base` itself uses −1 for "no base", but `ai_init` also uses 0 for the target and home base.)

So the computer prefers a base near the target, in a system with few planets, and away from other players' fleets.

### Production

On production turns, `ai_production` writes the production orders of every planet of the player. It does this in two passes: first the planets whose industry is more than 5 below their maximum, then the rest. The planets handled first draw on the shared treasury first. `ai_production`

For each planet, `ai_produce` first opens the orders if that has not been done yet (`plan_init`, prod.c). Opening also pays PDB and army maintenance and sets service population to the maximum. Next, `ai_want` draws up a **wish list**. The wishes are then bought round-robin, a small step at a time:

| Order (in this sequence) | Step per round |
|---|---|
| Service population | set straight to the wish (capped), up or down |
| Explorers | Standard: scouts, all wanted at once; Advanced: one Mark 1 |
| Industry | + 10 |
| Colonists | + 10 |
| New PDBs | + 1 (+ 2 under Advanced after turn 20) |
| New armies | + 1 |
| Social environment | + 2 |
| Planet environment | + 1 |
| Ship, nav, industry tech | + 10 RPs each |
| Warships | up to 10 ships per round; each wanted ship is the best type affordable: Mark 4, else Mark 3, 2, 1 |

Each step is limited by what the planet may order and can still afford. After every purchase the limits are recalculated (`plan_calc`, prod.c). Rounds repeat until nothing changes. Within a round the earlier rows take the RPs first.

A planet spends its own RPs plus the treasury, which counts at most 25,000. A planet that is *interdicted* (an enemy fleet with transports or warships, or a Xenophobe fleet, at its star) is here called **under threat** and may spend only its own RPs (`plan_init`, `plan_calc`, prod.c; see [Planet RPs and the global pool](#planet-rps-and-the-global-pool)). Every explorer or colonist ordered is counted at once. The colonist count is cumulative (see below). `ai_produce`

**Wish list.** `ai_want` starts with:

| Wish | Rule |
|---|---|
| Industry | as much as possible |
| Social environment | as much as possible if < 85 |
| Planet environment | as much as possible if (industry ≥ 10 and environment < 85), or environment < 35 |
| New PDBs | as many as possible if PDBs < 30. Advanced: none while armies < 5 |
| New armies | as many as possible if armies < 15 |
| Service population | the maximum |
| Ship, nav, industry tech | as much as possible, for each tech whose goal is above the current level. Experienced and Veteran players do this only on planets with industry > 10 |
| Explorers | the shortfall below *q* (Standard *q* = 4; Advanced *q* = turn/6 + 1, at most 4). Only on a planet whose industry is above (maximum − 5), or before turn 5 |

It then applies these modifications, in order:

1. **Planet under threat** (see above) with industry > 0: `rnd(6)` × 5 warships (5–30). Under Advanced, no colonists and only 1 new PDB.
2. **Social environment < 35, level > 0:** no industry and no environment.
   - In attack mode, or in the Tutorial: no armies if armies > 2, and no PDBs if PDBs > 4.
   - Otherwise: no armies and no PDBs.
3. **Population above (maximum − 6):** no social or planet environment. Then:
   - Attack mode and the colonist count < 100: colonists as many as possible. Under Standard, service population is halved.
   - Colonise mode and the colonist count < 20: colonists as many as possible, warships + (maximum colonists)/10. Under Standard, service population is halved.
   - Otherwise, for a human using Advice: colonists = population − maximum.
   - Otherwise, under Standard: service population halved.

   Halving service population saves RPs. It risks riots, which a Veteran never suffers.
4. **Attack mode:**
   - environment wish halved if the planet environment > 40;
   - if the social environment > 34, no social environment and + 40 warships;
   - before turn 20, no tech at all; later, with chance 1/10, ship tech as much as possible;
   - colonists as many as possible when the colonist count < 100 and (population above (maximum − 5), or under Advanced population > 50).
5. **Colonise mode:**
   - if population > 40, less than 15 below its maximum, and the colonist count < 20: colonists as many as possible, and warships + (maximum colonists)/10, at least 1;
   - Advanced, level > 0: if the social environment > 35, environment halved and no social environment; no armies if armies > 5; no PDBs if PDBs > 10; before turn 15, chance 2/5 of no tech at all.
6. **No plan**, Beginner: chance 4/200 of + 1 warship and + 1 colonist.
7. **Conquered planet:**
   - Advanced, if armies × 4 < population: + 1 warship and no service population. With level > 0, also no social or planet environment, no industry and no PDBs.
   - Advanced, otherwise: no warships unless under threat, no ship or nav tech, industry halved, no social environment if it is > 35, and no planet environment if it is > 45.
   - Standard, if population > PDBs × 2: colonists + (population − PDBs × 2), and + 10 warships. If the colonists exceed the maximum, they are capped and there is no social environment. If population > 40 and level > 0, no service population.
8. **Advanced, before turn 20:** no social environment if it is > 35.
9. **Thrift.** Applies when the treasury has < 100 RPs, the thrift flag is set, the level is > 0, and the planet is own-founded and not under threat:
   - no explorers, no nav or industry tech;
   - no social environment if it is > 34, and no planet environment if it is > 39;
   - under Advanced, no colonists;
   - in attack mode: no PDBs if PDBs ≥ 8, no armies if armies ≥ 4, and no warships if industry < 10;
   - in any other mode: no ship tech, PDBs, armies or warships.

`ai_want`

**The colonist count** (`g_ai_col_ordered`) is a per-player-slot total that `ai_produce` adds to each time it raises a colonist order by a step. It adds the planet's new order total, not the step: raising one planet's order to 20 colonists adds 10 + 20 = 30, and raising it to 40 adds 100. Nothing ever resets it: not a new game (`ai_init` resets all other computer state), not loading a game, and it is not saved. So a slot's colonise-mode colonist wishes stop for the rest of the session once the count reaches 20, typically after its first order of 20 colonists, and the attack-mode ones at 100, for example after one order of 40. From then on the computer builds colonists mainly through the conquered-planet rule (Standard) and the Beginner's random extra, and colonise plans rarely find the 10 (Advanced 15) transports they need. Bug: evidently meant as a per-game (or per-turn) count of colonists ordered. It also makes the computer behave differently in a second game played without restarting the program. Humans' records count too (Advice calls `ai_produce`).

### Exploration

**Standard** (`ai_scouts`). Every scout in an idle fleet is sent out on its own:

- Candidates: every star that is not unstable, not the scout's current star, and not yet explored by the player.
- Score: 30 − distance, + 2 for a yellow (class G) star.
- A candidate that might become the best is checked further:
  - If one of the player's fleets is already ordered or moving there, its score becomes 0. This includes scouts sent out a moment before, so scouts spread out.
  - Otherwise, (2 × distance from the star to the player's nearest planet) ÷ transport speed is subtracted. With option 6, "Task Force set up", this penalty applies only from turn 6.
- The scout goes to the highest score above 1. If no star scores that much, it goes to a random star.

**Advanced** (`ai_scouts10`). The computer picks up to four unexplored, non-exploded stars within range. They are ranked by `rnd(3)`, + 1 for a yellow star. For each in turn, the nearest idle fleet with a Mark 1 detaches one Mark 1 to explore it. This stops when no fleet has a Mark 1 left.

The same routines serve the human **AutoExp** button, and option 7, "Automatic explorer move", for humans (`cmd_key`, `turn_begin`, `human_turn` in main.c).

### Fleet orders

`ai_fleets` handles each idle fleet of the player in two steps. First it applies the **local rules** of `ai_fleet_local`. Then whatever is left of the fleet follows the plan:

- attack plan running: `ai_fleet_attack`;
- colonise plan running: `ai_colonize`;
- otherwise: `ai_settle`.

Ships told to stay where they are become separate fleets ordered to their own star. The later steps therefore leave them alone, and they are merged back afterwards.

**Local rules** (`ai_fleet_local`):

1. **Enemy fleet present.** If any other player has a fleet at the star, all warships stay. If the player has no planet there, this happens only with chance 3/5.
2. **Advanced: garrisons.** Half of the transports go to the nearest conquered planet whose armies × 4 < its population, with an escort (see below).
3. **Guarding own planets.** For each of the player's planets at the star, a guard requirement is added up:
   - Before turn 20: + 1 per planet, and + 5 more if it has < 15 PDBs. From turn 20: + 1 if it has < 5 PDBs.
   - A conquered planet: + max(1, 20 − PDBs). If PDBs × 2 < its population, transports land on it, + 1 more:
     - Standard: up to population − PDBs × 2. Transports landing on a conquered planet add to its PDBs (`fleets_move`, fleet.c).
     - Advanced: up to population − armies × 4. They add to its armies.
   - An own-founded planet with population < 15: up to 10 transports land on it as colonists, + 1 more.

   As many warships as required, lightest types first (Mark 1, then 2, 3, 4), then stay at the star as guards.
4. **Enemy planet at the star**, Experienced and Veteran only: chance 3/5 on production turns, always on movement-only turns.
   - If the star is not the attack target, or with chance 2/5 even if it is: one warship of the lightest type available stays as a picket.
   - Otherwise (the target star, chance 3/5): the whole fleet, transports included, stays.

   Ships left at a star with enemy planets bring on a planet attack at the end of the turn (see Attacking planets).

**Escorts** (`ai_escort`). Whenever transports split off to travel, they take transports/10 + 1 warships from the parent fleet, heaviest types first.

**Attack plan** (`ai_fleet_attack`). This does nothing unless both the base and the target are valid star numbers.

Away from the base:

- The transports go to the base, with an escort.
- Each warship type then leaves as a separate fleet. It goes to the base with chance 15/20 if the fleet is at the home base, otherwise 18/20. Failing that, it goes to the home base.

At the base, the whole fleet, transports included, sets off for the target when all of these hold:

- its warship strength is at least the strength needed (the target's defence strength when the plan was made);
- it is at least half the strength of the other players' fleets at the target;
- it carries 20 transports or more, or the plan has fewer than 2 turns left.

The attack plan then ends (`wait` = 0), and a new decision follows next turn. Bug: the sum of enemy strength at the target is never initialised in the original, but the result is deterministic. Its stack slot ([bp−8]) always holds the flag `found` left by `ai_fleet_local`, which runs just before for the same fleet at the same stack depth (`ai_fleets`): 1 if the base star has another player's planet (at a star without planets, another player's fleet), else 0. So the fleet needs one strength point more than half the enemy strength there. This matters only on an exact tie, such as a transports-only force with no enemies at the target.

**Colonise plan** (`ai_colonize`).

Away from the target:

- The transports go to the target, with an escort.
- Warships go to the home base, if they are not already there.

At the target, with at least 10 transports (15 under Advanced):

- Each unowned planet is scored: maximum industry/10 + environment/20 + `rnd(3)`. Standard adds maximum population/16. Advanced adds the class, population and environment terms of the colony score.
- The best planet receives the transports, at most 25 and at most its maximum population.
- The colonise plan ends. It also ends if there is no free planet.

**No plan** (`ai_settle`).

- A fleet with more than 15 transports drops 15 on each unowned planet of its star where maximum industry/10 + maximum population/16 > `rnd(10)`+10.
- Everything else not at the home base goes there, with escorts for the transports.

The 15-transport test is made once, before the loop, but each landing fleet is created with 15 transports regardless. A fleet with 16–29 transports at a star with two such planets (16–44 with three) lands more than it has: up to 14 (29) transports are created from nothing, and the parent fleet is left with a negative count. Away from the home base the parent is then deleted, because all its counts are below 1, so the gain is permanent. At the home base the pool keeps the negative count, and transports later arriving, merging or built there first pay it off. A negative count has no other effect: combat, speed and the landing and invasion routines ignore it. Bug: every other split caps the number at what the fleet holds. (Under Advanced, `ai_settle` also computes a colony-style score per planet and never uses it.)

### Attacking planets

At the end of a turn, a computer fleet with warships at a star that has enemy planets runs `ai_attack`. This also happens with transports only, if the star has an undefended enemy planet.

1. **Choose the target.** Each planet at the star not owned by the attacker gets the score: industry − defence strength/8 + `rnd(10)`. The best score above 0 wins.
   - Unowned planets are candidates too, so the computer may pick an empty planet.
   - If no planet scores above 0, the code uses planet 0, the unused slot with no owner, star or population. This can happen only when every planet there not owned by the attacker belongs to an enemy and is heavily defended for its industry (an unowned planet always scores at least 1). All the warships then "bombard" that empty slot and earn 4 destruction points per hit (step 4), while the real planets are left alone. Bug: there is no "nothing found" check.
2. **Defended target** (PDBs > 0).
   - The attack goes ahead only if the target's defence strength/2 is below the fleet's strength.
   - Before attacking, a rearguard stays behind: `rnd(n/10 + 1)` ships of the first type, Mark 1 to Mark 4, of which the fleet has more than 5.
   - All the other warships fight a Planet Attack battle (`planet_attack`, combat.c).
3. **Undefended target.** The warships go ahead without a battle.
4. **Bombardment.** If the defences are down and the planet is still not the attacker's, the warships bombard it in any of these cases:
   - the transports at the star are not enough to take it: transports × 2 < population (Standard), or transports × 4 < population (Advanced);
   - its population is under 6;
   - its population exceeds 40 + `rnd(20)`;
   - under Advanced, it has any armies.

   Every bombardment hit scores 4 destruction points, whatever it hits, even when the planet is empty (`planet_attack`). Since unowned planets are candidates, the computer can earn destruction points by bombarding an empty planet. This contradicts the manual's award per unit of enemy population, industry and garrison destroyed (App. A.2; see [Bombardment](#bombardment-undefended-planets)).
5. **Invasion.** Every planet at the star that is not the attacker's and has no PDBs is invaded when both hold:
   - its population exceeds the level-dependent limit in the table under [Player levels](#player-levels);
   - the fleet has more than 15 transports, or twice the population in transports.

   The number landed is:

   - Standard: population/2 + `rnd(10)`, at most 50;
   - Advanced: population/4 + armies + `rnd(10)`.

   It is then raised to at least 10, and cut to the transports available.

   - **Standard:** the planet changes hands at once, and the landed transports become its PDBs, as for a human.
   - **Advanced:** an Invasion battle is fought (`invade`, combat.c).

`ai_attack`

### Retreat from battle

After each round of a space battle, before the round's losses are applied to the fleets, `ai_combat` adds up the warship strength of every side still fighting. Then, for each computer side whose fleet is still active, it compares the strength of all the others (*diff*) with its own (*mine*). Nothing happens unless *diff* > *mine*. When it does:

- If *mine* ≤ 8, the side retreats.
- Otherwise it retreats with a chance that depends on (*diff* ÷ *mine*), with integer division:

  | *diff* ÷ *mine* | 1 | 2 | 3 | 4 | ≥ 5 |
  |---|---|---|---|---|---|
  | Chance of retreat | 4/20 | 9/20 | 14/20 | 19/20 | certain |

- If it stays, and it has more transports than `rnd(10)`, the transports alone leave the battle (`ai_transports_out`).
- In every one of these cases, the star is marked explored for the player.

`ai_combat` is not called in planet attacks or invasions, so the computer never retreats from those.

**Where to go** (`ai_retreat`, `ai_transports_out`):

- the attack base, if the player is in attack mode, is not already there and the base is stable;
- otherwise the home base, if it is not already there and the home base is stable;
- otherwise the nearest stable star (distance + `rnd(5)`, under 50; under Advanced, within range) (`ai_refuge`).

The retreating ships form a new fleet that is already under way, so the side leaves the battle. Under Advanced, both routines take the home base only if the **attack base** is within range, and `ai_retreat` lets the ships leave at all only in that case, even when they are bound for the home base or a refuge. The stored attack base is kept after a plan ends, and is star 0 until one is picked, so it is usually not where the ships are going. Bug: `ai_transports_out` checks the real destination at that point, so the `ai_retreat` check (and the home-base condition in both) is a copying slip. If no fleet slot is free, or no destination is found, the ships stay and fight on.

### Humans and the computer routines

Humans can use the same routines:

- **AutoExp.** The command-bar button sends a human's scouts out by `ai_scouts` (see [Exploration](#exploration-1)).
- **AutoTurn.** The command-bar button plays the human's turn with the computer routines: `ai_production` if production is pending, then `ai_turn`, `ai_scouts` and `ai_fleets` (`cmd_key`, main.c).
- **Advice.** The button in the Prod Orders window fills in the current planet's orders by `ai_produce` (`plan_button`, prod.c).

A human player therefore has a computer record too. `ai_turn` also runs for a human after End Production (`plan_button`, prod.c; `human_turn`, main.c), on AutoTurn, and for everybody after a Restore (`main`). In these routines a human counts as "level > 0" and as "not a computer". The grudge update does nothing for a human, and a human never retreats automatically. The simulated decision is real, though. Before turn 10, a human's record can take up an attack plan and become the early attacker, with the usual chance (attack score)/30. Only the human's own later `ai_turn` clears the marker, and that runs at most every other turn, so the marker normally stays until turn 10; in the meantime no computer player can start an attack. The same simulated plan also sets the mode that Advice uses for that human (see [Production](#production)).

A human player who is no longer in the game (no planet owned, no planet of which he is the original owner, no fleet) is turned into a Beginner (`turn_begin`, main.c; see [Order of play](#order-of-play-within-a-turn-hot-seat)).

## Appendix: the shipped README files and the code

The v3.01 release carries a short README.DOC (shown in three screens by README.BAT as README1–3.DOC) with corrections and additions to the printed manual (the manual itself is compared with the code in the next appendix). Every statement of README.DOC, checked against the code:

| README.DOC says | The code | Verdict |
|---|---|---|
| Setup has three extra items: "Switch screens during vertical retrace" (normally on; turn off for LCD or other non-raster screens), "Composite Video Monitor", "Alternate CGA Colors" (CGA only) | RFTS.INI byte 5 (`g_video_flags`). Bit 0 *skips* the wait for vertical retrace (port 3DAh bit 3) before the mode register is written when screens are switched, so the Setup item is stored inverted; the shipped RFTS.INI has it on (bit 0 clear). Bit 1 loads the composite CRTC tables (`crtc_cga_gc`, `crtc_cga_tc`, `crtc_tdy_gc`, `crtc_tdy_tc`) instead of the normal ones. Bit 2 sets bit 2 of the mode register (port 3D8h), which on a CGA selects the other 320-mode palette. All in asm.asm (`video_mode` and the CRTC loaders). | Correct; bit 0 is inverted |
| The tutorial (manual page 8) says the Task Force Control window shows distances in hexes; it does not, but the Task Force report under Status does | `fleet_row` prints the distance only when called with its "wide" flag, which only `task_draw` (the Task Force Report) does. See [The Task Force Control window](#fleets-the-map-and-movement). | Correct: the manual is wrong |
| When the Full Map opens, the Task Force and Star System windows are behind it; PLUS and MINUS bring other windows to the front, DEL closes the Full Map | In `human_turn` (main.c): "-" moves the focus to the next window (`win_cycle`), "+" and "=" bring the focused window to the front (`win_raise2`; not the map or command bar, which buzz), Del closes the focused window (`win_del`). | Correct |
| RFTS runs in 256 KB but it is a tight fit; with too little memory the message is "Program too big for memory" | The game contains no such message: it is DOS's own loader error ("Program too big to fit in memory"). On a Tandy (display card 3) `mem_claim` (asm.asm) enlarges the program's memory block to all free memory when the machine has at most 256 KB. | Correct, but the message is DOS's |
| If RFTS is close to the limit it loads without displaying the title screen | `pcx_load` (asm.asm) asks DOS for memory for the picture (INT 21h function 48h); if that or the file fails, `pcx_show` (newgame.c) skips the picture and only waits (`title_wait`). | Correct |
| Tandy owners with 256 KB using the 16-colour mode may have to reboot after a game | Not examined (a hardware state on exit). | — |
| On 320-mode CGA screens some reports take the whole screen; F10 switches back to the original screen | F10 (key 0x144) calls `page_toggle` only while the production window is shown on the other page or the reports are on page 1 (`g_plan_shown`, `g_page1_on`; `human_turn`, main.c). | Correct |
| On any keyboard "=" has the effect of "+" | `human_turn` treats "+" and "=" alike. | Correct |
| When attacking several planets at one star, use New TF to form separate attack forces; Next Planet cycles through the possible destinations, or the planet number can be typed | `fleet_key` (fleet.c), phase 5. Next Plt has an off-by-one in its wrap-around test and can pick a planet number from the next star (see [The Task Force Control window](#fleets-the-map-and-movement)). | Correct, with a bug |


## Appendix: the 1988 manual and the code

The printed manual of the MS-DOS Third Edition (foreword by Ian Trout dated January 1988) is available as a transcription at <https://archive.org/details/manual_20251219>. Its section numbers are cited as §n and its appendix as App. A. Where it helps, the older Apple II / C64 Second Edition manual (1985) is cited as "ED2". The manual describes the rules in prose and gives few formulas; below, every rule and number it states is checked against the v3.01 code.

### Where the code differs from the manual

| Manual (section) | The code | Function |
|---|---|---|
| Task Force Setup: a fleet of "4 Mark 1s, 4 scouts and 60 transports" and "400 Global RPs" (§10) | 4 scouts, 40 transports and 2 Mark 1s; the RPs become 400 only if they are still the default 200 (other Initial RPs are kept) | `homes_random` (newgame.c) |
| Global RPs "earn interest at the rate of 6.25% per production phase" (§5.1) | 1/16 of the pool at the end of **every** turn, movement-only turns included, so twice per production cycle; uncapped, so a pool near 30,000 overflows to a negative value | `turn_end` (main.c) |
| Underserviced population causes "lower birthrate, industrial sabotage and pollution of the environment" (§5.1) | Riots cut industry and divide the social environment by 4; the growth penalty lowers the birthrate; the planet environment is never touched | `planet_turn` (prod.c) |
| Colony Destruction: "4 VPs for the destruction of each unit of enemy population, industry and occupying garrison" (App. A.2) | 4 VPs per bombardment **hit**, also for hits on the planet environment and for hits after the colony is dead or on an unowned planet; plus 4 × industry (and population) when the colony is wiped out | `planet_attack` (combat.c) |
| Starship Battles: "Mk Is = 4" (App. A.2; ED2 has 5) | A Mark 1 is worth 5 (transports 10, Mk 2 8, Mk 3 12, Mk 4 20 as in the manual) | `combat_round` (combat.c) |
| Planetary Conquest: 1 VP per 4 population, 8 industry and "16 garrisons" (App. A.2) | Under Advanced the garrison term still counts PDBs, not armies | `turn_end` (main.c) |
| Overwhelming Victory "at any time" (§6) | Only after turn 15 (Advanced: 25), and never again after Continue Play | `turn_end`, `game_over` (main.c) |
| Ship Tech: 400 RPs for Mark II, then "a further 1000 RPs and 2000 RPs" for Mark III and IV (§5.1), i.e. 1,400 and 3,400 in all | Thresholds are cumulative totals of 400, 1,000 and 2,000 | `costs_std` (newgame.c), `plan_endturn` (prod.c) |
| Advanced tech costs marked "+700, +2000, +5000" (Nav +400/+1500/+4000, Ind +500/+1800/+6500), i.e. further investments (App. A.1) | The same numbers are used as cumulative totals | `costs_opt10` (newgame.c), `plan_endturn` |
| Computer players get one extra hex of range "at each Nav Tech level except level four" (§12; §13.3 "all except level") | The bonus applies only at Nav 2 and Nav 3 (code levels 1 and 2), not at the starting Nav 1 | `in_range` (fleet.c) |
| Out-of-range star names are "blanked out" on the strategic map (§12) | They are drawn dimmed | `map_draw_adv` (map.c), `fullmap_cell` (report.c) |
| Novas: "a chance that the stars outer atmosphere will restabilise" (§10) | Bug: the calming roll compares instead of assigning, so an unstable star never becomes stable | `novas` (main.c) |
| Interdiction "when enemy warships are present" (§5.1) | Enemy transports also interdict (scouts do not); a xenophobe fleet too, as §10 says | `plan_init` (prod.c) |
| "The total number of these ships [scouts and Mark I–IV] that a planet may construct in a turn is limited to the current industrial capacity" (§5.1) | Only Mark 1–4 count against industry; scouts have their own limit of 5 a turn, colonists are limited separately | `plan_calc` (prod.c) |
| Social Env: "if greater than 40 then the population will increase" (§5.1) | On an own-founded planet population is steady at 40–49 and grows from 50; on a conquered planet it grows only above 60 | `planet_turn` (prod.c) |
| Population growth "increases … also with the absolute population level" (§13.2) | Growth depends only on the social environment and the service shortfall, not on the population | `planet_turn` (prod.c) |
| "Each transport costs 10 RPs" (§13.2) | A colonist costs 5 in Standard (25 under Advanced) | `costs_std`, `costs_opt10` (newgame.c) |
| Home worlds have "industry between 30 and 45" (§13.2) | Maximum industry 35, 40 or 45; current industry 15 | `homes_place` (newgame.c) |
| Advanced: Ship and Nav technology cost double on conquered planets (§12) | Tech RPs always cost 1 per point; on a conquered planet only the order limit is divided by 2 | `plan_set`, `plan_calc` (prod.c) |
| Advanced service cost: 1 RP at Soc Env 0–60, 2 at 61–75, 3 at 76–90, 4 at 91+ (§12) | As stated, but conquered planets always pay 1, and computer players pay 1 less whenever the cost is above 1 | `plan_svcost` (prod.c) |
| Planet types for B stars: 2 % primary, 48 % hostile (App. A.3) | 0 % primary, 50 % hostile (the other four classes match) | `g_classprob` (newgame.c) |
| Planetary characteristics: Tertiary population 20–50, Hostile 20–30; Tertiary industry 25–80, Hostile 25–100; Primary industry 26–60 (App. A.4) | Tertiary population 10–50, Hostile 10–30; Tertiary industry 25–75, Hostile 25–95; Primary industry 25–60 | `planet_new` (newgame.c) |
| Colonists: "Up to 25% of a planet's population" plus any excess (§5.1); "Transports built on a conquered planet are identical" (§5.5) | As stated, but a conquered planet may build at most 5 colonists a turn, and (Standard) no new PDBs | `plan_calc` (prod.c) |
| Variable Victory Conditions: multipliers are set at the start; nothing about the end of the game (§11) | `turn_end` calls an end-of-game re-weighting, `vp_vary`, which because of a bug changes no player | `vp_vary` (main.c) |
| The Task Force Control window gives the distance "as 7 hexes" (§4.2) | Not shown in that window, only in the Task Force Report (as README.DOC says) | `fleet_row` (fleet.c) |

### Where the code agrees with the manual

- **Turns and production:** odd turns are production turns, even turns movement only (§1); production happens in each player's own segment.
- **RP formula** `pop × 2 + industry × social / 16`, population above the maximum not counted (§5.1); GPP as shown.
- **Spending:** RPs come from the planet first, then from Global RPs (§5.1); End Production is enabled once every planet has been looked at; service and PDB maintenance are entered automatically.
- **Industry** is limited by the RPs and the planet's maximum; social environment drifts towards the planet environment; an empty planet has social environment 0; planet environment rises only by orders (§5.1).
- **Service** costs 1 RP per person (Standard) (§5.1, §13.2).
- **PDBs** (Standard): maintenance and price depend on ship tech; at most 5 new a turn and 50 in all; unmaintained PDBs are lost; PDBs never fight better than Mark 3 (§5.1).
- **Transports** have no firepower and take the protection of the best escorting warship type (§5.1).
- **Map:** 34 × 23 hexes, wrapping (§1); Solar Debris ends the move (§10); random star map scatters the 54 stars (§10).
- **Task forces:** ships in flight cannot be redirected; idle task forces are consolidated into the system pool; Reform and Colonize as described (§5.2–5.3); Auto Explore sends unassigned scouts to unexplored stars and is then disabled until the next turn (§8.3).
- **Movement allowances** 10 / 5 / 5 / 8 / 12 / 17 (map sheet; ED2); a task force moves at its slowest ship's speed (ED2).
- **Combat:** a battle needs at least one warship; scouts meeting enemy warships are destroyed (§5.4); withdrawn ships move at the next movement phase; only the winner scores the losses of the eliminated or withdrawn sides; only attackers can withdraw from a planet attack; PDBs fight as warships of the owner's tech level; bombardment is one pass after the PDBs are gone.
- **Invasion** (Standard): immediate; the garrison acts as PDBs and must be at least half the population, otherwise rebels reduce it and at 0 the planet returns to its original owner; colonists landed on a conquered planet join the garrison (§5.3, §5.5).
- **Victory points:** Colony Development 1 per 16 population + industry on own-founded planets each turn; Conquest 1 per 4 population, 8 industry and 16 PDBs each turn (App. A.2); transports 10, Mk 2 8, Mk 3 12, Mk 4 20; default multipliers 2, custom ones 1–4 adding up to 8, computer players draw their own (§11); the true (weighted) totals decide the winner and the overwhelming victory (§6); Continue Play adds 100 turns (§6); game length up to 150 (§13.3).
- **VP Report:** each player sees his own multipliers and weighted score, all are shown at the end (§8.2, §11); Hidden Victory Conditions closes it until the game is over (§10).
- **Novas:** risk rises with ship technology; the star system report warns; most of the population can be evacuated; planets and ships are destroyed, and ships arriving later are lost (§10).
- **Natural disasters** damage population, industry and environment; plague persists until it ends (§10).
- **Xenophobes** interdict the planets of their star, raise combat losses, cannot be attacked and have no effect in open space (§10).
- **Tutorial** is deterministic (§10); player 1 at Furud, player 2 at Megrez, 7 hexes apart (§4).
- **Home worlds:** one planet only, population 50 (§13.2); at least 6 hexes apart (ED2: "never within 5 hexes").
- **Task Force Setup** starts at a star without planets and is unavailable with the Advanced Scenario (§10); Automatic Scout Movement has no scouts to move under Advanced.
- **Advanced Scenario** (§12, App. A.1): armies from up to 1/8 of the population, shared with colonists; armies need maintenance (4); 1 army supports 2 PDBs; PDBs have no maintenance, a fixed price of 50, at most industry/8 new a turn and no cap; no scouts; ships limited by industry/8; invaders must beat the army; Nav range 3, 4, 5, 7 from Nav 1; Ind Tech bonus 25 / 50 / 100 %; excess population removed; conquered planets need armies of a quarter of the population, cannot recruit, pay double for industry, environment, PDBs, starships and army maintenance and cannot fund Ind Tech; planets with both environments at 80 or more improve, likelier for primary planets, up to 100 population and 200 industry; no interest; costs Industry 10, Planet Env 10, Social 4, Transport 25, Mark 1–4 40 / 90 / 200 / 500, PDB 50, Army 12, Army maintenance 4; starting armies support 12 PDBs (§13.3).
- **Planet types** for M, K, G and F stars and the environment ranges of all classes (App. A.3, A.4); primary and secondary population ranges.
- **Computer players:** they hold grudges against humans, against whoever takes their colonies and against the VP leader (§13.2); Enhanced Veterans is not explained in the manual (§11) and gives each Veteran +200 RPs a turn; AutoTurn and Advice use the computer's own routines (§8.5, §4).
