// report.js -- report windows and the Full Map (RFTS.EXE code segment 1A7C).
//
// Faithful JS port of reconstruction/src/report.c:
//   * win_center / status_turn / pages_restore  -- window placement + the
//     two-page (CGA/Tandy) "reports live on display page 1" machinery.
//   * optwin_close / costwin_close / movewin_close -- close the externally
//     owned Options / Costs / Moves dialogs (created by newgame.c).
//   * Victory Points report   (vp_open / vp_draw / vp_close).
//   * Exploration Report      (exp_open / exp_draw / exp_close / exp_key) --
//     the scrollable star list (Pop/Ind/Soc columns shown only where seen).
//   * Task Report             (task_open / task_draw / task_close / task_key) --
//     the player's fleets under way, with a movable selection.
//   * Full Map                (fullmap_open / fullmap_draw / fullmap_close /
//     fullmap_cell) -- the whole galaxy, one glyph per hex, plus cursor_key.
//
// Porting contract (see PORTING.md): every function takes the state `S` first;
// each C global becomes a field of `S`. The report/full-map globals:
//   g_vpwin      -> S.vpwin       g_vp_open      -> S.vp_open
//   g_expwin     -> S.expwin      g_exp_open     -> S.exp_open
//   g_exp_top    -> S.exp_top     g_exp_last     -> S.exp_last
//   g_exp_next   -> S.exp_next
//   g_taskwin    -> S.taskwin     g_task_open    -> S.task_open
//   g_tasksel    -> S.tasksel
//   g_fullmap    -> S.fullmap     g_fullmap_open -> S.fullmap_open
//   g_fullmap_1page -> S.fullmap_1page   g_card_saved -> S.card_saved
//   g_game_over  -> S.game_over
//   g_optwin(_open)/g_costwin(_open)/g_movewin(_open) -> S.optwin etc.
//   g_idle_trn/mk1/mk2/mk3/mk4/sct -> S.idle_trn ...   g_page1_on -> S.page1_on
//   g_cursor_row/col -> S.cursor_row/col   g_cur_player/star -> S.cur_player/star
//   g_page -> S.page   g_card -> S.card   g_hires -> S.hires
//   g_scr_cols/rows/left/top -> S.scr_cols ...   g_scr -> S.scr
//   g_turn -> S.turn   g_advanced -> S.options[10]   g_attr_dim -> S.attr_dim
//   g_names -> S.names   g_starnames -> S.starnames   g_planet_class -> core
//   g_grid -> S.grid   g_starfleet -> S.starfleet
//   g_cmdbar -> S.cmdbar   g_planwin -> S.planwin   g_plan_shown -> S.plan_shown
// The module also keeps thin local mirrors of the four WINDOW pointers it owns
// (see g_* below) purely to mirror the C globals for debugging; S is the source
// of truth and every reader uses the S fields.
//
// Calls into not-yet-ported modules are routed through S.hooks[name] (PORTING.md).
// Hooks used (intended behaviour in the final report):
//   fleet_row(S, row,col,state,dest,fleet,trn,sct,mk1,mk2,mk3,mk4,enemy,wide)
//                                    -- fleet.c 043D:1DB5 (deferred in fleet.js):
//                                       draw one fleet's Dest/ETA/Hex/ship-count
//                                       cells into the current window.
//   player_at(S, player, star)  -> { at_fl, at_pl }     (main.c 0000:2347)
//   player_at2(S, player, star) -> { at_fl, at_pl }     (main.c 0000:23C9)
//   star_label(S, x, y, star)   -- map.c 12DD:0857 (overlap-aware name draw)
//   cursor_show(S, row, col) / cursor_hide(S, row, col) -- map.c 12DD:10A8/1261
//   map_goto(S, star, centre)   -- main.c 0000:152A
//   star_select(S, flag)        -- main.c 0000:16A9
//   win_raise(S, w) / win_raise2(S, w) -- win.c 0F96:0A63 / main.c 0000:1099
//   page_lists(S, pg) / page_set(S, pg) -- win.c 0F96:0A9D/0ACE (page swap)
//   shadow_clear(S) / video_mode(S, card) / colors_init(S) / scr_init(S) /
//   scr_page(S, pg) / hgc_clear_bottom(S) / win_drawitems_mapwin(S) --
//                                       screen.js / win.js display plumbing.
//   hook_bold(S, on) / hook_hline(S, w, y) -- sfx.c 12A1:032E / 0320 (both are
//                                       empty stubs in the original; no-ops here).
// player_at / player_at2 have local faithful fallbacks so the reports stay
// testable without the shell; the display hooks default to no-ops, which is the
// correct single-page-browser behaviour for the two-page machinery.

import {
  WINDOW, winSelect, winCurrent, gotoxy, winPuts, winPutc, winPad,
  rectSet, rectClear, strLen, pushWindow, winUnlink, winClose,
} from './win.js';
import { PLANET_CLASS } from './core.js';
import { in_range } from './fleet.js';

// NB: fullmap_cell draws fleet/colony *markers* (font glyphs 0xE6..0xF6), not
// spectral-class star glyphs, so core's STAR_GLYPH/STAR_ATTR are not needed in
// this module -- star appearance on the full map is carried entirely by the
// marker byte and the name colour (in_range -> bright vs. S.attr_dim).

// Thin local mirrors of the four WINDOW pointers this module owns (the C
// globals g_vpwin/g_expwin/g_taskwin/g_fullmap). Kept in step with the S fields
// in open/close; all logic reads the S fields.
let g_vpwin = null, g_expwin = null, g_taskwin = null, g_fullmap = null; // eslint-disable-line no-unused-vars

// Route a call into a module that is not ported yet (see PORTING.md).
function hook(S, name, ...args) {
  const h = S.hooks && S.hooks[name];
  return h ? h(S, ...args) : undefined;
}

/* ---- small printf helpers ---------------------------------------------- */
const p2z = (n) => String(n | 0).padStart(2, '0');       // "%02d"
const p3  = (n) => String(n | 0).padStart(3, ' ');       // "%3d"
const p6  = (n) => String(n | 0).padStart(6, ' ');       // "%6d"

// ((w->flags & 7) == 1) == g_page : is window w on the active display page?
function onThisPage(S, w) {
  return (((w.flags & 7) === 1) ? 1 : 0) === (S.page ? 1 : 0);
}

// win_raise (win.c 0F96:0A63) / win_raise2 (main.c 0000:1099) fallback: switch
// page lists/sets (no-ops in a single-page browser) and bring w to the top of
// the window stack.
function winRaise(S, w) {
  if (hook(S, 'win_raise', w) !== undefined) return;
  hook(S, 'page_lists', w.flags & 1);
  hook(S, 'page_set', w.flags & 1);
  winUnlink(w);
  pushWindow(w);
  winSelect(w);
}
function winRaise2(S, w) {
  if (hook(S, 'win_raise2', w) !== undefined) return;
  winRaise(S, w);
}

// player_at (main.c 0000:2347): player p owns a planet (at_pl) / has an idle
// fleet (at_fl) at star s. Hook-overridable; local faithful fallback.
function player_at(S, p, s) {
  const r = hook(S, 'player_at', p, s);
  if (r) return r;
  const st = S.stars[s];
  const at_fl = S.starfleet[s][p] > 0 ? 1 : 0;
  let at_pl = 0;
  for (let i = 0; i < st.nplanets; i++)
    if (S.planets[st.first_planet + i].owner === p) at_pl = 1;
  return { at_fl, at_pl };
}

// player_at2 (main.c 0000:23C9): like player_at, but at_fl is true for ANY
// non-moving fleet of p at s (not just the registered idle one).
function player_at2(S, p, s) {
  const r = hook(S, 'player_at2', p, s);
  if (r) return r;
  const st = S.stars[s];
  let at_fl;
  if (S.starfleet[s][p] > 0) {
    at_fl = 1;
  } else {
    let found = 0;
    for (let i = 1; !found && i < 108; i++)
      if (S.fleets[i].owner === p && S.fleets[i].star === s && S.fleets[i].state !== 2) found = 1;
    at_fl = found;
  }
  let at_pl = 0;
  for (let i = 0; i < st.nplanets; i++)
    if (S.planets[st.first_planet + i].owner === p) at_pl = 1;
  return { at_fl, at_pl };
}

/* ======================================================================= *
 *  1A7C:0009  win_center -- centre a w x h window on the current page.
 *  C signature: win_center(int *x, int *y, int *page, int w, int h).
 *  JS form: returns { x, y, page }.
 * ======================================================================= */
export function win_center(S, w, h) {
  if (S.page) {
    const scr = S.scr || { left: 0, top: 0, right: (S.scr_cols || 80), bottom: (S.scr_rows || 25) };
    return {
      page: 1,
      x: ((scr.right - w - scr.left - 2) / 2) | 0,
      y: ((scr.bottom - h - scr.top - 2) / 2) | 0,
    };
  }
  return {
    page: 0,
    x: (((S.scr_cols || 80) - w - (S.scr_left || 0) - 2) / 2) | 0,
    y: (((S.scr_rows || 25) - h - (S.scr_top || 0) - 2) / 2) | 0,
  };
}

/* 1A7C:007D -- on two-page displays, switch to page 1 and show the turn.
 * On a single-page (modern) display g_card is not 1/3, so the whole body is
 * skipped -- the faithful no-op. The page-1 "Turn N" print into the command
 * bar uses S.cmdbar when the shell provides it. */
export function status_turn(S) {
  if (!((S.card === 1 || S.card === 3) && (!S.hires || S.fullmap_1page))) return;
  if (!S.plan_shown && S.planwin && S.planwin.shown) {
    S.planwin.shown = 0;
    winUnlink(S.planwin);
    hook(S, 'shadow_clear');
  }
  hook(S, 'page_lists', 1);
  hook(S, 'page_set', 1);
  S.page1_on = 1;
  if (S.cmdbar) {
    winSelect(S.cmdbar);
    gotoxy(0x42, (S.scr_rows || 25) - 1);
    const attr = S.cmdbar.attr;
    S.cmdbar.attr = 15;
    winPuts('Turn ' + p3(S.turn));
    S.cmdbar.attr = attr;
  }
}

/* 1A7C:0149 -- back to page 0 once only the command bar is left.
 * The C inspects the live window list (g_winlist == g_cmdbar, etc.), which
 * lives in main.c/win.c; the shell can own that decision via the
 * 'pages_restore' hook. The fallback clears the page-1 flag and requests
 * page 0, which is all that is observable on a single-page browser. */
export function pages_restore(S) {
  if (hook(S, 'pages_restore') !== undefined) return;
  if (S.planwin && S.planwin.shown) { S.page1_on = 0; return; }
  hook(S, 'page_lists', 0);
  hook(S, 'page_set', 0);
  S.page1_on = 0;
}

/* 1A7C:01A1 / 01E7 / 022D -- close the externally-owned Options / Costs /
 * Moves dialogs when they are on the active page. */
export function optwin_close(S) {
  if (S.optwin_open && S.optwin && onThisPage(S, S.optwin)) {
    winUnlink(S.optwin);
    S.optwin_open = 0;
    pages_restore(S);
  }
}
export function costwin_close(S) {
  if (S.costwin_open && S.costwin && onThisPage(S, S.costwin)) {
    winUnlink(S.costwin);
    S.costwin_open = 0;
    pages_restore(S);
  }
}
export function movewin_close(S) {
  if (S.movewin_open && S.movewin && onThisPage(S, S.movewin)) {
    winUnlink(S.movewin);
    S.movewin_open = 0;
    pages_restore(S);
  }
}

/* ======================================================================= *
 *  Victory Points report (1A7C:0273 / 0331 / 087A)
 * ======================================================================= */

/* 1A7C:0273 -- open (or raise) the Victory Points window. */
export function vp_open(S) {
  if (S.vp_open) {
    winRaise2(S, S.vpwin);
  } else {
    const h = 15;
    const width = strLen(' 9999999 9999999 9999999 9999999 9999999') + strLen(S.names[1]);
    status_turn(S);
    const c = win_center(S, width, h);
    const w = new WINDOW(c.y + 2, c.x, h, width, 'Victory Points', 0x1f, 1);
    w.flags = c.page;                       // win_create(..., flags=pgno, ...)
    g_vpwin = S.vpwin = w;
    S.vp_open = 1;
  }
  winSelect(S.vpwin);
  vp_draw(S);
  return S.vpwin;
}

/* 1A7C:0331 -- players ranked by victory points. Mid-game a human sees only
 * their own weighted total and weights (pnum == g_cur_player); at g_game_over
 * every player's weights and weighted totals are shown and the unweighted
 * "Total" column is blanked. Honours option 8 (Hidden victory points) via the
 * caller: mid-game only the current player's row carries weights/total. */
export function vp_draw(S) {
  winSelect(S.vpwin);
  const w = S.vpwin;
  const game_over = !!S.game_over;

  const x_first = strLen(S.names[1]) + 1;
  const colw = strLen('9999999 ');                  // 8
  const order = [0, 0, 0, 0, 0];
  const points = [0, 0, 0, 0, 0];
  const wscore = [0, 0, 0, 0, 0];

  // insertion sort, descending (by unweighted total mid-game, weighted at end)
  for (let pnum = 4; pnum > 0; pnum--) {
    const pl = S.players[pnum];
    let sum = pl.develop + pl.battles + pl.conquest + pl.destruct;
    const wsum = Math.trunc(pl.w_dev * pl.develop / 2)
               + Math.trunc(pl.w_bat * pl.battles / 2)
               + Math.trunc(pl.w_con * pl.conquest / 2)
               + Math.trunc(pl.w_des * pl.destruct / 2);
    for (let pos = 1; pos < 5 && sum > -1; pos++) {
      if ((points[pos] <= sum && !game_over) || (wscore[pos] <= wsum && game_over)) {
        for (let k = 4; k > pos; k--) {
          order[k] = order[k - 1]; points[k] = points[k - 1]; wscore[k] = wscore[k - 1];
        }
        order[pos] = pnum; points[pos] = sum; wscore[pos] = wsum;
        sum = -1;
      }
    }
  }

  hook(S, 'hook_bold', 1);
  let row_y = 0, xcol = 3;
  gotoxy(xcol, row_y); winPuts('Player');
  xcol = x_first;      gotoxy(xcol, row_y); winPuts('Develop');
  xcol += colw;        gotoxy(xcol, row_y); winPuts('Battles');
  xcol += colw;        gotoxy(xcol, row_y); winPuts("Conq'st");
  xcol += colw;        gotoxy(xcol, row_y); winPuts("Destr'n");
  xcol += colw;        gotoxy(xcol, row_y); winPuts('Total');

  for (let pos = 1; pos < 5; pos++) {
    const pnum = order[pos];
    const pl = S.players[pnum];
    row_y = pos * 3 - 1;
    gotoxy(1, row_y);            winPuts(String(S.names[pnum]));
    xcol = x_first;  gotoxy(xcol, row_y); winPuts(p6(pl.develop));
    xcol += colw;    gotoxy(xcol, row_y); winPuts(p6(pl.battles));
    xcol += colw;    gotoxy(xcol, row_y); winPuts(p6(pl.conquest));
    xcol += colw;    gotoxy(xcol, row_y); winPuts(p6(pl.destruct));
    xcol += colw;    gotoxy(xcol, row_y);
    if (game_over) winPuts('      ');
    else winPuts(p6(points[pos]));

    if (pnum === S.cur_player || game_over) {
      xcol = x_first;
      row_y++;
      w.attr = 0x17;
      gotoxy(xcol, row_y);      winPuts('(' + pl.w_dev + ')');
      xcol += colw; gotoxy(xcol, row_y); winPuts('(' + pl.w_bat + ')');
      xcol += colw; gotoxy(xcol, row_y); winPuts('(' + pl.w_con + ')');
      xcol += colw; gotoxy(xcol, row_y); winPuts('(' + pl.w_des + ')');
      w.attr = 0x1f;
      xcol += colw; gotoxy(xcol, row_y); winPuts(p6(wscore[pos]));
    }
  }
  winRaise(S, S.vpwin);
}

/* 1A7C:087A */
export function vp_close(S) {
  if (S.vp_open && S.vpwin && onThisPage(S, S.vpwin)) {
    winClose(S.vpwin);
    S.vp_open = 0;
    pages_restore(S);
  }
}

/* ======================================================================= *
 *  Exploration Report (1A7C:08C0 / 09C4 / 0A0A / 0DEA)
 * ======================================================================= */

/* 1A7C:08C0 -- open the Exploration Report. Computes g_exp_last, the highest
 * top-of-list star for which the last page still fills (16 content rows). */
export function exp_open(S) {
  const h = 19;
  const width = strLen("Rastaban Second'y (9) 999 999 999 ") + 3;
  status_turn(S);
  const c = win_center(S, width, h);
  const w = new WINDOW(c.y, c.x, h, width, 'Exploration Report', 0x1f, 1);
  w.flags = c.page + 8;
  g_expwin = S.expwin = w;
  S.exp_open = 1;
  winSelect(S.expwin);

  let last_star = 0;                          // C leaves this uninitialised
  let lines = 16;
  for (let s = 53; s >= 0 && lines > 0; s--) {
    if (!S.stars[s].seen[S.cur_player] || !S.stars[s].nplanets) lines--;
    else lines -= S.stars[s].nplanets;
    if (lines > 0) last_star = s;
  }
  S.exp_last = last_star;
  S.exp_top = 0;
  exp_draw(S);
  winRaise(S, S.expwin);
  return S.expwin;
}

/* 1A7C:09C4 */
export function exp_close(S) {
  if (S.exp_open && S.expwin && onThisPage(S, S.expwin)) {
    winClose(S.expwin);
    S.exp_open = 0;
    pages_restore(S);
  }
}

/* 1A7C:0A0A -- one page of the Exploration Report, from g_exp_top. */
export function exp_draw(S) {
  winSelect(S.expwin);
  const w = S.expwin;

  const class_column = strLen('Rastaban ') + 3;       // 12
  const owner_column = strLen("Second'y ") + class_column; // 21
  const pop_column   = strLen('(9) ') + owner_column;      // 25
  const ind_column   = strLen('999 ') + pop_column;        // 29
  const soc_column   = strLen('999 ') + ind_column;        // 33
  const header_w     = strLen('999 ') + soc_column;        // 37
  const xmax = w.view.right;

  hook(S, 'hook_bold', 1);
  let line = 1;
  gotoxy(3, line);            winPuts(' Star');
  gotoxy(class_column, line); winPuts('Planet');
  gotoxy(pop_column, line);   winPuts('Pop');
  gotoxy(ind_column, line);   winPuts('Ind');
  gotoxy(soc_column, line);   winPuts('Soc');
  hook(S, 'hook_bold', 0);
  gotoxy(0, line);
  hook(S, 'hook_hline', header_w, line);              // no-op in the original
  line++;

  let system = S.exp_top;
  let height;
  do {
    gotoxy(0, line);
    winPuts(p2z(system) + ' ');
    winPuts(String(S.starnames[system]));
    winPad(class_column);
    if (!S.stars[system].seen[S.cur_player]) {
      winPuts('Unexplored');
      winPad(xmax);
      line++;
    } else if (S.stars[system].nplanets < 1) {
      winPuts('No Habitable Planets');
      winPad(xmax);
      line++;
    } else {
      let left = class_column;
      const { at_fl, at_pl } = player_at(S, S.cur_player, system);
      const own_fleet = at_fl, own_colony = at_pl;
      for (let planet = S.stars[system].first_planet;
           planet < S.stars[system].first_planet + S.stars[system].nplanets;
           left = 0, ++line, planet++) {
        const pl = S.planets[planet];
        gotoxy(left, line);
        winPad(class_column);
        winPuts(String(PLANET_CLASS[pl.klass]));
        winPad(owner_column);
        if (own_fleet || own_colony) {
          if (pl.owner > 0) winPuts('(' + pl.owner + ')');
          else winPuts('(*)');
        }
        winPad(pop_column);
        winPuts(p3(pl.pop_max) + ' ');
        winPad(ind_column);
        winPuts(p3(pl.ind_max) + ' ');
        winPad(soc_column);
        winPuts(p3(Math.trunc(pl.planet_env / 5) * 5) + ' ');
        winPad(xmax);
      }
    }
    system++;
    // The C reads g_stars[system] here even when system == 54 (one past the
    // array, benign in the DOS build). Guard it; the value is irrelevant since
    // the while-test then exits on system < 54.
    if (system < 54 && (!S.stars[system].seen[S.cur_player] || S.stars[system].nplanets < 1))
      height = 1;
    else if (system < 54) height = S.stars[system].nplanets;
    else height = 1;
  } while (height + line <= 19 && system < 54);

  S.exp_next = system;
  const r = { top: 0, left: 0, bottom: 0, right: 0 };
  rectSet(r, 0, line, w.view.right, w.view.bottom);
  rectClear(r);
}

/* 1A7C:0DEA -- scroll the Exploration Report. `key` is a DOS key code (see
 * KEYS below); up/down by a star, page up/down by ~16 content rows, home/end
 * to the top/last useful star. */
export function exp_key(S, key) {
  const old = S.exp_top;
  switch (key) {
    case 0x148:                                    // up
      if (S.exp_top > 0) S.exp_top--;
      break;
    case 0x150:                                    // down
      if (S.exp_top < S.exp_last) S.exp_top++;
      break;
    case 8: case 0x149: {                          // page up
      let rows = 16, st = S.exp_top;
      while (--st >= 0 && rows > 0) {
        if (!S.stars[st].seen[S.cur_player] || S.stars[st].nplanets < 1) rows--;
        else rows -= S.stars[st].nplanets;
        if (rows < 1 || st === 0) S.exp_top = st;
      }
      break;
    }
    case 2: case 0x151:                            // page down
      S.exp_top = S.exp_next <= S.exp_last ? S.exp_next : S.exp_last;
      break;
    case 0x147:                                    // home
      S.exp_top = 0;
      break;
    case 0x14f:                                    // end
      S.exp_top = S.exp_last;
      break;
  }
  if (old !== S.exp_top) exp_draw(S);
}

/* ======================================================================= *
 *  Task Report (1A7C:0EDB / 0FA0 / 0FE6 / 10E5)
 * ======================================================================= */

/* 1A7C:0EDB -- open the Task Report. */
export function task_open(S) {
  const h = 14;
  status_turn(S);
  const c = win_center(S, 0x34, h);
  const w = new WINDOW(c.y - 2, c.x, h, 0x34, 'Task Report', 0x1f, 1);
  w.flags = c.page + 8;
  g_taskwin = S.taskwin = w;
  S.task_open = 1;
  winSelect(S.taskwin);
  gotoxy(0, 0);
  winPuts('Location  Dest      ETA Hex Trn Mk1 Mk2 Mk3 Mk4');
  if (!S.options[10]) winPuts(' Sct');
  S.tasksel = -1;
  task_draw(S);
  winRaise(S, S.taskwin);
  return S.taskwin;
}

/* 1A7C:0FA0 */
export function task_close(S) {
  if (S.task_open && S.taskwin && onThisPage(S, S.taskwin)) {
    S.task_open = 0;
    winClose(S.taskwin);
    pages_restore(S);
  }
}

// Does fleet f belong to the current player and still carry ships?
function fleetListed(S, f) {
  const fl = S.fleets[f];
  return fl.owner === S.cur_player &&
    (fl.ships[0] || fl.ships[1] || fl.ships[2] || fl.ships[3] || fl.ships[4] || fl.ships[5]);
}

/* 1A7C:0FE6 -- move the Task Report selection by `key` (DOS key code). */
export function task_key(S, key) {
  if (S.tasksel < 0) return;
  let count;
  switch (key) {
    case 0x148: count = -1; break;                 // up
    case 0x150: count = 1; break;                  // down
    case 8: case 0x149: count = -13; break;        // page up
    case 2: case 0x151: count = 13; break;         // page down
    case 0x147: count = -108; break;               // home
    case 0x14f: count = 108; break;                // end
    default: return;                               // C relies on valid keys
  }
  let dir;
  if (count < 0) { dir = -1; count = -count; } else dir = 1;

  let f = S.tasksel, new_sel = S.tasksel;
  for (;;) {
    f += dir;
    if (!count) break;
    if (f >= 108 || f < 0) break;
    if (fleetListed(S, f)) { new_sel = f; count--; }
  }
  if (new_sel !== S.tasksel && (f !== 108 || !count || key === 0x14f)) {
    S.tasksel = new_sel;
    task_draw(S);
  }
}

/* 1A7C:10E5 -- list the player's fleets from the selected one on, and total
 * the idle ships at the current star. The per-row Dest/ETA/Hex/ship cells are
 * drawn by fleet.c's fleet_row (routed through S.hooks.fleet_row). */
export function task_draw(S) {
  if (!(S.task_open && S.taskwin && onThisPage(S, S.taskwin))) return;
  const saved = winCurrent();
  winSelect(S.taskwin);
  const w = S.taskwin;

  S.idle_trn = 0; S.idle_mk1 = 0; S.idle_mk2 = 0; S.idle_mk3 = 0; S.idle_mk4 = 0; S.idle_sct = 0;

  const start = S.tasksel < 0 ? 1 : S.tasksel;
  S.tasksel = -1;
  let row = 1;
  for (let f = start; f < 108; f++) {
    if (row <= 13) {
      if (fleetListed(S, f)) {
        if (S.tasksel < 0) S.tasksel = f;
        gotoxy(0, row);
        const fl = S.fleets[f];
        if (fl.state === 2) {
          winPuts('In Flight ');
        } else {
          winPuts(String(S.starnames[fl.star]));
          winPad(10);
        }
        hook(S, 'fleet_row', row, 10, fl.state, fl.dest, f,
             fl.ships[1], fl.ships[0], fl.ships[2], fl.ships[3], fl.ships[4], fl.ships[5], 0, 1);
        row++;
      }
      continue;
    }
    break;
  }
  if (row <= 13) {
    const blank = { top: 0, left: 0, bottom: 0, right: 0 };
    rectSet(blank, 0, row, w.view.right, w.view.bottom);
    rectClear(blank);
    if (row === 1) {
      S.tasksel = -1;
      gotoxy(((w.view.right - 8) / 2) | 0, 7);
      winPuts('No Ships');
    }
  }
  // idle ship totals at the current star (used by fleet_row's " %3d" columns)
  for (let f = 1; f < 108; f++) {
    const fl = S.fleets[f];
    if (fl.star === S.cur_star && fl.owner === S.cur_player && !fl.state) {
      S.idle_trn += fl.ships[1]; S.idle_mk1 += fl.ships[2]; S.idle_mk2 += fl.ships[3];
      S.idle_mk3 += fl.ships[4]; S.idle_mk4 += fl.ships[5]; S.idle_sct += fl.ships[0];
    }
  }
  winSelect(saved);
}

/* ======================================================================= *
 *  Full Map (1A7C:133A / 1455 / 14FF / 1622 / 16E2)
 * ======================================================================= */

/* 1A7C:133A -- open the Full Map: the whole galaxy, one glyph per hex. On a
 * two-page display it first collapses to a single hi-res page (skipped on a
 * modern single-page display, where g_card is not 1/3). */
export function fullmap_open(S) {
  if (!S.fullmap_open) {
    const ht = 23, wp = 68;
    if ((S.card === 1 || S.card === 3) && !S.hires) {
      hook(S, 'page_lists', 0);
      hook(S, 'page_set', 0);
      S.fullmap_1page = 1;
      S.card_saved = S.card;
      S.card = 1;
      S.hires = 1;
      hook(S, 'colors_init');
      hook(S, 'video_mode', S.card);
      hook(S, 'scr_init');
      hook(S, 'win_drawitems_mapwin');
    }
    const w = new WINDOW(0, 1, ht, wp, 'Full Map', 7, 1);
    w.flags = 8;
    g_fullmap = S.fullmap = w;
    S.fullmap_open = 1;
    fullmap_draw(S, S.cur_player);
    pushWindow(S.fullmap);                           // win_show
  } else {
    winRaise2(S, S.fullmap);
  }
  // On the collapsed single page, re-show every window above the map.
  // (The shell owns that z-order; delegated when it supplies the hook.)
  if (S.fullmap_1page) hook(S, 'fullmap_show_above');
  winSelect(S.fullmap);
  return S.fullmap;
}

/* 1A7C:1455 -- stars (markers) first, then the names. */
export function fullmap_draw(S, player) {
  winSelect(S.fullmap);
  for (let y = 0; y < 23; y++)
    for (let x = 0; x < 34; x++)
      if (S.grid[x][y] > -1) fullmap_cell(S, x, y, player, 1);
  for (let y = 0; y < 23; y++)
    for (let x = 0; x < 34; x++)
      if (S.grid[x][y] > -1) fullmap_cell(S, x, y, player, 0);
  hook(S, 'cursor_show', S.cursor_row, S.cursor_col);
}

/* 1A7C:14FF -- close the Full Map, centring the main map on the cursor's star. */
export function fullmap_close(S) {
  if (S.fullmap_open && !S.page) {
    S.fullmap_open = 0;
    const system = S.grid[S.cursor_col][S.cursor_row];
    if (system > -1 && system < 55) hook(S, 'map_goto', system, 1);
    if (S.fullmap_1page) {
      hook(S, 'cursor_hide', S.cursor_row, S.cursor_col);
      S.fullmap_1page = 0;
      S.hires = 0;
      S.card = S.card_saved;
      hook(S, 'colors_init');
      hook(S, 'video_mode', S.card);
      hook(S, 'scr_page', 0);
      hook(S, 'scr_init');
      hook(S, 'win_drawitems_mapwin');
      S.fullmap.shown = false;
      winClose(S.fullmap);
      hook(S, 'fullmap_show_all');                   // win_show every window
      if (S.fleetwin_open) hook(S, 'win_drawitems_fleetwin');
      hook(S, 'cursor_show', S.cursor_row, S.cursor_col);
    } else {
      winClose(S.fullmap);
      if (S.card === 2) hook(S, 'hgc_clear_bottom');
    }
  }
}

/* 1A7C:1622 -- move the map cursor (wraps around). */
export function cursor_key(S, key) {
  hook(S, 'cursor_hide', S.cursor_row, S.cursor_col);
  switch (key) {
    case 0x14d: S.cursor_col++; break;              // right
    case 0x14b: S.cursor_col--; break;              // left
    case 0x148: S.cursor_row--; break;              // up
    case 0x150: S.cursor_row++; break;              // down
    case 0x147: S.cursor_col = 17; S.cursor_row = 11; break; // home -> centre
    case 0x14f: S.cursor_col = 33; S.cursor_row = 22; break; // end  -> corner
  }
  if (S.cursor_col < 0) S.cursor_col += 34;
  else if (S.cursor_col >= 34) S.cursor_col -= 34;
  if (S.cursor_row < 0) S.cursor_row += 23;
  else if (S.cursor_row >= 23) S.cursor_row -= 23;
  hook(S, 'cursor_show', S.cursor_row, S.cursor_col);
  hook(S, 'star_select', 0);
}

/* 1A7C:16E2 -- one hex of the Full Map.
 *   pass 1: the fleet/colony marker glyph (0xE6..0xF6). Low nibble bit (p-1)
 *           set per player with a fleet there; the current player's own fleet
 *           forced on; a bare colony with no fleets marks 0x10 (+0xE6 = 0xF6).
 *   pass 0: the star's name, bright if in range (or non-Advanced) else dim. */
export function fullmap_cell(S, x, y, player, pass) {
  if (S.grid[x][y] >= 55) {                          // nebula / non-star hex
    if (pass) gotoxy(x * 2, y);
    return;
  }
  const system = S.grid[x][y];
  const { at_fl: has_fleet, at_pl: has_colony } = player_at2(S, player, system);
  if (pass) {
    let marker = 0;
    if (has_fleet || has_colony) {
      for (let k = 4; k > 0; k--)
        marker = (S.starfleet[system][k] > 0 ? 1 : 0) + marker * 2;
      marker |= has_fleet << (player - 1);
    }
    if (!marker && has_colony) marker = 16;
    marker += 0xe6;
    gotoxy(x * 2, y);
    winPutc(marker);
  } else {
    const dim = (S.attr_dim != null) ? S.attr_dim : 0x08;
    S.fullmap.attr = (!S.options[10] || in_range(S, system, player)) ? 7 : dim;
    // star_label (map.c 12DD:0857) is overlap-aware; delegate when available,
    // else draw the name plainly at the same spot.
    if (hook(S, 'star_label', x * 2 + 1, y + 1, system) === undefined) {
      gotoxy(x * 2 + 1, y + 1);
      winPuts(String(S.starnames[system] || ''));
    }
    S.fullmap.attr = 7;
  }
}

/* DOS key codes the *_key handlers accept (extended scan + 0x100), and a
 * convenience map so a browser shell can translate its own key names. */
export const KEYS = {
  UP: 0x148, DOWN: 0x150, LEFT: 0x14b, RIGHT: 0x14d,
  PGUP: 0x149, PGDN: 0x151, HOME: 0x147, END: 0x14f, BACKSPACE: 8,
};
export const BROWSER_KEY = {
  ArrowUp: 0x148, ArrowDown: 0x150, ArrowLeft: 0x14b, ArrowRight: 0x14d,
  PageUp: 0x149, PageDown: 0x151, Home: 0x147, End: 0x14f, Backspace: 8,
};

/*
 * Non-executed self-test (hand-traceable):
 *
 *  win_center(S, width=40+len(names[1]), h=15), page 0, 80x25:
 *    x = (80 - width - 0 - 2)/2, y = (25 - 15 - 0 - 2)/2 = 4 -> window top y+2 = 6.
 *
 *  vp_draw sort, mid-game (game_over=0), players' unweighted totals
 *    p1=10 p2=40 p3=20 p4=5 (develop only, rest 0), weights all 2:
 *    pnum=4 (sum 5):  pos1 points[1]=0<=5 -> order=[_,4,..] points=[_,5,0,0]
 *    pnum=3 (sum 20): pos1 0? no wait points[1]=5<=20 -> insert at 1, shift:
 *        order=[_,3,4], points=[_,20,5,0]
 *    pnum=2 (sum 40): points[1]=20<=40 -> order=[_,2,3,4] points=[_,40,20,5]
 *    pnum=1 (sum 10): points[1]=40<=10? no; points[2]=20<=10? no;
 *        points[3]=5<=10? yes -> insert at 3: order=[_,2,3,1,4] points=[_,40,20,10,5]
 *    => ranking 2,3,1,4. Total column shows 40,20,10,5. Only g_cur_player's
 *       row adds a weights line "(2)(2)(2)(2)" + weighted total. At g_game_over
 *       the Total column is blank and every row carries weights + wscore.
 *    wsum for p2: w_dev*develop/2 = 2*40/2 = 40 (other terms 0).
 *
 *  exp_draw columns: class=12 owner=21 pop=25 ind=29 soc=33 header_w=37.
 *    An explored star with a Primary planet pop_max=90 ind_max=40 env=63,
 *    player present and owner 2:
 *      "NN Name" | pad12 "Primary" pad21 "(2)" pad25 " 90 " pad29 " 40 " pad33
 *      " 60 " (env 63 -> trunc(63/5)*5 = 60). Unexplored -> "Unexplored";
 *      explored but nplanets<1 -> "No Habitable Planets".
 *
 *  task_key down from tasksel=3 with only fleets 3 and 7 listed:
 *    count=1,dir=1; f=3->4..7: f=7 listed -> new_sel=7,count=0; next f=8,!count
 *    -> break. new_sel(7)!=3 and f(8)!=108 -> tasksel=7, redraw.
 *
 *  fullmap_cell pass 1, star with player-2 fleet and player viewing = 2,
 *    starfleet[system] = [_,0,F,0,0] (p2 has a fleet):
 *      k=4..1: marker bits -> b2 set -> marker = 0b0010 = 2;
 *      marker |= has_fleet<<(2-1)=1<<1=2 -> 2; +0xE6 = 0xE8.
 *    A lone colony, no fleets: marker 0 -> 16 -> +0xE6 = 0xF6.
 *
 *  cursor_key RIGHT at col 33 -> 34 -> wraps to 0 (34-wide y axis).
 *  cursor_key HOME -> centre (col 17,row 11); END -> (col 33,row 22).
 */
