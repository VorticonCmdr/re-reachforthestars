/*
 * win.c -- text-window library (code segment 0F96, C part)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x0F960-0x115D2.
 * The assembly half of the segment (0F96:1C73-30AF: screen output,
 * keyboard, speaker) is in win_a.asm / speaker.asm.
 *
 * Status: IN PROGRESS -- see tools/verify.sh win (per-function).
 */

#include "rfts.h"

/* 0F96:0000 -- initialise the window system and the file dialog */
void win_init()
{
    g_page = 1;
    g_winlist = 0;
    g_curwin = 0;
    g_winlist1 = 0;
    g_winlist2 = 0;
    scr_init();
    if (g_card == 2) {
        g_hgcbuf = malloc(0x700);
        hgc_font(g_hgcbuf);
    }
    g_5B58 = 0;
    if ((g_card == 1 || g_card == 3) && g_2AAC == 0)
        g_scr_cols = 40;
    else if (g_card == 2)
        g_scr_cols = 90;
    else
        g_scr_cols = 80;
    g_5B56 = 0;
    g_scr_rows = g_card == 2 ? 24 : 25;
    g_scr.left = 0;
    g_scr.right = 80;
    g_scr.top = 0;
    g_scr.bottom = 25;
    g_2956 = (g_card == 0 || g_card > 4) ? 0xbf : 0xdc;
    win_create(&g_filewin, 0, 0, 0, 0, 0x13, 0x10, 0x13, 0x10, 0, 0x1f, 1,
               "Choose File", 0, -1);
    gotoxy(1, 0);
    win_puts("Current Directory");
    item_add(&g_filewin, 2, 3, "", 0x500, 0);
    item_add(&g_filewin, 1, 0xf, "Continue", 0x2100);
    item_add(&g_filewin, 0xa, 0xf, "Cancel", 0x2100);
    g_winlist1 = 0;
}

/* 0F96:0181 -- set up window w and link it in after window "after"
 * (or at the head of its list) */
WINDOW *win_create(w, x, y, left, top, right, bottom, cols, rows, a10,
                   attr, border, title, flags, after)
WINDOW *w;
int x, y, left, top, right, bottom, cols, rows, a10, attr, border;
char *title;
int flags;
WINDOW *after;
{
    register int i, cnt;
    WINDOW **head;
    WINDOW *prev;
    int xf, yf;

    cnt = rows * cols * 2;
    if (w->buf = malloc(cnt)) {
        for (i = 0; i < cnt; ) {
            w->buf[i++] = ' ';
            w->buf[i++] = attr;
        }
        switch (((flags & 7) == 1) * 2 + g_page) {
        case 0:
        case 3:
            head = &g_winlist;
            break;
        case 1:
            head = &g_winlist1;
            break;
        case 2:
            head = &g_winlist2;
            break;
        }
        for (prev = *head; prev != after && prev; prev = prev->next)
            ;
        if (prev == 0) {
            w->next = *head;
            *head = w;
        } else {
            w->next = prev->next;
            prev->next = w;
        }
        if ((flags & 7) == 1)
            ;
        xf = 1;
        yf = 1;
        w->border = border;
        w->flags = flags;
        w->view.left = left;
        w->view.top = top;
        w->view.right = right;
        w->view.bottom = bottom;
        w->frame.left = x;
        w->frame.top = y;
        w->frame.right = (border * 2 + right - left) * xf + x;
        w->frame.bottom = (border * 2 + bottom - top) * yf + y;
        w->cols = cols;
        w->rows = rows;
        w->_1c = a10;
        w->attr = attr;
        w->title = title;
        w->items = 0;
        w->cur = 0;
        w->shown = 0;
        w->_22 = 0;
        win_select(w);
        return w;
    }
    err_puts("Memory Allocation in New Window");
    return 0;
}

/* 0F96:0351 -- print a message on stderr */
void err_puts(s)
char *s;
{
    fprintf(stderr, s);
}

/* 0F96:036B -- write a string at the cursor */
void win_puts(s)
char *s;
{
    int i;

    i = 0;
    while (s[i])
        win_putc(s[i++]);
}

/* 0F96:03A4 -- string length */
int str_len(s)
char *s;
{
    register int n;

    n = 0;
    while (s[n++])
        ;
    return n - 1;
}

/* 0F96:03C7 -- make w the current window */
void win_select(w)
WINDOW *w;
{
    g_curwin = w;
    /* The original tests the window type here and then does the same
     * thing either way: the optimizer drops the branch but keeps the
     * byte "and al,7". An if with an empty body reproduces it. */
    if ((w->flags & 7) == 1)
        ;
    g_32D0 = 1;
    g_2D96 = 1;
}

/* 0F96:03EE */
void win_current(pw)
WINDOW **pw;
{
    *pw = g_curwin;
}

/* 0F96:0404 -- character under the cursor */
void win_getch(pc)
int *pc;
{
    *pc = g_curwin->buf[(g_curwin->row * g_curwin->cols + g_curwin->col) * 2];
}

/* 0F96:0435 -- character and attribute under the cursor */
void win_getcell(pc, pa)
int *pc, *pa;
{
    register int i;

    i = (g_curwin->row * g_curwin->cols + g_curwin->col) * 2;
    *pc = g_curwin->buf[i++];
    *pa = g_curwin->buf[i];
}

/* 0F96:0476 */
void win_close(w)
WINDOW *w;
{
    win_unlink(w);
    win_free(w);
}

/* 0F96:0497 */
void win_free(w)
WINDOW *w;
{
    ITEM *p, *q;

    free(w->buf);
    for (p = w->items; p; p = q) {
        q = p->next;
        free(p);
    }
}

/* 0F96:04D8 -- remove w from its window list */
void win_unlink(w)
WINDOW *w;
{
    WINDOW **head;
    WINDOW *last;

    if (w->shown)
        win_hide(w);
    switch (((w->flags & 7) == 1) * 2 + g_page) {
    case 0:
    case 3:
        head = &g_winlist;
        break;
    case 1:
        head = &g_winlist1;
        break;
    case 2:
        head = &g_winlist2;
        break;
    }
    for (last = *head; last && last->next != w; last = last->next)
        ;
    if (*head == w)
        *head = w->next;
    else if (last)
        last->next = w->next;
    if (w == g_curwin)
        g_curwin = w->next;
}

/* 0F96:0589 -- set the title and redraw */
void win_settitle(w, v)
WINDOW *w;
char *v;
{
    w->title = v;
    if (w->shown && w->border)
        win_redraw(w);
}

/* 0F96:05B8 -- set or clear the highlight flag (0x10) */
void win_highlight(w, on)
WINDOW *w;
int on;
{
    if (w->shown && w->border && ((w->flags & 0x10) != 0) != on) {
        w->flags ^= 0x10;
        win_redraw(w);
    }
}

/* 0F96:05F9 -- highlight only the current window */
void win_focus()
{
    WINDOW *p;

    for (p = g_winlist; p; p = p->next)
        if ((p->flags & 0x10) && p != g_curwin)
            win_highlight(p, 0);
    if (!(g_curwin->flags & 0x10))
        win_highlight(g_curwin, 1);
}

/* 0F96:064D -- blank a rectangle */
void rect_clear(rc)
RECT *rc;
{
    int r, c;

    for (r = rc->top; r < rc->bottom; r++) {
        gotoxy(rc->left, r);
        for (c = rc->left; c < rc->right; c++)
            win_putc(' ');
    }
}

/* 0F96:06A5 */
void win_pad(n)
int n;
{
    while (g_curwin->f2a - (g_curwin->border == 1) - g_curwin->frame.left < n)
        win_putc(' ');
}

/* 0F96:06E3 -- append an item to w's item list */
void item_add(w, x, y, a4, flags, a8, aa, ac)
WINDOW *w;
int x, y, a4, flags, a8, aa, ac;
{
    ITEM *p, *last;

    p = w->items;
    last = 0;
    while (p) {
        last = p;
        p = p->next;
    }
    p = (ITEM *)malloc(sizeof(ITEM));
    if (last == 0)
        w->items = p;
    else
        last->next = p;
    p->x = x;
    p->y = y;
    p->_04 = a4;
    p->flags = flags;
    p->next = 0;
    p->_08 = a8;
    p->_0a = aa;
    p->_0c = ac;
}

/* 0F96:0782 -- change the flags of item n and redraw it */
void item_setflags(w, n, flags)
WINDOW *w;
int n, flags;
{
    ITEM *p;
    WINDOW *oldwin;
    int a;

    for (p = w->items; --n >= 0; p = p->next)
        ;
    p->flags = flags;
    win_current(&oldwin);
    win_select(w);
    a = w->attr;
    item_draw(p);
    w->attr = a;
    win_select(oldwin);
}

/* 0F96:07EB -- draw an item's marker in the two cells left of it */
void item_mark(it)
ITEM *it;
{
    register int a;

    a = g_curwin->attr;
    gotoxy(it->x - 2, it->y);
    if (it->flags & 0x200)
        win_putca(0xfb, a);
    else if (it->flags & 0x1000)
        win_putca(0xfa, a);
    else if (it->flags & 0x800)
        win_putca(9, a);
    if (it->flags & 0x1a00)
        win_putca(' ', a);
}

/* 0F96:0A15 -- draw all items of w */
void win_drawitems(w)
WINDOW *w;
{
    ITEM *p;
    WINDOW *oldwin;

    win_current(&oldwin);
    win_select(w);
    for (p = w->items; p; p = p->next)
        item_draw(p);
    win_select(oldwin);
}

/* 0F96:0A63 -- bring w's display page forward and show w */
void win_raise(w)
WINDOW *w;
{
    page_lists(w->flags & 1);
    page_set(w->flags & 1);
    win_show(w);
}

/* 0F96:0A9D -- swap the window lists when changing page */
void page_lists(pg)
int pg;
{
    if (pg != g_page) {
        if (g_page) {
            g_winlist2 = g_winlist;
            g_winlist = g_winlist1;
        } else {
            g_winlist1 = g_winlist;
            g_winlist = g_winlist2;
        }
    }
}

/* 0F96:0ACE -- switch the display page */
void page_set(pg)
int pg;
{
    if (pg != g_page) {
        scr_23A1();
        scr_2507();
        scr_23C2(pg);
        g_page = pg;
    }
}

/* 0F96:0CD7 -- empty callback */
void win_nop()
{
}

/* 0F96:0CE5 -- read input in w without a callback; strips bit 0x2000 */
int win_getkey(w, a)
WINDOW *w;
int a;
{
    register int k;

    k = win_input(w, a, win_nop);
    return k == -1 ? k : k & ~0x2000;
}

/* 0F96:11AA -- clamp the selected item's value (flag 0x4000) */
void item_clamp(w)
WINDOW *w;
{
    ITEM *p;

    p = w->cur;
    if ((p->flags & 0x4000) && p->_08 < p->_0a) {
        p->_08 = p->_0a;
        buzz(1);
    }
}

/* 0F96:1427 */
void rect_set(r, left, top, right, bottom)
RECT *r;
int left, top, right, bottom;
{
    r->left = left;
    r->top = top;
    r->bottom = bottom;
    r->right = right;
}

/* 0F96:1458 */
void point_set(p, x, y)
POINT *p;
int x, y;
{
    p->x = x;
    p->y = y;
}
