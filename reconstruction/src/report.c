/*
 * report.c -- report windows and the full map (code segment 1A7C)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x1A7C9-0x1BFD6:
 * the Victory Points table, the Exploration Report, the Task Report,
 * the Full Map window and the map cursor keys.
 */

#include "rfts.h"

/* 1A7C:0009 -- centre a w x h window on the current display page */
void win_center(px, py, ppage, w, h)
int *px, *py, *ppage, w, h;
{
    if (g_page) {
        *ppage = 1;
        *px = (g_scr.right - w - g_scr.left - 2) / 2;
        *py = (g_scr.bottom - h - g_scr.top - 2) / 2;
    } else {
        *ppage = 0;
        *px = (g_scr_cols - w - g_5B58 - 2) / 2;
        *py = (g_scr_rows - h - g_5B56 - 2) / 2;
    }
}

/* 1A7C:007D -- on two-page displays, switch to page 1 and show the turn */
void status_turn()
{
    int a;

    if ((g_card == 1 || g_card == 3) && (!g_2AAC || g_583E)) {
        if (!g_2E54 && g_2F0C->shown) {
            g_2F0C->shown = 0;
            win_unlink(g_2F0C);
            f_0F96_253A();
        }
        page_lists(1);
        page_set(1);
        g_31EC = 1;
        win_select(g_cmdbar);
        gotoxy(0x42, g_scr_rows - 1);
        a = g_cmdbar->attr;
        g_cmdbar->attr = 15;
        sprintf(g_tmp, "Turn %3d", g_587E);
        win_puts(g_tmp);
        g_cmdbar->attr = a;
    }
}

/* 1A7C:0149 -- back to page 0 once only the command bar is left */
void pages_restore()
{
    if (g_winlist == g_cmdbar || g_winlist == g_2F0C && g_winlist->next == g_cmdbar) {
        if (!g_2F0C->shown) {
            page_lists(0);
            page_set(0);
            g_curwin = g_winlist;
        }
        g_31EC = 0;
    }
}

/* 1A7C:01A1 */
void optwin_close()
{
    if (g_optwin_open && ((g_optwin->flags & 7) == 1) == g_page) {
        win_unlink(g_optwin);
        g_optwin_open = 0;
        pages_restore();
    }
}

/* 1A7C:01E7 */
void win2D74_close()
{
    if (g_2D74_open && ((g_2D74->flags & 7) == 1) == g_page) {
        win_unlink(g_2D74);
        g_2D74_open = 0;
        pages_restore();
    }
}

/* 1A7C:022D */
void win2D94_close()
{
    if (g_2D94_open && ((g_2D94->flags & 7) == 1) == g_page) {
        win_unlink(g_2D94);
        g_2D94_open = 0;
        pages_restore();
    }
}

/* 1A7C:0273 -- open (or raise) the Victory Points window */
void vp_open()
{
    int pg, pxs, py0, h, ws;

    if (g_vp_open)
        f_0000_1099(g_vpwin);
    else {
        h = 15;
        ws = str_len(" 9999999 9999999 9999999 9999999 9999999") + str_len(g_names[1]);
        status_turn();
        win_center(&pxs, &py0, &pg, ws, h);
        g_vpwin = win_create(&g_vpwin_s, pxs, py0 + 2, 0, 0, ws, h, ws, h, 0, 0x1f, 1,
                             "Victory Points", pg, -1);
        g_vp_open = 1;
    }
    win_select(g_vpwin);
    vp_draw();
}

/* 1A7C:0331 -- players ranked by victory points; the weights are shown
 * only for the current player unless g_vp_weighted */
void vp_draw()
{
    int wscore[5], yx, wsum, xx, scorev[5], ip, colw, p2, x0s, k, order[5], sum, ts;

    x0s = str_len(g_names[1]) + 1;
    colw = str_len("9999999 ");
    for (ip = 1; ip < 5; ip++) {
        order[ip] = 0;
        scorev[ip] = 0;
        wscore[ip] = 0;
    }
    for (p2 = 4; p2 > 0; p2--) {
        sum = g_players[p2].develop + g_players[p2].battles
            + g_players[p2].conquest + g_players[p2].destruct;
        wsum = (int)g_players[p2].w_dev * g_players[p2].develop / 2
             + (int)g_players[p2].w_bat * g_players[p2].battles / 2
             + (int)g_players[p2].w_con * g_players[p2].conquest / 2
             + (int)g_players[p2].w_des * g_players[p2].destruct / 2;
        for (ip = 1; ip < 5 && sum > -1; ip++)
            if (scorev[ip] <= sum && !g_vp_weighted || wscore[ip] <= wsum && g_vp_weighted) {
                for (k = 4; k > ip; k--) {
                    order[k] = order[k - 1];
                    scorev[k] = scorev[k - 1];
                    wscore[k] = wscore[k - 1];
                }
                order[ip] = p2;
                scorev[ip] = sum;
                wscore[ip] = wsum;
                sum = -1;
            }
    }
    sfx_hook_032E(1);
    yx = 0;
    xx = 3;
    gotoxy(xx, yx);
    win_puts("Player");
    xx = x0s;
    gotoxy(xx, yx);
    win_puts("Develop");
    xx += colw;
    gotoxy(xx, yx);
    win_puts("Battles");
    xx += colw;
    gotoxy(xx, yx);
    win_puts("Conq'st");
    xx += colw;
    gotoxy(xx, yx);
    win_puts("Destr'n");
    xx += colw;
    gotoxy(xx, yx);
    win_puts("Total");
    for (ip = 1; ip < 5; ip++) {
        p2 = order[ip];
        yx = ip * 3 - 1;
        xx = 1;
        gotoxy(xx, yx);
        sprintf(g_tmp, "%s", g_names[p2]);
        win_puts(g_tmp);
        xx = x0s;
        gotoxy(xx, yx);
        sprintf(g_tmp, "%6d", g_players[p2].develop);
        win_puts(g_tmp);
        xx += colw;
        gotoxy(xx, yx);
        sprintf(g_tmp, "%6d", g_players[p2].battles);
        win_puts(g_tmp);
        xx += colw;
        gotoxy(xx, yx);
        sprintf(g_tmp, "%6d", g_players[p2].conquest);
        win_puts(g_tmp);
        xx += colw;
        gotoxy(xx, yx);
        sprintf(g_tmp, "%6d", g_players[p2].destruct);
        win_puts(g_tmp);
        xx += colw;
        gotoxy(xx, yx);
        if (g_vp_weighted)
            win_puts("      ");
        else {
            sprintf(g_tmp, "%6d", scorev[ip]);
            win_puts(g_tmp);
        }
        if (p2 == g_cur_player || g_vp_weighted) {
            xx = x0s;
            yx++;
            g_vpwin->attr = 0x17;
            gotoxy(xx, yx);
            ts = g_players[p2].w_dev;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xx += colw;
            gotoxy(xx, yx);
            ts = g_players[p2].w_bat;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xx += colw;
            gotoxy(xx, yx);
            ts = g_players[p2].w_con;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xx += colw;
            gotoxy(xx, yx);
            ts = g_players[p2].w_des;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            g_vpwin->attr = 0x1f;
            xx += colw;
            gotoxy(xx, yx);
            sprintf(g_tmp, "%6d", wscore[ip]);
            win_puts(g_tmp);
        }
    }
    win_raise(g_vpwin);
}

/* 1A7C:087A */
void vp_close()
{
    if (g_vp_open && ((g_vpwin->flags & 7) == 1) == g_page) {
        win_close(g_vpwin);
        g_vp_open = 0;
        pages_restore();
    }
}

/* 1A7C:08C0 -- open the Exploration Report */
void exp_open()
{
    int pg, pxs, py0, h, s, ws, lasts, n;

    h = 19;
    ws = str_len("Rastaban Second'y (9) 999 999 999 ") + 3;
    status_turn();
    win_center(&pxs, &py0, &pg, ws, h);
    g_expwin = win_create(&g_expwin_s, pxs, py0, 0, 0, ws, h, ws, h, 11, 0x1f, 1,
                          "Exploration Report", pg + 8, -1);
    g_exp_open = 1;
    win_select(g_expwin);
    n = 16;
    for (s = 53; s >= 0 && n > 0; s--) {
        if (!g_stars[s].seen[g_cur_player] || !g_stars[s].nplanets)
            n--;
        else
            n -= g_stars[s].nplanets;
        if (n > 0)
            lasts = s;
    }
    g_exp_last = lasts;
    g_exp_top = 0;
    exp_draw();
    win_raise(g_expwin);
}

/* 1A7C:09C4 */
void exp_close()
{
    if (g_exp_open && ((g_expwin->flags & 7) == 1) == g_page) {
        win_close(g_expwin);
        g_exp_open = 0;
        pages_restore();
    }
}

/* 1A7C:0A0A -- one page of the Exploration Report, from g_exp_top */
void exp_draw()
{
    int up, xx, c4, c1p, c5w;
    register int row0;
    int cnt, c3x, pl2, wcols0, c6_c;
    register int st2;
    int av, c2, bs;
    RECT r;

    c1p = str_len("Rastaban ") + 3;
    c2 = str_len("Second'y ") + c1p;
    c3x = str_len("(9) ") + c2;
    c4 = str_len("999 ") + c3x;
    c5w = str_len("999 ") + c4;
    c6_c = str_len("999 ") + c5w;
    wcols0 = g_expwin->view.right;
    sfx_hook_032E(1);
    row0 = 1;
    gotoxy(3, row0);
    win_puts(" Star");
    gotoxy(c1p, row0);
    win_puts("Planet");
    gotoxy(c3x, row0);
    win_puts("Pop");
    gotoxy(c4, row0);
    win_puts("Ind");
    gotoxy(c5w, row0);
    win_puts("Soc");
    sfx_hook_032E(0);
    gotoxy(0, row0);
    sfx_hook_0320(c6_c, row0);
    row0++;
    st2 = g_exp_top;
    do {
        gotoxy(0, row0);
        sprintf(g_tmp, "%02d ", st2);
        win_puts(g_tmp);
        sprintf(g_tmp, "%s", g_starnames[st2]);
        win_puts(g_tmp);
        win_pad(c1p);
        if (!g_stars[st2].seen[g_cur_player]) {
            win_puts("Unexplored");
            win_pad(wcols0);
            row0++;
        } else if (g_stars[st2].nplanets < 1) {
            win_puts("No Habitable Planets");
            win_pad(wcols0);
            row0++;
        } else {
            xx = c1p;
            f_0000_2347(&av, &bs, g_cur_player, st2);
            for (pl2 = g_stars[st2].first_planet;
                 pl2 < g_stars[st2].first_planet + g_stars[st2].nplanets;
                 xx = 0, ++row0, pl2++) {
                gotoxy(xx, row0);
                win_pad(c1p);
                sprintf(g_tmp, "%s", g_planet_class[g_planets[pl2].klass]);
                win_puts(g_tmp);
                win_pad(c2);
                if (av || bs) {
                    if (g_planets[pl2].owner > 0) {
                        sprintf(g_tmp, "(%1d)", g_planets[pl2].owner);
                        win_puts(g_tmp);
                    } else
                        win_puts("(*)");
                }
                win_pad(c3x);
                sprintf(g_tmp, "%3d ", g_planets[pl2]._0a);
                win_puts(g_tmp);
                win_pad(c4);
                sprintf(g_tmp, "%3d ", g_planets[pl2]._0e);
                win_puts(g_tmp);
                win_pad(c5w);
                sprintf(g_tmp, "%3d ", g_planets[pl2]._14 / 5 * 5);
                win_puts(g_tmp);
                win_pad(wcols0);
            }
        }
        st2++;
        if (!g_stars[st2].seen[g_cur_player] || g_stars[st2].nplanets < 1)
            cnt = 1;
        else
            cnt = g_stars[st2].nplanets;
    } while (cnt + row0 <= 19 && st2 < 54);
    g_exp_next = st2;
    rect_set(&r, 0, row0, g_expwin->view.right, g_expwin->view.bottom);
    rect_clear(&r);
}

/* 1A7C:0DEA -- scroll the Exploration Report */
void exp_key(key)
int key;
{
    register int n;
    int old;
    register int s2;

    old = g_exp_top;
    switch (key) {
    case 0x148:
        if (g_exp_top > 0)
            g_exp_top--;
        break;
    case 0x150:
        if (g_exp_top < g_exp_last)
            g_exp_top++;
        break;
    case 8:
    case 0x149:
        n = 16;
        s2 = g_exp_top;
        while (--s2 >= 0 && n > 0) {
            if (!g_stars[s2].seen[g_cur_player] || g_stars[s2].nplanets < 1)
                n--;
            else
                n -= g_stars[s2].nplanets;
            if (n < 1 || s2 == 0)
                g_exp_top = s2;
        }
        break;
    case 2:
    case 0x151:
        g_exp_top = g_exp_next <= g_exp_last ? g_exp_next : g_exp_last;
        break;
    case 0x147:
        g_exp_top = 0;
        break;
    case 0x14f:
        g_exp_top = g_exp_last;
        break;
    }
    if (old != g_exp_top)
        exp_draw();
}

/* 1A7C:0EDB -- open the Task Report */
void task_open()
{
    int pg, pxs, py0, h;

    h = 14;
    status_turn();
    win_center(&pxs, &py0, &pg, 0x34, h);
    g_taskwin = win_create(&g_taskwin_s, pxs, py0 - 2, 0, 0, 0x34, h, 0x34, h, 11, 0x1f, 1,
                           "Task Report", pg + 8, -1);
    g_task_open = 1;
    win_select(g_taskwin);
    gotoxy(0, 0);
    win_puts("Location  Dest      ETA Hex Trn Mk1 Mk2 Mk3 Mk4");
    if (!g_5162)
        win_puts(" Sct");
    g_2DA8 = -1;
    task_draw();
    win_raise(g_taskwin);
}

/* 1A7C:0FA0 */
void task_close()
{
    if (g_task_open && ((g_taskwin->flags & 7) == 1) == g_page) {
        g_task_open = 0;
        win_close(g_taskwin);
        pages_restore();
    }
}

/* 1A7C:0FE6 -- move the Task Report selection */
void task_key(key)
int key;
{
    register int f;
    register int n;
    int sel2, dir;

    if (g_2DA8 >= 0) {
        switch (key) {
        case 0x148:
            n = -1;
            break;
        case 0x150:
            n = 1;
            break;
        case 8:
        case 0x149:
            n = -13;
            break;
        case 2:
        case 0x151:
            n = 13;
            break;
        case 0x147:
            n = -108;
            break;
        case 0x14f:
            n = 108;
            break;
        }
        if (n < 0) {
            dir = -1;
            n = -n;
        } else
            dir = 1;
        f = sel2 = g_2DA8;
        while (f += dir, n) {
            if (f >= 108 || f < 0)
                break;
            if (g_fleets[f].owner == g_cur_player
                && (g_fleets[f].ships[0] || g_fleets[f].ships[1] || g_fleets[f].ships[2]
                    || g_fleets[f].ships[3] || g_fleets[f].ships[4] || g_fleets[f].ships[5])) {
                sel2 = f;
                n--;
            }
        }
        if (sel2 != g_2DA8 && (f != 108 || !n || key == 0x14f)) {
            g_2DA8 = sel2;
            task_draw();
        }
    }
}

/* 1A7C:10E5 -- list the player's fleets from the selected one on, and
 * total the idle ships at the current star */
void task_draw()
{
    int start;
    register int f;
    WINDOW *saved;
    register int row;
    RECT rx;

    if (g_task_open && ((g_taskwin->flags & 7) == 1) == g_page) {
        win_current(&saved);
        win_select(g_taskwin);
        g_3298 = 0;
        g_31A4 = 0;
        g_31E4 = 0;
        g_31F0 = 0;
        g_3294 = 0;
        g_5B50 = 0;
        if (g_2DA8 < 0)
            start = 1;
        else
            start = g_2DA8;
        g_2DA8 = -1;
        row = 1;
        for (f = start; f < 108; f++) {
            if (row <= 13) {
                if (g_fleets[f].owner == g_cur_player
                    && (g_fleets[f].ships[0] || g_fleets[f].ships[1] || g_fleets[f].ships[2]
                        || g_fleets[f].ships[3] || g_fleets[f].ships[4] || g_fleets[f].ships[5])) {
                    if (g_2DA8 < 0)
                        g_2DA8 = f;
                    gotoxy(0, row);
                    if (g_fleets[f].state == 2)
                        win_puts("In Flight ");
                    else {
                        win_puts(g_starnames[g_fleets[f].star]);
                        win_pad(10);
                    }
                    fleet_row(row, 10, g_fleets[f].state, g_fleets[f].dest, f,
                              g_fleets[f].ships[1], g_fleets[f].ships[0], g_fleets[f].ships[2],
                              g_fleets[f].ships[3], g_fleets[f].ships[4], g_fleets[f].ships[5], 0, 1);
                    row++;
                }
                continue;
            }
            break;
        }
        if (row <= 13) {
            rect_set(&rx, 0, row, g_taskwin->view.right, g_taskwin->view.bottom);
            rect_clear(&rx);
            if (row == 1) {
                g_2DA8 = -1;
                gotoxy((g_taskwin->view.right - 8) / 2, 7);
                win_puts("No Ships");
            }
        }
        for (f = 1; f < 108; f++)
            if (g_fleets[f].star == g_cur_star && g_fleets[f].owner == g_cur_player
                && !g_fleets[f].state) {
                g_3298 += g_fleets[f].ships[1];
                g_31A4 += g_fleets[f].ships[2];
                g_31E4 += g_fleets[f].ships[3];
                g_31F0 += g_fleets[f].ships[4];
                g_3294 += g_fleets[f].ships[5];
                g_5B50 += g_fleets[f].ships[0];
            }
        win_select(saved);
    }
}

/* 1A7C:133A -- open the Full Map: the whole galaxy, one character per
 * hex. On two-page displays it switches to a single page first. */
void fullmap_open()
{
    int u3;
    WINDOW *p;
    int u2, u1, h2, wp;

    if (!g_2F8A) {
        h2 = 23;
        wp = 68;
        if ((g_card == 1 || g_card == 3) && !g_2AAC) {
            page_lists(0);
            page_set(0);
            g_583E = 1;
            g_card_saved = g_card;
            g_card = 1;
            g_2AAC = 1;
            colors_init();
            f_0F96_2AE2(g_card);
            scr_init();
            win_drawitems(g_mapwin);
        }
        g_31E6 = win_create(&g_fullmap_s, 1, 0, 0, 0, wp, h2, wp, h2, 0, 7, 1, "Full Map", 8, -1);
        g_2F8A = 1;
        fullmap_draw(g_cur_player);
        win_show(g_31E6);
    } else
        f_0000_1099(g_31E6);
    if (g_583E)
        for (p = g_winlist; p != g_mapwin; p = p->next)
            win_show(p);
    win_select(g_31E6);
}

/* 1A7C:1455 -- stars first, then the names */
void fullmap_draw(player)
int player;
{
    int yx, x, u;

    for (yx = 0; yx < 23; yx++)
        for (x = 0; x < 34; x++)
            if (g_grid[x][yx] > -1)
                fullmap_cell(x, yx, player, 1);
    for (yx = 0; yx < 23; yx++)
        for (x = 0; x < 34; x++)
            if (g_grid[x][yx] > -1)
                fullmap_cell(x, yx, player, 0);
    cursor_show(g_2E64, g_2E66);
}

/* 1A7C:14FF */
void fullmap_close()
{
    WINDOW *p2;
    int v;

    if (g_2F8A && !g_page) {
        g_2F8A = 0;
        v = g_grid[g_2E66][g_2E64];
        if (v > -1 && v < 55)
            f_0000_152A(v, 1);
        if (g_583E) {
            cursor_hide(g_2E64, g_2E66);
            g_583E = 0;
            g_2AAC = 0;
            g_card = g_card_saved;
            colors_init();
            f_0F96_2AE2(g_card);
            scr_23C2(0);
            scr_init();
            win_drawitems(g_mapwin);
            g_31E6->shown = 0;
            win_close(g_31E6);
            for (p2 = g_winlist; p2; p2 = p2->next)
                win_show(p2);
            if (g_fleetwin_open)
                win_drawitems(g_fleetwin);
            cursor_show(g_2E64, g_2E66);
        } else {
            win_close(g_31E6);
            if (g_card == 2)
                f_0F96_227A();
        }
    }
}

/* 1A7C:1622 -- move the map cursor (wraps around) */
void cursor_key(key)
int key;
{
    int u1, u2, u3, u4;

    cursor_hide(g_2E64, g_2E66);
    switch (key) {
    case 0x14d:
        g_2E66++;
        break;
    case 0x14b:
        g_2E66--;
        break;
    case 0x148:
        g_2E64--;
        break;
    case 0x150:
        g_2E64++;
        break;
    case 0x147:
        g_2E66 = 17;
        g_2E64 = 11;
        break;
    case 0x14f:
        g_2E66 = 33;
        g_2E64 = 22;
        break;
    }
    if (g_2E66 < 0)
        g_2E66 += 34;
    else if (g_2E66 >= 34)
        g_2E66 -= 34;
    if (g_2E64 < 0)
        g_2E64 += 23;
    else if (g_2E64 >= 23)
        g_2E64 -= 23;
    cursor_show(g_2E64, g_2E66);
    f_0000_16A9(0);
}

/* 1A7C:16E2 -- one hex of the Full Map: pass 1 the star (fleet markers
 * in glyphs 0xE6-0xF6), pass 0 its name */
void fullmap_cell(x, y, player, pass)
int x, y, player, pass;
{
    int k, v, a2;
    register int masks;
    int bs;

    if (g_grid[x][y] >= 55) {
        if (pass)
            gotoxy(x * 2, y);
    } else {
        v = g_grid[x][y];
        f_0000_23C9(&a2, &bs, player, v);
        if (pass) {
            masks = 0;
            if (a2 || bs) {
                for (k = 4; k > 0; k--)
                    masks = (g_starfleet[v][k] > 0) + masks * 2;
                masks |= a2 << (player - 1);
            }
            if (!masks && bs)
                masks = 16;
            masks += 0xe6;
            gotoxy(x * 2, y);
            win_putc(masks);
        } else {
            g_31E6->attr = !g_5162 || in_range(v, player) ? 7 : g_44D4;
            star_label(x * 2 + 1, y + 1, v);
            g_31E6->attr = 7;
        }
    }
}
