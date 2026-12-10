/*
 * colony.c -- colonise / invade dialog (code segment 03C5)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x03C51-0x043D9.
 * The dialog lists the planets of the current star with a number field
 * per planet: how many transports to land there. Transports at the star
 * are pooled and then handed out (colonise) or sent as invasion fleets.
 */

#include "rfts.h"

/* 03C5:0001 -- dialog header: planet numbers and row labels */
void colon_header()
{
    int spare2, i, star;

    star = g_cur_star;
    gotoxy(4, 0);
    win_puts(" Planet ID ");
    for (i = 0; i < g_stars[star].nplanets; i++) {
        gotoxy(i * 5 + 17, 0);
        sprintf(g_tmp, "# %1d", g_planets[g_stars[star].first_planet + i].num);
        win_puts(g_tmp);
    }
    gotoxy(4, 1);
    win_puts(" Maximum ");
    gotoxy(6, 2);
    win_puts(g_phase == 0 ? " Landing " : " Invading ");
}

/* 03C5:00DD -- dialog callback: recompute each planet's maximum from the
 * transports not yet assigned elsewhere */
int colon_update()
{
    int total, avail, i, planet;
    ITEM *it;

    it = g_colwin->items->next->next;
    total = 0;
    for (i = 0; i < g_stars[g_cur_star].nplanets; i++) {
        total += it->value;
        it = it->next;
    }
    it = g_colwin->items->next->next;
    for (i = 0; i < g_stars[g_cur_star].nplanets; i++) {
        planet = g_stars[g_cur_star].first_planet + i;
        avail = it->value - total + g_col_ships;
        if (g_phase == 0) {
            if (g_cur_player == g_planets[planet].owner || g_planets[planet].owner == 0) {
                if (g_planets[planet].owner == g_planets[planet].orig_owner
                    && avail > g_planets[planet].pop_max - g_planets[planet].pop_cur) {
                    avail = g_planets[planet].pop_max - g_planets[planet].pop_cur;
                    if (avail < 0)
                        avail = 0;
                }
            } else
                avail = 0;
        } else if (g_planets[planet].owner == g_cur_player || g_planets[planet].owner == 0
                   || g_planets[planet].pdbs > 0)
            avail = 0;
        if (avail > 50 && !g_advanced)
            avail = 50;
        it->max = avail;
        gotoxy(i * 5 + 17, 1);
        sprintf(g_tmp, "(%2d)", avail);
        win_puts(g_tmp);
        win_pad(i * 5 + 22);
        it = it->next;
    }
}

/* 03C5:0261 -- the dialog */
void colonise()
{
    int ordered[3], fl;
    register int n;
    int pl;
    ITEM *itx;
    char *title0;
    int landed;

    if ((g_card == 1 || g_card == 3) && !g_hires && g_syswin_open)
        win_raise2(g_syswin);
    if (g_phase == 0)
        title0 = "Colonise Planets";
    else
        title0 = "Invade Planets";
    n = g_stars[g_cur_star].nplanets * 5 + 17;
    if (n < 19)
        n = 19;
    win_select(g_colwin = win_create(&g_colwin_s, 0, 3, 0, 0, n, 4, n, 4, 0, 31, 1,
                                     title0, 0, (WINDOW *)-1));
    if (g_phase == 0)
        title0 = "Done";         /* never used: the button says "Done" */
    else
        title0 = "Invade";
    item_add(g_colwin, 1, 3, "Done", 0x2100);
    item_add(g_colwin, 6, 3, "Cancel", 0x2100);
    g_col_ships = 0;
    ordered[0] = 0;
    ordered[1] = 0;
    ordered[2] = 0;
    for (n = 1; n < 108; n++)
        if (g_fleets[n].owner == g_cur_player && g_fleets[n].star == g_cur_star) {
            if (g_fleets[n].state == 0)
                g_col_ships += g_fleets[n].ships[1];
            else if (g_fleets[n].dest == -1)
                ordered[0] += g_fleets[n].ships[1];
            else if (g_fleets[n].dest == -2)
                ordered[1] += g_fleets[n].ships[1];
            else if (g_fleets[n].dest == -3)
                ordered[2] += g_fleets[n].ships[1];
        }
    g_col_ships += ordered[0] + ordered[1] + ordered[2];
    for (n = 0; n < g_stars[g_cur_star].nplanets; n++)
        item_add(g_colwin, n * 5 + 17, 2, "", 0x4180, ordered[n], 0, 0);
    colon_header();
    colon_update();
    if (!win_dialog(g_colwin, colon_update, 0)) {
        /* pool all transports already ordered to a planet */
        for (n = 1; n < 108; n++)
            if (g_fleets[n].owner == g_cur_player && g_fleets[n].star == g_cur_star
                && g_fleets[n].state == 1 && g_fleets[n].dest <= -1
                && g_fleets[n].dest >= -3) {
                g_fleets[n].owner = 0;
                fleet_add(g_cur_star, g_cur_player, g_fleets[n].ships[0],
                    g_fleets[n].ships[1], g_fleets[n].ships[2], g_fleets[n].ships[3],
                    g_fleets[n].ships[4], g_fleets[n].ships[5], 0);
            }
        itx = g_colwin->items->next->next;
        landed = 0;
        for (n = 0; n < g_stars[g_cur_star].nplanets; n++) {
            if (itx->value > 0) {
                if (g_phase) {
                    pl = g_stars[g_cur_star].first_planet + n;
                    if (g_advanced) {
                        fl = fleet_new(g_cur_star, g_cur_player, 0, itx->value, 0, 0, 0, 0);
                        invade(fl, pl);
                    } else {
                        ai_hit(g_cur_player, g_planets[pl].owner, pl);
                        g_planets[pl].pdbs = itx->value;
                        g_planets[pl].owner = g_cur_player;
                        sys_refresh(g_cur_star);
                        g_players[g_cur_player].home = g_cur_star;
                    }
                } else {
                    fl = fleet_new(g_cur_star, g_cur_player, 0, itx->value, 0, 0, 0, 0);
                    g_fleets[fl].dest = -n - 1;
                    g_fleets[fl].state = 1;
                }
            }
            landed += itx->value;
            itx = itx->next;
        }
        /* take the landed transports out of the idle fleets */
        for (n = 1; n < 108 && landed; n++)
            if (g_fleets[n].owner == g_cur_player && g_fleets[n].star == g_cur_star
                && g_fleets[n].state == 0) {
                if (g_fleets[n].ships[1] <= landed) {
                    landed -= g_fleets[n].ships[1];
                    g_fleets[n].ships[1] = 0;
                    if (g_fleets[n].ships[0] == 0 && g_fleets[n].ships[2] == 0
                        && g_fleets[n].ships[3] == 0 && g_fleets[n].ships[4] == 0
                        && g_fleets[n].ships[5] == 0) {
                        g_fleets[n].owner = 0;
                        if (g_starfleet[g_cur_star][g_cur_player] == n)
                            g_starfleet[g_cur_star][g_cur_player] = 0;
                    }
                } else {
                    g_fleets[n].ships[1] -= landed;
                    landed = 0;
                }
            }
    }
    win_free(g_colwin);
    if ((g_card == 1 || g_card == 3) && !g_hires && g_fleetwin_open)
        win_raise2(g_fleetwin);
}

/* 03C5:06E9 -- open the invade dialog when the star has an enemy planet
 * without PDBs and the current player has an idle fleet with transports
 * there */
void colonise_check()
{
    register int i, flag;

    flag = 0;
    for (i = g_stars[g_cur_star].first_planet;
         i < g_stars[g_cur_star].first_planet + g_stars[g_cur_star].nplanets; i++)
        if (g_planets[i].owner > 0 && g_planets[i].owner != g_cur_player
            && g_planets[i].pdbs < 1)
            flag = 1;
    if (flag) {
        for (i = 1; i < 108; i++)
            if (g_fleets[i].owner == g_cur_player && g_fleets[i].star == g_cur_star
                && g_fleets[i].state == 0 && g_fleets[i].ships[1] > 0)
                flag = 0;
        if (!flag)
            colonise();
    }
}
