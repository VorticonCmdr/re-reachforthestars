/*
 * map.c -- drawing the hex map (code segment 12DD)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x12DDE-0x14200 (the segment begins
 * at 0x12DD0 with map_nop, the last function of sfx.c).
 * The map is 34 columns by 23 rows of hexes and wraps both ways;
 * g_map_x0/g_map_y0 is the hex shown at the top left. Each hex is
 * 2 x 2 character cells; odd columns sit one cell lower.
 */

#include "rfts.h"


/* 12DD:000E -- 1 for odd columns, which are shifted down half a hex */
int odd_col(n)
int n;
{
    return n / 2 * 2 != n;
}

/* 12DD:0030 -- draw the 2 x 2 characters c, c+1, c+2, c+3 at hex hx, hy */
void hex_putc(c, hx, hy, attr)
int c, hx, hy, attr;
{
    hy += odd_col(hx) + hy;
    hx *= 2;
    if (g_mapwin->view.left <= hx && hy + 1 >= g_mapwin->view.top
        && hx + 1 < g_mapwin->view.right && hy < g_map_lines) {
        if (g_mapwin->view.top <= hy) {
            gotoxy(hx, hy);
            win_putca(c++, attr);
            win_putca(c++, attr);
        } else
            c += 2;
        if (++hy < g_map_lines) {
            gotoxy(hx, hy);
            win_putca(c++, attr);
            win_putca(c, attr);
        }
    }
}

/* 12DD:00F2 -- blank hex */
void hex_blank(hx, hy)
int hx, hy;
{
    hy += odd_col(hx) + hy;
    hx *= 2;
    if (g_mapwin->view.left <= hx && hy + 1 >= g_mapwin->view.top
        && hx + 1 < g_mapwin->view.right && hy < g_map_lines) {
        if (g_mapwin->view.top <= hy) {
            gotoxy(hx, hy);
            win_putca(' ', 7);
            win_putca(' ', 7);
        }
        if (++hy < g_map_lines) {
            gotoxy(hx, hy);
            win_putca(' ', 7);
            win_putca(' ', 7);
        }
    }
}

/* 12DD:01AA -- draw a star. Bits 0-3 of mask replace a corner with a
 * player's fleet marker; ch 0 = the star's own glyph, 0xCE = colony
 * glyph (animated), 0xDE = blocked star. */
void star_draw(hx, hy, star, mask, ch)
int hx, hy, star, mask, ch;
{
    int attrs[4], cell_chars[4], i, attr;

    hy += odd_col(hx) + hy;
    hx *= 2;
    if (ch == 0)
        ch = g_starglyph[g_starclass[star]][g_twinkle_frame[star]];
    else if (ch == 0xce)
        ch += g_twinkle_frame[star] * 4;
    attr = g_starattr[g_starclass[star]];
    for (i = 0; i < 2; i++) {
        if (mask & 1) {
            cell_chars[i] = i + 0xc4;
            attrs[i] = 15;
        } else {
            cell_chars[i] = ch + i;
            attrs[i] = attr;
        }
        mask >>= 1;
    }
    while (i < 4) {
        if (mask & 2) {
            cell_chars[i] = 0xc9 - i;
            attrs[i] = 15;
        } else {
            cell_chars[i] = ch + i;
            attrs[i] = attr;
        }
        mask <<= 1;
        i++;
    }
    if (g_mapwin->view.left <= hx && hy + 1 >= g_mapwin->view.top
        && hx + 1 < g_mapwin->view.right && hy < g_map_lines) {
        if (g_mapwin->view.top <= hy) {
            gotoxy(hx, hy);
            win_putca(cell_chars[0], attrs[0]);
            win_putca(cell_chars[1], attrs[1]);
        }
        if (++hy < g_map_lines) {
            gotoxy(hx, hy);
            win_putca(cell_chars[2], attrs[2]);
            win_putca(cell_chars[3], attrs[3]);
        }
    }
}

/* 12DD:0330 -- draw map hex hx, hy (absolute) with mark kind: a star is
 * drawn framed (0xDA) when flag is set; elsewhere flag -1 restores the
 * saved cells, any other flag draws the mark glyphs over them */
void map_cell(hx, hy, flag, kind)
int hx, hy, flag, kind;
{
    int sy, sx, code;

    if ((sx = hx - g_map_x0) < 0)
        sx += 34;
    if ((sy = hy - g_map_y0) < 0)
        sy += 23;
    code = g_grid[hx][hy];
    if (code < 54 && code > -1) {
        if (flag)
            flag = 0xda;
        star_draw(sx, sy, code, 0, flag);
        return;
    }
    if (flag)
        flag = 0xda;
    else if ((flag = code) >= 55)
        flag = 0xe2;
    sy += odd_col(sx) + sy;
    sx *= 2;
    if (flag == -1) {
        if (g_mapwin->view.left <= sx && sy + 1 >= g_mapwin->view.top
            && sx + 1 < g_mapwin->view.right && sy < g_map_lines) {
            if (g_mapwin->view.top <= sy) {
                gotoxy(sx, sy);
                win_putca(g_cellch[kind], g_cellattr[kind]);
                gotoxy(sx + 1, sy);
                win_putca(g_cellch[kind + 1], g_cellattr[kind + 1]);
            }
            if (++sy < g_map_lines) {
                gotoxy(sx, sy);
                win_putca(g_cellch[kind + 2], g_cellattr[kind + 2]);
                gotoxy(sx + 1, sy);
                win_putca(g_cellch[kind + 3], g_cellattr[kind + 3]);
            }
        }
    } else if (g_mapwin->view.left <= sx && sy + 1 >= g_mapwin->view.top
               && sx + 1 < g_mapwin->view.right && sy < g_map_lines) {
        if (g_mapwin->view.top <= sy) {
            gotoxy(sx, sy);
            win_getcell(&g_cellch[kind], &g_cellattr[kind]);
            win_putca(flag++, 7);
            win_getcell(&g_cellch[kind + 1], &g_cellattr[kind + 1]);
            win_putca(flag++, 7);
        } else
            flag += 2;
        if (++sy < g_map_lines) {
            gotoxy(sx, sy);
            win_getcell(&g_cellch[kind + 2], &g_cellattr[kind + 2]);
            win_putca(flag++, 7);
            win_getcell(&g_cellch[kind + 3], &g_cellattr[kind + 3]);
            win_putca(flag, 7);
        }
    }
}

/* 12DD:05C1 -- called by delay() while it waits: animate the next star
 * ("Star Twinkle") */
void idle_hook()
{
    static int g_twinkle;       /* DGROUP:1EE6 (_BSS) star animated last */
    static long g_twinkle_t;    /* DGROUP:1EE8 (_BSS) when */
    int at0, ch, dy0, dxs, c1ap, c1b, c2a, c2bx;
    WINDOW *saved;

    if (g_twinkle_on) {
        win_current(&saved);
        win_select(g_mapwin);
        if (++g_twinkle >= 54)
            g_twinkle = 0;
        if ((dxs = g_stars[g_twinkle].y - g_map_x0) < 0)
            dxs += 34;
        dy0 = g_stars[g_twinkle].x - g_map_y0;
        if (dy0 < -1)
            dy0 += 23;
        dy0 += odd_col(dxs) + dy0;
        dxs *= 2;
        c1ap = g_starglyph[g_starclass[g_twinkle]][g_twinkle_frame[g_twinkle]];
        c2a = g_twinkle_frame[g_twinkle] * 4 + 0xce;
        if (++g_twinkle_frame[g_twinkle] >= 3)
            g_twinkle_frame[g_twinkle] = 0;
        c1b = g_starglyph[g_starclass[g_twinkle]][g_twinkle_frame[g_twinkle]];
        c2bx = g_twinkle_frame[g_twinkle] * 4 + 0xce;
        if (g_mapwin->view.left <= dxs && dy0 + 1 >= g_mapwin->view.top
            && dxs + 1 < g_mapwin->view.right && dy0 < g_map_lines) {
            if (g_mapwin->view.top <= dy0) {
                gotoxy(dxs, dy0);
                win_getcell(&ch, &at0);
                if (ch == c1ap++)
                    win_putca(c1b, at0);
                else if (ch == c2a++)
                    win_putca(c2bx, at0);
                else
                    gotoxy(dxs + 1, dy0);
                win_getcell(&ch, &at0);
                if (ch == c1ap++)
                    win_putca(c1b + 1, at0);
                else if (ch == c2a++)
                    win_putca(c2bx + 1, at0);
            } else {
                c1ap += 2;
                c2a += 2;
            }
            if (++dy0 < g_map_lines) {
                gotoxy(dxs, dy0);
                win_getcell(&ch, &at0);
                if (ch == c1ap++)
                    win_putca(c1b + 2, at0);
                else if (ch == c2a++)
                    win_putca(c2bx + 2, at0);
                else
                    gotoxy(dxs + 1, dy0);
                win_getcell(&ch, &at0);
                if (ch == c1ap)
                    win_putca(c1b + 3, at0);
                else if (ch == c2a)
                    win_putca(c2bx + 3, at0);
            }
        }
        g_twinkle_t = bios_ticks();
        win_select(saved);
    }
}

/* 12DD:0857 -- write star's name left of screen column x, row y, unless
 * it would overlap another name */
void star_label(x, y, star)
int x, y, star;
{
    int skip, start, lenv, j, ch;

    skip = 0;
    lenv = str_len2(g_starnames[star]);
    ch = 0;
    for (start = x; start >= 0; start--) {
        gotoxy(start, y);
        win_getch(&ch);
        if (ch == ' ')
            continue;
        break;
    }
    start++;
    if (ch >= 'A' && ch <= 'Z' || ch >= 'a' && ch <= 'z')
        start++;
    if (start + lenv - 1 > x) {
        for (j = x; j < g_map_cols * 2; j++) {
            gotoxy(j, y);
            win_getch(&ch);
            if (ch == ' ')
                continue;
            break;
        }
        if (j - start <= lenv)
            skip = 1;
    } else
        start = x - lenv + 1;
    gotoxy(start, y);
    if (!skip)
        win_puts(g_starnames[star]);
}

/* 12DD:0955 -- draw the whole map, advanced game: star names, and stars
 * out of the player's range dimmed */
void map_draw_adv(player, show)
int player, show;
{
    int gyi, gx_c, i0, name_gy, name_gx, scr_row, u, ch, column, who;
    WINDOW *saved;
    int ships_in, marks, star, colony;

    win_current(&saved);
    win_select(g_mapwin);
    g_map_drawn = 1;
    gx_c = g_map_x0;
    if ((gyi = g_map_y0 - 1) < 0)
        gyi += 23;
    name_gx = gx_c;
    if ((name_gy = gyi - 2) < 0)
        name_gy += 23;
    for (scr_row = -1; scr_row <= g_map_rows; scr_row++) {
        for (column = 0; column < g_map_cols; column++) {
            star = g_grid[gx_c][gyi];
            if (star == -1)
                hex_blank(column, scr_row);
            else if (star >= 55)
                hex_putc(star * 4 + 6, column, scr_row, 7);
            else if (star > -1) {
                ch = 0;
                marks = 0;
                if (show) {
                    player_at2(&ships_in, &colony, player, star);
                    if (ships_in || colony) {
                        for (who = 4; who > 0; who--)
                            marks = (g_starfleet[star][who] > 0) + marks * 2;
                        marks |= ships_in << (player - 1);
                    }
                    if (colony)
                        ch = 0xce;
                }
                if (g_stars[star].nova >= 2)
                    ch = 0xde;
                star_draw(column, scr_row, star, marks, ch);
            }
            if (column >= 0 && scr_row > 0) {
                star = g_grid[gx_c][name_gy];
                if (star > -1 && star < 55) {
                    if (show && g_advanced && !in_range(star, player))
                        g_mapwin->attr = g_attr_dim;
                    else
                        g_mapwin->attr = 7;
                    star_label(column * 2 + 1, scr_row * 2 + odd_col(column) - 2, star);
                }
            }
            if (++gx_c >= 34)
                gx_c = 0;
            if (++name_gx >= 34)
                name_gx = 0;
        }
        gx_c = g_map_x0;
        if (++gyi >= 23)
            gyi = 0;
        name_gx = g_map_x0;
        if (++name_gy >= 23)
            name_gy = 0;
    }
    for (i0 = 0; i0 < 2; i0++)
        if (g_xeno[i0].on)
            map_cell(g_xeno[i0].x, g_xeno[i0].y, 1, i0 * 4);
    g_drawn_x0 = g_map_x0;
    g_drawn_y0 = g_map_y0;
    cursor_show(g_cursor_row, g_cursor_col);
    win_select(saved);
}

/* 12DD:0C0E -- draw the whole map for player; show = fleet markers */
void map_draw(player, show)
int player, show;
{
    int gy, gx, iv, row, k2, glyphs, col0;
    WINDOW *saved;
    int ships_in, v2, marks, has_col, u2, u1;

    g_map_drawn = 1;
    if (g_advanced) {
        map_draw_adv(player, show);
        return;
    }
    win_current(&saved);
    win_select(g_mapwin);
    gx = g_map_x0;
    if ((gy = g_map_y0 - 1) < 0)
        gy += 23;
    for (row = -1; row <= g_map_rows; row++) {
        for (col0 = 0; col0 < g_map_cols; col0++) {
            v2 = g_grid[gx][gy];
            if (v2 > -1 && v2 < 55) {
                glyphs = 0;
                marks = 0;
                if (show) {
                    player_at2(&ships_in, &has_col, player, v2);
                    if (ships_in || has_col) {
                        for (k2 = 4; k2 > 0; k2--)
                            marks = (g_starfleet[v2][k2] > 0) + marks * 2;
                        marks |= ships_in << (player - 1);
                    }
                    if (has_col)
                        glyphs = 0xce;
                }
                if (g_stars[v2].nova >= 2)
                    glyphs = 0xde;
                star_draw(col0, row, v2, marks, glyphs);
            }
            if (++gx >= 34)
                gx = 0;
        }
        gx = g_map_x0;
        if (++gy >= 23)
            gy = 0;
    }
    for (iv = 0; iv < 2; iv++)
        if (g_xeno[iv].on) {
            v2 = g_grid[g_xeno[iv].x][g_xeno[iv].y];
            if (v2 < 54 && v2 > -1)
                map_cell(g_xeno[iv].x, g_xeno[iv].y, 1, iv * 4);
        }
    cursor_show(g_cursor_row, g_cursor_col);
    win_select(saved);
}

/* 12DD:0E01 -- player's marker in a corner of star's hex */
void star_mark(star, player)
int star, player;
{
    int dy, dx;
    WINDOW *old_win;

    win_current(&old_win);
    win_select(g_mapwin);
    player--;
    if ((dx = g_stars[star].y - g_map_x0) < 0)
        dx += 34;
    if ((dy = g_stars[star].x - g_map_y0) < 0)
        dy += 23;
    dy += player / 2 + odd_col(dx) + dy;
    dx *= 2;
    if (player == 1 || player == 2)
        dx++;
    if (g_mapwin->view.left <= dx && g_mapwin->view.top <= dy
        && g_mapwin->view.right > dx && dy < g_map_lines) {
        gotoxy(dx, dy);
        win_putca(player + 0xc4, 15);
    }
    win_select(old_win);
}

/* 12DD:0EDD -- redraw every star on screen, without fleet markers */
void stars_redraw()
{
    int gy, gx, iv, row, col0, star, u2, u1;

    gx = g_map_x0;
    if ((gy = g_map_y0 - 1) < 0)
        gy += 23;
    for (row = -1; row <= g_map_rows; row++) {
        for (col0 = 0; col0 < g_map_cols; col0++) {
            star = g_grid[gx][gy];
            if (star > -1 && star < 55 && g_stars[star].nova != 2)
                star_redraw(star, 1);
            if (++gx >= 34)
                gx = 0;
        }
        gx = g_map_x0;
        if (++gy >= 23)
            gy = 0;
    }
    for (iv = 0; iv < 2; iv++)
        if (g_xeno[iv].on) {
            star = g_grid[g_xeno[iv].x][g_xeno[iv].y];
            if (star < 54 && star > -1)
                map_cell(g_xeno[iv].x, g_xeno[iv].y, 1, iv * 4);
        }
}

/* 12DD:0FE1 -- redraw one star; plain = without fleet markers */
void star_redraw(star, plain)
int star, plain;
{
    int dyv, k, dxv;
    WINDOW *saved;
    int marks;

    win_current(&saved);
    win_select(g_mapwin);
    if ((dxv = g_stars[star].y - g_map_x0) < 0)
        dxv += 34;
    dyv = g_stars[star].x - g_map_y0;
    if (dyv < -1)
        dyv += 23;
    marks = 0;
    if (!plain)
        for (k = 4; k > 0; k--)
            marks = (g_starfleet[star][k] != 0) + marks * 2;
    star_draw(dxv, dyv, star, marks, 0);
    win_select(saved);
}

/* 12DD:10A8 -- show the cursor on map hex (y, x), saving the colours */
void cursor_show(y, x)
int y, x;
{
    int attr0, ch, visv, sy, sx;
    WINDOW *saved;
    register int attr;

    attr = g_hires == 1 ? 0x80 : 0x70;
    win_current(&saved);
    win_select(g_mapwin);
    if ((sx = x - g_map_x0) < 0)
        sx += 34;
    if ((sy = y - g_map_y0) < 0)
        sy += 23;
    visv = sx >= 0 && sx < g_map_cols && sy >= 1 && sy < g_map_rows - 1;
    sy = sy * 2 + odd_col(sx);
    sx *= 2;
    if (visv) {
        gotoxy(sx, sy);
        win_getcell(&ch, &attr0);
        if (attr0 < 16)
            g_curattr[0] = attr0;
        win_putca(ch, attr);
        win_getcell(&ch, &attr0);
        if (attr0 < 16)
            g_curattr[1] = attr0;
        win_putca(ch, attr);
        gotoxy(sx, sy + 1);
        win_getcell(&ch, &attr0);
        if (attr0 < 16)
            g_curattr[2] = attr0;
        win_putca(ch, attr);
        win_getcell(&ch, &attr0);
        if (attr0 < 16)
            g_curattr[3] = attr0;
        win_putca(ch, attr);
    }
    if (g_fullmap_open) {
        win_select(g_fullmap);
        gotoxy(x * 2, y);
        win_getcell(&ch, &attr0);
        if (attr0 < 16)
            g_fullcuratt = attr0;
        win_putca(ch, attr);
    }
    win_select(saved);
}

/* 12DD:1261 -- remove the cursor from map hex (y, x) */
void cursor_hide(y, x)
int y, x;
{
    int cell_attr, ch, visible, dy, dx;
    WINDOW *old_win;

    win_current(&old_win);
    win_select(g_mapwin);
    if ((dx = x - g_map_x0) < 0)
        dx += 34;
    if ((dy = y - g_map_y0) < 0)
        dy += 23;
    visible = dx >= 0 && dx < g_map_cols && dy >= 1 && dy < g_map_rows - 1;
    dy = dy * 2 + odd_col(dx);
    dx *= 2;
    gotoxy(dx, dy);
    if (visible) {
        win_getcell(&ch, &cell_attr);
        win_putca(ch, cell_attr > 15 && g_curattr[0] ? g_curattr[0] : cell_attr);
        win_getcell(&ch, &cell_attr);
        win_putca(ch, cell_attr > 15 && g_curattr[1] ? g_curattr[1] : cell_attr);
        gotoxy(dx, dy + 1);
        win_getcell(&ch, &cell_attr);
        win_putca(ch, cell_attr > 15 && g_curattr[2] ? g_curattr[2] : cell_attr);
        win_getcell(&ch, &cell_attr);
        win_putca(ch, cell_attr > 15 && g_curattr[3] ? g_curattr[3] : cell_attr);
    }
    if (g_fullmap_open) {
        win_select(g_fullmap);
        gotoxy(x * 2, y);
        win_getcell(&ch, &cell_attr);
        win_putca(ch, cell_attr > 15 && g_fullcuratt ? g_fullcuratt : cell_attr);
    }
    win_select(old_win);
}
