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
    int tf, p, star, drawn, human_in;
    long until_tick;

    for (star = 0; star < 54; star++) {
        drawn = 0;
        if (combat_check(star)) {
            map_goto(star, 0);
            drawn = 1;
            star_redraw(star, 0);
            sfx_high_ping();
            combat_scouts(star);
            until_tick = bios_ticks() + 16;
            while (bios_ticks() < until_tick)
                idle_hook();
            if (combat_check(star)) {
                g_phase = 1;
                human_in = 0;
                for (p = 1; p < 5; p++) {
                    tf = g_starfleet[star][p];
                    if (tf > 0) {
                        g_combat[p].ships[0] = g_fleets[tf].ships[1];
                        g_combat[p].ships[1] = g_fleets[tf].ships[2];
                        g_combat[p].ships[2] = g_fleets[tf].ships[3];
                        g_combat[p].ships[3] = g_fleets[tf].ships[4];
                        g_combat[p].ships[4] = g_fleets[tf].ships[5];
                        g_combat[p].lost[0] = 0;
                        g_combat[p].lost[1] = 0;
                        g_combat[p].lost[2] = 0;
                        g_combat[p].lost[3] = 0;
                        g_combat[p].lost[4] = 0;
                        g_combat[p].lost_vp = 0;
                        g_combat[p].active = 1;
                        g_combat[p].fleet = tf;
                        if (g_players[p].level == 3)
                            human_in = 1;
                    } else {
                        g_combat[p].active = 0;
                        g_combat[p].lost_vp = 0;
                    }
                }
                if (human_in) {
                    combat_open(1);
                    combat_draw(star);
                    hook_ready();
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
                    if (human_in) {
                        human_in = 0;
                        for (p = 1; p < 5; p++)
                            if (g_players[p].level == 3 && g_combat[p].active > 0)
                                human_in = 1;
                        if (!human_in) {
                            combat_close();
                            hook_back();
                        }
                    }
                }
                combat_end();
                combat_close();
                hook_back();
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
    int tf;
    register int star;
    int p;
    register int plp;
    int chosen;

    g_phase = 5;
    for (star = 0; star < 54; star++) {
        if (planet_attackable(star)) {
            g_cur_star = star;
            hook_ready();
            for (p = 1; p < 5; p++)
                if (g_starfleet[g_cur_star][p] > 0) {
                    tf = g_starfleet[g_cur_star][p];
                    if (g_fleets[tf].ships[1] + g_fleets[tf].ships[2] + g_fleets[tf].ships[3]
                        + g_fleets[tf].ships[4] + g_fleets[tf].ships[5] > 0)
                        g_cur_player = p;
                }
            map_goto(g_cur_star, 1);
            star_redraw(g_cur_star, 0);
            sfx_ping();
            if (g_players[g_cur_player].level == 3) {
                chosen = 0;
                tf = g_starfleet[g_cur_star][g_cur_player];
                for (plp = g_stars[g_cur_star].first_planet;
                     !chosen && plp < g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets;
                     plp++)
                    if (g_planets[plp].owner && g_planets[plp].owner != g_cur_player) {
                        chosen = 1;
                        g_fleets[tf].state = 1;
                        g_fleets[tf].dest = g_stars[g_cur_star].first_planet - plp - 1;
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
    int battle, fl, nfl, px, n_armed;

    n_armed = 0;
    nfl = 0;
    for (px = 1; px < 5; px++) {
        fl = g_starfleet[star][px];
        if (fl > 0) {
            nfl++;
            if (g_fleets[fl].ships[2] > 0 || g_fleets[fl].ships[3] > 0
                || g_fleets[fl].ships[4] > 0 || g_fleets[fl].ships[5] > 0)
                n_armed++;
        }
    }
    if (n_armed > 1 || n_armed == 1 && nfl > 1)
        battle = 1;
    else
        battle = 0;
    return battle;
}

/* 1828:04E8 -- scouts at a star with enemy warships are lost, but may
 * report the star explored first (computer players, one in four) */
void combat_scouts(star)
int star;
{
    int u2, p, enemy_p, others;

    for (p = 1; p < 5; p++)
        if (g_starfleet[star][p] > 0 && g_fleets[g_starfleet[star][p]].ships[0] > 0) {
            others = 0;
            for (enemy_p = 1; enemy_p < 5; enemy_p++)
                if (g_starfleet[star][enemy_p] > 0 && enemy_p != p
                    && (g_fleets[g_starfleet[star][enemy_p]].ships[2] > 0
                        || g_fleets[g_starfleet[star][enemy_p]].ships[3] > 0
                        || g_fleets[g_starfleet[star][enemy_p]].ships[4] > 0
                        || g_fleets[g_starfleet[star][enemy_p]].ships[5] > 0))
                    others = 1;
            if (others) {
                g_fleets[g_starfleet[star][p]].ships[0] = 0;
                if (g_players[p].level < 3 && g_players[p].level > 0 && rnd(4) == 1)
                    g_stars[star].seen[p] = 1;
                if (!g_fleets[g_starfleet[star][p]].ships[1]
                    && !g_fleets[g_starfleet[star][p]].ships[2]
                    && !g_fleets[g_starfleet[star][p]].ships[3]
                    && !g_fleets[g_starfleet[star][p]].ships[4]
                    && !g_fleets[g_starfleet[star][p]].ships[5]) {
                    g_fleets[g_starfleet[star][p]].owner = 0;
                    g_starfleet[star][p] = 0;
                }
            }
        }
}

/* 1828:064A -- open the battle window; kind 1 space combat, 2 planet
 * attack, 3 invasion */
void combat_open(kind)
int kind;
{
    int field, frame_rows, top, left, bottom_y, right_edge, frame_width, u5p, w10;
    char *title;
    int u4, u3, u2, u1, btn_len;

    ai_done();
    frame_rows = 19;
    hook_bold(1);
    w10 = str_len("W ");
    btn_len = str_len("  Withdraw 4  ");
    hook_bold(0);
    field = str_len(" 999 999 ");
    frame_width = (w10 + field) * 2;
    if (frame_width < btn_len * 2 + 2)
        frame_width = btn_len * 2 + 2;
    top = (g_scr_rows - frame_rows) / 2 - 1;
    left = (g_scr_cols - frame_width) / 2;
    bottom_y = top + frame_rows;
    right_edge = left + frame_width;
    if (kind == 1)
        title = "Space Combat";
    else if (kind == 2)
        title = "Planet Attack";
    else if (kind == 3)
        title = "Invasion";
    g_combatwin = win_create(&g_combatwin_s, left, top, 0, 0, frame_width, frame_rows, frame_width, frame_rows, 0, 0x1f, 1, title, 0, -1);
    win_select(g_combatwin);
    hook_style(9);
    hook_bold(1);
    item_add(g_combatwin, frame_width / 2 - 6, 0x12, "  Continue  ", 0x2100);
    item_add(g_combatwin, 1, 8, "Withdraw 1", 0x2000);
    item_add(g_combatwin, frame_width - 11, 8, "Withdraw 2", 0x2000);
    item_add(g_combatwin, frame_width - 11, 16, "Withdraw 3", 0x2000);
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
    int accuracy[5], power[5], i, n_sides, damage[5], star, p, qx, at_xeno, shots;

    n_sides = 0;
    at_xeno = 0;
    star = -1;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active == 1)
            star = g_fleets[g_combat[p].fleet].star;
    if (star > -1)
        for (i = 0; i < 2; i++)
            if (g_xeno[i].on && g_stars[star].x == g_xeno[i].y && g_stars[star].y == g_xeno[i].x)
                at_xeno = 1;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            n_sides++;
            power[p] = 0;
            damage[p] = 0;
            accuracy[p] = 60;
            g_combat[p].lost[0] = 0;
            g_combat[p].lost[1] = 0;
            g_combat[p].lost[2] = 0;
            g_combat[p].lost[3] = 0;
            g_combat[p].lost[4] = 0;
            if (g_combat[p].ships[1] > 0) {
                power[p] += g_combat[p].ships[1] * 4;
                accuracy[p] = 90;
            }
            if (g_combat[p].ships[2] > 0) {
                power[p] += g_combat[p].ships[2] * 6;
                accuracy[p] = 92;
            }
            if (g_combat[p].ships[3] > 0) {
                power[p] += g_combat[p].ships[3] * 10;
                accuracy[p] = 94;
            }
            if (g_combat[p].ships[4] > 0) {
                power[p] += g_combat[p].ships[4] * 20;
                accuracy[p] = 96;
            }
            if (at_xeno)
                power[p] *= 1.5;
        }
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0)
            for (qx = 1; qx < 5; qx++)
                if (g_combat[qx].active > 0 && qx != p)
                    damage[qx] += power[p] / (n_sides - 1);
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            shots = damage[p] / 5;
            if (shots < 1 && damage[p] > 0)
                shots = damage[p];
            while (shots > 0 && g_combat[p].ships[0] > 0) {
                if (accuracy[p] < rnd(100)) {
                    g_combat[p].ships[0]--;
                    g_combat[p].lost[0]++;
                    g_combat[p].lost_vp += 10;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            shots += damage[p] / 5;
            while (shots > 0 && g_combat[p].ships[1] > 0) {
                if (rnd(100) > 90) {
                    g_combat[p].ships[1]--;
                    g_combat[p].lost[1]++;
                    g_combat[p].lost_vp += 5;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            shots += damage[p] / 5;
            while (shots > 0 && g_combat[p].ships[2] > 0) {
                if (rnd(100) > 92) {
                    g_combat[p].ships[2]--;
                    g_combat[p].lost[2]++;
                    g_combat[p].lost_vp += 8;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            shots += damage[p] / 5;
            while (shots > 0 && g_combat[p].ships[3] > 0) {
                if (rnd(100) > 94) {
                    g_combat[p].ships[3]--;
                    g_combat[p].lost[3]++;
                    g_combat[p].lost_vp += 12;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            shots += damage[p] / 5;
            while (shots > 0 && g_combat[p].ships[4] > 0) {
                if (rnd(100) > 96) {
                    g_combat[p].ships[4]--;
                    g_combat[p].lost[4]++;
                    g_combat[p].lost_vp += 20;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            while (shots > 0 && g_combat[p].ships[3] > 0) {
                if (rnd(100) > 94) {
                    g_combat[p].ships[3]--;
                    g_combat[p].lost[3]++;
                    g_combat[p].lost_vp += 12;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            while (shots > 0 && g_combat[p].ships[2] > 0) {
                if (rnd(100) > 92) {
                    g_combat[p].ships[2]--;
                    g_combat[p].lost[2]++;
                    g_combat[p].lost_vp += 8;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            while (shots > 0 && g_combat[p].ships[1] > 0) {
                if (rnd(100) > 90) {
                    g_combat[p].ships[1]--;
                    g_combat[p].lost[1]++;
                    g_combat[p].lost_vp += 5;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
            }
            while (shots > 0 && g_combat[p].ships[0] > 0) {
                if (accuracy[p] < rnd(100)) {
                    g_combat[p].ships[0]--;
                    g_combat[p].lost[0]++;
                    g_combat[p].lost_vp += 10;
                }
                if (shots > 100)
                    shots -= 10;
                else if (shots > 50)
                    shots -= 5;
                else
                    shots--;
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
    int off[5], u, p, n;

    n = 0;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            off[p] = 0;
            n++;
            if (!g_combat[p].ships[0] && !g_combat[p].ships[1] && !g_combat[p].ships[2]
                && !g_combat[p].ships[3] && !g_combat[p].ships[4]) {
                off[p] = 1;
                n--;
            } else if (g_combat[p].active == 2)
                off[p] = 1;
            else if (g_combat[p].active == 4)
                off[p] = 1;
            else if (g_players[p].level < 3)
                off[p] = 1;
        } else
            off[p] = 1;
    item_setflags(g_combatwin, 1, off[1] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 2, off[2] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 3, off[3] || n < 2 ? 0x2000 : 0x2100);
    item_setflags(g_combatwin, 4, off[4] || n < 2 ? 0x2000 : 0x2100);
}

/* 1828:0FA3 -- the battle window: star name, the four sides in the
 * corners, the ship-type legend between them */
void combat_draw(star)
int star;
{
    int name_x, width;
    RECT r;
    POINT key_pt;

    width = g_combatwin->view.right - g_combatwin->view.left;
    name_x = (width - str_len(g_starnames[star])) / 2;
    gotoxy(name_x, 0);
    sprintf(g_tmp, "%s", g_starnames[star]);
    win_puts(g_tmp);
    key_pt.x = 1;
    key_pt.y = 2;
    r.left = str_len("W ");
    r.top = 1;
    combat_side(1, &r, &key_pt);
    key_pt.x = g_combatwin->view.right - str_len("W ");
    key_pt.y = 2;
    r.left = width / 2 + 2;
    r.top = 1;
    combat_side(2, &r, &key_pt);
    key_pt.x = g_combatwin->view.right - str_len("W ");
    key_pt.y = 10;
    r.left = width / 2 + 2;
    r.top = 9;
    combat_side(3, &r, &key_pt);
    key_pt.x = 1;
    key_pt.y = 10;
    r.left = str_len("W ");
    r.top = 9;
    combat_side(4, &r, &key_pt);
    win_drawitems(g_combatwin);
}

/* 1828:1107 -- copy the survivors back; a side with nothing left drops
 * out (a planet falls back to its original owner) */
void combat_apply()
{
    int unit, p;

    for (p = 1; p < 5; p++) {
        unit = g_combat[p].fleet;
        if (g_combat[p].active == 1) {
            g_fleets[unit].ships[1] = g_combat[p].ships[0];
            g_fleets[unit].ships[2] = g_combat[p].ships[1];
            g_fleets[unit].ships[3] = g_combat[p].ships[2];
            g_fleets[unit].ships[4] = g_combat[p].ships[3];
            g_fleets[unit].ships[5] = g_combat[p].ships[4];
            if (g_fleets[unit].ships[1] < 1 && g_fleets[unit].ships[2] < 1
                && g_fleets[unit].ships[3] < 1 && g_fleets[unit].ships[4] < 1
                && g_fleets[unit].ships[5] < 1) {
                if (g_phase == 1)
                cse:
                    g_starfleet[g_fleets[unit].star][p] = 0;
                g_fleets[unit].owner = 0;
                g_combat[p].active = 0;
            }
        } else if (g_combat[p].active == 2) {
            g_planets[unit].pdbs = g_combat[p].ships[1] + g_combat[p].ships[2] + g_combat[p].ships[3];
            if (g_planets[unit].pdbs < 1) {
                g_planets[unit].pdbs = 0;
                if (!g_advanced)
                    g_planets[unit].owner = g_planets[unit].orig_owner;
                g_combat[p].active = 0;
            }
        } else if (g_combat[p].active == 4) {
            if (g_combat[p].ships[2] < 1) {
                g_combat[p].ships[2] = 0;
                g_combat[p].active = 0;
                g_planets[unit].owner = g_planets[unit].orig_owner;
            }
            g_planets[unit].armies = g_combat[p].ships[2];
        } else if (g_combat[p].active == 3) {
            if (g_combat[p].ships[2] < 1) {
                g_combat[p].ships[2] = 0;
                g_combat[p].active = 0;
            }
            g_fleets[unit].ships[1] = g_combat[p].ships[2];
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
    int x, u9, u8, u7, u6, u5, lost_x, u4, u3, u2, u1, y;

    if (!g_combat[p].active) {
        r->right = r->left + 12;
        r->bottom = r->top + 7;
        rect_clear(r);
    } else {
        x = r->left;
        y = r->top + 1;
        lost_x = x + 6;
        gotoxy(x, y);
        win_puts("  OP");
        gotoxy(lost_x, y);
        win_puts(" KIA");
        y++;
        combat_num(x, y, g_combat[p].ships[0]);
        combat_num(lost_x, y, g_combat[p].lost[0]);
        y++;
        combat_num(x, y, g_combat[p].ships[1]);
        combat_num(lost_x, y, g_combat[p].lost[1]);
        y++;
        combat_num(x, y, g_combat[p].ships[2]);
        combat_num(lost_x, y, g_combat[p].lost[2]);
        y++;
        combat_num(x, y, g_combat[p].ships[3]);
        combat_num(lost_x, y, g_combat[p].lost[3]);
        y++;
        combat_num(x, y, g_combat[p].ships[4]);
        combat_num(lost_x, y, g_combat[p].lost[4]);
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
    int u42, btn, u3, p, u2, u1, quit;

    quit = 0;
    win_getkey(g_combatwin, -1);
    while (!quit) {
        idle_hook();
        if (poll_event(&btn)) {
            btn = win_getkey(g_combatwin, btn);
            if (btn >= 0) {
                if (btn == 0)
                    quit = 1;
                else {
                    p = btn;
                    if (g_phase == 1) {
                        combat_close();
                        hook_back();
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
    WINDOW *win;
    int keycode;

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
                win_current(&win);
                keycode = ev.key;
                if (keycode == 0x144 && g_page1_on)
                    page_toggle();
                else if (keycode == 0x2d)
                    win_cycle();
                else if (keycode == 0x153)
                    win_del(win);
                else if (keycode <= 0x270 && keycode >= 0x268)
                    cmd_key(keycode - 0x12d);
                else if (win != g_winlist && (keycode == 0x2b || keycode == 0x3d)) {
                    if (win == g_mapwin || win == g_cmdbar)
                        buzz(1);
                    else
                        win_raise2(win);
                } else if (win->btnmode) {
                    if (keycode == 0x1b) {
                        win_getkey(win, -1);
                        gotoxy(win->_30, win->_2e);
                    } else
                        btn_key(keycode);
                } else if (keycode == 0x152)
                    ins_key();
                else if ((win->flags & 8)
                         && (keycode == 0x148 || keycode == 0x150 || keycode == 0x14b || keycode == 0x14d
                             || keycode == 8 || keycode == 2 || keycode == 4
                             || (keycode == 6 | keycode == 0x149) || keycode == 0x151 || keycode == 0x14f
                             || keycode == 0x147))
                    arrow_key(keycode);
                else if (win == g_winlist || win == g_mapwin) {
                    if (keycode == 0x1b && win->items) {
                        *(long *)&win->_2e = *(long *)&win->row;
                        win_getkey(win, -1);
                    } else if (keycode >= 0x13b && keycode <= 0x143)
                        btn_key(keycode);
                    else
                        key_other(keycode);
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
    int planet, p, found;

    found = 0;
    for (p = 1; p < 5; p++)
        if (g_starfleet[star][p] > 0) {
            if (g_fleets[g_starfleet[star][p]].ships[2] > 0
                || g_fleets[g_starfleet[star][p]].ships[3] > 0
                || g_fleets[g_starfleet[star][p]].ships[4] > 0
                || g_fleets[g_starfleet[star][p]].ships[5] > 0) {
                for (planet = g_stars[star].first_planet;
                     planet < g_stars[star].first_planet + g_stars[star].nplanets; planet++)
                    if (g_planets[planet].owner > 0 && p != g_planets[planet].owner)
                        found = 1;
            } else if (g_fleets[g_starfleet[star][p]].ships[1] > 0)
                for (planet = g_stars[star].first_planet;
                     planet < g_stars[star].first_planet + g_stars[star].nplanets; planet++)
                    if (g_planets[planet].owner > 0 && g_planets[planet].owner != p
                        && g_planets[planet].pdbs < 1)
                        found = 1;
        }
    return found;
}

/* 1828:1AF5 -- a fleet attacks planet pl: an undefended planet is
 * bombarded (each hit costs population, industry, environment or
 * troops), a defended one fights a Planet Attack battle first.
 * Returns nonzero when a computer player may go on to bombard. */
int planet_attack(fl, pl)
int fl, pl;
{
    int u32, target, u2, p, damage, u1;

    if (g_planets[pl].pdbs < 1) {
        damage = g_fleets[fl].ships[2] * 4 + g_fleets[fl].ships[3] * 6
           + g_fleets[fl].ships[4] * 10 + g_fleets[fl].ships[5] * 20;
        sfx_zap();
        while (damage > 0) {
            if (damage > 100)
                damage -= 10;
            else if (damage > 50)
                damage -= 5;
            else
                damage--;
            if (rnd(100) > 90) {
                g_players[g_fleets[fl].owner].destruct += 4;
                if (g_advanced) {
                    target = rnd(10);
                    target = (target - 1) / 3 + 1;
                }
                else
                    target = rnd(3);
                switch (target) {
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
    int any, p, fl, n_armed;

    n_armed = 0;
    any = 0;
    for (p = 1; p < 5; p++)
        if (g_combat[p].active > 0) {
            any++;
            fl = g_combat[p].fleet;
            if (g_combat[p].active == 1) {
                if (g_fleets[fl].ships[2] > 0 || g_fleets[fl].ships[3] > 0
                    || g_fleets[fl].ships[4] > 0 || g_fleets[fl].ships[5] > 0)
                    n_armed++;
            } else if (g_combat[p].active == 2) {
                if (g_planets[fl].pdbs > 0)
                    n_armed++;
            } else if (g_combat[p].active == 3)
                n_armed++;
            else if (g_combat[p].active == 4)
                n_armed++;
        }
    if (n_armed > 1)
        return 1;
    if (n_armed == 1 && any > 1)
        return 1;
    return 0;
}

/* 1828:2071 -- Withdraw in a planet attack or invasion: side p's whole
 * fleet leaves the battle as a new idle task force at the star */
void combat_retreat(p)
int p;
{
    int old_fl, newfl;

    old_fl = g_combat[p].fleet;
    newfl = fleet_new(g_fleets[old_fl].star, g_fleets[old_fl].owner, 0, g_fleets[old_fl].ships[1],
                   g_fleets[old_fl].ships[2], g_fleets[old_fl].ships[3], g_fleets[old_fl].ships[4],
                   g_fleets[old_fl].ships[5]);
    g_fleets[old_fl].ships[1] = 0;
    g_fleets[old_fl].ships[2] = 0;
    g_fleets[old_fl].ships[3] = 0;
    g_fleets[old_fl].ships[4] = 0;
    g_fleets[old_fl].ships[5] = 0;
    g_fleets[old_fl].owner = 0;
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
            hook_back();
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
    WINDOW win_buf, *w;
    char *msg;
    long end;

    sys_open(g_cur_star);
    msg = "Bombard Planet n";
    msg[15] = g_planets[pl].num + '0';
    w = win_create(&win_buf, 10, 10, 0, 0, 19, 2, 19, 2, 0, 31, 1, msg, 0, (WINDOW *)-1);
    item_add(w, 0, 0, "Bombard", 0x2100);
    item_add(w, 0, 1, "Cancel", 0x2100);
    if (!win_dialog(w, win_nop, 0)) {
        win_free(w);
        win_select(w = win_create(&win_buf, 10, 10, 0, 0, 19, 1, 19, 1, 0, g_attr_alert, 1, "", 0,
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
