// core.js -- engine foundation for the Reach for the Stars port.
//
// Everything here is translated directly from the reconstructed C
// (reconstruction/src/*.c) and verified against the original where noted.
// The data model mirrors the structs in reconstruction/include/rfts.h.
//
// Conventions shared by every ported module (the porting contract):
//   * One mutable `state` object (see createState) holds the game. Arrays are
//     indexed exactly as the C globals: players/ai are [0..4] with 0 unused
//     and 1..4 the real players; stars are [0..53]; planets/fleets/plans are
//     [0..107] with fleets[0] unused; ships[] within a fleet/plan has 6 slots.
//   * The RNG lives on state (state.rng). rnd(n) returns 1..n.
//   * The map is a 23-row x 34-column torus. A "star" struct stores its hex as
//     {x: column, y: row} -- matching the C, where STAR.x is the column.
//     (Beware: point_set(&s, col, row) sets s.x=col, s.y=row.)

export const MAP_ROWS = 23;
export const MAP_COLS = 34;
export const NSTARS = 54;

// Two different ship-slot layouts (confirmed in fleet.c and prod.c):
//   FLEET.ships[6]: 0 scouts, 1 transports, 2 Mark1, 3 Mark2, 4 Mark3, 5 Mark4.
//   PLAN.ships[6] : 0 colonists, 1 scouts, 2 Mark1..5 Mark4 (production orders).
export const FSHIP_SCT = 0, FSHIP_TRN = 1, FSHIP_MK1 = 2, FSHIP_MK4 = 5;
export const PSHIP_COL = 0, PSHIP_SCT = 1, PSHIP_MK1 = 2, PSHIP_MK4 = 5;

// ---------------------------------------------------------------------------
// RNG. Microsoft C rand() LCG; rnd() transcribed from asm.asm (_rnd):
//   rnd(n) = ((rand() * n) >> 15) + 1,  rand() in [0, 32767].
// Verified against the real game (tutorial srand(23) reproduces the map).
// ---------------------------------------------------------------------------
export function makeRng(seed = 1) {
  return {
    s: seed >>> 0,
    srand(seed) { this.s = seed >>> 0; },
    rand() { this.s = (Math.imul(this.s, 0x343fd) + 0x269ec3) >>> 0; return (this.s >>> 16) & 0x7fff; },
    rnd(n) { return (((this.rand() * n) >>> 15) | 0) + 1; },
  };
}

// ---------------------------------------------------------------------------
// Hex geometry (fleet.c), verified against the game.
// ---------------------------------------------------------------------------
export const oddCol = (n) => ((n / 2) | 0) * 2 !== n; // odd columns sit half a hex lower

// hex_dist(a, b): distance on the staggered hex grid, a/b are {x: col, y: row}.
export function hexDist(a, b) {
  const ady = Math.abs(b.y - a.y);
  const dx = a.x - b.x;
  let adx, par;
  if (dx > 0) { adx = dx; par = oddCol(a.y) ? 0 : 1; }
  else { adx = -dx; par = oddCol(a.y) ? 1 : 0; }
  let sv = ((ady + par) / 2) | 0;
  if (sv > adx) sv = adx;
  return ady + adx - sv;
}

// star_dist (fleet.c): shortest hex distance across the torus wrap. The map
// axes: a.y is the 34-wide staggered "column" axis, a.x the 23-tall "row" axis,
// so y wraps by 34 and x by 23 (half-extents 17 and 11 pick the nearer tile).
export function starDist(a, b) {
  const ilo = a.y < 17 ? -1 : 0;        // y: 34-axis
  const jlo = a.x < 11 ? -1 : 0;        // x: 23-axis
  let best = 9999;
  for (let i = ilo; i <= ilo + 1; i++)
    for (let j = jlo; j <= jlo + 1; j++) {
      const d = hexDist(a, { x: b.x + MAP_ROWS * j, y: b.y + MAP_COLS * i });
      if (d < best) best = d;
    }
  return best;
}

// ---------------------------------------------------------------------------
// Static data tables (from the reconstructed source; offsets noted).
// ---------------------------------------------------------------------------
// main.c
export const STAR_ATTR = [6, 0xc, 0xe, 2, 9];                 // by spectral class
export const STAR_GLYPH = [                                    // [class][twinkle frame]
  [0xb0, 0xb4, 0xc0], [0xa4, 0xa8, 0xac], [0x98, 0x9c, 0xa0],
  [0x8c, 0x90, 0x94], [0x80, 0x84, 0x88],
];
export const SPEC_NAMES = ['M  Red', 'K  Orange', 'G  Yellow', 'F  Green', 'B  Blue'];
export const OPT_NAMES = [
  'Tutorial Game', 'Novas', 'Natural Disasters', 'Xenophobes',
  'Solar Debris effects', 'Random star map', 'Task Force set up',
  'Automatic explorer move', 'Hidden victory points', 'Enhanced Veterans',
  'Advanced Rules', 'Variable victory points',
];
export const LEVELS = ['Human', 'Beginner', 'Experienced', 'Veteran'];
export const DEFAULT_NAMES = ['', 'Player One', 'Player Two', 'Player Three', 'Player Four'];
// sysrep.c
export const PLANET_CLASS = ['Primary', 'Sec', "Tert'ry", 'Hostile'];
// newgame.c -- spectral class of each of the 54 stars (standard map)
export const STAR_CLASS = [
  0, 0, 0, 3, 3, 4, 4, 4, 2, 1, 4, 1, 1, 1, 2, 2, 0, 3,
  4, 2, 1, 4, 1, 3, 1, 0, 3, 3, 4, 2, 2, 2, 2, 1, 0, 3,
  1, 0, 2, 2, 2, 1, 2, 2, 3, 1, 1, 2, 1, 2, 2, 4, 0, 1,
];
// newgame.c -- per spectral class, d100 cutoffs for planet classes 0,1,2
export const CLASS_PROB = [
  [7, 26, 63], [13, 44, 63], [55, 68, 81], [19, 44, 57], [0, 13, 50],
];
// newgame.c -- new-planet stat bases and 5x d(n) dice, by planet class
export const NP_POP = [65, 35, 5, 5], NP_POP_D = [7, 9, 9, 5];
export const NP_IND = [20, 20, 20, 20], NP_IND_D = [8, 10, 11, 15];
export const NP_ENV = [50, 25, 5, 0], NP_ENV_D = [10, 11, 10, 4];
// newgame.c -- nebula (solar-debris) hexes {row, col} and their grid code - 54
export const NEB = [
  [19, 8], [18, 8], [17, 8], [16, 9], [16, 10], [12, 13], [12, 14], [11, 14],
  [10, 15], [10, 16], [16, 15], [16, 16], [15, 17], [15, 18], [14, 18], [6, 16],
  [5, 17], [5, 18], [4, 18], [3, 19], [13, 20], [12, 20], [11, 21], [10, 21],
  [10, 22], [17, 21], [17, 22], [16, 22], [15, 23], [15, 24], [6, 23], [6, 24],
  [6, 25], [6, 26], [5, 27],
];
// fleet.c / setup.c defaults
export const RANGE = [3, 4, 5, 7];              // by nav-tech level
export const SPEED = [10, 5, 5, 8, 12, 17];     // scout, transport, Mk1..Mk4 (setup.c)

// ---------------------------------------------------------------------------
// State container. Plain objects mirror the C structs field-for-field.
// ---------------------------------------------------------------------------
const zeros = (n) => Array(n).fill(0);

function newStar() {
  return { x: 0, y: 0, seen: zeros(5), nplanets: 0, first_planet: 0, nova: 0 };
}
function newPlanet() {
  return {
    star: 0, num: 0, klass: 0, planned: 0, event: 0, owner: 0, orig_owner: 0,
    pop_max: 0, pop_cur: 0, ind_max: 0, industry: 0, soc_env: 0, planet_env: 0,
    pdbs: 0, armies: 0,
  };
}
function newFleet() {
  return { star: 0, owner: 0, state: 0, x: 0, y: 0, dest: 0, ships: zeros(6) };
}
function newPlayer() {
  return {
    home: 0, rps: 0, ship_rps: 0, ind_rps: 0, nav_rps: 0,
    develop: 0, battles: 0, conquest: 0, destruct: 0,
    w_dev: 2, w_bat: 2, w_con: 2, w_des: 2, level: 0,
    tech_ship: 0, tech_i: 0, tech_r: 0, has_moved: 0, may_produce: 0,
  };
}
function newAi() {
  return {
    mode: 0, wait: 0, wait2: 0, lv_ship: 0, lv_r: 0, lv_i: 0,
    atk_need: 0, target: 0, base: 0, homebase: 0, grudge: zeros(5),
    ships: 0, tech_focus: 0, thrift: 0,
  };
}

export function createState(assets, { seed = 1 } = {}) {
  const S = {
    assets,
    rng: makeRng(seed),
    turn: 1,
    prod_turn: 1,
    game_len: 40,
    cur_player: 1,
    options: zeros(12),           // see OPT_NAMES; [10] is Advanced Rules
    costs: zeros(31),
    speed: SPEED.slice(),
    range: RANGE.slice(),
    stars: Array.from({ length: NSTARS }, newStar),
    planets: Array.from({ length: 108 }, newPlanet),
    fleets: Array.from({ length: 108 }, newFleet),
    players: Array.from({ length: 5 }, newPlayer),
    ai: Array.from({ length: 5 }, newAi),
    starfleet: Array.from({ length: NSTARS }, () => zeros(5)), // [star][player]
    grid: Array.from({ length: MAP_COLS }, () => zeros(MAP_ROWS)), // [col][row] -> star+1 or neb code
    names: DEFAULT_NAMES.slice(),
    starclass: STAR_CLASS.slice(),
    starnames: (assets && assets.starnames) || [],
    twinkle_frame: zeros(NSTARS),
    nextpl: 1,
    // viewport + cursor. col0/cursor_col run along the 34-wide y-axis;
    // row0/cursor_row along the 23-tall x-axis.
    map_col0: 0, map_row0: 0,
    cursor_col: 0, cursor_row: 0,
    cur_star: 0, cur_planet: 0, cur_fleet: 0,
    // UI / screen state the report + window modules read (colors_init/scr_init
    // set these in the game; here are single-page EGA-ish defaults).
    scr_rows: 25, scr_cols: 80, card: 4, hires: 1, page: 0, phase: 0,
    show_fleets: 0, map_drawn: 0,
    syswin_open: 0, exp_open: 0, task_open: 0, vp_open: 0, fullmap_open: 0,
    optwin_open: 0, costwin_open: 0, movewin_open: 0, fleetwin_open: 0,
    attr_dim: 0x08, attr_emph: 0x1e, attr_mark: 0x70, attr_alert: 0x4f,
    exp_top: 0, exp_last: 0, exp_next: 0, tasksel: 0, game_over: 0,
    idle_trn: 0, idle_sct: 0, idle_mk1: 0, idle_mk2: 0, idle_mk3: 0, idle_mk4: 0,
    // turn-cycle state (turn.js / main.c)
    resume_player: 0, ovw_check: 1, nova_timer: 0, debris: 0,
  };
  // Seed star positions and names from the EXE's own tables when available.
  if (assets && assets.stars) {
    for (let i = 0; i < NSTARS; i++) {
      S.stars[i].x = assets.stars[i].x;        // column
      S.stars[i].y = assets.stars[i].y;        // row
      S.starclass[i] = assets.stars[i].cls;
    }
    S.starnames = assets.stars.map((s) => s.name);
  }
  return S;
}

export const isAdvanced = (S) => !!S.options[10];
export const isTutorial = (S) => !!S.options[0];

// point_eq (win.c): compares x then y. g_neb entries are {row(=x), col(=y)}.
const pointEq = (star, nebRowCol) => star.x === nebRowCol[0] && star.y === nebRowCol[1];

// ---------------------------------------------------------------------------
// Galaxy / game generation (newgame.c).
// ---------------------------------------------------------------------------

// 0720:14C6 stars_scatter -- random map placement, away from nebulae, >=2 apart.
export function starsScatter(S) {
  const rnd = (n) => S.rng.rnd(n);
  for (let ss = 0; ss < NSTARS; ss++) {
    const star = S.stars[ss];
    star.x = rnd(MAP_COLS) - 1;   // point_set(&s, col, row): col first
    star.y = rnd(22) - 1;
    let ok = false;
    while (!ok) {
      ok = true;
      for (let kp = 0; kp < 35; kp++)
        if (pointEq(star, NEB[kp])) { ok = false; star.y++; if (star.y >= MAP_COLS) star.y = 0; }
      for (let kp = 0; kp < ss; kp++) {
        if (starDist(star, S.stars[kp]) < 2) {
          ok = false; star.y++;
          if (star.y >= MAP_COLS) { star.y = 0; star.x++; if (star.x >= MAP_ROWS) star.x = 0; }
        }
      }
    }
  }
}

// 0720:0F4E planet_new
export function planetNew(S, klass, s) {
  const rnd = (n) => S.rng.rnd(n);
  const p = S.planets[S.nextpl];
  const star = S.stars[s];
  if (star.first_planet === S.nextpl) p.num = rnd(4) - 1;
  else p.num = S.planets[S.nextpl - 1].num + rnd(3);
  p.star = s;
  p.klass = klass;
  p.event = 0; p.owner = 0; p.orig_owner = 0;
  p.pop_max = NP_POP[klass] + rnd(NP_POP_D[klass]) * 5;
  p.ind_max = NP_IND[klass] + rnd(NP_IND_D[klass]) * 5;
  p.planet_env = NP_ENV[klass] + rnd(NP_ENV_D[klass]) * 5;
  p.pop_cur = 0; p.industry = 0; p.soc_env = 0; p.pdbs = 0; p.armies = 0; p.planned = 0;
  S.nextpl++;
}

// 0720:1363 planets_make -- 0..3 planets per star by spectral class.
export function planetsMake(S) {
  const rnd = (n) => S.rng.rnd(n);
  S.nextpl = 1;
  for (let s = 0; s < NSTARS; s++) {
    const star = S.stars[s];
    star.nplanets = ((rnd(4) + rnd(4) - 1) / 2) | 0;
    if (star.nplanets + S.nextpl > 108) star.nplanets = 0;
    let haveZero = false, haveOne = false;
    if (star.nplanets > 0) star.first_planet = S.nextpl;
    for (let k = 0; k < star.nplanets; k++) {
      const die = rnd(100);
      let pclass = 3;
      const cp = CLASS_PROB[S.starclass[s]];
      if (die <= cp[0]) pclass = 0;
      else if (die <= cp[1]) pclass = 1;
      else if (die <= cp[2]) pclass = 2;
      if (pclass === 0) { if (haveZero) pclass = 1; haveZero = true; }
      if (pclass === 1) { if (haveOne) pclass = 2; haveOne = true; }
      planetNew(S, pclass, s);
    }
  }
}

// 0720:109B homes_place -- standard home worlds.
export function homesPlace(S) {
  const rnd = (n) => S.rng.rnd(n);
  for (let ps = 1; ps < 5; ps++) {
    let good = false, home = 0;
    do {
      good = true;
      home = rnd(54) - 1;
      if (S.options[0] && ps === 2) home = 38; // tutorial: player 2 at Megrez
      if (S.stars[home].nplanets === 0) good = false;
      for (let j = 1; j < ps; j++)
        if (starDist(S.stars[home], S.stars[S.players[j].home]) < 6) good = false;
      if (isAdvanced(S) && S.players[ps].level < 3) {
        let close = false;
        for (let j = 0; j < 54 && !close; j++)
          if (j !== home && starDist(S.stars[home], S.stars[j]) < 4) close = true;
        if (!close) good = false;
      }
    } while (!good);
    const star = S.stars[home];
    if (star.nplanets > 1) {
      for (let hp = star.first_planet + 1; hp < star.first_planet + star.nplanets; hp++) {
        S.planets[hp].pop_max = 0; S.planets[hp].ind_max = 0; S.planets[hp].planet_env = 0;
      }
      star.nplanets = 1;
    }
    const hp = star.first_planet;
    const P = S.planets[hp];
    P.owner = ps; P.orig_owner = ps; P.klass = 0;
    const bonus = () => { const r = rnd(8); return r === 1 ? 5 : r === 8 ? 15 : 10; };
    P.pop_max = bonus() + 80;
    P.ind_max = bonus() + 30;
    P.planet_env = bonus() + 65;
    if (P.planet_env > 75) P.planet_env = 75;
    if (S.options[0] && ps === 1) { P.pop_max = 90; P.ind_max = 40; P.planet_env = 75; }
    P.pop_cur = 50; P.industry = 15; P.soc_env = 52; P.pdbs = 12;
    if (isAdvanced(S)) P.armies = 6;
    S.players[ps].home = home;
    star.seen[ps] = 1;
  }
}

// 0720:26AB homes_random -- Task Force set-up start.
export function homesRandom(S) {
  const rnd = (n) => S.rng.rnd(n);
  for (let p = 1; p < 5; p++) {
    let valid = false, s = 0;
    while (!valid) {
      valid = true;
      s = rnd(54) - 1;
      for (let prev = 1; prev < p; prev++)
        if (starDist(S.stars[s], S.stars[S.players[prev].home]) < 6) valid = false;
    }
    const star = S.stars[s];
    if (star.nplanets > 0) {
      for (let pl = star.first_planet; pl < star.first_planet + star.nplanets; pl++) {
        S.planets[pl].pop_max = 0; S.planets[pl].ind_max = 0; S.planets[pl].planet_env = 0;
      }
      star.nplanets = 0;
    }
    S.players[p].home = s;
    star.seen[p] = 1;
    const f = fleetNew(S, s, p, [4, 40, 2, 0, 0, 0]);
    S.starfleet[s][p] = f;
    if (S.players[p].rps === 200) S.players[p].rps = 400;
  }
}

// Minimal fleet_new for setup (full version comes with the fleet module).
// ships order here matches homes_random's call: scouts, transports, Mk1...
// but the FLEET.ships[6] layout is col,sct,mk1..mk4; map accordingly later.
let _fleetWarned = false;
export function fleetNew(S, star, owner, ships) {
  for (let f = 1; f < 108; f++) {
    if (S.fleets[f].owner === 0) {
      const fl = S.fleets[f];
      fl.star = star; fl.owner = owner; fl.state = 0;
      fl.x = S.stars[star].x; fl.y = S.stars[star].y;
      fl.dest = star;
      fl.ships = ships.slice(0, 6);
      while (fl.ships.length < 6) fl.ships.push(0);
      return f;
    }
  }
  if (!_fleetWarned) { console.warn('no free fleet slot'); _fleetWarned = true; }
  return 0;
}

// 0720:18D8 grid_init -- g_grid[y][x] (y 0..33, x 0..22): -1 empty, star index
// 0..53, or nebtype+54 for a solar-debris hex.
export function gridInit(S) {
  for (let y = 0; y < MAP_COLS; y++) for (let x = 0; x < MAP_ROWS; x++) S.grid[y][x] = -1;
  for (let k = 0; k < NEB.length; k++) S.grid[NEB[k][1]][NEB[k][0]] = 1 + 54; // nebtype 1 + 54
  for (let s = 0; s < NSTARS; s++) S.grid[S.stars[s].y][S.stars[s].x] = s;
}

// Orchestrates a new game like game_new's tail (newgame.c), minus the dialogs.
// Production-cost sub-tables (newgame.c g_shp_s..g_pdc_a). Index k = tech level.
const SHP_S = [0, 400, 1000, 2000], PDM_S = [1, 2, 2, 2], PDC_S = [4, 8, 16, 16];
const SHP_A = [0, 700, 2000, 5000], NAV_A = [0, 400, 1500, 4000];
const IND_A = [0, 500, 1800, 6500], PDM_A = [0, 0, 0, 0], PDC_A = [50, 50, 50, 50];

// costs_std() / costs_opt10() (newgame.c 0720:17CC / :17F?). Fill the 31-entry
// g_costs table from the standard or advanced defaults. Called at game setup
// and whenever the Advanced option changes; the game can then override entries
// via the Production Costs dialog (costs_edit), not modelled here.
export function costsInit(S) {
  const C = S.costs; C.fill(0);
  if (S.options[10]) {                       // advanced
    C[0] = 10; C[1] = 25;
    for (let k = 0; k < 4; k++) { C[2 + k] = SHP_A[k]; C[6 + k] = NAV_A[k]; C[10 + k] = IND_A[k]; C[14 + k] = PDM_A[k]; C[18 + k] = PDC_A[k]; }
    C[22] = 4; C[23] = 12; C[24] = 3; C[25] = 40; C[26] = 90; C[27] = 200; C[28] = 500; C[29] = 4; C[30] = 10;
  } else {                                   // standard
    C[0] = 10; C[1] = 5;
    for (let k = 0; k < 4; k++) { C[2 + k] = SHP_S[k]; C[14 + k] = PDM_S[k]; C[18 + k] = PDC_S[k]; }
    C[22] = 4; C[23] = 12; C[24] = 3; C[25] = 14; C[26] = 30; C[27] = 80; C[28] = 120; C[29] = 4; C[30] = 8;
  }
  return C;
}

export function newGame(S, { levels = [0, 1, 1, 1], advanced = false, tutorial = false,
  randomMap = false, taskForce = false, variableVp = false } = {}) {
  for (let p = 1; p < 5; p++) {
    S.players[p] = newPlayer();
    S.players[p].level = levels[p - 1];
    S.players[p].rps = 200;
    S.names[p] = DEFAULT_NAMES[p];
    S.ai[p] = newAi();
  }
  S.options[0] = tutorial ? 1 : 0;
  S.options[5] = randomMap ? 1 : 0;
  S.options[6] = taskForce ? 1 : 0;
  S.options[10] = advanced ? 1 : 0;
  S.options[11] = variableVp ? 1 : 0;
  costsInit(S);                              // standard/advanced production costs
  S.debris = S.options[4] ? 1 : 0;           // Solar Debris effects (fleets_move)
  if (variableVp) {
    for (let j = 1; j < 5; j++) if (S.players[j].level < 3) {
      S.players[j].w_dev = S.rng.rnd(3);
      S.players[j].w_bat = S.rng.rnd(3);
      S.players[j].w_con = S.rng.rnd(3);
      const sum = S.players[j].w_bat + S.players[j].w_con + S.players[j].w_dev;
      if (sum > 7) S.players[j].w_con = 1; else if (sum < 4) S.players[j].w_con = 3;
      S.players[j].w_des = 8 - (S.players[j].w_bat + S.players[j].w_con + S.players[j].w_dev);
    }
  }
  if (tutorial) S.rng.srand(23);
  if (randomMap) starsScatter(S);
  planetsMake(S);
  if (taskForce) homesRandom(S); else homesPlace(S);
  gridInit(S);
  S.cur_star = S.players[1].home;
  S.turn = 1;
  return S;
}
