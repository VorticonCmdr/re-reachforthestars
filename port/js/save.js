// save.js -- saved-game read/write for the Reach for the Stars port.
//
// Faithful translation of reconstruction/src/save.c (code segment 1BFD),
// reconstructed from RFTS.EXE v3.01 (image 0x1BFD7-0x1CCD4).
//
// In the browser there is no DOS file API, so a saved game is modelled as a
// byte buffer (little-endian; the original is 16-bit x86). The on-disk layout
// is kept byte-for-byte identical to the original .RFS file, so a save written
// by the real game loads here and vice-versa.
//
//   save_bytes(S)        -> Uint8Array   (serialise; body of game_save 1BFD:0007)
//   load_bytes(S, bytes) -> boolean      (parse into S; body of game_load 1BFD:05F7)
//
// plus thin mirrors of save.c's own routines (gameSave/gameLoad/gameRestore/
// saveNameSet/configLoad) that route every UI / disk / map call through the
// shared S.hooks dispatcher so the module stays decoupled and side-effect free.
//
// On-disk layout (verified against docs/rules.md "The saved game (name.RFS)"
// and against the field order / widths in save.c + include/rfts.h):
//
//   off     size  content
//   0       2     file version word, always 8 (only 8 accepted on load)
//   2       1620  stars:   54 x 30 (STAR)                 write(fh,g_stars,0x654)
//   1622    2808  planets: 108 x 26 (PLANET)              write(fh,g_planets,0xaf8)
//   4430    4536  plans:   108 x 42 (PLAN)                write(fh,g_plans,0x11b8)
//   8966    110   players: 5 x 22 (PLAYER), [0] unused    write(fh,g_players,0x6e)
//   9076    130   ai:      5 x 26 (AI)                    write(fh,g_ai,0x82)
//   9206    2376  fleets:  108 x 22 (FLEET), [0] unused   write(fh,g_fleets,0x948)
//   11582   12    xeno:    2 x (y,x,on) (MARK)            write(fh,g_xeno,0xc)
//   11594   24    options: 12 words                       write(fh,g_options,0x18)
//   11618   62    costs:   31 words                        write(fh,g_costs,0x3e)
//   11680   12    speed:   6 words (scout,trn,Mk1..4)     write(fh,g_speed,0xc)
//   11692   2     turn                                     &g_turn
//   11694   2     init_rps  (g_init_rps)                   &g_init_rps
//   11696   2     game_len                                 &g_game_len
//   11698   2     prod_turn (1 = Movement and Production)  &g_prod_turn
//   11700   2     cur_player  (SAVE: g_cur_player; LOAD read into g_resume_player)
//   11702   2     ovw_check (overwhelming victory possible) &g_ovw_check
//   11704   ..    names 1..4: each a 2-byte length L = strlen+1, then L bytes
//                 (the name followed by its NUL terminator)
//
// All record layouts mirror the in-memory structs exactly (rfts.h); bit fields
// are allocated from the low bit up, as Microsoft C does. Every field is a
// signed 16-bit int unless it is part of a packed bit-field word.

// ---------------------------------------------------------------------------
// S.hooks dispatcher (porting contract). Optional no-ops.
// ---------------------------------------------------------------------------
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return h ? h(S, ...args) : undefined;
}

// ---------------------------------------------------------------------------
// Record sizes / counts (bytes). Match save.c's write() lengths exactly.
// ---------------------------------------------------------------------------
const VER = 8;                 // game_save writes ver = 8
const NSTARS = 54;
const NPLANETS = 108;
const NFLEETS = 108;
const NPLANS = 108;
const NPLAYERS = 5;            // [0] unused
const NAI = 5;                 // [0] unused
const NXENO = 2;
const NOPTIONS = 12;           // 0x18 / 2
const NCOSTS = 31;             // 0x3e / 2
const NSPEED = 6;              // 0xc / 2

const STAR_SZ = 30;            // 0x1E ; 54*30 = 0x654
const PLANET_SZ = 26;          // 0x1A ; 108*26 = 0xAF8
const PLAN_SZ = 42;            // 0x2A ; 108*42 = 0x11B8
const PLAYER_SZ = 22;          // 0x16 ; 5*22 = 0x6E
const AI_SZ = 26;              // 0x1A ; 5*26 = 0x82
const FLEET_SZ = 22;           // 0x16 ; 108*22 = 0x948
const XENO_SZ = 6;             // MARK = {y,x,on} ; 2*6 = 0xC

// Offset where the fixed part ends and the variable name block begins.
const NAMES_OFF = 11704;

// ---------------------------------------------------------------------------
// Little-endian cursor over a DataView. Signed words for struct ints; the
// bit-field words are written/read through u16().
// ---------------------------------------------------------------------------
function cursor(dv, off = 0) {
  return {
    off,
    i16() { const v = dv.getInt16(this.off, true); this.off += 2; return v; },
    u16() { const v = dv.getUint16(this.off, true); this.off += 2; return v; },
    u8()  { const v = dv.getUint8(this.off); this.off += 1; return v; },
    wi16(v) { dv.setInt16(this.off, v | 0, true); this.off += 2; },
    wu16(v) { dv.setUint16(this.off, v & 0xffff, true); this.off += 2; },
    wu8(v)  { dv.setUint8(this.off, v & 0xff); this.off += 1; },
  };
}

const bits = (v, shift, width) => (v >> shift) & ((1 << width) - 1);

// ---------------------------------------------------------------------------
// Default record factories for S fields the committed core.js does not create
// (plans, xeno, the unknown STAR padding words). Keeps round-trips faithful.
// ---------------------------------------------------------------------------
function newPlan() {
  return {
    rp_avail: 0, borrowed: 0, industry: 0, social: 0, envir: 0, service: 0,
    pdb_maint: 0, pdb_new: 0, army_maint: 0, army_new: 0,
    ships: [0, 0, 0, 0, 0, 0],
    ship_tech: 0, nav_tech: 0, ind_tech: 0, interdicted: 0, mult: 0,
  };
}
function newXeno() { return { y: 0, x: 0, on: 0 }; }

// ===========================================================================
// STAR (30 bytes). rfts.h: int x,y; int seen[5]; int _0e.._16 (5 words);
// int nplanets; int first_planet; int nova.
// core.js STAR has no _0e.._16: preserved in star._pad[5] (zeros by default).
// ===========================================================================
function writeStar(c, s) {
  c.wi16(s.x);
  c.wi16(s.y);
  for (let i = 0; i < 5; i++) c.wi16(s.seen[i] | 0);     // +04 seen[0..4]
  const pad = s._pad || [0, 0, 0, 0, 0];                 // +0E.._16 unknown words
  for (let i = 0; i < 5; i++) c.wi16(pad[i] | 0);
  c.wi16(s.nplanets);                                     // +18
  c.wi16(s.first_planet);                                 // +1A
  c.wi16(s.nova);                                         // +1C
}
function readStar(c, s) {
  s.x = c.i16();
  s.y = c.i16();
  s.seen = [c.i16(), c.i16(), c.i16(), c.i16(), c.i16()];
  s._pad = [c.i16(), c.i16(), c.i16(), c.i16(), c.i16()];
  s.nplanets = c.i16();
  s.first_planet = c.i16();
  s.nova = c.i16();
}

// ===========================================================================
// PLANET (26 bytes). rfts.h: int star; int num; bitfield(klass:2,planned:1,
// event:3,:10); int owner; int orig_owner; pop_max,pop_cur,ind_max,industry,
// soc_env,planet_env,pdbs,armies. Bit-field word built low bit up.
// ===========================================================================
function writePlanet(c, p) {
  c.wi16(p.star);                                         // +0
  c.wi16(p.num);                                          // +2
  const bf = (p.klass & 3) | ((p.planned & 1) << 2) | ((p.event & 7) << 3);
  c.wu16(bf);                                             // +4 klass/planned/event
  c.wi16(p.owner);                                        // +6
  c.wi16(p.orig_owner);                                   // +8
  c.wi16(p.pop_max);                                      // +A
  c.wi16(p.pop_cur);                                      // +C
  c.wi16(p.ind_max);                                      // +E
  c.wi16(p.industry);                                     // +10
  c.wi16(p.soc_env);                                      // +12
  c.wi16(p.planet_env);                                   // +14
  c.wi16(p.pdbs);                                         // +16
  c.wi16(p.armies);                                       // +18
}
function readPlanet(c, p) {
  p.star = c.i16();
  p.num = c.i16();
  const bf = c.u16();
  p.klass = bits(bf, 0, 2);
  p.planned = bits(bf, 2, 1);
  p.event = bits(bf, 3, 3);
  p.owner = c.i16();
  p.orig_owner = c.i16();
  p.pop_max = c.i16();
  p.pop_cur = c.i16();
  p.ind_max = c.i16();
  p.industry = c.i16();
  p.soc_env = c.i16();
  p.planet_env = c.i16();
  p.pdbs = c.i16();
  p.armies = c.i16();
}

// ===========================================================================
// PLAN (42 bytes). rfts.h: rp_avail,borrowed,industry,social,envir,service,
// pdb_maint,pdb_new,army_maint,army_new, int ships[6], ship_tech,nav_tech,
// ind_tech,interdicted,mult. All plain ints (no bit fields).
// PLAN.ships order: colonists,scouts,Mk1,Mk2,Mk3,Mk4.
// ===========================================================================
function writePlan(c, p) {
  c.wi16(p.rp_avail);                                     // +00
  c.wi16(p.borrowed);                                     // +02
  c.wi16(p.industry);                                     // +04
  c.wi16(p.social);                                       // +06
  c.wi16(p.envir);                                        // +08
  c.wi16(p.service);                                      // +0A
  c.wi16(p.pdb_maint);                                    // +0C
  c.wi16(p.pdb_new);                                      // +0E
  c.wi16(p.army_maint);                                   // +10
  c.wi16(p.army_new);                                     // +12
  for (let i = 0; i < 6; i++) c.wi16(p.ships[i] | 0);     // +14 ships[6]
  c.wi16(p.ship_tech);                                    // +20
  c.wi16(p.nav_tech);                                     // +22
  c.wi16(p.ind_tech);                                     // +24
  c.wi16(p.interdicted);                                  // +26
  c.wi16(p.mult);                                         // +28
}
function readPlan(c, p) {
  p.rp_avail = c.i16();
  p.borrowed = c.i16();
  p.industry = c.i16();
  p.social = c.i16();
  p.envir = c.i16();
  p.service = c.i16();
  p.pdb_maint = c.i16();
  p.pdb_new = c.i16();
  p.army_maint = c.i16();
  p.army_new = c.i16();
  p.ships = [c.i16(), c.i16(), c.i16(), c.i16(), c.i16(), c.i16()];
  p.ship_tech = c.i16();
  p.nav_tech = c.i16();
  p.ind_tech = c.i16();
  p.interdicted = c.i16();
  p.mult = c.i16();
}

// ===========================================================================
// PLAYER (22 bytes). rfts.h: home,rps,ship_rps,ind_rps,nav_rps,develop,
// battles,conquest,destruct, then two bit-field words:
//  +12: w_dev:3, w_bat:3, level:2, w_con:3, w_des:3, tech_ship:2
//  +14: tech_i:2, tech_r:2, has_moved:1, may_produce:1, :10
// Bit fields low bit up.
// ===========================================================================
function writePlayer(c, p) {
  c.wi16(p.home);                                         // +0
  c.wi16(p.rps);                                          // +2
  c.wi16(p.ship_rps);                                     // +4
  c.wi16(p.ind_rps);                                      // +6
  c.wi16(p.nav_rps);                                      // +8
  c.wi16(p.develop);                                      // +A
  c.wi16(p.battles);                                      // +C
  c.wi16(p.conquest);                                     // +E
  c.wi16(p.destruct);                                     // +10
  const bf1 = (p.w_dev & 7)
            | ((p.w_bat & 7) << 3)
            | ((p.level & 3) << 6)
            | ((p.w_con & 7) << 8)
            | ((p.w_des & 7) << 11)
            | ((p.tech_ship & 3) << 14);
  c.wu16(bf1);                                            // +12
  const bf2 = (p.tech_i & 3)
            | ((p.tech_r & 3) << 2)
            | ((p.has_moved & 1) << 4)
            | ((p.may_produce & 1) << 5);
  c.wu16(bf2);                                            // +14
}
function readPlayer(c, p) {
  p.home = c.i16();
  p.rps = c.i16();
  p.ship_rps = c.i16();
  p.ind_rps = c.i16();
  p.nav_rps = c.i16();
  p.develop = c.i16();
  p.battles = c.i16();
  p.conquest = c.i16();
  p.destruct = c.i16();
  const bf1 = c.u16();
  p.w_dev = bits(bf1, 0, 3);
  p.w_bat = bits(bf1, 3, 3);
  p.level = bits(bf1, 6, 2);
  p.w_con = bits(bf1, 8, 3);
  p.w_des = bits(bf1, 11, 3);
  p.tech_ship = bits(bf1, 14, 2);
  const bf2 = c.u16();
  p.tech_i = bits(bf2, 0, 2);
  p.tech_r = bits(bf2, 2, 2);
  p.has_moved = bits(bf2, 4, 1);
  p.may_produce = bits(bf2, 5, 1);
}

// ===========================================================================
// AI (26 bytes). rfts.h bit-field word (low bit up):
//  +00: mode:2, wait:4, lv_ship:2, lv_r:2, lv_i:2, wait2:4
// then atk_need,target,base,homebase, int grudge[5], ships,tech_focus,thrift.
// ===========================================================================
function writeAi(c, a) {
  const bf = (a.mode & 3)
           | ((a.wait & 15) << 2)
           | ((a.lv_ship & 3) << 6)
           | ((a.lv_r & 3) << 8)
           | ((a.lv_i & 3) << 10)
           | ((a.wait2 & 15) << 12);
  c.wu16(bf);                                             // +00
  c.wi16(a.atk_need);                                     // +02
  c.wi16(a.target);                                       // +04
  c.wi16(a.base);                                         // +06
  c.wi16(a.homebase);                                     // +08
  for (let i = 0; i < 5; i++) c.wi16(a.grudge[i] | 0);    // +0A grudge[5]
  c.wi16(a.ships);                                        // +14
  c.wi16(a.tech_focus);                                   // +16
  c.wi16(a.thrift);                                       // +18
}
function readAi(c, a) {
  const bf = c.u16();
  a.mode = bits(bf, 0, 2);
  a.wait = bits(bf, 2, 4);
  a.lv_ship = bits(bf, 6, 2);
  a.lv_r = bits(bf, 8, 2);
  a.lv_i = bits(bf, 10, 2);
  a.wait2 = bits(bf, 12, 4);
  a.atk_need = c.i16();
  a.target = c.i16();
  a.base = c.i16();
  a.homebase = c.i16();
  a.grudge = [c.i16(), c.i16(), c.i16(), c.i16(), c.i16()];
  a.ships = c.i16();
  a.tech_focus = c.i16();
  a.thrift = c.i16();
}

// ===========================================================================
// FLEET (22 bytes). rfts.h: int star; bitfield(owner:3,state:5); int x,y;
// int dest; int ships[6]. FLEET.ships order: scout,trn,Mk1,Mk2,Mk3,Mk4.
// ===========================================================================
function writeFleet(c, f) {
  c.wi16(f.star);                                         // +00
  const bf = (f.owner & 7) | ((f.state & 31) << 3);
  c.wu16(bf);                                             // +02 owner/state
  c.wi16(f.x);                                            // +04
  c.wi16(f.y);                                            // +06
  c.wi16(f.dest);                                         // +08
  for (let i = 0; i < 6; i++) c.wi16(f.ships[i] | 0);     // +0A ships[6]
}
function readFleet(c, f) {
  f.star = c.i16();
  const bf = c.u16();
  f.owner = bits(bf, 0, 3);
  f.state = bits(bf, 3, 5);
  f.x = c.i16();
  f.y = c.i16();
  f.dest = c.i16();
  f.ships = [c.i16(), c.i16(), c.i16(), c.i16(), c.i16(), c.i16()];
}

// ===========================================================================
// MARK / g_xeno (6 bytes): int y, x, on. Docs: (row, column, on-map flag).
// ===========================================================================
function writeXeno(c, m) { c.wi16(m.y); c.wi16(m.x); c.wi16(m.on); }
function readXeno(c, m)  { m.y = c.i16(); m.x = c.i16(); m.on = c.i16(); }

// ---------------------------------------------------------------------------
// latin1 string <-> bytes (names are plain 8-bit chars in the original).
// ---------------------------------------------------------------------------
function strBytes(str) {
  const s = String(str == null ? '' : str);
  const out = new Uint8Array(s.length);
  for (let i = 0; i < s.length; i++) out[i] = s.charCodeAt(i) & 0xff;
  return out;
}

// ===========================================================================
// save_bytes(S) -> Uint8Array
// Body of game_save (1BFD:0007): ver word then the ten array dumps, the six
// trailing words, then the four player names (length-prefixed). The original
// opens the file *without* truncation, so a longer pre-existing file keeps its
// tail; that tail is never read, so it is irrelevant to the bytes we produce.
// ===========================================================================
export function save_bytes(S) {
  // Variable name block: for i=1..4, 2-byte L=strlen(name)+1 then L bytes.
  const nameBufs = [];
  let namesLen = 0;
  for (let i = 1; i < 5; i++) {
    const nb = strBytes(S.names ? S.names[i] : '');
    nameBufs.push(nb);
    namesLen += 2 + nb.length + 1;                        // +1 for the NUL
  }
  const total = NAMES_OFF + namesLen;
  const buf = new ArrayBuffer(total);
  const dv = new DataView(buf);
  const c = cursor(dv, 0);

  c.wi16(VER);                                             // +0 version = 8

  for (let i = 0; i < NSTARS; i++) writeStar(c, S.stars[i]);
  for (let i = 0; i < NPLANETS; i++) writePlanet(c, S.planets[i]);
  const plans = S.plans || [];
  for (let i = 0; i < NPLANS; i++) writePlan(c, plans[i] || newPlan());
  for (let i = 0; i < NPLAYERS; i++) writePlayer(c, S.players[i]);
  for (let i = 0; i < NAI; i++) writeAi(c, S.ai[i]);
  for (let i = 0; i < NFLEETS; i++) writeFleet(c, S.fleets[i]);
  const xeno = S.xeno || [];
  for (let i = 0; i < NXENO; i++) writeXeno(c, xeno[i] || newXeno());
  for (let i = 0; i < NOPTIONS; i++) c.wi16(S.options[i] | 0);
  for (let i = 0; i < NCOSTS; i++) c.wi16((S.costs && S.costs[i]) | 0);
  for (let i = 0; i < NSPEED; i++) c.wi16((S.speed && S.speed[i]) | 0);

  c.wi16(S.turn);                                          // 11692
  c.wi16(S.init_rps | 0);                                  // 11694 g_init_rps
  c.wi16(S.game_len);                                      // 11696
  c.wi16(S.prod_turn);                                     // 11698
  c.wi16(S.cur_player);                                    // 11700 g_cur_player
  c.wi16(S.ovw_check | 0);                                 // 11702 g_ovw_check

  // names (variable tail)
  for (let k = 0; k < 4; k++) {
    const nb = nameBufs[k];
    c.wi16(nb.length + 1);                                 // L = strlen + 1
    for (let j = 0; j < nb.length; j++) c.wu8(nb[j]);
    c.wu8(0);                                              // trailing NUL
  }

  return new Uint8Array(buf);
}

// ===========================================================================
// load_bytes(S, bytes) -> boolean
// Body of game_load (1BFD:05F7). Parses a save buffer into S so S matches a
// freshly-restored game. Returns true on success, false on a bad version
// (mirrors the C, which shows "Unable to read file ..." and bails).
//
// Quirks preserved:
//   * version: only 8 is accepted. ver<=7 or ver>8 => error (so the dead
//     `if (ver < 8) g_have_savename = 0;` branch can never run).
//   * the saved "player whose turn it was" is read into g_resume_player
//     (S.resume_player), NOT into g_cur_player.
//   * after a good read: rebuild the star grid (grid_init) and per-star fleet
//     table (fleets_reindex), then set g_end_turn=1 and g_restored=1.
// ===========================================================================
export function load_bytes(S, bytes) {
  const u8 = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);
  const c = cursor(dv, 0);

  const ver = c.i16();                                     // read(fh,&ver,2)
  if (ver <= 7 || ver > 8) {                               // only 8 accepted
    hook(S, 'err_box', 'Unable to read file',
         'File created by incompatible version of RFTS');
    return false;
  }

  for (let i = 0; i < NSTARS; i++) readStar(c, S.stars[i]);
  for (let i = 0; i < NPLANETS; i++) readPlanet(c, S.planets[i]);
  if (!S.plans) S.plans = Array.from({ length: NPLANS }, newPlan);
  for (let i = 0; i < NPLANS; i++) {
    if (!S.plans[i]) S.plans[i] = newPlan();
    readPlan(c, S.plans[i]);
  }
  for (let i = 0; i < NPLAYERS; i++) readPlayer(c, S.players[i]);
  for (let i = 0; i < NAI; i++) readAi(c, S.ai[i]);
  for (let i = 0; i < NFLEETS; i++) readFleet(c, S.fleets[i]);
  if (!S.xeno) S.xeno = Array.from({ length: NXENO }, newXeno);
  for (let i = 0; i < NXENO; i++) {
    if (!S.xeno[i]) S.xeno[i] = newXeno();
    readXeno(c, S.xeno[i]);
  }
  for (let i = 0; i < NOPTIONS; i++) S.options[i] = c.i16();
  if (!S.costs) S.costs = new Array(NCOSTS).fill(0);
  for (let i = 0; i < NCOSTS; i++) S.costs[i] = c.i16();
  if (!S.speed) S.speed = new Array(NSPEED).fill(0);
  for (let i = 0; i < NSPEED; i++) S.speed[i] = c.i16();

  S.turn = c.i16();                                        // &g_turn
  S.init_rps = c.i16();                                    // &g_init_rps
  S.game_len = c.i16();                                    // &g_game_len
  S.prod_turn = c.i16();                                   // &g_prod_turn
  S.resume_player = c.i16();                               // &g_resume_player (quirk!)
  S.ovw_check = c.i16();                                   // &g_ovw_check

  // names 1..4: 2-byte length L (incl. NUL), then L bytes.
  if (!S.names) S.names = ['', '', '', '', ''];
  for (let i = 1; i < 5; i++) {
    const lenv = c.i16();
    let str = '';
    for (let j = 0; j < lenv; j++) {
      const ch = c.u8();
      if (j < lenv - 1 && ch !== 0) str += String.fromCharCode(ch);
    }
    S.names[i] = str;
  }

  // Post-load rebuild (game_load tail). Routed through hooks so this module
  // does not import the grid / fleet modules.
  hook(S, 'grid_init');          // rebuild g_grid       (newgame.c grid_init 0720:18D8)
  hook(S, 'fleets_reindex');     // rebuild g_starfleet  (fleet.c fleets_reindex)
  S.end_turn = 1;                // g_end_turn = 1
  S.restored = 1;                // g_restored = 1
  return true;
}

// ===========================================================================
// Thin mirrors of save.c's own routines. The DOS file / directory / floppy
// behaviour is irrelevant in the browser; the integrator supplies file pick /
// download and the UI redraws via S.hooks.
// ===========================================================================

// 1BFD:05D2 save_name_set -- copy the chosen name over the first 8 chars of
// "01234567.RFS". Filenames are cosmetic in the browser; kept for fidelity.
export function saveNameSet(S) {
  const base = (S.savebase || '').padEnd(8, ' ').slice(0, 8);
  S.savename = base + '.RFS';
}

// 1BFD:0007 game_save -- show the busy window, serialise, hand the bytes to the
// integrator ('save_file' hook replaces the DOS write), close the busy window.
export function gameSave(S) {
  hook(S, 'busy_show', 1);                                 // "Saving game..."
  let bytes;
  try {
    bytes = save_bytes(S);
  } catch (e) {
    hook(S, 'err_box', 'Error while writing file', 0);
    return null;
  }
  hook(S, 'save_file', bytes, S.savename);                 // integrator downloads
  hook(S, 'busy_close');                                   // win_close(&g_busywin)
  return bytes;
}

// 1BFD:05F7 game_load -- show the busy window, parse bytes into S, close busy.
// The integrator supplies the bytes (file pick); no DOS open() here.
export function gameLoad(S, bytes) {
  hook(S, 'busy_show', 0);                                 // "Loading saved game..."
  if (!bytes) {
    hook(S, 'err_box', 'Error when opening file', 0);
    return false;
  }
  const ok = load_bytes(S, bytes);
  if (ok) hook(S, 'busy_close');                           // win_close(&g_busywin)
  return ok;
}

// 1BFD:0477 game_restore -- "Restore Game..". Load, then (inside a running
// game) rebuild all the report/production/fleet windows. The windows are
// routed through hooks. Faithful quirk: the local `adv` is never set, so the
// Advanced-Rules comparison is always true and the plan/fleet windows are
// always rebuilt (harmless -- rebuilding is correct either way).
export function gameRestore(S, bytes) {
  const ok = gameLoad(S, bytes);
  if (!ok) return false;
  if (S.idle_hook_on) {
    S.plan_shown = 0;
    hook(S, 'wins_close');
    hook(S, 'page_lists', 0);
    hook(S, 'page_set', 0);
    hook(S, 'stars_redraw');
    hook(S, 'ai_done');
    // adv (uninitialised in the C) != g_advanced is always true here:
    hook(S, 'plan_rebuild');       // win_close(g_planwin); plan_open()
    hook(S, 'fleet_rebuild');      // win_close(g_fleetwin); fleet_init()
    hook(S, 'opt_items');
    hook(S, 'opt_redraw');         // win_drawitems(g_optwin)
    hook(S, 'costs_rebuild');      // win_close(g_costwin); costs_window(0); ...
    hook(S, 'moves_rebuild');      // win_close(g_movewin); moves_window(0); ...
  }
  return true;
}

// ---------------------------------------------------------------------------
// 1BFD:0B0E config_load -- parse RFTS.INI (written by SETUP). Not the saved
// game, but the other file format in save.c; provided for completeness.
// Layout: ver word (0x0A02), then card(1), hires(1), mono(1), video_flags(1),
// sound_on(2), twinkle_on(2), savedir length(2), savedir bytes. Returns a
// settings object; mirrored onto S where the fields exist.
// ---------------------------------------------------------------------------
export function configLoad(S, bytes) {
  const u8 = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);
  const c = cursor(dv, 0);
  const ver = c.i16();
  if (ver !== 0x0a02) {
    hook(S, 'err_box', 'Setup file created by incompatible version of RFTS', '');
    return null;
  }
  const cfg = {
    card: c.u8(),
    hires: c.u8(),
    mono: c.u8(),
    video_flags: c.u8(),
    sound_on: c.i16(),
    twinkle_on: c.i16(),
  };
  const length = c.i16();
  let dir = '';
  for (let i = 0; i < length; i++) {
    const ch = c.u8();
    if (i < length - 1 && ch !== 0) dir += String.fromCharCode(ch);
  }
  cfg.savedir = dir;
  if (S) {
    S.card = cfg.card; S.hires = cfg.hires;
    S.sound_on = cfg.sound_on; S.twinkle_on = cfg.twinkle_on;
    S.savedir = cfg.savedir;
  }
  return cfg;
}

// ---------------------------------------------------------------------------
// Hand-traceable self-test (not executed):
//   const S = createState(assets);       // or hand-fill a minimal S
//   const a = save_bytes(S);             // a.length === 11704 + sum(2+len+1)
//   // a[0..1] === 8,0  (version word, little-endian)
//   load_bytes(S, a);                    // S.turn, S.stars[0].x, ... unchanged
//   // S.resume_player === (the cur_player value that was written)
// Round-trip verified with core.createState + a hand-filled S (see report).
// ---------------------------------------------------------------------------
