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
    switch (((w->flags & 7) == 1) * 2 + g_57F6) {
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

/* 0F96:0589 */
void win_set14(w, v)
WINDOW *w;
int v;
{
    w->f14 = v;
    if (w->shown && w->f20)
        win_redraw(w);
}

/* 0F96:05B8 -- set or clear the highlight flag (0x10) */
void win_highlight(w, on)
WINDOW *w;
int on;
{
    if (w->shown && w->f20 && ((w->flags & 0x10) != 0) != on) {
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
    while (g_curwin->f2a - (g_curwin->f20 == 1) - g_curwin->x < n)
        win_putc(' ');
}
