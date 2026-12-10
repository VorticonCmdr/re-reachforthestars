/*
 * sysrep.c -- star-system report window (code segment 030E)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x030EC-0x03C50.
 * One column per planet: number, class, owner (and original owner),
 * population, industry, environment, defence and current event. Planets
 * of a star where the player has nobody show only rounded figures.
 */

#include "rfts.h"

char *g_planet_class[] = { "Primary", "Sec", "Tert'ry", "Hostile" };

/* 030E:000C -- open (or refresh) the report for star */
void sys_open(star)
int star;
{
    WINDOW *afterv;
    int b, a, h;
    WINDOW *saved;
    int total_w, py, px;

    win_current(&saved);
    if (!g_syswin_open) {
        g_syscol[0] = str_len(" Planet ");
        g_syscol[1] = str_len(" 999/999") + g_syscol[0];
        g_syscol[2] = str_len(" 999/999") + g_syscol[1];
        total_w = g_syscol[3] = str_len(" 999/999") + g_syscol[2];
        h = 10;
        if (g_fleetwin_open)
            afterv = g_fleetwin;
        else
            afterv = (WINDOW *)-1;
        if ((g_card == 1 || g_card == 3) && !g_hires || g_fullmap_1page) {
            px = 0;
            py = 11;
        } else {
            px = 40;
            py = g_scr_rows - 13;
        }
        g_syswin = win_create(&g_syswin_s, px, py, 0, 0, total_w, h, total_w, h, 0, 31, 1,
                              g_starnames[star], 0, afterv);
        g_syswin_open = 1;
        sys_refresh(star);
        win_raise(g_syswin);
    } else
        sys_refresh(star);
    win_select(saved);
}

/* 030E:0137 -- redraw the report window, if open */
void sys_refresh(star)
int star;
{
    int wd;
    WINDOW *saved_w;
    int height;

    if (g_syswin_open) {
        win_current(&saved_w);
        win_select(g_syswin);
        height = g_syswin->view.bottom - g_syswin->view.top;
        wd = g_syswin->view.right - g_syswin->view.left;
        sys_draw(star, 0, 0, wd, height);
        win_select(saved_w);
    }
}

/* 030E:0199 -- draw the report for star into the area x, y, w, h */
void sys_draw(star, x, y, w, h)
int star, x, y, w, h;
{
    int col_end, rowi, row2, centre_x, pl_no, k, colxx, colw;
    RECT r;
    int right, fleet_in, own_planet, bottom;

    right = x + w;
    bottom = y + h;
    gotoxy(x, rowi = y);
    if (g_stars[star].nova == 1) {
        win_pad((col_end = (w - str_len("WARNING:    Unstable Star")) / 2) + x);
        win_puts("WARNING:    Unstable Star");
    } else if (g_stars[star].nova == 2) {
        win_pad((col_end = (w - str_len("Nova Remnant")) / 2) + x);
        win_puts("Nova Remnant");
    } else {
        sprintf(g_tmp, "Spectral Class : %s", g_specnames[g_starclass[star]]);
        win_puts(g_tmp);
    }
    win_pad(right);
    rect_set(&r, x, y + 2, right, bottom);
    if (g_stars[star].seen[g_cur_player] == 0) {
        rect_clear(&r);
        rowi = h / 2;
        centre_x = (w - str_len("UNEXPLORED")) / 2;
        gotoxy(centre_x + x, rowi + y);
        win_puts("UNEXPLORED");
    } else if (g_stars[star].nplanets == 0) {
        rect_clear(&r);
        rowi = h / 2;
        centre_x = (w - str_len("NO USEFUL PLANETS")) / 2;
        gotoxy(centre_x + x, rowi + y);
        win_puts("NO USEFUL PLANETS");
    } else {
        rowi += 2;
        gotoxy(x + 1, rowi++);
        win_puts("Planet");
        gotoxy(x + 1, rowi++);
        win_puts("Class");
        gotoxy(x + 1, rowi++);
        win_puts("Owner");
        gotoxy(x + 1, rowi++);
        win_puts("  Pop   ");
        gotoxy(x + 1, rowi++);
        win_puts("  Ind");
        gotoxy(x + 1, rowi++);
        win_puts("  Env");
        gotoxy(x + 1, rowi++);
        win_puts("  Def");
        player_at2(&fleet_in, &own_planet, g_cur_player, star);
        if (fleet_in || own_planet) {
            /* the player has a presence here: full figures */
            pl_no = g_stars[star].first_planet;
            k = 0;
            while (k < g_stars[star].nplanets) {
                row2 = y + 2;
                colxx = g_syscol[k] + x;
                col_end = g_syscol[k + 1] + x;
                colw = g_syscol[k + 1] - g_syscol[k];
                if (g_planets[pl_no].event)
                    ;
                gotoxy(colxx, row2++);
                sprintf(g_tmp, "# %1d", g_planets[pl_no].num);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                sprintf(g_tmp, "%s", g_planet_class[g_planets[pl_no].klass]);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                if (g_planets[pl_no].owner == 0)
                    win_puts("  */  *");
                else {
                    sprintf(g_tmp, "  %1d/", g_planets[pl_no].owner);
                    win_puts(g_tmp);
                    if (g_planets[pl_no].orig_owner == g_planets[pl_no].owner)
                        win_puts("  *");
                    else {
                        sprintf(g_tmp, " (%1d)", g_planets[pl_no].orig_owner);
                        win_puts(g_tmp);
                    }
                }
                win_pad(col_end);
                gotoxy(colxx, row2++);
                sprintf(g_tmp, "%3d/%3d", g_planets[pl_no].pop_cur, g_planets[pl_no].pop_max);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                sprintf(g_tmp, "%3d/%3d", g_planets[pl_no].industry, g_planets[pl_no].ind_max);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                sprintf(g_tmp, "%3d/%3d", g_planets[pl_no].soc_env, g_planets[pl_no].planet_env);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                if (g_advanced)
                    sprintf(g_tmp, "%3d/%3d", g_planets[pl_no].pdbs, g_planets[pl_no].armies);
                else
                    sprintf(g_tmp, "%3d", g_planets[pl_no].pdbs);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, row2++);
                if (g_planets[pl_no].event > 0)
                    switch (g_planets[pl_no].event) {
                    case 1:
                        win_puts("Riots");
                        break;
                    case 2:
                        win_puts("Rebels");
                        break;
                    case 3:
                        win_puts("Quakes");
                        break;
                    case 4:
                        win_puts("Pollut'n");
                        break;
                    case 5:
                        win_puts("Plague");
                        break;
                    }
                win_pad(col_end);
                pl_no++;
                k++;
            }
        } else {
            /* only scouted: rounded figures */
            pl_no = g_stars[star].first_planet;
            for (k = 0; k < g_stars[star].nplanets; pl_no++, k++) {
                colxx = g_syscol[k] + x;
                col_end = g_syscol[k + 1] + x;
                rowi = y + 2;
                gotoxy(colxx, rowi++);
                sprintf(g_tmp, "# %1d", g_planets[pl_no].num);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                sprintf(g_tmp, "%s", g_planet_class[g_planets[pl_no].klass]);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                win_puts("......");
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                sprintf(g_tmp, "%3d", g_planets[pl_no].pop_max / 5 * 5);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                sprintf(g_tmp, "%3d", g_planets[pl_no].ind_max / 5 * 5);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                sprintf(g_tmp, "%3d", g_planets[pl_no].planet_env / 5 * 5);
                win_puts(g_tmp);
                win_pad(col_end);
                gotoxy(colxx, rowi++);
                win_puts("......");
                win_pad(col_end);
            }
        }
        /* clear the area right of the last planet */
        rect_set(&r, g_syscol[k] + x, y + 2, right, bottom);
        rect_clear(&r);
    }
    if (g_phase == 5)
        sys_hilite(g_cur_planet);
}

/* 030E:0A1A -- close the report window */
void sys_close()
{
    if (g_syswin_open) {
        win_close(g_syswin);
        g_syswin_open = 0;
        win_select(g_winlist);
    }
}

/* 030E:0A4D -- mark planet's column in a report drawn at x, y */
void sys_mark(planet, x, y)
int planet, x, y;
{
    int k;
    RECT r;

    for (k = 0; k < g_stars[g_cur_star].nplanets; k++)
        if (g_stars[g_cur_star].first_planet + k == planet) {
            r.left = g_syscol[k] + x;
            r.top = y + 2;
            r.right = g_syscol[k + 1] + x;
            r.bottom = r.top + 8;
            rect_attr(&r, g_attr_mark);
        }
}

/* 030E:0ACA -- highlight planet's column in the report window */
void sys_hilite(planet)
int planet;
{
    int new_attr, k;
    WINDOW *prev;
    RECT r;

    if (g_syswin_open) {
        win_current(&prev);
        win_select(g_syswin);
        for (k = 0; k < g_stars[g_cur_star].nplanets; k++) {
            r.left = g_syscol[k];
            r.top = 2;
            r.right = g_syscol[k + 1];
            r.bottom = r.top + 8;
            rect_attr(&r, new_attr = g_stars[g_cur_star].first_planet + k == planet
                                    ? g_attr_emph : 31);
        }
        win_select(prev);
    }
}
