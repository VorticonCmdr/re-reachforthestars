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
    int attrs[4], charss[4], i, attr;

    hy += odd_col(hx) + hy;
    hx *= 2;
    if (ch == 0)
        ch = g_starglyph[g_starclass[star]][g_twinkle_frame[star]];
    else if (ch == 0xce)
        ch += g_twinkle_frame[star] * 4;
    attr = g_starattr[g_starclass[star]];
    for (i = 0; i < 2; i++) {
        if (mask & 1) {
            charss[i] = i + 0xc4;
            attrs[i] = 15;
        } else {
            charss[i] = ch + i;
            attrs[i] = attr;
        }
        mask >>= 1;
    }
    while (i < 4) {
        if (mask & 2) {
            charss[i] = 0xc9 - i;
            attrs[i] = 15;
        } else {
            charss[i] = ch + i;
            attrs[i] = attr;
        }
        mask <<= 1;
        i++;
    }
    if (g_mapwin->view.left <= hx && hy + 1 >= g_mapwin->view.top
        && hx + 1 < g_mapwin->view.right && hy < g_map_lines) {
        if (g_mapwin->view.top <= hy) {
            gotoxy(hx, hy);
            win_putca(charss[0], attrs[0]);
            win_putca(charss[1], attrs[1]);
        }
        if (++hy < g_map_lines) {
            gotoxy(hx, hy);
            win_putca(charss[2], attrs[2]);
            win_putca(charss[3], attrs[3]);
        }
    }
}

/* 12DD:0330 -- draw map hex hx, hy (absolute) with mark kind: a star is
 * drawn framed (0xDA) when planned is set; elsewhere planned -1 restores the
 * saved cells, any other planned draws the mark glyphs over them */
void map_cell(hx, hy, planned, kind)
int hx, hy, planned, kind;
{
    int dyv, dxv, v;

    if ((dxv = hx - g_map_x0) < 0)
        dxv += 34;
    if ((dyv = hy - g_map_y0) < 0)
        dyv += 23;
    v = g_grid[hx][hy];
    if (v < 54 && v > -1) {
        if (planned)
            planned = 0xda;
        star_draw(dxv, dyv, v, 0, planned);
        return;
    }
    if (planned)
        planned = 0xda;
    else if ((planned = v) >= 55)
        planned = 0xe2;
    dyv += odd_col(dxv) + dyv;
    dxv *= 2;
    if (planned == -1) {
        if (g_mapwin->view.left <= dxv && dyv + 1 >= g_mapwin->view.top
            && dxv + 1 < g_mapwin->view.right && dyv < g_map_lines) {
            if (g_mapwin->view.top <= dyv) {
                gotoxy(dxv, dyv);
                win_putca(g_cellch[kind], g_cellattr[kind]);
                gotoxy(dxv + 1, dyv);
                win_putca(g_cellch[kind + 1], g_cellattr[kind + 1]);
            }
            if (++dyv < g_map_lines) {
                gotoxy(dxv, dyv);
                win_putca(g_cellch[kind + 2], g_cellattr[kind + 2]);
                gotoxy(dxv + 1, dyv);
                win_putca(g_cellch[kind + 3], g_cellattr[kind + 3]);
            }
        }
    } else if (g_mapwin->view.left <= dxv && dyv + 1 >= g_mapwin->view.top
               && dxv + 1 < g_mapwin->view.right && dyv < g_map_lines) {
        if (g_mapwin->view.top <= dyv) {
            gotoxy(dxv, dyv);
            win_getcell(&g_cellch[kind], &g_cellattr[kind]);
            win_putca(planned++, 7);
            win_getcell(&g_cellch[kind + 1], &g_cellattr[kind + 1]);
            win_putca(planned++, 7);
        } else
            planned += 2;
        if (++dyv < g_map_lines) {
            gotoxy(dxv, dyv);
            win_getcell(&g_cellch[kind + 2], &g_cellattr[kind + 2]);
            win_putca(planned++, 7);
            win_getcell(&g_cellch[kind + 3], &g_cellattr[kind + 3]);
            win_putca(planned, 7);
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
    int hide2, ip, lenv, j, ch;

    hide2 = 0;
    lenv = str_len2(g_starnames[star]);
    ch = 0;
    for (ip = x; ip >= 0; ip--) {
        gotoxy(ip, y);
        win_getch(&ch);
        if (ch == ' ')
            continue;
        break;
    }
    ip++;
    if (ch >= 'A' && ch <= 'Z' || ch >= 'a' && ch <= 'z')
        ip++;
    if (ip + lenv - 1 > x) {
        for (j = x; j < g_map_cols * 2; j++) {
            gotoxy(j, y);
            win_getch(&ch);
            if (ch == ' ')
                continue;
            break;
        }
        if (j - ip <= lenv)
            hide2 = 1;
    } else
        ip = x - lenv + 1;
    gotoxy(ip, y);
    if (!hide2)
        win_puts(g_starnames[star]);
}

/* 12DD:0955 -- draw the whole map, advanced game: star names, and stars
 * lost_vp of the player's range dimmed */
void map_draw_adv(player, show)
int player, show;
{
    int gyi, gx_c, i0, gy2, gx2, row2, u, ch, col2, kv;
    WINDOW *saved;
    int as, mask0, v2, b0;

    win_current(&saved);
    win_select(g_mapwin);
    g_map_drawn = 1;
    gx_c = g_map_x0;
    if ((gyi = g_map_y0 - 1) < 0)
        gyi += 23;
    gx2 = gx_c;
    if ((gy2 = gyi - 2) < 0)
        gy2 += 23;
    for (row2 = -1; row2 <= g_map_rows; row2++) {
        for (col2 = 0; col2 < g_map_cols; col2++) {
            v2 = g_grid[gx_c][gyi];
            if (v2 == -1)
                hex_blank(col2, row2);
            else if (v2 >= 55)
                hex_putc(v2 * 4 + 6, col2, row2, 7);
            else if (v2 > -1) {
                ch = 0;
                mask0 = 0;
                if (show) {
                    player_at2(&as, &b0, player, v2);
                    if (as || b0) {
                        for (kv = 4; kv > 0; kv--)
                            mask0 = (g_starfleet[v2][kv] > 0) + mask0 * 2;
                        mask0 |= as << (player - 1);
                    }
                    if (b0)
                        ch = 0xce;
                }
                if (g_stars[v2].nova >= 2)
                    ch = 0xde;
                star_draw(col2, row2, v2, mask0, ch);
            }
            if (col2 >= 0 && row2 > 0) {
                v2 = g_grid[gx_c][gy2];
                if (v2 > -1 && v2 < 55) {
                    if (show && g_advanced && !in_range(v2, player))
                        g_mapwin->attr = g_attr_dim;
                    else
                        g_mapwin->attr = 7;
                    star_label(col2 * 2 + 1, row2 * 2 + odd_col(col2) - 2, v2);
                }
            }
            if (++gx_c >= 34)
                gx_c = 0;
            if (++gx2 >= 34)
                gx2 = 0;
        }
        gx_c = g_map_x0;
        if (++gyi >= 23)
            gyi = 0;
        gx2 = g_map_x0;
        if (++gy2 >= 23)
            gy2 = 0;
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
    int gy, gx, iv, row, k2, chw, col0;
    WINDOW *saved;
    int as, v2, mask0, b0, u2, u1;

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
                chw = 0;
                mask0 = 0;
                if (show) {
                    player_at2(&as, &b0, player, v2);
                    if (as || b0) {
                        for (k2 = 4; k2 > 0; k2--)
                            mask0 = (g_starfleet[v2][k2] > 0) + mask0 * 2;
                        mask0 |= as << (player - 1);
                    }
                    if (b0)
                        chw = 0xce;
                }
                if (g_stars[v2].nova >= 2)
                    chw = 0xde;
                star_draw(col0, row, v2, mask0, chw);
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
    WINDOW *savedv;

    win_current(&savedv);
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
    win_select(savedv);
}

/* 12DD:0EDD -- redraw every star on screen, without fleet markers */
void stars_redraw()
{
    int gy, gx, iv, row, col0, vs, u2, u1;

    gx = g_map_x0;
    if ((gy = g_map_y0 - 1) < 0)
        gy += 23;
    for (row = -1; row <= g_map_rows; row++) {
        for (col0 = 0; col0 < g_map_cols; col0++) {
            vs = g_grid[gx][gy];
            if (vs > -1 && vs < 55 && g_stars[vs].nova != 2)
                star_redraw(vs, 1);
            if (++gx >= 34)
                gx = 0;
        }
        gx = g_map_x0;
        if (++gy >= 23)
            gy = 0;
    }
    for (iv = 0; iv < 2; iv++)
        if (g_xeno[iv].on) {
            vs = g_grid[g_xeno[iv].x][g_xeno[iv].y];
            if (vs < 54 && vs > -1)
                map_cell(g_xeno[iv].x, g_xeno[iv].y, 1, iv * 4);
        }
}

/* 12DD:0FE1 -- redraw one star; plain = without fleet markers */
void star_redraw(star, plain)
int star, plain;
{
    int dyv, k, dxv;
    WINDOW *saved;
    int mask0;

    win_current(&saved);
    win_select(g_mapwin);
    if ((dxv = g_stars[star].y - g_map_x0) < 0)
        dxv += 34;
    dyv = g_stars[star].x - g_map_y0;
    if (dyv < -1)
        dyv += 23;
    mask0 = 0;
    if (!plain)
        for (k = 4; k > 0; k--)
            mask0 = (g_starfleet[star][k] != 0) + mask0 * 2;
    star_draw(dxv, dyv, star, mask0, 0);
    win_select(saved);
}

/* 12DD:10A8 -- show the cursor on map hex (y, x), saving the colours */
void cursor_show(y, x)
int y, x;
{
    int at0, ch, visv, dy0, dxs;
    WINDOW *saved;
    register int attr;

    attr = g_2AAC == 1 ? 0x80 : 0x70;
    win_current(&saved);
    win_select(g_mapwin);
    if ((dxs = x - g_map_x0) < 0)
        dxs += 34;
    if ((dy0 = y - g_map_y0) < 0)
        dy0 += 23;
    visv = dxs >= 0 && dxs < g_map_cols && dy0 >= 1 && dy0 < g_map_rows - 1;
    dy0 = dy0 * 2 + odd_col(dxs);
    dxs *= 2;
    if (visv) {
        gotoxy(dxs, dy0);
        win_getcell(&ch, &at0);
        if (at0 < 16)
            g_curattr[0] = at0;
        win_putca(ch, attr);
        win_getcell(&ch, &at0);
        if (at0 < 16)
            g_curattr[1] = at0;
        win_putca(ch, attr);
        gotoxy(dxs, dy0 + 1);
        win_getcell(&ch, &at0);
        if (at0 < 16)
            g_curattr[2] = at0;
        win_putca(ch, attr);
        win_getcell(&ch, &at0);
        if (at0 < 16)
            g_curattr[3] = at0;
        win_putca(ch, attr);
    }
    if (g_fullmap_open) {
        win_select(g_fullmap);
        gotoxy(x * 2, y);
        win_getcell(&ch, &at0);
        if (at0 < 16)
            g_513C = at0;
        win_putca(ch, attr);
    }
    win_select(saved);
}

/* 12DD:1261 -- remove the cursor from map hex (y, x) */
void cursor_hide(y, x)
int y, x;
{
    int ats, ch0, vis, dy, dx;
    WINDOW *savedv;

    win_current(&savedv);
    win_select(g_mapwin);
    if ((dx = x - g_map_x0) < 0)
        dx += 34;
    if ((dy = y - g_map_y0) < 0)
        dy += 23;
    vis = dx >= 0 && dx < g_map_cols && dy >= 1 && dy < g_map_rows - 1;
    dy = dy * 2 + odd_col(dx);
    dx *= 2;
    gotoxy(dx, dy);
    if (vis) {
        win_getcell(&ch0, &ats);
        win_putca(ch0, ats > 15 && g_curattr[0] ? g_curattr[0] : ats);
        win_getcell(&ch0, &ats);
        win_putca(ch0, ats > 15 && g_curattr[1] ? g_curattr[1] : ats);
        gotoxy(dx, dy + 1);
        win_getcell(&ch0, &ats);
        win_putca(ch0, ats > 15 && g_curattr[2] ? g_curattr[2] : ats);
        win_getcell(&ch0, &ats);
        win_putca(ch0, ats > 15 && g_curattr[3] ? g_curattr[3] : ats);
    }
    if (g_fullmap_open) {
        win_select(g_fullmap);
        gotoxy(x * 2, y);
        win_getcell(&ch0, &ats);
        win_putca(ch0, ats > 15 && g_513C ? g_513C : ats);
    }
    win_select(savedv);
}
