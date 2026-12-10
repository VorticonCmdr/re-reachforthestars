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
        *px = (g_scr_cols - w - g_scr_left - 2) / 2;
        *py = (g_scr_rows - h - g_scr_top - 2) / 2;
    }
}

/* 1A7C:007D -- on two-page displays, switch to page 1 and show the turn */
void status_turn()
{
    int attr;

    if ((g_card == 1 || g_card == 3) && (!g_hires || g_fullmap_1page)) {
        if (!g_plan_shown && g_planwin->shown) {
            g_planwin->shown = 0;
            win_unlink(g_planwin);
            shadow_clear();
        }
        page_lists(1);
        page_set(1);
        g_page1_on = 1;
        win_select(g_cmdbar);
        gotoxy(0x42, g_scr_rows - 1);
        attr = g_cmdbar->attr;
        g_cmdbar->attr = 15;
        sprintf(g_tmp, "Turn %3d", g_turn);
        win_puts(g_tmp);
        g_cmdbar->attr = attr;
    }
}

/* 1A7C:0149 -- back to page 0 once only the command bar is left */
void pages_restore()
{
    if (g_winlist == g_cmdbar || g_winlist == g_planwin && g_winlist->next == g_cmdbar) {
        if (!g_planwin->shown) {
            page_lists(0);
            page_set(0);
            g_curwin = g_winlist;
        }
        g_page1_on = 0;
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
void costwin_close()
{
    if (g_costwin_open && ((g_costwin->flags & 7) == 1) == g_page) {
        win_unlink(g_costwin);
        g_costwin_open = 0;
        pages_restore();
    }
}

/* 1A7C:022D */
void movewin_close()
{
    if (g_movewin_open && ((g_movewin->flags & 7) == 1) == g_page) {
        win_unlink(g_movewin);
        g_movewin_open = 0;
        pages_restore();
    }
}

/* 1A7C:0273 -- open (or raise) the Victory Points window */
void vp_open()
{
    int pgno, xpos, top_y, h, width;

    if (g_vp_open)
        win_raise2(g_vpwin);
    else {
        h = 15;
        width = str_len(" 9999999 9999999 9999999 9999999 9999999") + str_len(g_names[1]);
        status_turn();
        win_center(&xpos, &top_y, &pgno, width, h);
        g_vpwin = win_create(&g_vpwin_s, xpos, top_y + 2, 0, 0, width, h, width, h, 0, 0x1f, 1,
                             "Victory Points", pgno, -1);
        g_vp_open = 1;
    }
    win_select(g_vpwin);
    vp_draw();
}

/* 1A7C:0331 -- players ranked by victory points; the weights are shown
 * only for the current player unless g_game_over */
void vp_draw()
{
    int wscore[5], row_y, wsum, xcol, points[5], pos, colw, pnum, x_first, k, order[5], sum, ts;

    x_first = str_len(g_names[1]) + 1;
    colw = str_len("9999999 ");
    for (pos = 1; pos < 5; pos++) {
        order[pos] = 0;
        points[pos] = 0;
        wscore[pos] = 0;
    }
    for (pnum = 4; pnum > 0; pnum--) {
        sum = g_players[pnum].develop + g_players[pnum].battles
            + g_players[pnum].conquest + g_players[pnum].destruct;
        wsum = (int)g_players[pnum].w_dev * g_players[pnum].develop / 2
             + (int)g_players[pnum].w_bat * g_players[pnum].battles / 2
             + (int)g_players[pnum].w_con * g_players[pnum].conquest / 2
             + (int)g_players[pnum].w_des * g_players[pnum].destruct / 2;
        for (pos = 1; pos < 5 && sum > -1; pos++)
            if (points[pos] <= sum && !g_game_over || wscore[pos] <= wsum && g_game_over) {
                for (k = 4; k > pos; k--) {
                    order[k] = order[k - 1];
                    points[k] = points[k - 1];
                    wscore[k] = wscore[k - 1];
                }
                order[pos] = pnum;
                points[pos] = sum;
                wscore[pos] = wsum;
                sum = -1;
            }
    }
    hook_bold(1);
    row_y = 0;
    xcol = 3;
    gotoxy(xcol, row_y);
    win_puts("Player");
    xcol = x_first;
    gotoxy(xcol, row_y);
    win_puts("Develop");
    xcol += colw;
    gotoxy(xcol, row_y);
    win_puts("Battles");
    xcol += colw;
    gotoxy(xcol, row_y);
    win_puts("Conq'st");
    xcol += colw;
    gotoxy(xcol, row_y);
    win_puts("Destr'n");
    xcol += colw;
    gotoxy(xcol, row_y);
    win_puts("Total");
    for (pos = 1; pos < 5; pos++) {
        pnum = order[pos];
        row_y = pos * 3 - 1;
        xcol = 1;
        gotoxy(xcol, row_y);
        sprintf(g_tmp, "%s", g_names[pnum]);
        win_puts(g_tmp);
        xcol = x_first;
        gotoxy(xcol, row_y);
        sprintf(g_tmp, "%6d", g_players[pnum].develop);
        win_puts(g_tmp);
        xcol += colw;
        gotoxy(xcol, row_y);
        sprintf(g_tmp, "%6d", g_players[pnum].battles);
        win_puts(g_tmp);
        xcol += colw;
        gotoxy(xcol, row_y);
        sprintf(g_tmp, "%6d", g_players[pnum].conquest);
        win_puts(g_tmp);
        xcol += colw;
        gotoxy(xcol, row_y);
        sprintf(g_tmp, "%6d", g_players[pnum].destruct);
        win_puts(g_tmp);
        xcol += colw;
        gotoxy(xcol, row_y);
        if (g_game_over)
            win_puts("      ");
        else {
            sprintf(g_tmp, "%6d", points[pos]);
            win_puts(g_tmp);
        }
        if (pnum == g_cur_player || g_game_over) {
            xcol = x_first;
            row_y++;
            g_vpwin->attr = 0x17;
            gotoxy(xcol, row_y);
            ts = g_players[pnum].w_dev;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xcol += colw;
            gotoxy(xcol, row_y);
            ts = g_players[pnum].w_bat;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xcol += colw;
            gotoxy(xcol, row_y);
            ts = g_players[pnum].w_con;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            xcol += colw;
            gotoxy(xcol, row_y);
            ts = g_players[pnum].w_des;
            sprintf(g_tmp, "(%1d)", ts);
            win_puts(g_tmp);
            g_vpwin->attr = 0x1f;
            xcol += colw;
            gotoxy(xcol, row_y);
            sprintf(g_tmp, "%6d", wscore[pos]);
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
    int pgno, xpos, top_y, h, s, width, last_star, lines;

    h = 19;
    width = str_len("Rastaban Second'y (9) 999 999 999 ") + 3;
    status_turn();
    win_center(&xpos, &top_y, &pgno, width, h);
    g_expwin = win_create(&g_expwin_s, xpos, top_y, 0, 0, width, h, width, h, 11, 0x1f, 1,
                          "Exploration Report", pgno + 8, -1);
    g_exp_open = 1;
    win_select(g_expwin);
    lines = 16;
    for (s = 53; s >= 0 && lines > 0; s--) {
        if (!g_stars[s].seen[g_cur_player] || !g_stars[s].nplanets)
            lines--;
        else
            lines -= g_stars[s].nplanets;
        if (lines > 0)
            last_star = s;
    }
    g_exp_last = last_star;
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
    int up, left, ind_column, class_column, soc_column;
    register int line;
    int height, pop_column, planet, xmax, header_w;
    register int system;
    int own_fleet, owner_column, own_colony;
    RECT r;

    class_column = str_len("Rastaban ") + 3;
    owner_column = str_len("Second'y ") + class_column;
    pop_column = str_len("(9) ") + owner_column;
    ind_column = str_len("999 ") + pop_column;
    soc_column = str_len("999 ") + ind_column;
    header_w = str_len("999 ") + soc_column;
    xmax = g_expwin->view.right;
    hook_bold(1);
    line = 1;
    gotoxy(3, line);
    win_puts(" Star");
    gotoxy(class_column, line);
    win_puts("Planet");
    gotoxy(pop_column, line);
    win_puts("Pop");
    gotoxy(ind_column, line);
    win_puts("Ind");
    gotoxy(soc_column, line);
    win_puts("Soc");
    hook_bold(0);
    gotoxy(0, line);
    hook_hline(header_w, line);
    line++;
    system = g_exp_top;
    do {
        gotoxy(0, line);
        sprintf(g_tmp, "%02d ", system);
        win_puts(g_tmp);
        sprintf(g_tmp, "%s", g_starnames[system]);
        win_puts(g_tmp);
        win_pad(class_column);
        if (!g_stars[system].seen[g_cur_player]) {
            win_puts("Unexplored");
            win_pad(xmax);
            line++;
        } else if (g_stars[system].nplanets < 1) {
            win_puts("No Habitable Planets");
            win_pad(xmax);
            line++;
        } else {
            left = class_column;
            player_at(&own_fleet, &own_colony, g_cur_player, system);
            for (planet = g_stars[system].first_planet;
                 planet < g_stars[system].first_planet + g_stars[system].nplanets;
                 left = 0, ++line, planet++) {
                gotoxy(left, line);
                win_pad(class_column);
                sprintf(g_tmp, "%s", g_planet_class[g_planets[planet].klass]);
                win_puts(g_tmp);
                win_pad(owner_column);
                if (own_fleet || own_colony) {
                    if (g_planets[planet].owner > 0) {
                        sprintf(g_tmp, "(%1d)", g_planets[planet].owner);
                        win_puts(g_tmp);
                    } else
                        win_puts("(*)");
                }
                win_pad(pop_column);
                sprintf(g_tmp, "%3d ", g_planets[planet].pop_max);
                win_puts(g_tmp);
                win_pad(ind_column);
                sprintf(g_tmp, "%3d ", g_planets[planet].ind_max);
                win_puts(g_tmp);
                win_pad(soc_column);
                sprintf(g_tmp, "%3d ", g_planets[planet].planet_env / 5 * 5);
                win_puts(g_tmp);
                win_pad(xmax);
            }
        }
        system++;
        if (!g_stars[system].seen[g_cur_player] || g_stars[system].nplanets < 1)
            height = 1;
        else
            height = g_stars[system].nplanets;
    } while (height + line <= 19 && system < 54);
    g_exp_next = system;
    rect_set(&r, 0, line, g_expwin->view.right, g_expwin->view.bottom);
    rect_clear(&r);
}

/* 1A7C:0DEA -- scroll the Exploration Report */
void exp_key(key)
int key;
{
    register int rows;
    int old;
    register int st;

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
        rows = 16;
        st = g_exp_top;
        while (--st >= 0 && rows > 0) {
            if (!g_stars[st].seen[g_cur_player] || g_stars[st].nplanets < 1)
                rows--;
            else
                rows -= g_stars[st].nplanets;
            if (rows < 1 || st == 0)
                g_exp_top = st;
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
    int pgno, xpos, top_y, h;

    h = 14;
    status_turn();
    win_center(&xpos, &top_y, &pgno, 0x34, h);
    g_taskwin = win_create(&g_taskwin_s, xpos, top_y - 2, 0, 0, 0x34, h, 0x34, h, 11, 0x1f, 1,
                           "Task Report", pgno + 8, -1);
    g_task_open = 1;
    win_select(g_taskwin);
    gotoxy(0, 0);
    win_puts("Location  Dest      ETA Hex Trn Mk1 Mk2 Mk3 Mk4");
    if (!g_advanced)
        win_puts(" Sct");
    g_tasksel = -1;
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
    register int count;
    int new_sel, dir;

    if (g_tasksel >= 0) {
        switch (key) {
        case 0x148:
            count = -1;
            break;
        case 0x150:
            count = 1;
            break;
        case 8:
        case 0x149:
            count = -13;
            break;
        case 2:
        case 0x151:
            count = 13;
            break;
        case 0x147:
            count = -108;
            break;
        case 0x14f:
            count = 108;
            break;
        }
        if (count < 0) {
            dir = -1;
            count = -count;
        } else
            dir = 1;
        f = new_sel = g_tasksel;
        while (f += dir, count) {
            if (f >= 108 || f < 0)
                break;
            if (g_fleets[f].owner == g_cur_player
                && (g_fleets[f].ships[0] || g_fleets[f].ships[1] || g_fleets[f].ships[2]
                    || g_fleets[f].ships[3] || g_fleets[f].ships[4] || g_fleets[f].ships[5])) {
                new_sel = f;
                count--;
            }
        }
        if (new_sel != g_tasksel && (f != 108 || !count || key == 0x14f)) {
            g_tasksel = new_sel;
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
    RECT blank;

    if (g_task_open && ((g_taskwin->flags & 7) == 1) == g_page) {
        win_current(&saved);
        win_select(g_taskwin);
        g_idle_trn = 0;
        g_idle_mk1 = 0;
        g_idle_mk2 = 0;
        g_idle_mk3 = 0;
        g_idle_mk4 = 0;
        g_idle_sct = 0;
        if (g_tasksel < 0)
            start = 1;
        else
            start = g_tasksel;
        g_tasksel = -1;
        row = 1;
        for (f = start; f < 108; f++) {
            if (row <= 13) {
                if (g_fleets[f].owner == g_cur_player
                    && (g_fleets[f].ships[0] || g_fleets[f].ships[1] || g_fleets[f].ships[2]
                        || g_fleets[f].ships[3] || g_fleets[f].ships[4] || g_fleets[f].ships[5])) {
                    if (g_tasksel < 0)
                        g_tasksel = f;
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
            rect_set(&blank, 0, row, g_taskwin->view.right, g_taskwin->view.bottom);
            rect_clear(&blank);
            if (row == 1) {
                g_tasksel = -1;
                gotoxy((g_taskwin->view.right - 8) / 2, 7);
                win_puts("No Ships");
            }
        }
        for (f = 1; f < 108; f++)
            if (g_fleets[f].star == g_cur_star && g_fleets[f].owner == g_cur_player
                && !g_fleets[f].state) {
                g_idle_trn += g_fleets[f].ships[1];
                g_idle_mk1 += g_fleets[f].ships[2];
                g_idle_mk2 += g_fleets[f].ships[3];
                g_idle_mk3 += g_fleets[f].ships[4];
                g_idle_mk4 += g_fleets[f].ships[5];
                g_idle_sct += g_fleets[f].ships[0];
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
    int u2, u1, ht, wp;

    if (!g_fullmap_open) {
        ht = 23;
        wp = 68;
        if ((g_card == 1 || g_card == 3) && !g_hires) {
            page_lists(0);
            page_set(0);
            g_fullmap_1page = 1;
            g_card_saved = g_card;
            g_card = 1;
            g_hires = 1;
            colors_init();
            video_mode(g_card);
            scr_init();
            win_drawitems(g_mapwin);
        }
        g_fullmap = win_create(&g_fullmap_s, 1, 0, 0, 0, wp, ht, wp, ht, 0, 7, 1, "Full Map", 8, -1);
        g_fullmap_open = 1;
        fullmap_draw(g_cur_player);
        win_show(g_fullmap);
    } else
        win_raise2(g_fullmap);
    if (g_fullmap_1page)
        for (p = g_winlist; p != g_mapwin; p = p->next)
            win_show(p);
    win_select(g_fullmap);
}

/* 1A7C:1455 -- stars first, then the names */
void fullmap_draw(player)
int player;
{
    int row_y, x, u;

    for (row_y = 0; row_y < 23; row_y++)
        for (x = 0; x < 34; x++)
            if (g_grid[x][row_y] > -1)
                fullmap_cell(x, row_y, player, 1);
    for (row_y = 0; row_y < 23; row_y++)
        for (x = 0; x < 34; x++)
            if (g_grid[x][row_y] > -1)
                fullmap_cell(x, row_y, player, 0);
    cursor_show(g_cursor_row, g_cursor_col);
}

/* 1A7C:14FF */
void fullmap_close()
{
    WINDOW *w;
    int system;

    if (g_fullmap_open && !g_page) {
        g_fullmap_open = 0;
        system = g_grid[g_cursor_col][g_cursor_row];
        if (system > -1 && system < 55)
            map_goto(system, 1);
        if (g_fullmap_1page) {
            cursor_hide(g_cursor_row, g_cursor_col);
            g_fullmap_1page = 0;
            g_hires = 0;
            g_card = g_card_saved;
            colors_init();
            video_mode(g_card);
            scr_page(0);
            scr_init();
            win_drawitems(g_mapwin);
            g_fullmap->shown = 0;
            win_close(g_fullmap);
            for (w = g_winlist; w; w = w->next)
                win_show(w);
            if (g_fleetwin_open)
                win_drawitems(g_fleetwin);
            cursor_show(g_cursor_row, g_cursor_col);
        } else {
            win_close(g_fullmap);
            if (g_card == 2)
                hgc_clear_bottom();
        }
    }
}

/* 1A7C:1622 -- move the map cursor (wraps around) */
void cursor_key(key)
int key;
{
    int u1, u2, u3, u4;

    cursor_hide(g_cursor_row, g_cursor_col);
    switch (key) {
    case 0x14d:
        g_cursor_col++;
        break;
    case 0x14b:
        g_cursor_col--;
        break;
    case 0x148:
        g_cursor_row--;
        break;
    case 0x150:
        g_cursor_row++;
        break;
    case 0x147:
        g_cursor_col = 17;
        g_cursor_row = 11;
        break;
    case 0x14f:
        g_cursor_col = 33;
        g_cursor_row = 22;
        break;
    }
    if (g_cursor_col < 0)
        g_cursor_col += 34;
    else if (g_cursor_col >= 34)
        g_cursor_col -= 34;
    if (g_cursor_row < 0)
        g_cursor_row += 23;
    else if (g_cursor_row >= 23)
        g_cursor_row -= 23;
    cursor_show(g_cursor_row, g_cursor_col);
    star_select(0);
}

/* 1A7C:16E2 -- one hex of the Full Map: pass 1 the star (fleet markers
 * in glyphs 0xE6-0xF6), pass 0 its name */
void fullmap_cell(x, y, player, pass)
int x, y, player, pass;
{
    int k, system, has_fleet;
    register int marker;
    int has_colony;

    if (g_grid[x][y] >= 55) {
        if (pass)
            gotoxy(x * 2, y);
    } else {
        system = g_grid[x][y];
        player_at2(&has_fleet, &has_colony, player, system);
        if (pass) {
            marker = 0;
            if (has_fleet || has_colony) {
                for (k = 4; k > 0; k--)
                    marker = (g_starfleet[system][k] > 0) + marker * 2;
                marker |= has_fleet << (player - 1);
            }
            if (!marker && has_colony)
                marker = 16;
            marker += 0xe6;
            gotoxy(x * 2, y);
            win_putc(marker);
        } else {
            g_fullmap->attr = !g_advanced || in_range(system, player) ? 7 : g_attr_dim;
            star_label(x * 2 + 1, y + 1, system);
            g_fullmap->attr = 7;
        }
    }
}
