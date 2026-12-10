; speaker.asm -- hand-written assembly helpers inside segment 0F96
; (image 0x1231A-0x12353). These have no C prologue and no __chkstk
; call, so they come from a MASM module, not from the C compiler.
;
; Status: EXACT. The instruction sequence matches the binary.

        .MODEL  LARGE           ; far code; the original used MASM 4.0-style
                                ; SEGMENT directives, see README
        .CODE

        PUBLIC  _spk_on, _spk_off, _spk_freq, _bios_ticks

; 0F96:29BA -- connect PIT channel 2 to the speaker
_spk_on PROC FAR
        in      al, 61h
        or      al, 3
        out     61h, al
        ret
_spk_on ENDP

; 0F96:29C1
_spk_off PROC FAR
        in      al, 61h
        and     al, 0FCh
        out     61h, al
        ret
_spk_off ENDP

; 0F96:29C8 -- spk_freq(int hz): divisor = 1193180 / hz
_spk_freq PROC FAR
        push    bp
        mov     bp, sp
        mov     al, 0B6h        ; ch.2, lo/hi byte, mode 3 (square wave)
        out     43h, al
        mov     ax, 34DCh       ; dx:ax = 0012:34DC = 1193180
        mov     dx, 12h
        div     word ptr [bp+6]
        out     42h, al
        mov     al, ah
        out     42h, al
        pop     bp
        ret
_spk_freq ENDP

; 0F96:29E0 -- long bios_ticks(void): BIOS tick count since midnight.
; If midnight has passed (AL != 0), it adds one day's worth of ticks
; (0x1800B0), so a delay that spans midnight still ends.
_bios_ticks PROC FAR
        mov     ah, 0
        int     1Ah
        or      al, al
        jz      @@ok
        add     dx, 00B0h
        adc     cx, 18h
@@ok:   mov     ax, dx
        mov     dx, cx
        ret
_bios_ticks ENDP

        END
