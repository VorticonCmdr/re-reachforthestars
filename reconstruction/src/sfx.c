/*
 * sfx.c -- PC speaker sound effects
 *
 * Reconstructed from RFTS.EXE v3.01, code segment 12A1
 * (unpacked image 0x12A10-0x12DDD, 0x3CE bytes; the last 14 bytes,
 * map_nop, lie in the map segment 12DD).
 *
 * Status: EXACT. With MSC 4.0, "CL /AM /c" (no other flags), this file
 * compiles to the original 960 bytes of segment 12A1 (verified with
 * tools/omf.py verify; only linker-filled bytes are masked).
 *
 * Style: K&R C, as MSC 4.0 accepted it. Names are ours; the original
 * symbols were not shipped. Every function carries its address.
 */

#include "rfts.h"

/* 12A1:0000 -- wait on the title screen for ~6 s (108 ticks) or until
 * an input event arrives, unless bit 1 of g_flags_0F5C is set. */
void title_wait()
{
    long end;               /* [bp-4] */
    char ev[4];             /* [bp-8], filled by poll_event */

    if (g_flags_0F5C & 2)
        return;
    end = bios_ticks() + 108L;
    while (bios_ticks() < end) {
        if (poll_event(ev))
            break;
    }
}

/* 12A1:0048 -- "double warble" (1 call site) */
void sfx_warble()
{
    tone(440, 1L);
    tone(220, 1L);
    tone(440, 1L);
    tone(220, 1L);
}

/* 12A1:009B -- "turn fanfare", called from the turn-counter display */
void sfx_fanfare()
{
    tone(440, 6L);
    tone(586, 18L);
}

/* 12A1:00CA -- "high trill" */
void sfx_trill()
{
    tone(3000, 1L);
    tone(2000, 1L);
    tone(3000, 1L);
}

/* 12A1:010B -- "falling growl".
 * The compiler evaluates i*i first, then multiplies by 15 with
 * (x<<4)-x, so the source was most likely written i*i*15. */
void sfx_growl()
{
    int i;                  /* [bp-2] */

    for (i = 0; i < 10; i++)
        tone((int)(1305480L / (long)(i * i * 15 + 7913)), (long)(i / 2 + 1));
}

/* 12A1:0161 -- "two-note call" */
void sfx_call()
{
    tone(586, 1L);
    tone(879, 6L);
    tone(586, 1L);
    tone(879, 9L);
}

/* 12A1:01B4 -- "descending steps"; also reached through sfx_steps2 */
void sfx_steps()
{
    int i;                  /* [bp-2] */

    for (i = 0; i < 5; i++)
        tone((int)(1305480L / (long)(50 * i + 742)), 2L);
}

/* 12A1:01F9 -- two error buzzes */
void sfx_double_buzz()
{
    buzz(2);
}

/* 12A1:0210 -- "combat blip", planet-attack screen. The loop only runs
 * twice (2000, 2400); 2800 already fails the f < 2500 test. */
void sfx_blip()
{
    int f;                  /* [bp-2] */

    for (f = 2000; f < 2500; f += 400)
        tone(f, 1L);
}

/* 12A1:0241 -- alias of sfx_steps */
void sfx_steps2()
{
    sfx_steps();
}

/* 12A1:0254 -- "zap": a short note, then a falling sweep of 0-tick tones.
 * A duration of 0 ends as soon as delay() starts, so the speed of the
 * sweep depends on the CPU. */
void sfx_zap()
{
    int i;                  /* [bp-2] */

    tone(3518, 2L);
    for (i = 1; i < 10; i++)
        tone((int)(1305480L / (long)(i * i * 50 + 371)), 0L);
}

/* 12A1:02AD -- "ping"
 * The original reserves 2 bytes of locals (mov ax,2 / __chkstk) that
 * are never used: an unused int, probably a leftover from copying a loop
 * function. It is required for a byte-identical match. */
void sfx_ping()
{
    int i;                  /* [bp-2], unused in the original too */

    tone(879, 4L);
}

/* 12A1:02CB -- "high ping" */
void sfx_high_ping()
{
    tone(1759, 3L);
}

/* 12A1:02E8 .. 12A1:0358 -- nine empty hooks, called from game code.
 * Each compiles to: push bp / mov bp,sp / xor ax,ax / call __chkstk /
 * mov sp,bp / pop bp / retf.  They do nothing in the PC version; the names
 * say how the game calls them (inferred, presumably for a port with fonts
 * or a mouse pointer):
 *   hook_bold(1/0)   around measuring and writing heading text
 *   hook_style(9)    right after a dialog window is selected
 *   hook_hline(x,y)  under the Exploration Report's heading
 *   hook_restart(f)  once at start-up, given game_setup
 *   hook_ready()     before the player interacts (combat, turn start, map)
 *   hook_back()      after a window closes and the map is current again */
void hook_02E8() { }   /* never called */
void hook_restart() { }   /* called from 1 site */
void hook_style() { }   /* 2 sites */
void hook_0312() { }   /* never called */
void hook_hline() { }   /* 1 site */
void hook_bold() { }   /* 10 sites: the most-called hook */
void hook_back() { }   /* 9 sites */
void hook_ready() { }   /* 5 sites */
void hook_0358() { }   /* never called */

/* 12A1:0366 -- error buzz, n times */
void buzz(n)
int n;
{
    while (n-- > 0) {
        tone(440, 2L);
        tone(220, 2L);
    }
}

/* 12A1:03A4, 12A1:03B2 -- two more empty hooks, never called */
void hook_03A4() { }
void hook_03B2() { }

/* 12A1:03C0 (= 12DD:0000) -- one more empty function. The map segment
 * begins with it, but it is the last function of this module: in the
 * EXEPACK relocation table, its __chkstk call comes before that of
 * hook_03B2, in one record with it, and map.c's records only end
 * where the original's do if map.c starts after it. */
void map_nop()
{
}
