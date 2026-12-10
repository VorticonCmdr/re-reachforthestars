/*
 * win.c -- text-window library (code segment 0F96, C part)
 *
 * Reconstructed from RFTS.EXE v3.01, image 0x0F960-0x115C2.
 * The assembly half of the segment (0F96:1C63-30AF: screen output,
 * video modes, keyboard, speaker, PCX pictures) is in asm.asm.
 *
 * Status: EXACT -- see tools/verify.sh win (per-function).
 */

#include "rfts.h"

int g_flags_0F5C = 0;   /* DGROUP:0F5C; MSC places an initialised variable
                           after the strings of the function that follows */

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
    g_scr_left = 0;
    if ((g_card == 1 || g_card == 3) && g_hires == 0)
        g_scr_cols = 40;
    else if (g_card == 2)
        g_scr_cols = 90;
    else
        g_scr_cols = 80;
    g_scr_top = 0;
    g_scr_rows = g_card == 2 ? 24 : 25;
    g_scr.left = 0;
    g_scr.right = 80;
    g_scr.top = 0;
    g_scr.bottom = 25;
    g_focus_ch = (g_card == 0 || g_card > 4) ? 0xbf : 0xdc;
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
    int xscale, yscale;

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
        xscale = 1;
        yscale = 1;
        w->border = border;
        w->flags = flags;
        w->view.left = left;
        w->view.top = top;
        w->view.right = right;
        w->view.bottom = bottom;
        w->frame.left = x;
        w->frame.top = y;
        w->frame.right = (border * 2 + right - left) * xscale + x;
        w->frame.bottom = (border * 2 + bottom - top) * yscale + y;
        w->cols = cols;
        w->rows = rows;
        w->_1c = a10;
        w->attr = attr;
        w->title = title;
        w->items = 0;
        w->cur = 0;
        w->shown = 0;
        w->btnmode = 0;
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
    register int len;

    len = 0;
    while (s[len++])
        ;
    return len - 1;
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
    g_xinc = 1;
    g_yinc = 1;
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
    ITEM *it, *next;

    free(w->buf);
    for (it = w->items; it; it = next) {
        next = it->next;
        free(it);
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
void win_settitle(w, title)
WINDOW *w;
char *title;
{
    w->title = title;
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
void item_add(w, x, y, label, flags, value, min, max)
WINDOW *w;
int x, y;
char *label;
int flags, value, min, max;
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
    p->label = label;
    p->flags = flags;
    p->next = 0;
    p->value = value;
    p->min = min;
    p->max = max;
}

/* 0F96:0782 -- change the flags of item n and redraw it */
void item_setflags(w, n, flags)
WINDOW *w;
int n, flags;
{
    ITEM *p;
    WINDOW *oldwin;
    int old_attr;

    for (p = w->items; --n >= 0; p = p->next)
        ;
    p->flags = flags;
    win_current(&oldwin);
    win_select(w);
    old_attr = w->attr;
    item_draw(p);
    w->attr = old_attr;
    win_select(oldwin);
}

/* 0F96:07EB -- draw an item's marker in the two cells left of it */
void item_mark(it)
ITEM *it;
{
    register int attr;

    attr = g_curwin->attr;
    gotoxy(it->x - 2, it->y);
    if (it->flags & 0x200)
        win_putca(0xfb, attr);
    else if (it->flags & 0x1000)
        win_putca(0xfa, attr);
    else if (it->flags & 0x800)
        win_putca(9, attr);
    if (it->flags & 0x1a00)
        win_putca(' ', attr);
}

/* 0F96:0865 -- draw one item in the current window */
void item_draw(it)
ITEM *it;
{
    register int attr;

    attr = g_curwin->attr;
    if (it->flags & ITEM_BUTTON) {
        if (g_page)
            g_curwin->attr = (it->flags & ITEM_BRIGHT) ? 0xf : 7;
        else
            g_curwin->attr = (it->flags & ITEM_BRIGHT) ? g_attr_hi : g_attr_lo;
    } else if (!(it->flags & ITEM_BRIGHT))
        g_curwin->attr = ((g_page ? 7 : g_attr_lo) & 0xf) + (g_curwin->attr & 0xf0);
    if (it->flags & ITEM_TEXT) {
        gotoxy(it->x - str_len2(it->label) - 1, it->y);
        win_puts(it->label);
        gotoxy(it->x, it->y);
        win_puts((char *)it->value);
    } else if (it->flags & ITEM_NUMBER) {
        if (!(it->flags & ITEM_NOLIMITS)) {
            gotoxy(it->x - str_len2(it->label) - 12, it->y);
            win_puts(it->label);
            sprintf(g_tmp, " (%3d-", it->min);
            win_puts(g_tmp);
            sprintf(g_tmp, "%3d)", it->max);
            win_puts(g_tmp);
        }
        gotoxy(it->x, it->y);
        sprintf(g_tmp, "%3d", it->value);
        win_puts(g_tmp);
    } else {
        gotoxy(it->x, it->y);
        win_puts(it->label);
    }
    item_mark(it);
    g_curwin->attr = attr;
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
        video_off();
        scr_swap();
        scr_page(pg);
        g_page = pg;
    }
}

/* 0F96:0AFF -- run a dialog: select item n, then handle keys until a
 * button ends it. Esc toggles between fields and buttons; leaving a
 * field calls cb(w, flags & 0x7e00 | index). Returns the button code
 * (low 7 bits), or -1 if the dialog was cancelled with key 0x153. */
int win_dialog(w, cb, n)
WINDOW *w;
int (*cb)();
int n;
{
    ITEM *it;
    register int idx;
    ITEM *start;
    int key;

    w->cur = 0;
    while (n-- >= 0)
        item_next(&it, w, 1);
    w->cur = it;
    w->btnmode = 0;
    start = it;
    if (w != g_winlist) {
        w->next = g_winlist;
        g_winlist = w;
    }
    win_drawitems(w);
    win_show(w);
    win_select(w);
    if (start == 0)
        win_getkey(w, -1);
    item_hilite(it, 1);
    for (;;) {
        while (!poll_event(&key))
            ;
        if (key == 0x153) {
            win_unlink(w);
            return -1;
        }
        if (key == 0x1b && start) {
            if (w->btnmode) {
                item_hilite(w->cur, 0);
                w->cur = start;
                w->btnmode = 0;
                item_hilite(w->cur, 1);
            } else {
                item_clamp(w);
                item_hilite(w->cur, 0);
                for (idx = 0, it = w->items; w->cur != it; idx++)
                    it = it->next;
                (*cb)(w, (w->cur->flags & 0x7e00) + idx);
                start = w->cur;
                w->cur = 0;
                win_getkey(w, -1);
                if (w->cur == 0) {
                    /* the compiler merges this copy with the one above */
                    w->cur = start;
                    w->btnmode = 0;
                    item_hilite(w->cur, 1);
                }
            }
        } else if ((key = win_input(w, key, cb)) >= 0) {
            if (key & 0x800)
                item_hilite(w->cur, 1);
            else if (key & 0x2000) {
                win_unlink(w);
                return key & 0x7f;
            }
        }
    }
}

/* 0F96:0CD7 -- empty callback */
void win_nop()
{
}

/* 0F96:0CE5 -- read input in w without a callback; strips bit 0x2000 */
int win_getkey(w, key)
WINDOW *w;
int key;
{
    register int k;

    k = win_input(w, key, win_nop);
    return k == -1 ? k : k & ~0x2000;
}

/* 0F96:0D16 -- handle one key in dialog w. Returns an item code
 * (flags & 0x7e00 | index) when a button is chosen, else -1.
 * key < 0 toggles the selection on/off; F1..F9 (0x13B-0x143) pick
 * the n-th button directly. */
int win_input(w, key, cb)
WINDOW *w;
int key;
int (*cb)();
{
    int n;
    ITEM *it, *p;
    int idx;

    if (w->items == 0)
        return -1;
    if (key < 0) {
        if (w->cur == 0) {
            w->btnmode = 1;
            item_next(&it, w, 1);
            item_hilite(it, 1);
            w->cur = it;
        } else {
            item_hilite(w->cur, 0);
            w->cur = 0;
            w->btnmode = 0;
        }
        return -1;
    }
    if (key <= 0x143 && key >= 0x13b) {
        idx = key - 0x13b;
        n = 0;
        it = w->items;
        do {
            if (it->flags & ITEM_BUTTON)
                idx--;
            if (idx >= 0) {
                it = it->next;
                n++;
            }
        } while (idx >= 0 && it);
        if (idx >= 0)
            return -1;
        if (!(it->flags & ITEM_BRIGHT))
            return -1;
        if (w->cur) {
            item_clamp(w);
            (*cb)(w, (w->cur->flags & 0x7e00) + idx);
            item_hilite(w->cur, 0);
        }
        w->cur = 0;
        item_flash(it);
        w->btnmode = 0;
        return (it->flags & 0x7e00) + n;
    }
    if (w->cur == 0) {
        err_puts("Uninitialised Dialog Box");
        return -1;
    }
    switch (key) {
    case 0x0d:
        item_flash(w->cur);
        for (idx = 0, it = w->items; w->cur != it; idx++)
            it = it->next;
        switch (it->flags & (ITEM_TEXT | ITEM_ARROW | ITEM_DOT | ITEM_NUMBER)) {
        default:
            w->cur = 0;
            w->btnmode = 0;
            return (it->flags & 0x7e00) + idx;
        case ITEM_NUMBER:
            if (it->value < it->min) {
                it->value = it->min;
                buzz(1);
            }
            (*cb)(w, idx + 0x7e00);
            item_next(&it, w, 1);
            item_hilite(w->cur, 0);
            item_hilite(it, 1);
            break;
        case ITEM_ARROW:
            it->flags |= ITEM_TICK;
            for (p = w->items; p; p = p->next)
                if (p->flags == it->flags && p != it) {
                    p->flags ^= ITEM_TICK;
                    item_mark(p);
                }
            item_mark(it);
            (*cb)(w, (it->flags & 0x7e00) + idx);
            item_hilite(w->cur, 0);
            item_hilite(it, 1);
            break;
        case ITEM_DOT:
            it->flags ^= ITEM_TICK;
            item_mark(it);
            /* fall through */
        case ITEM_TEXT:
            (*cb)(w, (it->flags & 0x7e00) + idx);
            item_next(&it, w, 1);
            item_hilite(w->cur, 0);
            item_hilite(it, 1);
            break;
        }
        break;
    case 8:
        it = w->cur;
        if ((it->flags & ITEM_TEXT) && (it->flags & ITEM_OFF)) {
            if ((it->flags & 0x7f) > 0) {
                ((char *)it->value)[--it->flags & 0x7f] = ' ';
                item_hilite(it, 0);
            }
            break;
        }
        if ((it->flags & ITEM_NUMBER) && (it->flags & ITEM_OFF)) {
            it->value /= 10;
            item_hilite(it, 0);
            break;
        }
        /* fall through */
    case 0x148:
    case 0x14b:
        item_clamp(w);
        (*cb)(w, (w->cur->flags & 0x7e00) + idx);
        item_next(&it, w, 0);
        item_hilite(w->cur, 0);
        item_hilite(it, 1);
        break;
    case 9:
    case 0x14d:
    case 0x150:
        item_clamp(w);
        (*cb)(w, (w->cur->flags & 0x7e00) + idx);
        item_next(&it, w, 1);
        item_hilite(w->cur, 0);
        item_hilite(it, 1);
        break;
    default:
        it = w->cur;
        if ((it->flags & ITEM_TEXT) && key >= 0x20 && key < 0x7f) {
            if (it->flags & ITEM_OFF) {
                if (((char *)it->value)[it->flags & 0x7f]) {
                    ((char *)it->value)[it->flags & 0x7f] = key;
                    it->flags++;
                    item_hilite(it, 0);
                }
            } else {
                it->flags = (it->flags & 0x7f80) + 1;
                *(char *)it->value = key;
                for (idx = 1; ((char *)it->value)[idx]; idx++)
                    ((char *)it->value)[idx] = ' ';
                item_hilite(it, 0);
            }
        } else if ((it->flags & ITEM_NUMBER) && key >= 0x30 && key <= 0x39) {
            if (it->flags & ITEM_OFF) {
                if (it->value * 10 + key - 0x30 <= it->max) {
                    it->value = it->value * 10 + key - 0x30;
                    item_hilite(it, 0);
                }
            } else if (key - 0x30 <= it->max) {
                it->value = key - 0x30;
                item_hilite(it, 0);
            }
        } else
            buzz(1);
        break;
    }
    if (w->cur != it)
        w->cur = it;
    return -1;
}

/* 0F96:11AA -- clamp the selected item's value (flag 0x4000) */
void item_clamp(w)
WINDOW *w;
{
    ITEM *p;

    p = w->cur;
    if ((p->flags & ITEM_NUMBER) && p->value < p->min) {
        p->value = p->min;
        buzz(1);
    }
}

/* 0F96:11E6 -- flash a button twice, then trill */
void item_flash(it)
ITEM *it;
{
    int i;

    if (it->flags & ITEM_BUTTON) {
        for (i = 0; i < 2; i++) {
            item_hilite(it, 1);
            delay(2L);
            item_hilite(it, 0);
            delay(2L);
        }
        sfx_trill();
    }
}

/* 0F96:124B -- find the next (dir != 0) or previous selectable item */
void item_next(pit, w, dir)
ITEM **pit;
WINDOW *w;
int dir;
{
    ITEM *it, *target;

    if (dir) {
        target = w->cur;
        do {
            if (target == 0)
                target = w->items;
            else
                target = target->next;
            if (target && (target->flags & ITEM_BRIGHT)
                && ((target->flags & ITEM_BUTTON) != 0) == w->btnmode)
                break;
        } while (w->cur != target);
    } else {
        it = w->cur;
        do {
            if ((it->flags & ITEM_BRIGHT)
                && ((it->flags & ITEM_BUTTON) != 0) == w->btnmode)
                target = it;
            if ((it = it->next) == 0)
                it = w->items;
        } while (w->cur != it);
    }
    *pit = target;
}

/* 0F96:1308 -- draw an item highlighted (on) or normal */
void item_hilite(it, on)
ITEM *it;
int on;
{
    int old, i;

    old = g_curwin->attr;
    gotoxy(it->x, it->y);
    if (it->flags & (ITEM_TEXT | ITEM_NUMBER)) {
        if (on)
            it->flags &= ~ITEM_OFF;
        else
            it->flags |= ITEM_OFF;
    }
    if (it->flags & ITEM_BUTTON) {
        if (on)
            g_curwin->attr = (g_page && !g_mono) ? 0x4f : g_attr_btn;
        else
            g_curwin->attr = g_page ? 0xf : g_attr_hi;
    } else
        g_curwin->attr = on ? 0x9f : old;
    if (it->flags & ITEM_TEXT) {
        if (on) {
            for (i = 0; i < (it->flags & 0x7f); i++)
                win_putc(((char *)it->value)[i]);
            win_puts((char *)it->value + i);
        } else
            win_puts((char *)it->value);
    } else if (it->flags & ITEM_NUMBER) {
        sprintf(g_tmp, "%3d", it->value);
        win_puts(g_tmp);
    } else
        win_puts(it->label);
    g_curwin->attr = old;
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

/* 0F96:1477 -- append an event to the queue */
void ev_push(type, key, arg)
int type, key, arg;
{
    EVENT *p, *last;

    p = g_evq;
    last = 0;
    while (p) {
        last = p;
        p = p->next;
    }
    p = (EVENT *)malloc(sizeof(EVENT));
    if (last == 0)
        g_evq = p;
    else
        last->next = p;
    p->type = type;
    p->key = key;
    p->_02 = arg;
    p->next = 0;
}

/* 0F96:14EC -- next event: queued first, else poll the keyboard */
int ev_get(ev)
EVENT *ev;
{
    int key;

    if (g_evq == 0) {
        if (poll_event(&key)) {
            ev->type = 1;
            ev->key = key;
        } else {
            ev->type = 0;
            return 0;
        }
    } else {
        *ev = *g_evq;
        free(g_evq);
        g_evq = ev->next;
    }
    return 1;
}

/* 0F96:1558 */
int point_eq(a, b)
POINT *a, *b;
{
    return a->x == b->x && a->y == b->y;
}

/* 0F96:1583 -- "Choose File" dialog. Lists the files matching pattern
 * (dir_list fills up to 40 names of 8 characters), 8 per page, with an
 * editable name field. On Enter stores the chosen name in *pname and
 * returns 0; returns -1 if cancelled, or dir_list's error code. */
int file_choose(pname, pattern)
char **pname;
char *pattern;
{
    RECT r;
    char fnames[40][9];
    int redraw;
    int index, kc, top_row;
    register int v, k;
    ITEM *ip;
    int total;
    char *cursor;
    char cwd[32];

    if (v = dir_list(fnames, &total, pattern))
        return v;
    g_filewin.next = g_winlist;
    g_winlist = &g_filewin;
    if (g_page) {
        g_filewin.flags = 1;
        g_filewin.frame.left = (g_scr.right - g_filewin.view.right - 2) / 2;
        g_filewin.frame.top = (g_scr.bottom - g_filewin.view.bottom) / 2;
    } else {
        g_filewin.flags = 0;
        g_filewin.frame.left = (g_scr_cols - g_filewin.view.right - 2) / 2;
        g_filewin.frame.top = (g_scr_rows - g_filewin.view.bottom) / 2;
    }
    g_filewin.frame.right = g_filewin.frame.left + g_filewin.view.right
                            - g_filewin.view.left + 2;
    g_filewin.frame.bottom = g_filewin.frame.top + g_filewin.view.bottom
                             - g_filewin.view.top + 2;
    win_select(&g_filewin);
    gotoxy(2, 1);
    if (getcwd(cwd, 30))
        win_puts(cwd);
    win_drawitems(&g_filewin);
    win_show(&g_filewin);

    /* preselect the current name, if it is in the list */
    index = 0;
    kc = 0;
    for (v = 0; kc == 0 && v < total; v++) {
        kc = 1;
        for (k = 0; kc && k < 8; k++)
            if (fnames[v][k] != (*pname)[k])
                kc = 0;
        if (kc)
            index = v;
    }
    top_row = index / 8 * 8;
    g_filewin.items->value = (int)strdup(total ? fnames[index] : "        ");
    g_filewin.items->flags &= 0x7f80;
    g_filewin.btnmode = 0;
    item_hilite(g_filewin.items, 1);
    win_pad(15);

    kc = -1;
    for (;;) {
        redraw = -1;
        if (kc == 0x1b) {
            item_hilite(g_filewin.cur, 0);
            if (g_filewin.btnmode) {
                g_filewin.btnmode = 0;
                g_filewin.cur = g_filewin.items;
                item_hilite(g_filewin.items, 1);
            } else {
                g_filewin.cur = 0;
                win_getkey(&g_filewin, -1);
            }
        } else if (kc == 0x153) {
            win_unlink(&g_filewin);
            return -1;
        } else if (!g_filewin.btnmode && (kc > 0x13c || kc < 0x13b)) {
            ip = g_filewin.items;
            if (kc == 0x0d) {
                *pname = (char *)g_filewin.items->value;
                win_unlink(&g_filewin);
                return 0;
            }
            if (kc == 8 && (ip->flags & ITEM_OFF)) {
                if ((ip->flags & 0x7f) > 0) {
                    *(char *)(ip->value + (--ip->flags & 0x7f)) = ' ';
                    item_hilite(ip, 0);
                }
            } else if (kc == -1)
                redraw = 1;
            else if (kc >= 0x20 && kc < 0x7f) {
                if (ip->flags & ITEM_OFF) {
                    cursor = (char *)(ip->value + (ip->flags & 0x7f));
                    if (*cursor) {
                        *cursor = kc;
                        ip->flags++;
                        item_hilite(ip, 0);
                    }
                } else {
                    ip->flags = (ip->flags & 0x7f80) + 1;
                    *(char *)ip->value = kc;
                    for (v = 1; ((char *)ip->value)[v]; v++)
                        ((char *)ip->value)[v] = ' ';
                    item_hilite(ip, 0);
                }
            } else
                switch (kc) {
                case 8:
                case 0x149:             /* PgUp */
                    if ((top_row -= 8) < 0)
                        top_row = 0;
                    redraw = 0;
                    break;
                case 0x147:             /* Home */
                    top_row = 0;
                    redraw = 0;
                    break;
                case 2:
                case 0x151:             /* PgDn */
                    if ((top_row += 8) < total)
                        redraw = 0;
                    else
                        top_row -= 8;
                    break;
                case 0x14f:             /* End */
                    if ((top_row = total - 8) < 0)
                        top_row = 0;
                    if ((index = total - 1) < 0)
                        index = 0;
                    redraw = 1;
                    break;
                case 0x148:             /* Up */
                    if (index > 0) {
                        if (--index < top_row) {
                            top_row--;
                            redraw = 1;
                        } else
                            redraw = 2;
                    }
                    break;
                case 0x150:             /* Down */
                    if (index < total - 1) {
                        index++;
                        if (index >= top_row + 8) {
                            top_row++;
                            redraw = 1;
                        } else
                            redraw = 3;
                    }
                    break;
                }
            switch (redraw) {
            case 0:                     /* new page: select its first entry */
                index = top_row;
            case 1:                     /* redraw the list */
                for (v = top_row, k = 0; k < 8 && v < total; v++, k++) {
                    gotoxy(4, k + 5);
                    win_puts("  ");
                    win_puts(fnames[v]);
                    win_pad(15);
                }
                rect_set(&r, 4, k + 5, 15, 13);
                rect_clear(&r);
                gotoxy(4, index - top_row + 5);
                win_puts(total > 0 ? "->" : "  No Files");
                break;
            case 2:                     /* moved up one line */
                gotoxy(4, index - top_row + 5);
                win_puts("->");
                gotoxy(4, index - top_row + 6);
                win_puts("  ");
                break;
            case 3:                     /* moved down one line */
                gotoxy(4, index - top_row + 4);
                win_puts("  ");
                gotoxy(4, index - top_row + 5);
                win_puts("->");
                break;
            }
            if (redraw >= 0 && total > 0) {
                free((char *)g_filewin.items->value);
                g_filewin.items->value = (int)strdup(fnames[index]);
                item_hilite(g_filewin.items, 1);
                win_pad(15);
            }
        } else if ((kc = win_getkey(&g_filewin, kc)) == 1) {
            *pname = (char *)g_filewin.items->value;
            win_unlink(&g_filewin);
            return 0;
        } else if (kc == 2) {
            win_unlink(&g_filewin);
            return -1;
        }
        while (!poll_event(&kc))
            ;
    }
}

/* ---- delay, tone, str_len2 (0F96:1BBD-1C62, image 0x1151D-0x115C2).
 * These were once a separate timer.c. They belong to this module: in the
 * EXEPACK relocation table their fixups come before those of the last
 * win functions, which only happens when both are in one data record. */
/* 0F96:1BBD -- busy-wait n BIOS ticks (1/18.2 s). While waiting it
 * keeps calling a background routine when g_idle_hook_on is set
 * (12DD:05C1; probably star twinkle or another animation). */
void delay(n)
long n;
{
    long end;               /* [bp-4] */
    long t;                 /* [bp-8]: the code copies n into a local first */

    /* MSC 4.0 assigns stack slots in symbol-table hash order, not in
     * declaration order: "t", "a" or "start" put this variable at [bp-8]
     * as in the original; "dur", "ticks" or "count" do not. */
    t = n;
    end = bios_ticks() + t;
    while (bios_ticks() < end) {
        if (g_idle_hook_on)
            idle_hook();
    }
}

/* 0F96:1C08 -- play freq Hz for n ticks. With sound off, the speaker
 * stays silent but the wait still happens, so game timing is the same. */
void tone(freq, n)
int freq;
long n;
{
    spk_freq(freq);
    if (g_sound_on)
        spk_on();
    delay(n);
    spk_off();
}

/* 0F96:1C40 -- string length; a second copy of str_len (0F96:03A4),
 * so this file was a separate source module with its own helper. */
int str_len2(s)
char *s;
{
    register int n;

    n = 0;
    while (s[n++])
        ;
    return n - 1;
}
