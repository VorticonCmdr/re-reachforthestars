/*
 * combat.c -- space combat, planet attacks and invasions (code segment 1828)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x18287-0x1A7C8.
 * g_combat[p] holds player p's side of the battle at the current star.
 */

#include "rfts.h"

/* 1828:0007 -- fight every space battle, star by star */
void combat_space()
{
    int fl0, p, star, drawn, humanp;
    long ts;

    for (star = 0; star < 54; star++) {
        drawn = 0;
        if (combat_check(star)) {
            map_goto(star, 0);
            drawn = 1;
            star_redraw(star, 0);
            sfx_high_ping();
            combat_scouts(star);
            ts = bios_ticks() + 16;
            while (bios_ticks() < ts)
                idle_hook();
            if (combat_check(star)) {
                g_phase = 1;
                humanp = 0;
                for (p = 1; p < 5; p++) {
                    fl0 = g_starfleet[star][p];
                    if (fl0 > 0) {
                        g_combat[p].ships[0] = g_fleets[fl0].ships[1];
                        g_combat[p].ships[1] = g_fleets[fl0].ships[2];
                        g_combat[p].ships[2] = g_fleets[fl0].ships[3];
                        g_combat[p].ships[3] = g_fleets[fl0].ships[4];
                        g_combat[p].ships[4] = g_fleets[fl0].ships[5];
                        g_combat[p].lost[0] = 0;
                        g_combat[p].lost[1] = 0;
                        g_combat[p].lost[2] = 0;
                        g_combat[p].lost[3] = 0;
                        g_combat[p].lost[4] = 0;
                        g_combat[p].lost_vp = 0;
                        g_combat[p].active = 1;
                        g_combat[p].fleet = fl0;
                        if (g_players[p].level == 3)
                            humanp = 1;
                    } else {
                        g_combat[p].active = 0;
                        g_combat[p].lost_vp = 0;
                    }
                }
                if (humanp) {
                    combat_open(1);
                    combat_draw(star);
                    sfx_hook_034A();
                }
                while (combat_check(star)) {
                    combat_round();
                    sfx_zap();
                    ai_combat();
                    if (g_combat_open) {
                        combat_draw(star);
                        combat_buttons();
                    }
                    combat_apply();
                    if (g_combat_open)
                        combat_wait();
                    if (humanp) {
                        humanp = 0;
                        for (p = 1; p < 5; p++)
                            if (g_players[p].level == 3 && g_combat[p].active > 0)
                                humanp = 1;
                        if (!humanp) {
                            combat_close();
                            sfx_hook_033C();
                        }
                    }
                }
                combat_end();
                combat_close();
                sfx_hook_033C();
            }
        }
        if (drawn)
            star_redraw(star, 1);
    }
    g_phase = 0;
}

/* 1828:0277 -- a player's fleet alone at a star with enemy planets: a
 * human picks a planet to attack, the computer attacks at once */
void combat_planets()
{
    int fl0;
    register int star;
    int p;
    register int plp;
    int attackeds;

    g_phase = 5;
    for (star = 0; star < 54; star++) {
        if (planet_attackable(star)) {
            g_cur_star = star;
            sfx_hook_034A();
            for (p = 1; p < 5; p++)
                if (g_starfleet[g_cur_star][p] > 0) {
                    fl0 = g_starfleet[g_cur_star][p];
                    if (g_fleets[fl0].ships[1] + g_fleets[fl0].ships[2] + g_fleets[fl0].ships[3]
                        + g_fleets[fl0].ships[4] + g_fleets[fl0].ships[5] > 0)
                        g_cur_player = p;
                }
            map_goto(g_cur_star, 1);
            star_redraw(g_cur_star, 0);
            sfx_ping();
            if (g_players[g_cur_player].level == 3) {
                attackeds = 0;
                fl0 = g_starfleet[g_cur_star][g_cur_player];
                for (plp = g_stars[g_cur_star].first_planet;
                     !attackeds && plp < g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets;
                     plp++)
                    if (g_planets[plp].owner && g_planets[plp].owner != g_cur_player) {
                        attackeds = 1;
                        g_fleets[fl0].state = 1;
                        g_fleets[fl0].dest = g_stars[g_cur_star].first_planet - plp - 1;
                        g_cur_planet = plp;
                    }
                g_starfleet[g_cur_star][g_cur_player] = 0;
                sys_open(g_cur_star);
                fleet_open();
                fleet_modal();
                fleets_cancel();
                colonise_check();
            } else
                ai_attack(g_cur_star, g_cur_player);
            ai_done();
            star_redraw(g_cur_star, 1);
        }
    }
    g_phase = 0;
}

/* 1828:0454 -- is there a battle at star: two players with warships,
 * or one with warships and another fleet */
int combat_check(star)
int star;
{
    int r, fl, nfl, px, nwar;

    nwar = 0;
    nfl = 0;
    for (px = 1; px < 5; px++) {
        fl = g_starfleet[star][px];
        if (fl > 0) {
            nfl++;
            if (g_fleets[fl].ships[2] > 0 || g_fleets[fl].ships[3] > 0
                || g_fleets[fl].ships[4] > 0 || g_fleets[fl].ships[5] > 0)
                nwar++;
        }
    }
    if (nwar > 1 || nwar == 1 && nfl > 1)
        r = 1;
    else
        r = 0;
    return r;
}

/* 1828:04E8 -- scouts at a star with enemy warships are lost, but may
 * report the star explored first (computer players, one in four) */
void combat_scouts(star)
int star;
{
    int u2, px, qw, others;

    for (px = 1; px < 5; px++)
        if (g_starfleet[star][px] > 0 && g_fleets[g_starfleet[star][px]].ships[0] > 0) {
            others = 0;
            for (qw = 1; qw < 5; qw++)
                if (g_starfleet[star][qw] > 0 && qw != px
                    && (g_fleets[g_starfleet[star][qw]].ships[2] > 0
                        || g_fleets[g_starfleet[star][qw]].ships[3] > 0
                        || g_fleets[g_starfleet[star][qw]].ships[4] > 0
                        || g_fleets[g_starfleet[star][qw]].ships[5] > 0))
                    others = 1;
            if (others) {
                g_fleets[g_starfleet[star][px]].ships[0] = 0;
                if (g_players[px].level < 3 && g_players[px].level > 0 && rnd(4) == 1)
                    g_stars[star].seen[px] = 1;
                if (!g_fleets[g_starfleet[star][px]].ships[1]
                    && !g_fleets[g_starfleet[star][px]].ships[2]
                    && !g_fleets[g_starfleet[star][px]].ships[3]
                    && !g_fleets[g_starfleet[star][px]].ships[4]
                    && !g_fleets[g_starfleet[star][px]].ships[5]) {
                    g_fleets[g_starfleet[star][px]].owner = 0;
                    g_starfleet[star][px] = 0;
                }
            }
        }
}

/* 1828:064A -- open the battle window; kind 1 space combat, 2 planet
 * attack, 3 invasion */
void combat_open(kind)
int kind;
{
    int w3s, hs, yx, x, bottomw, right2, ww, u5p, w10;
    char *title;
    int u4, u3, u2, u1, w2v;

    ai_done();
    hs = 19;
    sfx_hook_032E(1);
    w10 = str_len("W ");
    w2v = str_len("  Withdraw 4  ");
    sfx_hook_032E(0);
    w3s = str_len(" 999 999 ");
    ww = (w10 + w3s) * 2;
    if (ww < w2v * 2 + 2)
        ww = w2v * 2 + 2;
    yx = (g_scr_rows - hs) / 2 - 1;
    x = (g_scr_cols - ww) / 2;
    bottomw = yx + hs;
    right2 = x + ww;
    if (kind == 1)
        title = "Space Combat";
    else if (kind == 2)
        title = "Planet Attack";
    else if (kind == 3)
        title = "Invasion";
    g_combatwin = win_create(&g_combatwin_s, x, yx, 0, 0, ww, hs, ww, hs, 0, 0x1f, 1, title, 0, -1);
    win_select(g_combatwin);
    sfx_hook_0304(9);
    sfx_hook_032E(1);
    item_add(g_combatwin, ww / 2 - 6, 0x12, "  Continue  ", 0x2100);
    item_add(g_combatwin, 1, 8, "Withdraw 1", 0x2000);
    item_add(g_combatwin, ww - 11, 8, "Withdraw 2", 0x2000);
    item_add(g_combatwin, ww - 11, 16, "Withdraw 3", 0x2000);
    item_add(g_combatwin, 1, 16, "Withdraw 4", 0x2000);
    win_raise(g_combatwin);
    g_combat_open = 1;
}

/* 1828:081C */
void combat_close()
{
    if (g_combat_open) {
        win_close(g_combatwin);
        win_select(g_mapwin);
        g_combat_open = 0;
        g_combatwin = 0;
    }
}

/* 1828:0855 -- one round of space combat. Each side's firepower is
 * shared among its enemies; hits then destroy ships from the smallest
 * type up, and on down again, each ship surviving a hit by chance */
void combat_round()
{
    int acc[5], power[5], i, nact, hits0[5], star, p, qx, mark0, n;

    nact = 0;
    mark0 = 0;
    star = -1;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active == 1)
            star = g_fleets[g_combat[p].fleet].star;
    if (star > -1)
        for (i = 0; i < 2; i++)
            if (g_xeno[i].on && g_stars[star].x == g_xeno[i].y && g_stars[star].y == g_xeno[i].x)
                mark0 = 1;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            nact++;
            power[p] = 0;
            hits0[p] = 0;
            acc[p] = 60;
            g_combat[p].lost[0] = 0;
            g_combat[p].lost[1] = 0;
            g_combat[p].lost[2] = 0;
            g_combat[p].lost[3] = 0;
            g_combat[p].lost[4] = 0;
            if (g_combat[p].ships[1] > 0) {
                power[p] += g_combat[p].ships[1] * 4;
                acc[p] = 90;
            }
            if (g_combat[p].ships[2] > 0) {
                power[p] += g_combat[p].ships[2] * 6;
                acc[p] = 92;
            }
            if (g_combat[p].ships[3] > 0) {
                power[p] += g_combat[p].ships[3] * 10;
                acc[p] = 94;
            }
            if (g_combat[p].ships[4] > 0) {
                power[p] += g_combat[p].ships[4] * 20;
                acc[p] = 96;
            }
            if (mark0)
                power[p] *= 1.5;
        }
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0)
            for (qx = 1; qx < 5; qx++)
                if (g_combat[qx].active > 0 && qx != p)
                    hits0[qx] += power[p] / (nact - 1);
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            n = hits0[p] / 5;
            if (n < 1 && hits0[p] > 0)
                n = hits0[p];
            while (n > 0 && g_combat[p].ships[0] > 0) {
                if (acc[p] < rnd(100)) {
                    g_combat[p].ships[0]--;
                    g_combat[p].lost[0]++;
                    g_combat[p].lost_vp += 10;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            n += hits0[p] / 5;
            while (n > 0 && g_combat[p].ships[1] > 0) {
                if (rnd(100) > 90) {
                    g_combat[p].ships[1]--;
                    g_combat[p].lost[1]++;
                    g_combat[p].lost_vp += 5;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            n += hits0[p] / 5;
            while (n > 0 && g_combat[p].ships[2] > 0) {
                if (rnd(100) > 92) {
                    g_combat[p].ships[2]--;
                    g_combat[p].lost[2]++;
                    g_combat[p].lost_vp += 8;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            n += hits0[p] / 5;
            while (n > 0 && g_combat[p].ships[3] > 0) {
                if (rnd(100) > 94) {
                    g_combat[p].ships[3]--;
                    g_combat[p].lost[3]++;
                    g_combat[p].lost_vp += 12;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            n += hits0[p] / 5;
            while (n > 0 && g_combat[p].ships[4] > 0) {
                if (rnd(100) > 96) {
                    g_combat[p].ships[4]--;
                    g_combat[p].lost[4]++;
                    g_combat[p].lost_vp += 20;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            while (n > 0 && g_combat[p].ships[3] > 0) {
                if (rnd(100) > 94) {
                    g_combat[p].ships[3]--;
                    g_combat[p].lost[3]++;
                    g_combat[p].lost_vp += 12;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            while (n > 0 && g_combat[p].ships[2] > 0) {
                if (rnd(100) > 92) {
                    g_combat[p].ships[2]--;
                    g_combat[p].lost[2]++;
                    g_combat[p].lost_vp += 8;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            while (n > 0 && g_combat[p].ships[1] > 0) {
                if (rnd(100) > 90) {
                    g_combat[p].ships[1]--;
                    g_combat[p].lost[1]++;
                    g_combat[p].lost_vp += 5;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
            while (n > 0 && g_combat[p].ships[0] > 0) {
                if (acc[p] < rnd(100)) {
                    g_combat[p].ships[0]--;
                    g_combat[p].lost[0]++;
                    g_combat[p].lost_vp += 10;
                }
                if (n > 100)
                    n -= 10;
                else if (n > 50)
                    n -= 5;
                else
                    n--;
            }
        }
}

/* 1828:0E03 -- the last side standing scores the enemies' losses */
void combat_end()
{
    int pv, winner, total;

    winner = 0;
    total = 0;
    for (pv = 1; pv < 5; pv++)
        if (!g_combat[pv].active)
            total += g_combat[pv].lost_vp;
        else
            winner = pv;
    if (winner > 0)
        g_players[winner].battles += total;
}

/* 1828:0E5F -- enable the Withdraw buttons of human players still in
 * the fight, while at least two sides are left */
void combat_buttons()
{
    int dis2[5], u, p, n;

    n = 0;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            dis2[p] = 0;
            n++;
            if (!g_combat[p].ships[0] && !g_combat[p].ships[1] && !g_combat[p].ships[2]
                && !g_combat[p].ships[3] && !g_combat[p].ships[4]) {
                dis2[p] = 1;
                n--;
            } else if (g_combat[p].active == 2)
                dis2[p] = 1;
            else if (g_combat[p].active == 4)
                dis2[p] = 1;
            else if (g_players[p].level < 3)
                dis2[p] = 1;
        } else
            dis2[p] = 1;
    item_setflags(g_combatwin, 1, dis2[1] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 2, dis2[2] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 3, dis2[3] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 4, dis2[4] || n < 2 ? 0x2000 : 0x2100);
}

/* 1828:0FA3 -- the battle window: star name, the four sides in the
 * corners, the ship-type legend between them */
void combat_draw(star)
int star;
{
    int cx, w;
    RECT r;
    POINT bs;

    w = g_combatwin->view.right - g_combatwin->view.left;
    cx = (w - str_len(g_starnames[star])) / 2;
    gotoxy(cx, 0);
    sprintf(g_tmp, "%s", g_starnames[star]);
    win_puts(g_tmp);
    bs.x = 1;
    bs.y = 2;
    r.left = str_len("W ");
    r.top = 1;
    combat_side(1, &r, &bs);
    bs.x = g_combatwin->view.right - str_len("W ");
    bs.y = 2;
    r.left = w / 2 + 2;
    r.top = 1;
    combat_side(2, &r, &bs);
    bs.x = g_combatwin->view.right - str_len("W ");
    bs.y = 10;
    r.left = w / 2 + 2;
    r.top = 9;
    combat_side(3, &r, &bs);
    bs.x = 1;
    bs.y = 10;
    r.left = str_len("W ");
    r.top = 9;
    combat_side(4, &r, &bs);
    win_drawitems(g_combatwin);
}

/* 1828:1107 -- copy the survivors back; a side with nothing left drops
 * out (a planet falls back to its original owner) */
void combat_apply()
{
    int fls, p;

    for (p = 1; p < 5; p++) {
        fls = g_combat[p].fleet;
        if (g_combat[p].active == 1) {
            g_fleets[fls].ships[1] = g_combat[p].ships[0];
            g_fleets[fls].ships[2] = g_combat[p].ships[1];
            g_fleets[fls].ships[3] = g_combat[p].ships[2];
            g_fleets[fls].ships[4] = g_combat[p].ships[3];
            g_fleets[fls].ships[5] = g_combat[p].ships[4];
            if (g_fleets[fls].ships[1] < 1 && g_fleets[fls].ships[2] < 1
                && g_fleets[fls].ships[3] < 1 && g_fleets[fls].ships[4] < 1
                && g_fleets[fls].ships[5] < 1) {
                if (g_phase == 1)
                cse:
                    g_starfleet[g_fleets[fls].star][p] = 0;
                g_fleets[fls].owner = 0;
                g_combat[p].active = 0;
            }
        } else if (g_combat[p].active == 2) {
            g_planets[fls].pdbs = g_combat[p].ships[1] + g_combat[p].ships[2] + g_combat[p].ships[3];
            if (g_planets[fls].pdbs < 1) {
                g_planets[fls].pdbs = 0;
                if (!g_advanced)
                    g_planets[fls].owner = g_planets[fls].orig_owner;
                g_combat[p].active = 0;
            }
        } else if (g_combat[p].active == 4) {
            if (g_combat[p].ships[2] < 1) {
                g_combat[p].ships[2] = 0;
                g_combat[p].active = 0;
                g_planets[fls].owner = g_planets[fls].orig_owner;
            }
            g_planets[fls].armies = g_combat[p].ships[2];
        } else if (g_combat[p].active == 3) {
            if (g_combat[p].ships[2] < 1) {
                g_combat[p].ships[2] = 0;
                g_combat[p].active = 0;
            }
            g_fleets[fls].ships[1] = g_combat[p].ships[2];
        }
    }
}

/* 1828:12D5 -- one side's ships and losses, in rectangle r; the legend
 * at pt */
void combat_side(p, r, pt)
int p;
RECT *r;
POINT *pt;
{
    int x, u9, u8, u7, u6, u5, x2, u4, u3, u2, u1, y;

    if (!g_combat[p].active) {
        r->right = r->left + 12;
        r->bottom = r->top + 7;
        rect_clear(r);
    } else {
        x = r->left;
        y = r->top + 1;
        x2 = x + 6;
        gotoxy(x, y);
        win_puts("  OP");
        gotoxy(x2, y);
        win_puts(" KIA");
        y++;
        combat_num(x, y, g_combat[p].ships[0]);
        combat_num(x2, y, g_combat[p].lost[0]);
        y++;
        combat_num(x, y, g_combat[p].ships[1]);
        combat_num(x2, y, g_combat[p].lost[1]);
        y++;
        combat_num(x, y, g_combat[p].ships[2]);
        combat_num(x2, y, g_combat[p].lost[2]);
        y++;
        combat_num(x, y, g_combat[p].ships[3]);
        combat_num(x2, y, g_combat[p].lost[3]);
        y++;
        combat_num(x, y, g_combat[p].ships[4]);
        combat_num(x2, y, g_combat[p].lost[4]);
    }
    x = pt->x;
    y = pt->y + 1;
    gotoxy(x, y);
    win_puts("T");
    y++;
    gotoxy(x, y);
    win_puts("1");
    y++;
    gotoxy(x, y);
    win_puts("2");
    y++;
    gotoxy(x, y);
    win_puts("3");
    y++;
    gotoxy(x, y);
    win_puts("4");
}

/* 1828:1518 */
void combat_num(x, y, n)
int x, y, n;
{
    gotoxy(x, y);
    if (n) {
        sprintf(g_tmp, " %3d", n);
        win_puts(g_tmp);
    } else
        win_puts(" ...");
}

/* 1828:155B -- between rounds: Continue, or a Withdraw button */
void combat_wait()
{
    int u42, ev, u3, p, u2, u1, donev;

    donev = 0;
    win_getkey(g_combatwin, -1);
    while (!donev) {
        idle_hook();
        if (poll_event(&ev)) {
            ev = win_getkey(g_combatwin, ev);
            if (ev >= 0) {
                if (ev == 0)
                    donev = 1;
                else {
                    p = ev;
                    if (g_phase == 1) {
                        combat_close();
                        sfx_hook_033C();
                        combat_withdraw(p);
                        combat_open(1);
                    } else
                        combat_retreat(p);
                    combat_draw(g_fleets[g_combat[p].fleet].star);
                    combat_buttons();
                    win_getkey(g_combatwin, -1);
                }
            }
        }
    }
}

/* 1828:161E -- a human player withdraws ships: run the fleet window on
 * the battle star, then take the fleet left there back into the fight */
void combat_withdraw(p)
int p;
{
    g_cur_player = p;
    g_cur_star = g_fleets[g_combat[p].fleet].star;
    fleet_open();
    g_show_fleets = 1;
    map_draw(g_cur_player, 1);
    fleet_modal();
    g_cur_star = g_fleets[g_combat[p].fleet].star;
    fleets_gather();
cse:
    g_combat[p].fleet = g_starfleet[g_cur_star][g_cur_player];
    g_combat[p].ships[0] = g_fleets[g_combat[p].fleet].ships[1];
    g_combat[p].ships[1] = g_fleets[g_combat[p].fleet].ships[2];
    g_combat[p].ships[2] = g_fleets[g_combat[p].fleet].ships[3];
    g_combat[p].ships[3] = g_fleets[g_combat[p].fleet].ships[4];
    g_combat[p].ships[4] = g_fleets[g_combat[p].fleet].ships[5];
    combat_apply();
    g_show_fleets = 0;
    map_draw(0, 0);
}

/* 1828:171B -- run the game's event loop with the map menu disabled
 * until the fleet window is closed */
void fleet_modal()
{
    EVENT ev;
    WINDOW *w;
    int keys;

    item_setflags(g_mapwin, 0, 0x2000);
    item_setflags(g_mapwin, 2, 0x2000);
    item_setflags(g_mapwin, 3, 0x2000);
    item_setflags(g_mapwin, 4, 0x2000);
    while (g_fleetwin_open) {
        if (!(g_curwin->flags & 0x10))
            win_focus();
        if (ev_get(&ev))
            switch (ev.type) {
            case 1:
                win_current(&w);
                keys = ev.key;
                if (keys == 0x144 && g_page1_on)
                    page_toggle();
                else if (keys == 0x2d)
                    win_cycle();
                else if (keys == 0x153)
                    win_del(w);
                else if (keys <= 0x270 && keys >= 0x268)
                    cmd_key(keys - 0x12d);
                else if (w != g_winlist && (keys == 0x2b || keys == 0x3d)) {
                    if (w == g_mapwin || w == g_cmdbar)
                        buzz(1);
                    else
                        win_raise2(w);
                } else if (w->btnmode) {
                    if (keys == 0x1b) {
                        win_getkey(w, -1);
                        gotoxy(w->_30, w->_2e);
                    } else
                        btn_key(keys);
                } else if (keys == 0x152)
                    ins_key();
                else if ((w->flags & 8)
                         && (keys == 0x148 || keys == 0x150 || keys == 0x14b || keys == 0x14d
                             || keys == 8 || keys == 2 || keys == 4
                             || (keys == 6 | keys == 0x149) || keys == 0x151 || keys == 0x14f
                             || keys == 0x147))
                    arrow_key(keys);
                else if (w == g_winlist || w == g_mapwin) {
                    if (keys == 0x1b && w->items) {
                        *(long *)&w->_2e = *(long *)&w->row;
                        win_getkey(w, -1);
                    } else if (keys >= 0x13b && keys <= 0x143)
                        btn_key(keys);
                    else
                        key_other(keys);
                }
                break;
            case 2:
                mouse_event(&ev);
                break;
            }
        idle_hook();
    }
    item_setflags(g_mapwin, 0, 0x2100);
    item_setflags(g_mapwin, 2, 0x2100);
    item_setflags(g_mapwin, 3, 0x2100);
    item_setflags(g_mapwin, 4, 0x2100);
}

/* 1828:19D3 -- can a fleet at star attack an enemy planet there:
 * warships against any enemy planet, transports against an undefended one */
int planet_attackable(star)
int star;
{
    int pl2, p0, r;

    r = 0;
    for (p0 = 1; p0 < 5; p0++)
        if (g_starfleet[star][p0] > 0) {
            if (g_fleets[g_starfleet[star][p0]].ships[2] > 0
                || g_fleets[g_starfleet[star][p0]].ships[3] > 0
                || g_fleets[g_starfleet[star][p0]].ships[4] > 0
                || g_fleets[g_starfleet[star][p0]].ships[5] > 0) {
                for (pl2 = g_stars[star].first_planet;
                     pl2 < g_stars[star].first_planet + g_stars[star].nplanets; pl2++)
                    if (g_planets[pl2].owner > 0 && p0 != g_planets[pl2].owner)
                        r = 1;
            } else if (g_fleets[g_starfleet[star][p0]].ships[1] > 0)
                for (pl2 = g_stars[star].first_planet;
                     pl2 < g_stars[star].first_planet + g_stars[star].nplanets; pl2++)
                    if (g_planets[pl2].owner > 0 && g_planets[pl2].owner != p0
                        && g_planets[pl2].pdbs < 1)
                        r = 1;
        }
    return r;
}

/* 1828:1AF5 -- a fleet attacks planet pl: an undefended planet is
 * bombarded (each hit costs population, industry, environment or
 * troops), a defended one fights a Planet Attack battle first.
 * Returns nonzero when a computer player may go on to bombard. */
int planet_attack(fl, pl)
int fl, pl;
{
    int u32, k, u2, p, np, u1;

    if (g_planets[pl].pdbs < 1) {
        np = g_fleets[fl].ships[2] * 4 + g_fleets[fl].ships[3] * 6
           + g_fleets[fl].ships[4] * 10 + g_fleets[fl].ships[5] * 20;
        sfx_zap();
        while (np > 0) {
            if (np > 100)
                np -= 10;
            else if (np > 50)
                np -= 5;
            else
                np--;
            if (rnd(100) > 90) {
                g_players[g_fleets[fl].owner].destruct += 4;
                if (g_advanced) {
                    k = rnd(10);
                    k = (k - 1) / 3 + 1;
                }
                else
                    k = rnd(3);
                switch (k) {
                case 1:
                    g_planets[pl].industry--;
                    if (g_planets[pl].industry >= 0)
                        break;
                    g_planets[pl].industry = 0;
                case 2:
                    g_planets[pl].pop_cur--;
                    if (g_planets[pl].pop_cur < 1) {
                        g_players[g_fleets[fl].owner].destruct += g_planets[pl].industry * 4;
                        planet_kill(pl);
                    }
                    break;
                case 3:
                    g_planets[pl].planet_env--;
                    if (g_planets[pl].planet_env < 1) {
                        g_planets[pl].planet_env = 0;
                        g_players[g_fleets[fl].owner].destruct += g_planets[pl].pop_cur * 4
                                                                + g_planets[pl].industry * 4;
                        planet_kill(pl);
                    }
                    break;
                case 4:
                    g_planets[pl].armies--;
                    if (g_planets[pl].armies < 0) {
                        g_planets[pl].armies = 0;
                        g_planets[pl].owner = g_planets[pl].orig_owner;
                    }
                    break;
                }
            }
        }
        sys_refresh(g_fleets[fl].star);
    } else {
        for (p = 1; p < 5; p++) {
            g_combat[p].ships[0] = 0;
            g_combat[p].ships[1] = 0;
            g_combat[p].ships[2] = 0;
            g_combat[p].ships[3] = 0;
            g_combat[p].ships[4] = 0;
            g_combat[p].lost[0] = 0;
            g_combat[p].lost[1] = 0;
            g_combat[p].lost[2] = 0;
            g_combat[p].lost[3] = 0;
            g_combat[p].lost[4] = 0;
            g_combat[p].lost_vp = 0;
            g_combat[p].active = 0;
            g_combat[p].fleet = 0;
        }
        p = g_fleets[fl].owner;
        g_combat[p].ships[0] = g_fleets[fl].ships[1];
        g_combat[p].ships[1] = g_fleets[fl].ships[2];
        g_combat[p].ships[2] = g_fleets[fl].ships[3];
        g_combat[p].ships[3] = g_fleets[fl].ships[4];
        g_combat[p].ships[4] = g_fleets[fl].ships[5];
        g_combat[p].active = 1;
        g_combat[p].fleet = fl;
        p = g_planets[pl].owner;
        if (!g_players[p].tech_ship)
            g_combat[p].ships[1] = g_planets[pl].pdbs;
        else if (g_players[p].tech_ship == 1)
            g_combat[p].ships[2] = g_planets[pl].pdbs;
        else
            g_combat[p].ships[3] = g_planets[pl].pdbs;
        g_combat[p].active = 2;
        g_combat[p].fleet = pl;
        if (g_players[g_fleets[fl].owner].level == 3 || g_players[p].level == 3) {
            combat_open(2);
            combat_draw(g_planets[pl].star);
        }
        while (combat_more()) {
            combat_round();
            sfx_zap();
            if (g_combat_open) {
                combat_draw(g_planets[pl].star);
                combat_buttons();
                combat_apply();
                if (g_players[g_fleets[fl].owner].level == 3 || g_players[p].level == 3)
                    combat_wait();
            } else
                combat_apply();
        }
        if (g_combat_open)
            combat_close();
        if (g_planets[pl].pdbs < 1 && g_fleets[fl].owner != g_planets[pl].owner
            && (g_fleets[fl].ships[2] > 0 || g_fleets[fl].ships[3] > 0
                || g_fleets[fl].ships[4] > 0 || g_fleets[fl].ships[5] > 0)) {
            if (g_players[g_fleets[fl].owner].level < 3)
                return 1;
            bombard_ask(fl, pl);
        } else if (g_players[g_fleets[fl].owner].level < 3)
            return 0;
    }
}

/* 1828:1FA7 -- does the battle go on: two sides that can still fight */
int combat_more()
{
    int any, p, fl, sides0;

    sides0 = 0;
    any = 0;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            any++;
            fl = g_combat[p].fleet;
            if (g_combat[p].active == 1) {
                if (g_fleets[fl].ships[2] > 0 || g_fleets[fl].ships[3] > 0
                    || g_fleets[fl].ships[4] > 0 || g_fleets[fl].ships[5] > 0)
                    sides0++;
            } else if (g_combat[p].active == 2) {
                if (g_planets[fl].pdbs > 0)
                    sides0++;
            } else if (g_combat[p].active == 3)
                sides0++;
            else if (g_combat[p].active == 4)
                sides0++;
        }
    if (sides0 > 1)
        return 1;
    if (sides0 == 1 && any > 1)
        return 1;
    return 0;
}

/* 1828:2071 -- Withdraw in a planet attack or invasion: side p's whole
 * fleet leaves the battle as a new idle task force at the star */
void combat_retreat(p)
int p;
{
    int fl0, nf;

    fl0 = g_combat[p].fleet;
    nf = fleet_new(g_fleets[fl0].star, g_fleets[fl0].owner, 0, g_fleets[fl0].ships[1],
                   g_fleets[fl0].ships[2], g_fleets[fl0].ships[3], g_fleets[fl0].ships[4],
                   g_fleets[fl0].ships[5]);
    g_fleets[fl0].ships[1] = 0;
    g_fleets[fl0].ships[2] = 0;
    g_fleets[fl0].ships[3] = 0;
    g_fleets[fl0].ships[4] = 0;
    g_fleets[fl0].ships[5] = 0;
    g_fleets[fl0].owner = 0;
    g_combat[p].ships[0] = 0;
    g_combat[p].ships[1] = 0;
    g_combat[p].ships[2] = 0;
    g_combat[p].ships[3] = 0;
    g_combat[p].ships[4] = 0;
    g_combat[p].active = 0;
}

/* 1828:211F -- transports land troops on planet pl: an Invasion battle
 * against its troops, and the planet changes hands if any survive */
void invade(fl, pl)
int fl, pl;
{
    int u2, p, us;

    if (g_planets[pl].armies < 1) {
        ai_hit(g_fleets[fl].owner, g_planets[pl].owner, pl);
        g_planets[pl].armies = g_fleets[fl].ships[1];
        g_planets[pl].owner = g_fleets[fl].owner;
        sys_refresh(g_planets[pl].star);
        g_players[g_fleets[fl].owner].home = g_planets[pl].star;
        g_fleets[fl].owner = 0;
    } else {
        for (p = 1; p < 5; p++) {
            g_combat[p].ships[0] = 0;
            g_combat[p].ships[1] = 0;
            g_combat[p].ships[2] = 0;
            g_combat[p].ships[3] = 0;
            g_combat[p].ships[4] = 0;
            g_combat[p].lost[0] = 0;
            g_combat[p].lost[1] = 0;
            g_combat[p].lost[2] = 0;
            g_combat[p].lost[3] = 0;
            g_combat[p].lost[4] = 0;
            g_combat[p].lost_vp = 0;
            g_combat[p].active = 0;
            g_combat[p].fleet = 0;
        }
        p = g_fleets[fl].owner;
        g_combat[p].ships[2] = g_fleets[fl].ships[1];
        g_combat[p].active = 3;
        g_combat[p].fleet = fl;
        p = g_planets[pl].owner;
        g_combat[p].ships[2] = g_planets[pl].armies;
        g_combat[p].active = 4;
        g_combat[p].fleet = pl;
        sfx_steps2();
        if (g_players[g_fleets[fl].owner].level == 3 || g_players[p].level == 3) {
            combat_open(3);
            combat_draw(g_planets[pl].star);
        }
        while (combat_more()) {
            combat_round();
            sfx_zap();
            if (g_combat_open) {
                combat_draw(g_planets[pl].star);
                combat_buttons();
                combat_apply();
                if (g_players[g_fleets[fl].owner].level == 3 || g_players[p].level == 3)
                    combat_wait();
            } else
                combat_apply();
        }
        if (g_combat_open) {
            combat_wait();
            combat_close();
            sfx_hook_033C();
        }
        if (g_fleets[fl].ships[1] > 0) {
            ai_hit(g_fleets[fl].owner, g_planets[pl].owner, pl);
            g_planets[pl].armies = g_fleets[fl].ships[1];
            g_planets[pl].owner = g_fleets[fl].owner;
            g_players[g_fleets[fl].owner].home = g_planets[pl].star;
            g_fleets[fl].owner = 0;
        }
    }
}

/* 1828:23CD -- "Bombard Planet n": ask a human player, then bombard */
void bombard_ask(fl, pl)
int fl, pl;
{
    WINDOW win2, *w;
    char *msg;
    long end;

    sys_open(g_cur_star);
    msg = "Bombard Planet n";
    msg[15] = g_planets[pl].num + '0';
    w = win_create(&win2, 10, 10, 0, 0, 19, 2, 19, 2, 0, 31, 1, msg, 0, (WINDOW *)-1);
    item_add(w, 0, 0, "Bombard", 0x2100);
    item_add(w, 0, 1, "Cancel", 0x2100);
    if (!win_dialog(w, win_nop, 0)) {
        win_free(w);
        win_select(w = win_create(&win2, 10, 10, 0, 0, 19, 1, 19, 1, 0, g_attr_alert, 1, "", 0,
                                  (WINDOW *)-1));
        gotoxy(1, 0);
        win_puts(msg);
        win_show(w);
        planet_attack(fl, pl);
        end = bios_ticks() + 16;
        while (bios_ticks() < end)
            idle_hook();
        win_close(w);
    } else
        win_free(w);
}
