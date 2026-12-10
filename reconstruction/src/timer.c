/*
 * timer.c -- tick-based delay and tone, part of the shared utility
 * segment 0F96 (only these two functions are reconstructed so far).
 *
 * delay  0F96:1BBD  (image 0x1151D)
 * tone   0F96:1C08  (image 0x11568)
 *
 * Status: EXACT. Compiles with MSC 4.0 /AM to the original 131 bytes
 * at image 0x1151D (verified with tools/omf.py verify).
 */

#include "rfts.h"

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
