// shell.js -- the main-loop integration layer (from main.c / setup.c).
//
// Ties the ported modules together: the command bar and Status menu, the
// star-system report on a star, the scrolling reports (Exploration, Task,
// Victory Points, Full Map), and the S.hooks table that lets the modules call
// back into map rendering / presence tests without importing each other.
//
// Interactive production, combat and the full end-of-turn sequence arrive with
// the AI wave (ai.c); the command bar's End/Auto Turn are stubbed until then.

import * as win from './win.js';
import * as sysrep from './sysrep.js';
import * as report from './report.js';
import * as prod from './prod.js';
import * as ai from './ai.js';
import * as fleetui from './fleetui.js';
import * as combat from './combat.js';
import * as colony from './colony.js';
import { fleets_reindex } from './fleet.js';
import { gridInit } from './core.js';
import { turnBegin, turnEnd, runAiPlayer } from './turn.js';
import * as sound from './sound.js';

// ---- main.c presence helpers (0000:2347 / 0000:23C9) --------------------
export function player_at(S, p, s) {
  const at_fl = S.starfleet[s][p] > 0 ? 1 : 0;
  let at_pl = 0;
  const st = S.stars[s];
  for (let i = 0; i < st.nplanets; i++)
    if (S.planets[st.first_planet + i].owner === p) at_pl = 1;
  return { at_fl, at_pl };
}
export function player_at2(S, p, s) {
  let at_fl = 0;
  if (S.starfleet[s][p] > 0) at_fl = 1;
  else for (let i = 1; !at_fl && i < 108; i++)
    if (S.fleets[i].owner === p && S.fleets[i].star === s && S.fleets[i].state !== 2) at_fl = 1;
  let at_pl = 0;
  const st = S.stars[s];
  for (let i = 0; i < st.nplanets; i++)
    if (S.planets[st.first_planet + i].owner === p) at_pl = 1;
  return { at_fl, at_pl };
}

// ---- a minimal fleet_row for the Task report (fleet.c UI not ported) -----
// Draws the ship-count columns of one Task-report row into the current window.
function fleet_row(S, row, col, state, dest, fleet, trn, sct, mk1, mk2, mk3, mk4) {
  const f = S.fleets[fleet];
  const counts = f ? [f.ships[1], f.ships[0], f.ships[2], f.ships[3], f.ships[4], f.ships[5]]
                   : [trn, sct, mk1, mk2, mk3, mk4];
  win.gotoxy(col, row);
  win.winPuts(counts.map((n) => String(n).padStart(4)).join(''));
}

// =========================================================================
//  Shell object
// =========================================================================
export function createShell(S, scr, requestRedraw) {
  const CB_ROW = scr.rows - 1;              // command-bar row
  const CB = [                               // label, column, hotkey
    ['File', 1, 'f'], ['Status', 7, 's'], ['AutoExp', 14, 'x'],
    ['EndTurn', 22, 'e'], ['AutoTurn', 30, 'a'],
  ];

  // overlay stack for modal reports/menus. Each: {name, onKey(key), close()}
  const overlays = [];
  let dialogActive = false;   // a win.js winDialog is awaiting keys
  let busy = false;           // computer players / end-of-turn resolving
  let fleetFocus = false;     // true: keys drive the fleet window; false: the map

  // Run a win.js modal (winDialog-based) promise, routing keys to it meanwhile.
  function runModal(p) {
    dialogActive = true; requestRedraw();
    Promise.resolve(p).then(() => { dialogActive = false; requestRedraw(); });
  }

  // ---- S.hooks: how the modules reach map/sfx/main helpers ----
  S.hooks = {
    player_at, player_at2,
    sys_open: (s, star) => sysrep.sys_open(s, star),
    sys_refresh: (s, star) => sysrep.sys_refresh(s, star),
    // sys_draw/sys_mark paint the system panel *beside* another window (prod,
    // combat). Cosmetic; left as no-ops until that layout is ported.
    sys_draw: () => {}, sys_mark: () => {},
    fleet_row: (s, ...a) => fleetui.fleet_row(s, ...a),
    // the computer players (ai.c)
    ai_produce: (s, pl) => ai.ai_produce(s, pl),
    ai_turn: (s, p) => ai.ai_turn(s, p),
    ai_scouts: (s, p) => ai.ai_scouts(s, p),
    ai_fleets: (s, p) => ai.ai_fleets(s, p),
    ai_combat: (s) => ai.ai_combat(s),
    ai_attack: (s, star, p) => ai.ai_attack(s, star, p),
    ai_hit: (s, atk, vic, pl) => ai.ai_hit(s, atk, vic, pl),
    ai_done: () => {},
    // fleet-window UI (fleetui.js), used by combat's withdraw/planets branch
    fleet_open: (s) => fleetui.fleet_open(s),
    fleets_gather: (s) => fleetui.fleets_gather(s),
    fleets_cancel: (s) => fleetui.fleets_cancel(s),
    // planetary assault / colonise, driven from the fleet window (fleetui.js)
    colonise: (s) => colony.colonise(s),
    bombard_ask: (s, fl, pl) => combat.bombard_ask(s, fl, pl),
    planet_attack: (s, fl, pl) => combat.planet_attack(s, fl, pl),
    // main.c event queue: End Production pushes event type 3 to end the turn.
    ev_push: (s, type) => { if (type === 3) endTurnHuman(); },
    wins_close: () => {},
    game_over: (s, owp, p) => {
      flash((owp ? 'Overwhelming victory for ' : 'Victory for ') + (S.names[p] || ('player ' + p)) + ` — end of game on turn ${S.turn}`);
      report.vp_open(S); overlays.push(staticOverlay('vp', () => report.vp_close(S)));
      requestRedraw();
    },
    view_refresh: () => requestRedraw(), idle_hook: () => {},
    kbd_flush: () => {}, win_focus: () => {},
    col_raise_sys: () => {}, col_raise_fleet: () => {},
    // PC-speaker sound effects (sfx.c -> sound.js)
    buzz: (s, n) => sound.buzz(n || 1),
    sfx_blip: () => sound.sfx_blip(), sfx_call: () => sound.sfx_call(),
    sfx_steps: () => sound.sfx_steps(), sfx_steps2: () => sound.sfx_steps(),
    sfx_double_buzz: () => sound.sfx_double_buzz(), sfx_warble: () => sound.sfx_warble(),
    sfx_growl: () => sound.sfx_growl(), sfx_fanfare: () => sound.sfx_fanfare(),
    sys_hilite: (s, pl) => sysrep.sys_hilite && sysrep.sys_hilite(s, pl),
    map_goto: (s, star, centre) => mapGoto(star, centre),
    star_select: (s, open) => starSelect(open),
    cursor_show: () => {}, cursor_hide: () => {},  // the redraw draws the cursor
    star_redraw: () => requestRedraw(),
    star_mark: () => requestRedraw(),
    stars_redraw: () => requestRedraw(),
    map_draw: () => requestRedraw(),
    map_draw_adv: () => requestRedraw(),
    star_label: (s, x, y, star) => { win.gotoxy(x, y); win.winPuts(S.starnames[star] || ''); },
    // sounds (sound.js); cosmetic page/style ops stay no-ops
    sfx_ping: () => sound.sfx_ping(), sfx_high_ping: () => sound.sfx_high_ping(), sfx_zap: () => sound.sfx_zap(),
    hook_bold: () => {}, hook_style: () => {}, hook_back: () => {},
    hook_ready: () => {}, hook_hline: () => {}, page_lists: () => {}, page_set: () => {},
    win_raise: (s, w) => { win.winUnlink(w); win.pushWindow(w); win.winSelect(w); },
    win_raise2: (s, w) => { win.winUnlink(w); win.pushWindow(w); win.winSelect(w); },
    // save/restore (save.js): rebuild derived tables after a load.
    grid_init: (s) => gridInit(s),
    fleets_reindex: (s) => fleets_reindex(s),
    err_box: () => {}, busy_show: () => {}, busy_close: () => {},
    planet_kill: (s, pl) => prod.planet_kill(s, pl),
  };

  // ---- map navigation plumbing (subset of map.c map_goto) ----
  function mapGoto(star, centre) {
    const st = S.stars[star];
    S.cursor_col = st.y; S.cursor_row = st.x;
    requestRedraw();
  }

  // ---- star_select (main.c 0000:16A9) ----
  // The reports + production subset: open/refresh the star-system report, and
  // when `open` and the current player may produce, begin production on an
  // owned planet at the star. (Fleet-order branch waits for the fleet UI.)
  function starSelect(open) {
    const star = S.grid[S.cursor_col][S.cursor_row];
    // With a fleet selected, moving the cursor onto another star orders it there
    // (star_select's !open fleet branch).
    if (star > -1 && star < 55 && !open && S.fleetwin_open && S.cur_fleet && !S.shiptype && !S.editing) {
      if (S.fleets[S.cur_fleet].star !== star) fleetui.fleet_order(S, star);
      fleetui.fleet_list_draw(S);
      requestRedraw();
      return;
    }
    if (star > -1 && star < 55) {
      if (!S.fleetwin_open) S.cur_star = star;
      if (S.syswin_open) sysrep.sys_refresh(S, star);
      else sysrep.sys_open(S, star);
      if (open) {
        // a fleet of the current player present here? open the fleet window.
        const pa = player_at2(S, S.cur_player, star);
        if (pa.at_fl) {
          if (!S.fleetwin) fleetui.fleet_init(S);
          S.cur_fleet = 0; S.shiptype = -1;
          fleetui.fleet_open(S);
          fleetui.fleet_key(S, -1);     // select the first fleet
          fleetFocus = false;
          flash('Fleet: move cursor to a star to order · Tab edit · N new TF · R reform · C colonise · Esc close');
        } else if (S.fleetwin_open) {
          fleetui.fleet_close(S);
        }
        if (S.players[S.cur_player] && S.players[S.cur_player].may_produce) {
          const st = S.stars[star];
          for (let p = st.first_planet; p < st.first_planet + st.nplanets; p++)
            if (S.planets[p].owner === S.cur_player) { openProduction(p); break; }
        }
      }
    } else if (S.syswin_open) {
      sysrep.sys_close(S);
    }
  }

  // ---- interactive production (prod.c) ----
  function openProduction(planet) {
    if (overlays.some((o) => o.name === 'prod')) return;   // already editing
    if (!S.planwin) prod.plan_open(S);                      // build the window once
    S.cur_planet = planet;
    prod.plan_begin(S, planet);
    const K = { ArrowLeft: 0x14b, ArrowUp: 0x148, ArrowRight: 0x14d, ArrowDown: 0x150, Enter: 13, Tab: 9, Backspace: 8 };
    overlays.push({
      name: 'prod',
      onKey(key) {
        if (key === 'Escape') { prod.plan_end(S); overlays.pop(); return true; }
        if (key in K) { prod.plan_key(S, K[key]); return true; }
        if (/^[0-9]$/.test(key)) { prod.plan_key(S, key.charCodeAt(0)); return true; }
        const b = { a: 0, n: 1, p: 2, e: 3 }[key.toLowerCase()];
        if (b !== undefined) { if (prod.plan_button(S, b) === 0) overlays.pop(); return true; }
        return true;  // production is modal: swallow everything else
      },
    });
    requestRedraw();
  }

  // ---- command bar ----
  function drawCommandBar() {
    for (let x = 0; x < scr.cols; x++) scr.put(x, CB_ROW, 32, 0x07);
    for (const [label, col] of CB) {
      scr.text(col, CB_ROW, label, 0x0f);
      scr.put(col, CB_ROW, label.charCodeAt(0), 0x0e); // highlight the hotkey letter
    }
  }

  // ---- menus (main.c menu_run) via win.js winDialog ----
  async function runMenu(title, top, left, entries) {
    const w = new win.WINDOW(top, left, entries.length, 18, title, 0x1f, 1);
    entries.forEach((e, i) => win.itemAdd(w, 0, i, e.label, 0x2100));
    dialogActive = true;
    requestRedraw();
    const idx = await win.winDialog(w, null, 0);
    dialogActive = false;
    win.winClose(w);
    requestRedraw();
    if (idx >= 0 && entries[idx] && entries[idx].run) entries[idx].run();
  }

  function openStatusMenu() {
    runMenu('Status Menu', CB_ROW - 6, 7, [
      { label: 'Full Map', run: () => openReport('fullmap') },
      { label: 'VP Report', run: () => openReport('vp') },
      { label: 'Task Force Report', run: () => openReport('task') },
      { label: 'Explored Systems', run: () => openReport('exp') },
      { label: 'Options', run: () => openOptionsView() },
      { label: 'Production Costs', run: () => openNumberView('Production Costs', costRows()) },
      { label: 'Movement Points', run: () => openNumberView('Movement Points', moveRows()) },
    ]);
  }
  function openFileMenu() {
    runMenu('File Menu', CB_ROW - 5, 1, [
      { label: 'Save Game', run: () => { if (S.hooks.save_game) S.hooks.save_game(S); } },
      { label: 'Restore Game', run: () => { if (S.hooks.restore_game) S.hooks.restore_game(S); } },
      { label: 'End Game', run: () => flash('End Game arrives with the turn cycle.') },
    ]);
  }

  // ---- Status-menu read-only views: Options / Costs / Movement -------------
  // (main.c statmenu cases 4-6: open g_optwin / g_costwin / g_movewin.) The
  // originals double as the setup editors; here we show the data read-only,
  // mirroring the setup.c / newgame.c item layout. A number field is shown as
  // ITEM_TEXT (label + value) since the editing bounds have no meaning here.
  const OPT_NAMES = [
    'Tutorial Game', 'Novas', 'Natural Disasters', 'Xenophobes',
    'Solar Debris effects', 'Random star map', 'Task Force set up',
    'Automatic explorer move', 'Hidden victory points', 'Enhanced Veterans',
    'Advanced Rules', 'Variable victory points',
  ];
  function costRows() {
    const C = S.costs, adv = S.options[10], div100 = (v) => (v / 100) | 0;
    const r = [['Industry', C[0]], ['Social Env', C[29]], ['Planet Env', C[30]]];
    if (!adv) r.push(['Scouts', C[24]]);
    r.push(['Transports', C[1]], ['Mark 1s', C[25]], ['Mark 2s', C[26]], ['Mark 3s', C[27]], ['Mark 4s', C[28]], ['Mk 1 PDBs', C[18]]);
    if (!adv) r.push(['Mk 2 PDBs', C[19]], ['Mk 3 PDBs', C[20]]);
    if (adv) r.push(['Army', C[23]]);
    r.push(['Mk 2 Tech', div100(C[3])], ['Mk 3 Tech', div100(C[4])], ['Mk 4 Tech', div100(C[5])]);
    if (adv) r.push(['Nav 2 Tech', div100(C[7])], ['Nav 3 Tech', div100(C[8])], ['Nav 4 Tech', div100(C[9])],
      ['Ind 2 Tech', div100(C[11])], ['Ind 3 Tech', div100(C[12])], ['Ind 4 Tech', div100(C[13])]);
    r.push(['Initial RPs', ((S.init_rps || 200) / 100) | 0]);
    return r;
  }
  function moveRows() {
    const V = S.speed, r = [];
    if (!S.options[10]) r.push(['Scouts', V[0]]);
    r.push(['Transports', V[1]], ['Mark 1s', V[2]], ['Mark 2s', V[3]], ['Mark 3s', V[4]], ['Mark 4s', V[5]]);
    return r;
  }
  function showWindow(w) {
    win.winShow(w); win.winDrawItems(w); requestRedraw();
    overlays.push({ name: 'statview', onKey() { win.winClose(w); overlays.pop(); requestRedraw(); return true; } });
  }
  function openOptionsView() {
    const cols = 28, left = (scr.cols - (cols + 2)) >> 1;
    const w = new win.WINDOW(2, left, 12, cols, 'Optional Rules', 0x1f, 1);
    win.winSelect(w);
    OPT_NAMES.forEach((name, i) =>
      win.itemAdd(w, 3, i, name, (S.options[i] ? win.ITEM_TICK : 0) | win.ITEM_DOT | win.ITEM_BRIGHT));
    showWindow(w);
  }
  function openNumberView(title, rows) {
    const cols = 32, left = (scr.cols - (cols + 2)) >> 1;
    const w = new win.WINDOW(2, left, rows.length, cols, title, 0x1f, 1);
    win.winSelect(w);
    rows.forEach(([label, value], i) =>
      win.itemAdd(w, 28, i, label, win.ITEM_TEXT | win.ITEM_BRIGHT, String(value)));
    showWindow(w);
  }

  // ---- scrolling reports as modal overlays ----
  function openReport(kind) {
    let ov;
    if (kind === 'exp') { report.exp_open(S); ov = scrollOverlay('exp', report.exp_key, () => report.exp_close(S)); }
    else if (kind === 'task') { report.task_open(S); ov = scrollOverlay('task', report.task_key, () => report.task_close(S)); }
    else if (kind === 'fullmap') { report.fullmap_open(S); ov = scrollOverlay('fullmap', report.cursor_key, () => report.fullmap_close(S)); }
    else if (kind === 'vp') { report.vp_open(S); ov = staticOverlay('vp', () => report.vp_close(S)); }
    overlays.push(ov);
    requestRedraw();
  }
  function scrollOverlay(name, keyFn, closeFn) {
    return {
      name,
      onKey(key) {
        if (key === 'Escape' || key === 'Enter') { closeFn(); overlays.pop(); return true; }
        const code = report.BROWSER_KEY && report.BROWSER_KEY[key];
        if (code != null) { keyFn(S, code); return true; }
        return true; // swallow other keys while open
      },
    };
  }
  function staticOverlay(name, closeFn) {
    return { name, onKey() { closeFn(); overlays.pop(); return true; } };
  }

  let flashMsg = '', flashUntil = 0;
  function flash(msg) { flashMsg = msg; flashUntil = Date.now() + 2600; requestRedraw(); }

  // ---- the turn cycle (main.c main loop, via turn.js) ----
  function onHumanTurnStart(p) {
    mapGoto(S.players[p].home, 1);
    flash(S.prod_turn ? 'Your turn — Movement & Production' : 'Your turn — Movement Only');
    requestRedraw();
  }
  // Run players from the current point until a human's turn, or game over.
  async function drive() {
    busy = true; requestRedraw();
    for (;;) {
      const p = turnBegin(S);
      if (p === 0) {                       // every player has moved: end the turn
        await turnEnd(S);
        if (S.game_over) { busy = false; requestRedraw(); return; }
        continue;                          // turnEnd reset has_moved + turn++
      }
      if (S.players[p].level === 3) { busy = false; onHumanTurnStart(p); return; }
      runAiPlayer(S, p);
      S.players[p].has_moved = 1;
      requestRedraw();
      await new Promise((r) => setTimeout(r, 0));  // let the UI paint between players
    }
  }
  function endTurnHuman() {
    if (busy) return;
    while (overlays.length) overlays.pop();            // close any open report
    if (S.syswin_open) sysrep.sys_close(S);
    S.players[S.cur_player].has_moved = 1;
    drive();
  }
  function autoTurn() {
    if (busy) return;
    const p = S.cur_player;
    if (S.players[p] && S.players[p].level === 3) {
      busy = true; requestRedraw();
      runAiPlayer(S, p);
      S.players[p].has_moved = 1;
    }
    drive();
  }
  // Start the cycle at game load: pick the first player (hands control to the
  // human, or runs opening AI turns).
  function startCycle() { drive(); }

  // ---- public: draw the shell chrome over the map ----
  function drawChrome() {
    if (busy) {
      for (let x = 0; x < scr.cols; x++) scr.put(x, CB_ROW, 32, 0x07);
      scr.text(1, CB_ROW, `Turn ${S.turn}: computer players moving…`, 0x1e);
      return;
    }
    if (overlays.some((o) => o.name === 'prod')) {
      for (let x = 0; x < scr.cols; x++) scr.put(x, CB_ROW, 32, 0x07);
      scr.text(1, CB_ROW, 'Prod: arrows/Tab move  digits set  A Advice  N/P planet  E End  Esc leave', 0x0e);
    } else {
      drawCommandBar();
    }
    if (flashMsg && Date.now() < flashUntil) {
      scr.text(1, CB_ROW - 1, ' ' + flashMsg + ' ', 0x4f);
    }
  }

  // ---- public: route a key. Returns true if the shell consumed it. ----
  function routeKey(key) {
    if (busy) return true;   // computer players / turn resolving: ignore input
    if (dialogActive) { win.handleKey(key); requestRedraw(); return true; }
    if (overlays.length) { overlays[overlays.length - 1].onKey(key); requestRedraw(); return true; }
    const cb = CB.find((c) => c[2] === key.toLowerCase());
    if (cb) {
      const label = cb[0];
      if (label === 'File') openFileMenu();
      else if (label === 'Status') openStatusMenu();
      else if (label === 'AutoExp') { ai.ai_scouts(S, S.cur_player); flash('Auto-Explore: scouts dispatched.'); requestRedraw(); }
      else if (label === 'EndTurn') endTurnHuman();
      else if (label === 'AutoTurn') autoTurn();
      return true;
    }
    if (S.fleetwin_open && fleetFocus) {
      // fleet focus: keys drive the fleet window (fleet_key)
      const FK = { ArrowLeft: 0x14b, ArrowRight: 0x14d, ArrowUp: 0x148, ArrowDown: 0x150, PageUp: 0x149, PageDown: 0x151, Home: 0x147, Enter: 13, Backspace: 8 };
      if (key === 'Tab' || key === 'Escape') {
        fleetFocus = false; S.shiptype = 0; S.editing = 0;   // back to the Dest field
        if (key === 'Tab') flash('Map focus: move the cursor to a star to order the fleet');
        requestRedraw(); return true;
      }
      if (key === ' ') { fleetui.fleet_key(S, 0x20); requestRedraw(); return true; }
      if (key in FK) { fleetui.fleet_key(S, FK[key]); requestRedraw(); return true; }
      if (key.length === 1) { fleetui.fleet_key(S, key.charCodeAt(0)); requestRedraw(); return true; }
      return true;   // modal while editing
    }
    if (S.fleetwin_open) {
      // map focus: the map drives ordering; these keys run window commands
      if (key === 'Tab') { fleetFocus = true; flash('Fleet focus: ←→ ship type · ↑↓ fleet · digits set count · letters type dest · Space hold · Tab back'); requestRedraw(); return true; }
      if (key === 'n' || key === 'N') { fleetui.fleet_command(S, 0); fleetFocus = true; flash('New task force — set ship counts with digits, Tab when done'); requestRedraw(); return true; }
      if (key === 'r' || key === 'R') { fleetui.fleet_command(S, S.phase ? 1 : 3); requestRedraw(); return true; }
      if (key === 'c' || key === 'C') { if (!S.phase) runModal(colony.colonise(S)); return true; }
      if (key === 'Escape') { fleetui.fleet_close(S); requestRedraw(); return true; }
    }
    if (key === 'Enter') { starSelect(1); requestRedraw(); return true; }
    if (key === 'Escape' && S.syswin_open) { sysrep.sys_close(S); requestRedraw(); return true; }
    return false;
  }

  // after the cursor moves on the map: refresh the system report, and if a
  // fleet is selected, order it to the star under the cursor (star_select(0)).
  function onCursorMoved() {
    if (S.fleetwin_open && S.cur_fleet && !S.shiptype && !S.editing) { starSelect(0); return; }
    if (S.syswin_open) {
      const star = S.grid[S.cursor_col][S.cursor_row];
      if (star > -1 && star < 55) { S.cur_star = star; sysrep.sys_refresh(S, star); }
    }
  }

  return { drawChrome, routeKey, onCursorMoved, startCycle, overlaysOpen: () => overlays.length > 0 || dialogActive || busy };
}
