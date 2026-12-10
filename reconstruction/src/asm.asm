; asm.asm -- the hand-written assembly of segment 0F96: screen output for
; every display card, video modes and fonts, the keyboard, the speaker
; and timer, PCX pictures, DOS helpers.
;
; Reconstructed from RFTS.EXE v3.01, image 0x115C3-0x12A0F (0F96:1C63-30AF),
; its data at DGROUP:0FD2-10BD and two far data segments (the shadow
; screen buffer and the fonts). Assembled with MASM 4.0, 5.0 or 5.1 (/MX)
; it gives the original bytes; which assembler SSG used is not known.
;
; It is linked after win.c, which is compiled into the same code segment
; (UTIL_TEXT), so its code begins at 0F96:1C63.
;
; Display cards (g_card, from RFTS.INI):
;   0 EGA (text with its own font)   4 CGA type, written through the BIOS
;   1 CGA                            5, 6 text with font (6: 350 lines)
;   2 Hercules                       7 EGA mode 10h, title picture only
;   3 Tandy
;
; Windows (struct window in rfts.h) are drawn cell by cell: every cell
; goes through put_cell, which skips cells covered by windows in front.
; +28h/+2Ah of a window are the screen row and column being written.
;
; Status: EXACT. tools/verify.sh asm: 5197 bytes, 219/219 references.

UTIL_TEXT	segment byte public 'CODE'
UTIL_TEXT	ends
_DATA	segment word public 'DATA'

	extrn	__psp:word
	extrn	_g_focus_ch:byte
	extrn	_g_hires:byte
	extrn	_g_yinc:word
	extrn	_g_mono:byte
	extrn	_g_xinc:word
	extrn	_g_44D2:word
	extrn	_g_video_flags:byte
	extrn	_g_card:byte
	extrn	_g_curwin:word
	extrn	_g_flags_0F5C:byte
	extrn	_g_hgcbuf:word
	extrn	_g_idle_hook_on:word
	extrn	_g_page:byte
	extrn	_g_winlist:word
	extrn	_g_winlist1:word
	extrn	_g_winlist2:word
_DATA	ends
DGROUP	group	_DATA

	extrn	_idle_hook:far
	extrn	_rand:far

	public	_gotoxy
	public	_win_putc
	public	_win_putca
	public	_win_show
	public	_win_redraw
	public	_win_hide
	public	_rect_attr
	public	_rect_invert
	public	_poll_event
	public	_kbd_flush
	public	_hgc_clear_bottom
	public	_scr_init
	public	_video_off
	public	_scr_page
	public	_scr_swap
	public	_scr_save
	public	_shadow_clear
	public	_dir_list
	public	_spk_on
	public	_spk_off
	public	_spk_freq
	public	_bios_ticks
	public	_set_drive
	public	_rnd
	public	_int24_hook
	public	_int24_unhook
	public	_video_mode
	public	_pcx_load
	public	_buf_free
	public	_mem_claim

_DATA	segment
old_int24	dd	0		; critical-error handler before int24_hook
shadow		dd	0		; the shadow text screen (ASM_BUF)
screen		dd	0		; video memory of the text screen
cell_ptr	dd	0		; video address of the cell being written
buf_seg		dw	0		; DOS block: PCX file or graphics under windows
rect_fill	db	0		; attribute for rect_attr (0: invert)
font8		dd	0		; 8-line font for graphics modes (ASM_TAB)
put_vec		dw	0		; cell writer for the display card
put_tab		dw	offset put_text	; 0 EGA text
		dw	offset put_cga	; 1 CGA
		dw	offset put_hgc	; 2 Hercules
		dw	offset put_tandy	; 3 Tandy
		dw	offset put_bios	; 4 via the BIOS
		dw	offset put_text	; 5 text
		dw	offset put_text	; 6 text
		dw	offset put_ega	; 7 EGA mode 10h

; CRTC registers 0-15 for the CGA (6845), graphics and text page; the
; c variants are for composite monitors (g_5804 bit 1)
crtc_cga_g 	db	38h, 28h, 2Dh, 0Ah, 7Fh, 6, 64h, 70h, 2, 1, 6, 7, 0, 0, 0, 0
crtc_cga_gc	db	38h, 28h, 2Ch, 8, 7Fh, 6, 64h, 70h, 2, 1, 6, 7, 0, 0, 0, 0
crtc_cga_t 	db	71h, 50h, 5Ah, 0Ah, 1Fh, 6, 19h, 1Ch, 2, 7, 20h, 20h, 0, 0, 0, 0
crtc_cga_tc	db	71h, 50h, 58h, 10h, 1Fh, 6, 19h, 1Ch, 2, 7, 20h, 20h, 0, 0, 0, 0
; Hercules: 12 registers, graphics and text
crtc_hgc_g 	db	35h, 2Dh, 2Eh, 7, 5Bh, 2, 57h, 57h, 2, 3, 0, 0
crtc_hgc_t 	db	61h, 50h, 52h, 0Fh, 19h, 6, 19h, 19h, 2, 0Dh, 20h, 20h
; Tandy: 14 registers, text and graphics, normal and composite
crtc_tdy_t 	db	71h, 50h, 5Ah, 0Ah, 1Ch, 1, 19h, 1Ah, 2, 8, 20h, 20h, 0, 0
crtc_tdy_g 	db	71h, 50h, 5Ah, 0Ah, 3Fh, 6, 32h, 38h, 2, 3, 6, 7, 0, 0
crtc_tdy_tc	db	71h, 50h, 58h, 10h, 1Fh, 6, 19h, 1Ch, 2, 7, 20h, 20h, 0, 0
crtc_tdy_gc	db	71h, 50h, 58h, 10h, 3Fh, 6, 32h, 38h, 2, 3, 6, 7, 0, 0
; pixel patterns for the attribute colours: CGA (16), Tandy (35)
pat_cga		db	0, 0FFh, 55h, 0AAh, 0, 0, 0AAh, 0FFh
		db	0, 55h, 0, 0, 0AAh, 0, 0, 0AAh
pat_tdy		db	0, 0FFh, 0FFh, 0, 0, 0, 0, 0FFh
		db	0, 0FFh, 0, 0, 0, 0, 0, 0
		db	0, 0FFh, 0, 0FFh, 0, 0, 0FFh, 0FFh
		db	0, 0, 0, 0, 0FFh, 0, 0, 0FFh
		db	0, 0, 0
_DATA	ends

; the shadow text screen: 80 x 25 cells
ASM_BUF	segment para 'FAR_DATA'
	db	1000h dup (0)
ASM_BUF	ends

; fonts for characters 80h and up: 14 lines (EGA/VGA text, loaded into
; the character generator) and 8 lines (drawn in graphics modes)
ASM_TAB	segment para 'FAR_DATA'
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 9, 3, 7	; 80h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20h, 80h, 0C0h, 0F0h	; 81h
	db	0Fh, 3, 1, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 82h
	db	0E0h, 0C0h, 90h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 83h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 1, 3, 0Fh	; 84h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80h, 90h, 0C0h, 0E0h	; 85h
	db	0Eh, 3, 9, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 86h
	db	70h, 0C0h, 80h, 20h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 87h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0Bh, 7	; 88h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40h, 80h, 50h, 0E0h	; 89h
	db	7, 0Bh, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 8Ah
	db	0E0h, 0D0h, 80h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 8Bh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3, 16h, 7	; 8Ch
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 40h, 0, 0C0h, 0E8h, 0E0h	; 8Dh
	db	7, 17h, 3, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 8Eh
	db	0E0h, 0E8h, 0C0h, 0, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 8Fh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0Bh, 7, 7	; 90h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20h, 0C0h, 60h, 0E8h	; 91h
	db	26h, 7, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 92h
	db	0E0h, 0E0h, 0D0h, 0, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 93h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 3, 7, 17h	; 94h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 80h, 0, 0D0h, 0E0h, 60h	; 95h
	db	7, 7, 0Bh, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 96h
	db	0E8h, 0E0h, 0C0h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 97h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 3, 7, 1Fh	; 98h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 80h, 80h, 0D0h, 0E0h, 0F0h	; 99h
	db	0Fh, 6, 0Bh, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 9Ah
	db	0F8h, 0E0h, 0C0h, 0A0h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 9Bh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 3, 17h, 0Eh	; 9Ch
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 40h, 80h, 0C0h, 0E8h, 0B0h	; 9Dh
	db	0Fh, 17h, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 9Eh
	db	0F0h, 0E8h, 0C0h, 80h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0	; 9Fh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0Bh, 7, 0Fh	; A0h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0A0h, 0C0h, 0E0h, 0F8h	; A1h
	db	1Fh, 7, 3, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; A2h
	db	0F0h, 0A0h, 0D0h, 80h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0	; A3h
	db	0, 0, 0, 0, 0, 0, 0, 0, 2, 10h, 3, 7, 2Fh, 0Fh	; A4h
	db	0, 0, 0, 0, 0, 0, 0, 0, 40h, 8, 0C0h, 0E0h, 0F4h, 70h	; A5h
	db	0Fh, 2Dh, 7, 3, 10h, 2, 0, 0, 0, 0, 0, 0, 0, 0	; A6h
	db	0B0h, 0F4h, 0E0h, 0C0h, 8, 40h, 0, 0, 0, 0, 0, 0, 0, 0	; A7h
	db	0, 0, 0, 0, 0, 0, 0, 0, 9, 0, 3, 27h, 0Fh, 0Fh	; A8h
	db	0, 0, 0, 0, 0, 0, 0, 0, 20h, 0, 0C4h, 0E0h, 0F0h, 0D4h	; A9h
	db	2Fh, 0Fh, 7, 23h, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0	; AAh
	db	0F0h, 0F0h, 64h, 0C0h, 0, 0A0h, 0, 0, 0, 0, 0, 0, 0, 0	; ABh
	db	0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 23h, 7, 0Fh, 2Fh	; ACh
	db	0, 0, 0, 0, 0, 0, 0, 0, 90h, 0, 0C0h, 0E4h, 0F0h, 70h	; ADh
	db	0Fh, 0Fh, 27h, 3, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0	; AEh
	db	0F4h, 0F0h, 0E0h, 0C4h, 0, 20h, 0, 0, 0, 0, 0, 0, 0, 0	; AFh
	db	0, 0, 0, 0, 0, 0, 0, 0, 2, 11h, 7, 1Eh, 7Fh, 3Bh	; B0h
	db	0, 0, 0, 0, 0, 0, 0, 0, 40h, 88h, 0E0h, 0F8h, 0FCh, 0DCh	; B1h
	db	3Fh, 7Fh, 1Dh, 7, 11h, 2, 0, 0, 0, 0, 0, 0, 0, 0	; B2h
	db	0FCh, 0FEh, 0F8h, 0E0h, 88h, 40h, 0, 0, 0, 0, 0, 0, 0, 0	; B3h
	db	0, 0, 0, 0, 0, 0, 0, 0, 9, 1, 7, 5Fh, 3Dh, 3Fh	; B4h
	db	0, 0, 0, 0, 0, 0, 0, 0, 20h, 80h, 0E4h, 0F8h, 0BCh, 0FCh	; B5h
	db	7Fh, 3Eh, 1Fh, 27h, 1, 4, 0, 0, 0, 0, 0, 0, 0, 0	; B6h
	db	0FCh, 0FCh, 0FAh, 0E0h, 80h, 90h, 0, 0, 0, 0, 0, 0, 0, 0	; B7h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; B8h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; B9h
	db	36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h	; BAh
	db	0, 0, 0, 0, 0, 0FEh, 6, 0F6h, 36h, 36h, 36h, 36h, 36h, 36h	; BBh
	db	36h, 36h, 36h, 36h, 36h, 0F6h, 6, 0FEh, 0, 0, 0, 0, 0, 0	; BCh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; BDh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; BEh
	db	0, 0, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0, 0, 0, 0	; BFh
	db	0, 0, 0, 0, 0, 0, 0, 0, 4, 1, 27h, 1Fh, 3Fh, 7Fh	; C0h
	db	0, 0, 0, 0, 0, 0, 0, 0, 90h, 80h, 0E0h, 0FAh, 0BCh, 0ECh	; C1h
	db	37h, 3Fh, 5Fh, 7, 1, 9, 0, 0, 0, 0, 0, 0, 0, 0	; C2h
	db	0FEh, 0FCh, 0B8h, 0E4h, 80h, 20h, 0, 0, 0, 0, 0, 0, 0, 0	; C3h
	db	0, 0, 0, 0, 0, 0, 0, 78h, 10h, 1Dh, 1Dh, 10h, 78h, 0	; C4h
	db	0, 0, 0, 0, 0, 0, 0, 0, 13h, 7Eh, 78h, 0, 0, 0	; C5h
	db	0, 0, 0, 0F7h, 24h, 78h, 0, 0, 0, 0, 0, 0, 0, 0	; C6h
	db	0, 0B0h, 88h, 0FEh, 88h, 0B0h, 0, 0, 0, 0, 0, 0, 0, 0	; C7h
	db	36h, 36h, 36h, 36h, 36h, 37h, 30h, 3Fh, 0, 0, 0, 0, 0, 0	; C8h
	db	0, 0, 0, 0, 0, 3Fh, 30h, 37h, 36h, 36h, 36h, 36h, 36h, 36h	; C9h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; CAh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; CBh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; CCh
	db	0, 0, 0, 0, 0, 0FFh, 0, 0FFh, 0, 0, 0, 0, 0, 0	; CDh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8	; CEh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0C0h, 40h, 30h, 10h	; CFh
	db	8, 4, 2, 11h, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D0h
	db	10h, 0A0h, 40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D1h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8	; D2h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 10h, 80h, 48h, 20h, 10h	; D3h
	db	8, 0Ch, 2, 3, 10h, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D4h
	db	50h, 20h, 40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D5h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8	; D6h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 20h, 88h, 40h, 20h, 30h	; D7h
	db	8, 4, 13h, 1, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D8h
	db	10h, 20h, 40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; D9h
	db	0, 0, 0, 0, 0, 0, 0, 0, 2, 10h, 5, 0Ah, 25h, 0Bh	; DAh
	db	0, 0, 0, 0, 0, 0, 0, 0, 40h, 8, 0A0h, 50h, 0A4h, 0D0h	; DBh
	db	0Bh, 25h, 0Ah, 5, 20h, 2, 0, 0, 0, 0, 0, 0, 0, 0	; DCh
	db	0D0h, 0A4h, 50h, 0A0h, 8, 40h, 0, 0, 0, 0, 0, 0, 0, 0	; DDh
	db	0, 0, 0, 0, 0, 0, 0, 25h, 50h, 20h, 40h, 4Ah, 0, 81h	; DEh
	db	0, 0, 0, 0, 0, 0, 0, 20h, 0Ah, 94h, 2, 20h, 1, 4	; DFh
	db	21h, 0, 2Ch, 90h, 21h, 0, 29h, 2, 0, 0, 0, 0, 0, 0	; E0h
	db	80h, 1, 20h, 2, 8, 94h, 28h, 80h, 0, 0, 0, 0, 0, 0	; E1h
	db	0, 0, 40h, 1, 10h, 80h, 0, 49h, 0, 0, 6, 10h, 1, 42h	; E2h
	db	0, 0, 2, 8, 4, 20h, 0, 2, 10h, 0C2h, 20h, 40h, 8, 60h	; E3h
	db	9, 1, 4, 24h, 9, 2, 8, 50h, 0Ah, 30h, 80h, 1, 0, 10h	; E4h
	db	0, 48h, 80h, 10h, 40h, 0, 48h, 10h, 0, 0, 20h, 4, 0, 0	; E5h
	db	0, 0, 0, 0, 7Eh, 42h, 42h, 42h, 42h, 42h, 7Eh, 0, 0, 0	; E6h
	db	0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 0, 0, 42h, 0	; E7h
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 0, 0, 42h, 0	; E8h
	db	0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 0, 0, 42h, 0	; E9h
	db	0, 0, 0, 42h, 0, 0, 0, 0, 0, 0, 6, 6, 46h, 0	; EAh
	db	0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 6, 6, 46h, 0	; EBh
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 6, 6, 46h, 0	; ECh
	db	0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 6, 6, 46h, 0	; EDh
	db	0, 0, 0, 42h, 0, 0, 0, 0, 0, 0, 60h, 60h, 62h, 0	; EEh
	db	0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 60h, 60h, 62h, 0	; EFh
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 60h, 60h, 62h, 0	; F0h
	db	0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 60h, 60h, 62h, 0	; F1h
	db	0, 0, 0, 42h, 0, 0, 0, 0, 0, 0, 66h, 66h, 66h, 0	; F2h
	db	0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 66h, 66h, 66h, 0	; F3h
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 66h, 66h, 66h, 0	; F4h
	db	0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 66h, 66h, 66h, 0	; F5h
	db	0, 0, 0, 0, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 0, 0, 0	; F6h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; F7h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; F8h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0	; F9h
	db	0, 0, 0, 0, 0, 0, 0, 18h, 0, 0, 0, 0, 0, 0	; FAh
	db	0, 0Fh, 0Ch, 0Ch, 0Ch, 0Ch, 0Ch, 0ECh, 6Ch, 3Ch, 1Ch, 0, 0, 0	; FBh
font8_tab	label	byte
	db	0, 0, 0, 0, 1, 9, 3, 7	; 80h
	db	0, 0, 0, 0, 20h, 80h, 0C0h, 0F0h	; 81h
	db	0Fh, 3, 1, 4, 0, 0, 0, 0	; 82h
	db	0E0h, 0C0h, 90h, 80h, 0, 0, 0, 0	; 83h
	db	0, 0, 0, 0, 4, 1, 3, 0Fh	; 84h
	db	0, 0, 0, 0, 80h, 90h, 0C0h, 0E0h	; 85h
	db	0Eh, 3, 9, 1, 0, 0, 0, 0	; 86h
	db	70h, 0C0h, 80h, 20h, 0, 0, 0, 0	; 87h
	db	0, 0, 0, 0, 2, 1, 0Bh, 7	; 88h
	db	0, 0, 0, 0, 40h, 80h, 50h, 0E0h	; 89h
	db	7, 0Bh, 1, 2, 0, 0, 0, 0	; 8Ah
	db	0E0h, 0D0h, 80h, 40h, 0, 0, 0, 0	; 8Bh
	db	0, 0, 0, 2, 0, 3, 16h, 7	; 8Ch
	db	0, 0, 0, 40h, 0, 0C0h, 0E8h, 0E0h	; 8Dh
	db	7, 17h, 3, 0, 2, 0, 0, 0	; 8Eh
	db	0E0h, 0E8h, 0C0h, 0, 40h, 0, 0, 0	; 8Fh
	db	0, 0, 0, 1, 0, 0Bh, 7, 7	; 90h
	db	0, 0, 0, 0, 20h, 0C0h, 60h, 0E8h	; 91h
	db	26h, 7, 3, 4, 0, 0, 0, 0	; 92h
	db	0E0h, 0E0h, 0D0h, 0, 80h, 0, 0, 0	; 93h
	db	0, 0, 0, 0, 4, 3, 7, 17h	; 94h
	db	0, 0, 0, 80h, 0, 0D0h, 0E0h, 60h	; 95h
	db	7, 7, 0Bh, 0, 1, 0, 0, 0	; 96h
	db	0E8h, 0E0h, 0C0h, 40h, 0, 0, 0, 0	; 97h
	db	0, 0, 0, 0, 5, 3, 7, 1Fh	; 98h
	db	0, 0, 0, 80h, 80h, 0D0h, 0E0h, 0F0h	; 99h
	db	0Fh, 6, 0Bh, 1, 1, 0, 0, 0	; 9Ah
	db	0F8h, 0E0h, 0C0h, 0A0h, 0, 0, 0, 0	; 9Bh
	db	0, 0, 0, 2, 1, 3, 17h, 0Eh	; 9Ch
	db	0, 0, 0, 40h, 80h, 0C0h, 0E8h, 0B0h	; 9Dh
	db	0Fh, 17h, 3, 1, 2, 0, 0, 0	; 9Eh
	db	0F0h, 0E8h, 0C0h, 80h, 40h, 0, 0, 0	; 9Fh
	db	0, 0, 0, 1, 1, 0Bh, 7, 0Fh	; A0h
	db	0, 0, 0, 0, 0A0h, 0C0h, 0E0h, 0F8h	; A1h
	db	1Fh, 7, 3, 5, 0, 0, 0, 0	; A2h
	db	0F0h, 0A0h, 0D0h, 80h, 80h, 0, 0, 0	; A3h
	db	0, 0, 2, 10h, 3, 7, 2Fh, 0Fh	; A4h
	db	0, 0, 40h, 8, 0C0h, 0E0h, 0F4h, 70h	; A5h
	db	0Fh, 2Dh, 7, 3, 10h, 2, 0, 0	; A6h
	db	0B0h, 0F4h, 0E0h, 0C0h, 8, 40h, 0, 0	; A7h
	db	0, 0, 9, 0, 3, 27h, 0Fh, 0Fh	; A8h
	db	0, 0, 20h, 0, 0C4h, 0E0h, 0F0h, 0D4h	; A9h
	db	2Fh, 0Fh, 7, 23h, 0, 4, 0, 0	; AAh
	db	0F0h, 0F0h, 64h, 0C0h, 0, 0A0h, 0, 0	; ABh
	db	0, 0, 4, 0, 23h, 7, 0Fh, 2Fh	; ACh
	db	0, 0, 90h, 0, 0C0h, 0E4h, 0F0h, 70h	; ADh
	db	0Fh, 0Fh, 27h, 3, 0, 9, 0, 0	; AEh
	db	0F4h, 0F0h, 0E0h, 0C4h, 0, 20h, 0, 0	; AFh
	db	0, 0, 2, 11h, 7, 1Eh, 7Fh, 3Bh	; B0h
	db	0, 0, 40h, 88h, 0E0h, 0F8h, 0FCh, 0DCh	; B1h
	db	3Fh, 7Fh, 1Dh, 7, 11h, 2, 0, 0	; B2h
	db	0FCh, 0FEh, 0F8h, 0E0h, 88h, 40h, 0, 0	; B3h
	db	0, 0, 9, 1, 7, 5Fh, 3Dh, 3Fh	; B4h
	db	0, 0, 20h, 80h, 0E4h, 0F8h, 0BCh, 0FCh	; B5h
	db	7Fh, 3Eh, 1Fh, 27h, 1, 4, 0, 0	; B6h
	db	0FCh, 0FCh, 0FAh, 0E0h, 80h, 90h, 0, 0	; B7h
	db	0, 0, 0, 0, 0, 0, 0, 0	; B8h
	db	0, 0, 0, 0, 0, 0, 0, 0	; B9h
	db	14h, 14h, 14h, 14h, 14h, 14h, 14h, 14h	; BAh
	db	0, 0, 0FCh, 4, 0F4h, 14h, 14h, 14h	; BBh
	db	14h, 14h, 0F4h, 4, 0FCh, 0, 0, 0	; BCh
	db	0, 0, 0, 0, 0, 0, 0, 0	; BDh
	db	0, 0, 0, 0, 0, 0, 0, 0	; BEh
	db	0FFh, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0	; BFh
	db	0, 0, 4, 1, 27h, 1Fh, 3Fh, 7Fh	; C0h
	db	0, 0, 90h, 80h, 0E0h, 0FAh, 0BCh, 0ECh	; C1h
	db	37h, 3Fh, 5Fh, 7, 1, 9, 0, 0	; C2h
	db	0FEh, 0FCh, 0B8h, 0E4h, 80h, 20h, 0, 0	; C3h
	db	0, 78h, 10h, 1Dh, 1Dh, 10h, 78h, 0	; C4h
	db	0, 0, 13h, 7Eh, 78h, 0, 0, 0	; C5h
	db	0, 0, 0, 0F7h, 24h, 78h, 0, 0	; C6h
	db	0, 0B0h, 88h, 0FEh, 88h, 0B0h, 0, 0	; C7h
	db	14h, 14h, 17h, 10h, 1Fh, 0, 0, 0	; C8h
	db	0, 0, 1Fh, 10h, 17h, 14h, 14h, 14h	; C9h
	db	0, 0, 0, 0, 0, 0, 0, 0	; CAh
	db	0, 0, 0, 0, 0, 0, 0, 0	; CBh
	db	0, 0, 0, 0, 0, 0, 0, 0	; CCh
	db	0, 0, 0FFh, 0, 0FFh, 0, 0, 0	; CDh
	db	0, 0, 0, 0, 1, 2, 4, 8	; CEh
	db	0, 0, 0, 8, 0C0h, 40h, 30h, 10h	; CFh
	db	8, 4, 2, 11h, 4, 0, 0, 0	; D0h
	db	10h, 0A0h, 40h, 80h, 0, 0, 0, 0	; D1h
	db	0, 0, 0, 0, 1, 2, 4, 8	; D2h
	db	0, 0, 0, 10h, 80h, 48h, 20h, 10h	; D3h
	db	8, 0Ch, 2, 3, 10h, 0, 0, 0	; D4h
	db	50h, 20h, 40h, 80h, 0, 0, 0, 0	; D5h
	db	0, 0, 0, 0, 1, 2, 4, 8	; D6h
	db	0, 0, 0, 20h, 88h, 40h, 20h, 30h	; D7h
	db	8, 4, 13h, 1, 8, 0, 0, 0	; D8h
	db	10h, 20h, 40h, 80h, 0, 0, 0, 0	; D9h
	db	0, 0, 2, 10h, 5, 0Ah, 25h, 0Bh	; DAh
	db	0, 0, 40h, 8, 0A0h, 50h, 0A4h, 0D0h	; DBh
	db	0Bh, 25h, 0Ah, 5, 20h, 2, 0, 0	; DCh
	db	0D0h, 0A4h, 50h, 0A0h, 8, 40h, 0, 0	; DDh
	db	0, 25h, 50h, 20h, 40h, 4Ah, 0, 81h	; DEh
	db	0, 20h, 0Ah, 94h, 2, 20h, 1, 4	; DFh
	db	21h, 0, 2Ch, 90h, 21h, 0, 29h, 2	; E0h
	db	80h, 1, 20h, 2, 8, 94h, 28h, 80h	; E1h
	db	0, 8, 4, 1, 0, 54h, 2Ah, 43h	; E2h
	db	0, 2, 50h, 8, 2, 60h, 88h, 30h	; E3h
	db	28h, 7, 18h, 2, 20h, 0C3h, 28h, 0	; E4h
	db	80h, 22h, 10h, 0C0h, 4, 0, 10h, 0	; E5h
	db	0, 7Eh, 42h, 42h, 42h, 42h, 7Eh, 0	; E6h
	db	0, 62h, 60h, 60h, 0, 0, 0, 42h	; E7h
	db	0, 46h, 6, 6, 0, 0, 0, 42h	; E8h
	db	0, 66h, 66h, 66h, 0, 0, 0, 42h	; E9h
	db	0, 42h, 0, 0, 0, 6, 6, 46h	; EAh
	db	0, 62h, 60h, 60h, 0, 6, 6, 46h	; EBh
	db	0, 46h, 6, 6, 0, 6, 6, 46h	; ECh
	db	0, 66h, 66h, 66h, 0, 6, 6, 46h	; EDh
	db	0, 42h, 0, 0, 0, 60h, 60h, 62h	; EEh
	db	0, 62h, 60h, 60h, 0, 60h, 60h, 62h	; EFh
	db	0, 46h, 6, 6, 0, 60h, 60h, 62h	; F0h
	db	0, 66h, 66h, 66h, 0, 60h, 60h, 62h	; F1h
	db	0, 42h, 0, 0, 0, 66h, 66h, 66h	; F2h
	db	0, 62h, 60h, 60h, 0, 66h, 66h, 66h	; F3h
	db	0, 46h, 6, 6, 0, 66h, 66h, 66h	; F4h
	db	0, 66h, 66h, 66h, 0, 66h, 66h, 66h	; F5h
	db	0, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 0	; F6h
	db	0, 0, 0, 0, 0, 0, 0, 0	; F7h
	db	0, 0, 0, 0, 0, 0, 0, 0	; F8h
	db	0, 0, 0, 0, 0, 0, 0, 0	; F9h
	db	0, 0, 0, 0, 18h, 0, 0, 0	; FAh
	db	0Fh, 0Ch, 0Ch, 0Ch, 0ECh, 6Ch, 3Ch, 1Ch	; FBh
	db	0, 0, 0, 0, 0, 0, 0, 0	; FCh
ASM_TAB	ends

UTIL_TEXT	segment
	assume	cs:UTIL_TEXT, ds:DGROUP

; 0F96:1C63 -- pixel doubling: 2 bits -> 4 bits (with xlat)
pix2x	db	0, 3, 0Ch, 0Fh, 30h, 33h, 3Ch, 3Fh
	db	0C0h, 0C3h, 0CCh, 0CFh, 0F0h, 0F3h, 0FCh, 0FFh

; 0F96:1C73 -- gotoxy(x, y): move the cursor of the current window (g_curwin) to
; column x, row y of its buffer, and compute the screen position (+28h
; row, +2Ah column) and the video address of that cell in cell_ptr.
_gotoxy	proc	far
	push	bp
	mov	bp, sp
	mov	bx, word ptr _g_curwin
	mov	cx, word ptr [bx+20h]
	mov	ax, word ptr [bp+8]
	mov	word ptr [bx+24h], ax
	add	ax, cx
	add	ax, word ptr [bx]
	mov	word ptr [bx+28h], ax
	mov	dx, word ptr [bp+6]
	mov	word ptr [bx+26h], dx
	add	dx, cx
	add	dx, word ptr [bx+2]
	mov	word ptr [bx+2Ah], dx
	mov	cl, byte ptr _g_card
	jcxz	gxy_text
	cmp	cl, 5
	jae	gxy_text
	test	byte ptr _g_page, 1
	jne	gxy_text
	dec	cl
	je	gxy_cga
	dec	cl
	je	gxy_hgc
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	shl	bx, 1
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	gxy_store
	add	ax, bx
	jmp	short gxy_store
gxy_hgc:
	test	ax, 1
	je	gxy_hgc_bank
	add	dx, 4000h
gxy_hgc_bank:
	mov	bx, ax
	shl	ax, 1
	shl	ax, 1
	shr	bx, 1
	sbb	ax, bx
	mov	cx, 5Ah
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short gxy_store
gxy_cga:
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	gxy_store
	add	ax, bx
gxy_store:
	mov	word ptr cell_ptr, ax
	pop	bp
	ret
gxy_text:
	mov	cl, 50h
	mov	bx, dx
	mul	cx
	add	ax, bx
	shl	ax, 1
	jmp	short gxy_store
_gotoxy	endp

; 0F96:1D09 -- win_putc(c): write character c with the window's attribute (+1Ah) at
; the cursor, into the buffer and, if the window is shown, onto the
; screen; then advance the cursor.
_win_putc	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr _g_curwin
	call	cur_inside
	mov	dx, word ptr [bx+12h]
	mov	ax, word ptr [bx+24h]
	mul	dl
	add	ax, word ptr [bx+26h]
	shl	ax, 1
	mov	si, word ptr [bx+18h]
	add	si, ax
	mov	al, byte ptr [bp+6]
	mov	ah, byte ptr [bx+1Ah]
	cmp	ax, word ptr [si]
	je	putc_advance
	mov	word ptr [si], ax
	test	byte ptr [bx+16h], 0FFh
	je	putc_advance
	call	put_cell
putc_advance:
	inc	word ptr [bx+26h]
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	si
	pop	bp
	ret
_win_putc	endp

; 0F96:1D49 -- win_putca(c, attr): as win_putc, with attribute attr.
_win_putca	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr _g_curwin
	call	cur_inside
	mov	dx, word ptr [bx+12h]
	mov	ax, word ptr [bx+24h]
	mul	dl
	add	ax, word ptr [bx+26h]
	shl	ax, 1
	mov	si, word ptr [bx+18h]
	add	si, ax
	mov	al, byte ptr [bp+6]
	mov	ah, byte ptr [bp+8]
	cmp	ax, word ptr [si]
	je	putca_advance
	mov	word ptr [si], ax
	test	byte ptr [bx+16h], 0FFh
	je	putca_advance
	call	put_cell
putca_advance:
	inc	word ptr [bx+26h]
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	si
	pop	bp
	ret
_win_putca	endp

; 0F96:1D89 -- cur_inside: carry set when the cursor of window bx lies inside its
; buffer (row < +12h, column < +10h).
cur_inside	proc	near
	mov	ax, word ptr [bx+26h]
	cmp	ax, word ptr [bx+12h]
	jae	inside_no
	mov	ax, word ptr [bx+24h]
	cmp	ax, word ptr [bx+10h]
	jae	inside_no
	ret
inside_no:
	ret
	nop
	nop
	jmp	short inside_no
cur_inside	endp

; 0F96:1D9F -- put_cell: show the character/attribute in ax at window bx's screen
; position (+28h, +2Ah), unless a window in front of it covers that
; place. The writer for the display card is reached through put_vec.
; The four instructions after the first jmp are never executed: the
; jmp skips a choice between the window lists of the two pages.
put_cell	proc	near
	push	cx
	mov	si, word ptr _g_winlist
	mov	cl, byte ptr [bx+1Eh]
	and	cl, 1
	mov	ch, cl
	xor	cl, byte ptr _g_page
	je	pc_win_loop
	jmp	pc_hidden
	mov	si, word ptr _g_winlist2
	cmp	ch, 1
	je	pc_win_loop
	mov	si, word ptr _g_winlist1
pc_win_loop:
	cmp	bx, si
	je	pc_visible
	test	byte ptr [si+16h], 0FFh
	je	pc_next_win
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	pc_next_win
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	pc_next_win
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	pc_next_win
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	pc_next_win
pc_hidden:
	pop	cx
	ret
pc_next_win:
	mov	si, word ptr [si+2Ch]
	jmp	short pc_win_loop
pc_visible:
	pop	cx
	call	cell_addr
	jmp	word ptr put_vec
put_cell	endp

; 0F96:1DFC -- win_show(w): put window w on the screen: save what is under it
; (graphics modes, g_flags_0F5C bit 0), draw the frame if it has a
; border, then show its buffer from the view rectangle.
_win_show	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr [bp+6]
	mov	word ptr [bx+16h], 1
	test	byte ptr _g_flags_0F5C, 1
	je	show_saved
	call	under_save
show_saved:
	push	word ptr [bx+2Ah]
	push	word ptr [bx+28h]
	mov	ax, word ptr [bx+2]
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	mov	word ptr [bx+28h], ax
	cmp	byte ptr [bx+20h], 1
	jne	show_body
	call	frame_draw
show_body:
	mov	di, word ptr [bx+0Ch]
	mov	dx, word ptr [bx+12h]
	mov	ax, word ptr [bx+8]
	sub	di, ax
	mul	dl
	add	ax, word ptr [bx+0Ah]
	shl	ax, 1
	mov	si, word ptr [bx+18h]
	add	si, ax
	mov	cx, word ptr [bx+0Eh]
	sub	cx, word ptr [bx+0Ah]
	sub	dx, cx
	shl	dx, 1
show_row_loop:
	push	word ptr [bx+2Ah]
	push	cx
show_col_loop:
	lodsw
	push	si
	push	di
	push	dx
	call	put_cell
	mov	dx, word ptr _g_xinc
	add	word ptr [bx+2Ah], dx
	pop	dx
	pop	di
	pop	si
	loop	show_col_loop
	add	si, dx
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	pop	cx
	pop	word ptr [bx+2Ah]
	dec	di
	jne	show_row_loop
	pop	word ptr [bx+28h]
	pop	word ptr [bx+2Ah]
	pop	di
	pop	si
	pop	bp
	ret
_win_show	endp

; 0F96:1E7E -- frame_top: draw the top edge of window bx with its title.
frame_top	proc	near
	mov	ah, byte ptr [bx+1Ah]
	mov	al, 0C9h
	cmp	word ptr _g_page, 1
	jne	ftop_corner
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	ftop_corner
	test	byte ptr [bx+1Eh], 10h
	je	ftop_corner
	mov	al, 0DCh
ftop_corner:
	call	put_cell
	inc	word ptr [bx+2Ah]
	mov	cx, word ptr [bx+0Eh]
	sub	cx, word ptr [bx+0Ah]
	mov	si, word ptr [bx+14h]
	or	si, si
	je	ftop_right
	mov	al, 0
ftop_strlen:
	inc	si
	cmp	byte ptr [si-1], al
	loopne	ftop_strlen
	shr	cx, 1
	mov	al, 0CDh
	test	byte ptr [bx+1Eh], 10h
	je	ftop_left_loop
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	ftop_left_loop
	mov	al, byte ptr _g_focus_ch
ftop_left_loop:
	call	put_cell
	inc	word ptr [bx+2Ah]
	loop	ftop_left_loop
	mov	si, word ptr [bx+14h]
ftop_title_loop:
	lodsb
	cmp	al, 0
	je	ftop_right
	push	si
	call	put_cell
	inc	word ptr [bx+2Ah]
	pop	si
	jmp	short ftop_title_loop
ftop_right:
	mov	cx, word ptr [bx+6]
	dec	cx
	mov	al, 0CDh
	test	byte ptr [bx+1Eh], 10h
	je	ftop_right_loop
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	ftop_right_loop
	mov	al, byte ptr _g_focus_ch
ftop_right_loop:
	cmp	word ptr [bx+2Ah], cx
	jae	ftop_rcorner
	call	put_cell
	inc	word ptr [bx+2Ah]
	jmp	short ftop_right_loop
ftop_rcorner:
	mov	al, 0BBh
	cmp	word ptr _g_page, 1
	jne	ftop_rcorner_put
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	ftop_rcorner_put
	test	byte ptr [bx+1Eh], 10h
	je	ftop_rcorner_put
	mov	al, 0DCh
ftop_rcorner_put:
	call	put_cell
	ret
frame_top	endp

; 0F96:1F25 -- frame_draw: draw the whole frame of window bx (double lines).
frame_draw	proc	near
	call	frame_top
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	al, 0BAh
fdraw_right_loop:
	inc	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jae	fdraw_left
	call	put_cell
	jmp	short fdraw_right_loop
fdraw_left:
	mov	cx, word ptr [bx+2]
	mov	word ptr [bx+2Ah], cx
	mov	cx, word ptr [bx]
fdraw_left_loop:
	dec	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jbe	fdraw_bottom
	call	put_cell
	jmp	short fdraw_left_loop
fdraw_bottom:
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	word ptr [bx+28h], cx
	mov	al, 0C8h
	call	put_cell
	inc	word ptr [bx+2Ah]
	mov	al, 0CDh
	mov	cx, word ptr [bx+6]
	dec	cx
fdraw_bottom_loop:
	call	put_cell
	inc	word ptr [bx+2Ah]
	cmp	word ptr [bx+2Ah], cx
	jb	fdraw_bottom_loop
	mov	al, 0BCh
	call	put_cell
	mov	ax, word ptr [bx+2]
	inc	ax
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	inc	ax
	mov	word ptr [bx+28h], ax
	ret
frame_draw	endp

; 0F96:1F83 -- win_redraw(w): redraw the top edge of the frame (the title) of w.
_win_redraw	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr [bp+6]
	push	word ptr [bx+2Ah]
	push	word ptr [bx+28h]
	mov	ax, word ptr [bx+2]
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	mov	word ptr [bx+28h], ax
	call	frame_top
	pop	word ptr [bx+28h]
	pop	word ptr [bx+2Ah]
	pop	di
	pop	si
	pop	bp
	ret
_win_redraw	endp

; 0F96:1FA9 -- win_hide(w): take window w off the screen: restore the graphics saved
; by win_show, or redraw every cell from the windows behind it.
_win_hide	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr [bp+6]
	xor	ax, ax
	mov	word ptr [bx+16h], ax
	test	byte ptr _g_flags_0F5C, 1
	je	hide_redraw
	call	under_restore
	pop	di
	pop	si
	pop	bp
	ret
hide_redraw:
	push	word ptr [bx+2Ah]
	push	word ptr [bx+28h]
	mov	di, word ptr [bx+0Ch]
	mov	ax, word ptr [bx+8]
	sub	di, ax
	mov	cx, word ptr [bx+0Eh]
	sub	cx, word ptr [bx+0Ah]
	mov	ax, word ptr [bx+20h]
	add	ax, ax
	add	di, 2
	add	di, ax
	add	cx, ax
	mov	ax, word ptr [bx+2]
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	sub	ax, word ptr _g_yinc
	jae	hide_top_ok
	add	ax, word ptr _g_yinc
	dec	di
hide_top_ok:
	mov	word ptr [bx+28h], ax
hide_row_loop:
	push	word ptr [bx+2Ah]
	push	cx
hide_col_loop:
	push	cx
	push	di
	call	cell_restore
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	cx
	loop	hide_col_loop
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	pop	cx
	pop	word ptr [bx+2Ah]
	dec	di
	jne	hide_row_loop
	pop	word ptr [bx+28h]
	pop	word ptr [bx+2Ah]
	pop	di
	pop	si
	pop	bp
	ret
_win_hide	endp

; 0F96:2024 -- cell_restore: redraw one screen cell of window bx from the window
; behind it that covers the place (used by win_hide).
cell_restore	proc	near
	mov	si, word ptr _g_winlist
	mov	cl, byte ptr [bx+1Eh]
	and	cl, 1
	mov	ch, cl
	xor	cl, byte ptr _g_page
	je	cr_win_loop
	jmp	cr_hidden
	mov	si, word ptr _g_winlist2
	cmp	ch, 1
	je	cr_win_loop
	mov	si, word ptr _g_winlist1
cr_win_loop:
	cmp	bx, si
	je	cr_behind_loop
	test	byte ptr [si+16h], 0FFh
	je	cr_next_win
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	cr_next_win
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	cr_next_win
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	cr_next_win
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	cr_next_win
cr_hidden:
	ret
cr_next_win:
	mov	si, word ptr [si+2Ch]
	jmp	short cr_win_loop
cr_behind_loop:
	mov	si, word ptr [si+2Ch]
	or	si, si
	jne	cr_behind_test
	ret
cr_behind_test:
	test	byte ptr [si+16h], 0FFh
	je	cr_behind_loop
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	cr_behind_loop
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	cr_behind_loop
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	cr_behind_loop
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	cr_behind_loop
	xor	cx, cx
	mov	ax, word ptr [bx+2Ah]
	sub	ax, word ptr [si+2]
	sub	al, byte ptr [si+20h]
	adc	cl, 0
	jne	cr_row_check
	mov	dl, byte ptr [si+0Ah]
	add	dl, al
	cmp	dl, byte ptr [si+0Eh]
	jb	cr_row_check
	or	cl, 2
cr_row_check:
	mov	ax, word ptr [bx+28h]
	sub	ax, word ptr [si]
	sub	al, byte ptr [si+20h]
	jb	cr_top_edge
	add	al, byte ptr [si+8]
	cmp	al, byte ptr [si+0Ch]
	jae	cr_bottom_edge
	or	cx, cx
	jne	cr_side_edge
	mul	byte ptr [si+12h]
	mov	dh, 0
	add	ax, dx
	shl	ax, 1
	mov	si, word ptr [si+18h]
	add	si, ax
	mov	ax, word ptr [si]
cr_put:
	call	cell_addr
	jmp	word ptr put_vec
cr_side_edge:
	mov	al, 0BAh
	mov	ah, byte ptr [si+1Ah]
	jmp	short cr_put
cr_top_edge:
	jcxz	cr_top_title
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0C9h
	dec	cx
	je	cr_top_corner
	mov	al, 0BBh
cr_top_corner:
	cmp	word ptr _g_page, 1
	jne	cr_top_corner_put
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	cr_top_corner_put
	test	byte ptr [si+1Eh], 10h
	je	cr_top_corner_put
	mov	al, 0DCh
cr_top_corner_put:
	jmp	short cr_put
cr_bottom_edge:
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0CDh
	jcxz	cr_put
	mov	al, 0C8h
	dec	cx
	jcxz	cr_put
	mov	al, 0BCh
	jmp	short cr_put
cr_top_title:
	push	bx
	mov	cx, word ptr [si+0Eh]
	sub	cx, word ptr [si+0Ah]
	mov	bx, word ptr [si+14h]
	or	bx, bx
	je	cr_no_title
	xor	dx, dx
	mov	al, dl
	dec	dl
cr_title_strlen:
	inc	bx
	inc	dl
	cmp	byte ptr [bx-1], al
	loopne	cr_title_strlen
	shr	cx, 1
	add	dx, cx
	pop	bx
	mov	ax, word ptr [bx+2Ah]
	sub	ax, word ptr [si+2]
	dec	ax
	cmp	ax, cx
	jb	cr_top_line
	cmp	ax, dx
	jae	cr_top_line
	mov	ah, byte ptr [si+1Ah]
	mov	si, word ptr [si+14h]
	sub	al, cl
	xchg	al, cl
	add	si, cx
	lodsb
	jmp	cr_put
cr_no_title:
	pop	bx
cr_top_line:
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0CDh
	test	byte ptr [si+1Eh], 10h
	je	cr_top_line_put
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	cr_top_line_put
	mov	al, byte ptr _g_focus_ch
cr_top_line_put:
	jmp	cr_put
cell_restore	endp

; 0F96:2186 -- rect_attr(r, attr): set the attribute of rectangle r of the current
; window to attr. Shares its body with rect_invert.
_rect_attr	proc	far
	push	bp
	mov	bp, sp
	mov	al, byte ptr [bp+8]
	mov	byte ptr rect_fill, al
	jmp	short rect_body
_rect_attr	endp

; 0F96:2191 -- rect_invert(r): invert (xor 80h) the attribute of rectangle r of the
; current window, in the buffer and on the screen.
_rect_invert	proc	far
	push	bp
	mov	bp, sp
	mov	byte ptr rect_fill, 0
rect_body:
	push	si
	push	di
	mov	di, word ptr [bp+6]
	mov	bx, word ptr _g_curwin
	mov	cx, word ptr [bx+20h]
	push	word ptr [bx+28h]
	mov	ax, word ptr [di]
	add	ax, cx
	mov	word ptr [bx+28h], ax
	add	cx, word ptr [di+6]
	add	cx, word ptr [bx+2]
rect_row_loop:
	push	word ptr [bx+2Ah]
	mov	dx, word ptr [di+2]
	mov	word ptr [bx+2Ah], dx
	mov	al, byte ptr [bx+2]
	add	byte ptr [bx+2Ah], al
	mov	al, byte ptr [bx+20h]
	add	byte ptr [bx+2Ah], al
	neg	al
	add	al, byte ptr [bx+28h]
	mul	byte ptr [bx+12h]
	add	ax, dx
	shl	ax, 1
	mov	si, word ptr [bx+18h]
	add	si, ax
	mov	ax, word ptr [bx]
	add	word ptr [bx+28h], ax
rect_col_loop:
	mov	ah, byte ptr rect_fill
	or	ah, ah
	jne	rect_set
	xor	byte ptr [si+1], 80h
	jmp	short rect_put
rect_set:
	mov	byte ptr [si+1], ah
rect_put:
	lodsw
	test	byte ptr [bx+16h], 0FFh
	je	rect_next_col
	push	si
	push	di
	call	put_cell
	pop	di
	pop	si
rect_next_col:
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	cmp	word ptr [bx+2Ah], cx
	jb	rect_col_loop
	mov	ax, word ptr [bx]
	sub	word ptr [bx+28h], ax
	pop	word ptr [bx+2Ah]
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	mov	ax, word ptr [di+4]
	add	ax, word ptr [bx+20h]
	cmp	word ptr [bx+28h], ax
	jb	rect_row_loop
	pop	word ptr [bx+28h]
	pop	di
	pop	si
	pop	bp
	ret
_rect_invert	endp

; 0F96:222A -- poll_event(ev): run idle_hook (when enabled, on page 0), then read a
; key if one is waiting: *ev = ASCII code, or scan code in the low byte
; with 1 (2 with Alt) in the high byte for extended keys. Returns 1 if
; there was a key, else 0.
_poll_event	proc	far
	cmp	byte ptr _g_page, 0
	jne	poll_key
	cmp	word ptr _g_idle_hook_on, 0
	je	poll_key
	call	_idle_hook
poll_key:
	mov	ah, 1
	int	16h
	je	poll_none
	push	bp
	mov	bp, sp
	mov	ah, 0
	int	16h
	mov	bl, ah
	mov	bh, 1
	mov	ah, 0
	cmp	al, 0
	jne	poll_store
	mov	ah, 2
	int	16h
	test	al, 8
	je	poll_ext
	inc	bh
poll_ext:
	mov	ax, bx
poll_store:
	mov	bx, word ptr [bp+6]
	mov	word ptr [bx], ax
	mov	ax, 1
	pop	bp
	ret
poll_none:
	xor	ax, ax
	ret
_poll_event	endp

; 0F96:226D -- kbd_flush: empty the BIOS keyboard buffer.
_kbd_flush	proc	far
	mov	ah, 1
	int	16h
	je	flush_done
	mov	ah, 0
	int	16h
	jmp	short _kbd_flush
flush_done:
	ret
_kbd_flush	endp

; 0F96:227A -- hgc_clear_bottom: clear the Hercules graphics lines 336-347.
_hgc_clear_bottom	proc	far
	mov	ax, 0B000h
	cld
	push	di
	mov	es, ax
	mov	bx, 150h
hcb_line_loop:
	xor	di, di
	mov	ax, bx
	shr	ax, 1
	jae	hcb_bank_ok
	add	di, 2000h
hcb_bank_ok:
	shr	ax, 1
	jae	hcb_clear_line
	add	di, 4000h
hcb_clear_line:
	mov	cx, 5Ah
	mul	cx
	mov	cx, 2Dh
	add	di, ax
	xor	ax, ax
	rep stosw
	inc	bx
	cmp	bx, 15Ch
	jb	hcb_line_loop
	pop	di
	ret
_hgc_clear_bottom	endp

; 0F96:22AF -- scr_init: set up the video variables for g_card: the video segment,
; the cell writer (put_tab), the shadow buffer, the 8-line font; load
; the 14-line font into the EGA/VGA character generator (cards 0, 5, 6).
_scr_init	proc	far
	mov	bl, byte ptr _g_card
	cmp	bl, 2
	je	init_font8
	mov	word ptr _g_hgcbuf, 0FA6Eh
init_font8:
	mov	word ptr _g_44D2, 0F000h
	mov	word ptr font8, 6C8h
	mov	word ptr font8+2, seg ASM_TAB
	xor	ax, ax
	mov	word ptr screen, ax
	mov	ax, 0B800h
	cmp	bl, 7
	jne	init_not_ega10
	mov	word ptr font8, 0
	mov	ax, 1130h
	mov	bh, 2
	push	bp
	int	10h
	mov	word ptr _g_hgcbuf, bp
	mov	bp, es
	mov	word ptr _g_44D2, bp
	pop	bp
	mov	dx, 3CEh
	mov	al, 5
	out	dx, al
	inc	dx
	mov	al, 2
	out	dx, al
	mov	dx, 3C4h
	mov	al, 2
	out	dx, al
	inc	dx
	mov	ax, 0Fh
	out	dx, al
	mov	bl, 7
	mov	ax, 0A000h
	jmp	short init_seg
init_not_ega10:
	cmp	bl, 2
	jne	init_seg
	mov	al, 1
	mov	dx, 3BFh
	out	dx, al
	mov	word ptr font8, 0
	mov	ax, ds
	mov	word ptr _g_44D2, ax
	call	far ptr _hgc_clear_bottom
	mov	ax, 0B000h
	mov	bl, byte ptr _g_card
init_seg:
	mov	word ptr screen+2, ax
	mov	word ptr cell_ptr+2, ax
	mov	word ptr shadow, 0
	mov	word ptr shadow+2, seg ASM_BUF
	mov	bh, 0
	shl	bx, 1
	mov	ax, put_tab[bx]
	mov	word ptr put_vec, ax
	or	bx, bx
	je	init_load_font
	cmp	bl, 0Ah
	je	init_load_font
	cmp	bl, 0Ch
	je	init_350
	cmp	bl, 8
	jne	init_ret
	mov	ax, 3
	int	10h
init_ret:
	ret
init_350:
	mov	ax, 1201h
	mov	bl, 30h
	int	10h
init_load_font:
	push	bp
	mov	ax, 1100h
	mov	bp, 0
	mov	bx, seg ASM_TAB
	mov	es, bx
	mov	bx, 0E00h
	mov	cx, 7Ch
	mov	dx, 80h
	int	10h
	mov	bl, byte ptr _g_card
	cmp	bl, 5
	jne	init_cursor
	mov	ax, 1103h
	mov	bl, 0
	int	10h
init_cursor:
	mov	ah, 1
	mov	cx, 2020h
	int	10h
	pop	bp
	ret
_scr_init	endp

; 0F96:23A1 -- video_off: blank the display (mode control register = 0) on CGA,
; Tandy and Hercules.
_video_off	proc	far
	mov	cl, byte ptr _g_card
	or	cl, cl
	je	voff_ret
	cmp	cl, 5
	je	voff_ret
	cmp	cl, 6
	je	voff_ret
	mov	dx, 3B8h
	cmp	cl, 2
	je	voff_out
	mov	dx, 3D8h
voff_out:
	mov	al, 0
	out	dx, al
voff_ret:
	ret
_video_off	endp

; 0F96:23C2 -- scr_page(page): program the CRTC for the text page (1) or the
; graphics page (0) on CGA, Hercules and Tandy. g_5804 bit 1 selects the
; composite-monitor timings; bit 2 turns the colour burst off.
_scr_page	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	cl, byte ptr _g_card
	or	cl, cl
	je	page_ret
	cmp	cl, 5
	je	page_ret
	cmp	cl, 6
	je	page_ret
	dec	cl
	je	page_cga
	dec	cl
	je	page_hgc
	jmp	page_tandy
page_hgc:
	cmp	byte ptr [bp+6], 1
	je	page_hgc_text
	mov	si, offset DGROUP:crtc_hgc_g
	mov	al, 2
page_hgc_load:
	call	hgc_crtc
page_ret:
	pop	di
	pop	si
	pop	bp
	ret
page_hgc_text:
	mov	si, offset DGROUP:crtc_hgc_t
	mov	al, 20h
	jmp	short page_hgc_load
page_cga:
	cmp	byte ptr [bp+6], 1
	je	page_cga_text
	mov	si, offset DGROUP:crtc_cga_g
	test	byte ptr _g_video_flags, 2
	je	page_cga_mode
	mov	si, offset DGROUP:crtc_cga_gc
page_cga_mode:
	mov	ax, 3F1Eh
	cmp	byte ptr _g_hires, 1
	je	page_cga_burst
	mov	ax, 102Ah
page_cga_burst:
	test	byte ptr _g_video_flags, 4
	je	page_cga_load
	or	al, 4
page_cga_load:
	call	crtc_load16
	pop	di
	pop	si
	pop	bp
	ret
page_cga_text:
	mov	si, offset DGROUP:crtc_cga_t
	test	byte ptr _g_video_flags, 2
	je	page_cga_text_mode
	mov	si, offset DGROUP:crtc_cga_tc
page_cga_text_mode:
	mov	ax, 2029h
	jmp	short page_cga_burst
page_tandy:
	mov	al, 0
	mov	dx, 3D8h
	out	dx, al
	cmp	byte ptr [bp+6], 1
	je	page_tdy_text
	mov	si, offset DGROUP:crtc_tdy_g
	test	byte ptr _g_video_flags, 2
	je	page_tdy_gfx
	mov	si, offset DGROUP:crtc_tdy_gc
page_tdy_gfx:
	mov	al, 0F6h
	mov	dx, 3DFh
	out	dx, al
	mov	dx, 3DAh
	mov	al, 3
	out	dx, al
	add	dx, 4
	cmp	byte ptr _g_hires, 1
	je	page_tdy_hires
	mov	al, 10h
	out	dx, al
	mov	ax, 102Bh
	jmp	short page_tdy_load
page_tdy_hires:
	mov	al, 8
	out	dx, al
	mov	al, 11h
	mov	dx, 3DAh
	out	dx, al
	add	dx, 4
	mov	al, 3
	out	dx, al
	sub	dx, 4
	mov	al, 12h
	out	dx, al
	add	dx, 4
	mov	al, 4
	out	dx, al
	sub	dx, 4
	mov	al, 13h
	out	dx, al
	add	dx, 4
	mov	al, 0Fh
	out	dx, al
	sub	dx, 4
	mov	al, 1
	out	dx, al
	mov	ax, 1Bh
page_tdy_load:
	mov	cx, 0Eh
	test	byte ptr _g_video_flags, 4
	je	page_tdy_crtc
	or	al, 4
page_tdy_crtc:
	call	crtc_load
	pop	di
	pop	si
	pop	bp
	ret
page_tdy_text:
	mov	si, offset DGROUP:crtc_tdy_t
	test	byte ptr _g_video_flags, 2
	je	page_tdy_text_regs
	mov	si, offset DGROUP:crtc_tdy_tc
page_tdy_text_regs:
	mov	al, 36h
	mov	dx, 3DFh
	out	dx, al
	mov	dx, 3DAh
	mov	al, 3
	out	dx, al
	mov	al, 0
	add	dx, 4
	out	dx, al
	mov	al, 11h
	mov	dx, 3DAh
	out	dx, al
	add	dx, 4
	mov	al, 1
	out	dx, al
	sub	dx, 4
	mov	al, 12h
	out	dx, al
	add	dx, 4
	mov	al, 2
	out	dx, al
	sub	dx, 4
	mov	al, 13h
	out	dx, al
	add	dx, 4
	mov	al, 3
	out	dx, al
	sub	dx, 4
	mov	al, 1
	out	dx, al
	mov	ax, 3019h
	jmp	short page_tdy_load
_scr_page	endp

; 0F96:2507 -- scr_swap: exchange the text screen and the shadow buffer (4 KB).
_scr_swap	proc	far
	push	es
	push	ds
	push	di
	push	si
	mov	cx, 800h
	les	di, dword ptr screen
	lds	si, dword ptr shadow
swap_loop:
	mov	ax, word ptr es:[di]
	movsw
	mov	word ptr [si-2], ax
	loop	swap_loop
	pop	si
	pop	di
	pop	ds
	pop	es
	ret
_scr_swap	endp

; 0F96:2524 -- scr_save: copy the text screen into the shadow buffer.
_scr_save	proc	far
	push	es
	push	ds
	push	di
	push	si
	mov	cx, 800h
	les	di, dword ptr shadow
	lds	si, dword ptr screen
	rep movsw
	pop	si
	pop	di
	pop	ds
	pop	es
	ret
_scr_save	endp

; 0F96:253A -- shadow_clear: fill the shadow buffer with blanks (attribute 7).
_shadow_clear	proc	far
	push	di
	mov	cx, 780h
	les	di, dword ptr shadow
	mov	ax, 720h
	rep stosw
	pop	di
	ret
_shadow_clear	endp

; 0F96:2549 -- crtc_load16 / crtc_load: load cx (16) CRTC registers of the CGA from
; ds:si, after optionally waiting for vertical retrace; al = mode
; control, ah = colour select.
crtc_load16	proc	near
	mov	cx, 10h
crtc_load16	endp

; 0F96:254C
crtc_load	proc	near
	push	ax
	mov	dx, 3D8h
	xor	ax, ax
	out	dx, al
	sub	dx, 4
crtc_reg_loop:
	mov	al, ah
	out	dx, al
	inc	dx
	lodsb
	out	dx, al
	inc	ah
	dec	dx
	loop	crtc_reg_loop
	test	byte ptr _g_video_flags, 1
	jne	crtc_no_wait
	mov	dx, 3DAh
crtc_wait_vr:
	in	al, dx
	test	al, 8
	je	crtc_wait_vr
crtc_no_wait:
	pop	ax
	mov	dx, 3D8h
	out	dx, al
	mov	al, ah
	inc	dx
	out	dx, al
	ret
crtc_load	endp

; 0F96:257A -- hgc_crtc: load the 12 CRTC registers of the Hercules card from ds:si,
; al = mode control.
;
; Then the cell writers, one per display card (put_tab), entered with
; the character in al and the attribute in ah at cell_ptr.
hgc_crtc	proc	near
	push	ax
	mov	dx, 3B8h
	out	dx, al
	xor	ax, ax
	sub	dx, 4
	mov	cx, 0Ch
hgc_reg_loop:
	mov	al, ah
	out	dx, al
	inc	dx
	lodsb
	out	dx, al
	inc	ah
	dec	dx
	loop	hgc_reg_loop
	pop	ax
	add	dx, 4
	or	al, 8
	out	dx, al
	ret
put_cga:
	test	byte ptr _g_page, 1
	je	put_cga_gfx
	push	es
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	byte ptr _g_mono, 1
	je	put_cga_color
	and	ah, 8Fh
	or	ah, 7
	test	ah, 80h
	je	put_cga_snow
	mov	ah, 70h
	jmp	short put_cga_snow
put_cga_color:
	test	ah, 80h
	je	put_cga_snow
	xor	ah, 0EFh
put_cga_snow:
	mov	si, ax
	mov	dx, 3DAh
put_cga_wait_hr_end:
	in	al, dx
	test	al, 1
	jne	put_cga_wait_hr_end
put_cga_wait_hr:
	in	al, dx
	test	al, 1
	je	put_cga_wait_hr
	mov	ax, si
	stosw
	pop	es
	ret
put_cga_gfx:
	push	ds
	push	es
	push	ax
	cmp	byte ptr _g_hires, 1
	jne	put_cga_lores
	push	cx
	les	di, dword ptr cell_ptr
	inc	word ptr cell_ptr
	test	al, 80h
	je	put_cga_rom_font
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_cga_hi_attr
put_cga_rom_font:
	lds	si, dword ptr _g_hgcbuf
put_cga_hi_attr:
	xor	dx, dx
	mov	cx, 55AAh
	cmp	ah, 0Dh
	je	put_cga_hi_glyph
	xor	cx, cx
	dec	cx
	test	ah, 80h
	je	put_cga_hi_glyph
	dec	dx
put_cga_hi_glyph:
	mov	ah, 0
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	lodsw
	xor	ax, dx
	and	ax, cx
	stosb
	mov	byte ptr es:[di+1FFFh], ah
	add	di, 4Fh
	lodsw
	xor	ax, dx
	and	ax, cx
	stosb
	mov	byte ptr es:[di+1FFFh], ah
	add	di, 4Fh
	lodsw
	xor	ax, dx
	and	ax, cx
	stosb
	mov	byte ptr es:[di+1FFFh], ah
	add	di, 4Fh
	lodsw
	xor	ax, dx
	and	ax, cx
	stosb
	mov	byte ptr es:[di+1FFFh], ah
	pop	cx
	pop	ax
	pop	es
	pop	ds
	ret
put_cga_lores:
	push	bx
	push	cx
	mov	dl, al
	mov	dh, 0
	mov	bx, offset DGROUP:pat_cga
	test	ah, 80h
	je	put_cga_lo_pat
	mov	ah, 32h
put_cga_lo_pat:
	mov	al, ah
	and	al, 0Fh
	xlat
	xchg	al, ah
	shr	al, 1
	shr	al, 1
	shr	al, 1
	shr	al, 1
	xlat
	xchg	dx, ax
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	al, 80h
	je	put_cga_lo_rom
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_cga_lo_glyph
put_cga_lo_rom:
	lds	si, dword ptr _g_hgcbuf
put_cga_lo_glyph:
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	bx, offset pix2x
	push	bp
	mov	bp, 4
put_cga_lo_row_loop:
	lodsb
	mov	ah, al
	shr	al, 1
	shr	al, 1
	shr	al, 1
	shr	al, 1
	xlat	byte ptr cs:[bx]
	xchg	al, ah
	and	al, 0Fh
	xlat	byte ptr cs:[bx]
	mov	cx, ax
	and	al, dh
	and	ah, dh
	not	cx
	and	cl, dl
	and	ch, dl
	or	ax, cx
	xchg	al, ah
	stosw
	lodsb
	mov	ah, al
	shr	al, 1
	shr	al, 1
	shr	al, 1
	shr	al, 1
	xlat	byte ptr cs:[bx]
	xchg	al, ah
	and	al, 0Fh
	xlat	byte ptr cs:[bx]
	mov	cx, ax
	and	al, dh
	and	ah, dh
	not	cx
	and	cl, dl
	and	ch, dl
	or	ax, cx
	xchg	al, ah
	mov	word ptr es:[di+1FFEh], ax
	add	di, 4Eh
	dec	bp
	jne	put_cga_lo_row_loop
	pop	bp
	pop	cx
	pop	bx
	pop	ax
	pop	es
	pop	ds
	ret
put_ega:
	push	ds
	push	es
	push	ax
	push	bx
	push	cx
	push	dx
	les	di, dword ptr cell_ptr
	inc	word ptr cell_ptr
	test	al, 80h
	je	put_ega_rom
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_ega_attr
put_ega_rom:
	lds	si, dword ptr _g_hgcbuf
put_ega_attr:
	mov	bl, ah
	test	bl, 80h
	je	put_ega_colors
	xor	bl, 0EFh
put_ega_colors:
	mov	bh, bl
	shr	bh, 1
	shr	bh, 1
	shr	bh, 1
	shr	bh, 1
	and	bl, 0Fh
	mov	ah, 0
	shl	ax, 1
	sub	si, ax
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	al, 8
	mov	dx, 3CEh
	out	dx, al
	inc	dx
	mov	al, 0FFh
	out	dx, al
	mov	al, bh
	mov	cx, 0Eh
put_ega_bg_loop:
	stosb
	add	di, 4Fh
	loop	put_ega_bg_loop
	sub	di, 460h
	mov	cx, 0Eh
put_ega_fg_loop:
	lodsb
	out	dx, al
	mov	al, byte ptr es:[di]
	mov	al, bl
	stosb
	add	di, 4Fh
	loop	put_ega_fg_loop
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	es
	pop	ds
	ret
put_text:
	push	es
put_text_write:
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	byte ptr _g_mono, 1
	je	put_text_color
	and	ah, 8Fh
	or	ah, 7
	test	ah, 80h
	je	put_text_store
	mov	ah, 70h
	jmp	short put_text_store
put_text_color:
	test	ah, 80h
	je	put_text_store
	xor	ah, 0EFh
put_text_store:
	stosw
	pop	es
	ret
put_hgc:
	push	es
	test	word ptr _g_page, 1
	jne	put_text_write
	push	ds
	push	cx
	push	bx
	push	ax
	mov	bx, word ptr [bx+28h]
	les	di, dword ptr cell_ptr
	inc	word ptr cell_ptr
	test	al, 80h
	je	put_hgc_rom
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_hgc_attr
put_hgc_rom:
	mov	si, word ptr _g_hgcbuf
put_hgc_attr:
	xor	dx, dx
	mov	cx, 55AAh
	cmp	ah, 0Dh
	je	put_hgc_glyph
	xor	cx, cx
	dec	cx
	test	ah, 80h
	je	put_hgc_glyph
	dec	dx
put_hgc_glyph:
	push	cx
	mov	ah, 0
	shl	ax, 1
	mov	cx, ax
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	sub	ax, cx
	add	si, ax
	mov	ch, 7
	mov	cl, 2
	test	bx, 1
	je	put_hgc_rows
	dec	cl
put_hgc_rows:
	pop	bx
put_hgc_row_loop:
	lodsw
	xor	ax, dx
	and	ax, bx
	stosb
	mov	al, ah
	add	di, 1FFFh
	stosb
	add	di, 1FFFh
	dec	ch
	je	put_hgc_done
	dec	cl
	jne	put_hgc_row_loop
	sub	di, 7FA6h
	mov	cl, 2
	jmp	short put_hgc_row_loop
put_hgc_done:
	pop	ax
	pop	bx
	pop	cx
	pop	ds
	pop	es
	ret
	ret
put_tandy:
	test	byte ptr _g_page, 1
	je	put_tdy_gfx
	push	es
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	ah, 80h
	je	put_tdy_text_store
	xor	ah, 0EFh
put_tdy_text_store:
	mov	si, ax
	mov	ax, si
	stosw
	pop	es
	ret
put_tdy_gfx:
	push	ds
	push	es
	push	ax
	push	bx
	push	cx
	cmp	byte ptr _g_hires, 1
	jne	put_tdy_lores
	push	bp
	mov	dl, al
	mov	dh, 0
	mov	bx, offset DGROUP:pat_tdy
	test	ah, 80h
	je	put_tdy_pat
	not	ah
put_tdy_pat:
	mov	al, ah
	and	al, 0Fh
	xlat
	mov	cl, al
	mov	al, ah
	and	al, 0Fh
	or	al, 10h
	xlat
	mov	ch, al
	mov	bp, cx
	shr	ah, 1
	shr	ah, 1
	shr	ah, 1
	shr	ah, 1
	mov	al, ah
	xlat
	xchg	al, ah
	or	al, 10h
	xlat
	xchg	al, ah
	xchg	dx, ax
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	al, 80h
	je	put_tdy_rom
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_tdy_glyph
put_tdy_rom:
	lds	si, dword ptr _g_hgcbuf
put_tdy_glyph:
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	cl, 2
put_tdy_bank_loop:
	mov	ch, 4
put_tdy_row_loop:
	lodsb
	mov	ah, al
	mov	bx, ax
	and	ax, bp
	not	bx
	and	bx, dx
	or	ax, bx
	stosw
	add	di, 1FFEh
	dec	ch
	jne	put_tdy_row_loop
	sub	di, 7F60h
	dec	cl
	jne	put_tdy_bank_loop
	pop	bp
	jmp	short put_tdy_done
put_tdy_lores:
	test	ah, 80h
	je	put_tdy_lo_colors
	xor	ah, 0EFh
put_tdy_lo_colors:
	mov	dh, ah
	mov	dl, ah
	and	dh, 0Fh
	shr	dl, 1
	shr	dl, 1
	shr	dl, 1
	shr	dl, 1
	xor	dh, dl
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 4
	test	al, 80h
	je	put_tdy_lo_rom
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short put_tdy_lo_glyph
put_tdy_lo_rom:
	lds	si, dword ptr _g_hgcbuf
put_tdy_lo_glyph:
	mov	ah, 0
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	bh, 2
put_tdy_lo_bank_loop:
	mov	bl, 4
put_tdy_lo_row_loop:
	lodsb
	mov	cx, 4
	mov	ah, al
put_tdy_lo_pix_loop:
	shl	ah, 1
	mov	al, dl
	jae	put_tdy_lo_pix2
	xor	al, dh
put_tdy_lo_pix2:
	shl	al, 1
	shl	al, 1
	shl	al, 1
	shl	al, 1
	or	al, dl
	shl	ah, 1
	jae	put_tdy_lo_store
	xor	al, dh
put_tdy_lo_store:
	stosb
	loop	put_tdy_lo_pix_loop
	add	di, 1FFCh
	dec	bl
	jne	put_tdy_lo_row_loop
	sub	di, 7F60h
	dec	bh
	jne	put_tdy_lo_bank_loop
put_tdy_done:
	pop	cx
	pop	bx
	pop	ax
	pop	es
	pop	ds
	ret
put_bios:
	push	cx
	push	bx
	mov	dh, byte ptr [bx+28h]
	mov	dl, byte ptr [bx+2Ah]
	push	ax
	mov	bh, 0
	mov	ah, 2
	int	10h
	pop	ax
	push	ax
	mov	bh, 0
	mov	cx, 1
	test	ah, 80h
	je	bios_attr
	xor	ah, 0EFh
bios_attr:
	cmp	ah, 7
	jne	bios_write
	mov	ah, 0
bios_write:
	mov	bl, ah
	mov	ah, 9
	int	10h
	pop	ax
	pop	bx
	pop	cx
	ret
hgc_crtc	endp

; 0F96:2964 -- dir_list(names, n, pattern): file names matching pattern as
; blank-padded 8-character names (no extension); *n = count.
_dir_list	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	push	ds
	cld
	mov	ah, 4Eh
	mov	dx, word ptr [bp+0Ah]
	xor	cx, cx
	int	21h
	pushf
	push	ax
	xor	dx, dx
	mov	ah, 2Fh
	int	21h
	mov	ax, ds
	mov	cx, es
	mov	es, ax
	mov	ds, cx
	mov	di, word ptr [bp+6]
	pop	ax
	popf
dir_loop:
	jae	dir_found
	cmp	ax, 12h
	jne	dir_done
	xor	ax, ax
	mov	bx, word ptr [bp+8]
	mov	word ptr [bx], dx
dir_done:
	pop	ds
	pop	di
	pop	si
	pop	bp
	ret
dir_found:
	inc	dx
	mov	cx, 8
	lea	si, [bx+1Eh]
dir_copy_loop:
	lodsb
	cmp	al, 2Eh
	je	dir_pad
	stosb
	loop	dir_copy_loop
	jmp	short dir_next
dir_pad:
	mov	al, 20h
	rep stosb
dir_next:
	mov	al, 0
	stosb
	mov	ah, 4Fh
	int	21h
	jmp	short dir_loop
_dir_list	endp

; 0F96:29BA -- spk_on: speaker on (timer 2 gate and data bits).
_spk_on	proc	far
	in	al, 61h
	or	al, 3
	out	61h, al
	ret
_spk_on	endp

; 0F96:29C1 -- spk_off: speaker off.
_spk_off	proc	far
	in	al, 61h
	and	al, 0FCh
	out	61h, al
	ret
_spk_off	endp

; 0F96:29C8 -- spk_freq(hz): set timer 2 to hz.
_spk_freq	proc	far
	push	bp
	mov	bp, sp
	mov	al, 0B6h
	out	43h, al
	mov	ax, 34DCh
	mov	dx, 12h
	div	word ptr [bp+6]
	out	42h, al
	mov	al, ah
	out	42h, al
	pop	bp
	ret
_spk_freq	endp

; 0F96:29E0 -- bios_ticks: BIOS tick count since midnight (long), adding a day's
; ticks (1800B0h) when midnight has passed.
_bios_ticks	proc	far
	mov	ah, 0
	int	1Ah
	or	al, al
	je	ticks_ret
	add	dx, 0B0h
	adc	cx, 18h
ticks_ret:
	mov	ax, dx
	mov	dx, cx
	ret
_bios_ticks	endp

; 0F96:29F4 -- set_drive(letter): make drive letter the current drive.
_set_drive	proc	far
	push	bp
	mov	bp, sp
	mov	dl, byte ptr [bp+6]
	sub	dl, 41h
	and	dl, 0DFh
	mov	ah, 0Eh
	int	21h
	pop	bp
	ret
_set_drive	endp

; 0F96:2A06 -- rnd(n): random number 1..n.
_rnd	proc	far
	push	bp
	mov	bp, sp
	call	_rand
	mov	cx, word ptr [bp+6]
	mul	cx
	shl	ax, 1
	rcl	dx, 1
	mov	ax, dx
	inc	ax
	pop	bp
	ret
_rnd	endp

; 0F96:2A1C -- int24_hook: install int24_fail as the critical-error handler.
_int24_hook	proc	far
	push	ds
	mov	ax, 3524h
	int	21h
	mov	word ptr old_int24, bx
	mov	word ptr old_int24+2, es
	mov	ax, 2524h
	mov	dx, cs
	mov	ds, dx
	mov	dx, offset int24_fail
	int	21h
	pop	ds
	ret
_int24_hook	endp

; 0F96:2A38 -- int24_unhook: restore the critical-error handler; text mode 3.
_int24_unhook	proc	far
	push	ds
	mov	ax, 2524h
	lds	dx, dword ptr old_int24
	int	21h
	pop	ds
	mov	ax, 3
	int	10h
	ret
int24_fail:
	mov	al, 3
	iret
_int24_unhook	endp

; 0F96:2A4C -- cell_addr: video address of window bx's screen position, into
; cell_ptr (as in gotoxy).
cell_addr	proc	near
	push	ax
	push	bx
	push	cx
	push	dx
	mov	ch, 0
	mov	ax, word ptr [bx+28h]
	mov	dx, word ptr [bx+2Ah]
	mov	cl, byte ptr _g_card
	jcxz	ca_text
	cmp	cl, 5
	je	ca_text
	cmp	cl, 6
	je	ca_text
	test	byte ptr _g_page, 1
	jne	ca_text
	dec	cl
	je	ca_cga
	dec	cl
	je	ca_hgc
	cmp	cl, 5
	je	ca_ega
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	shl	bx, 1
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	ca_store
	add	ax, bx
	jmp	short ca_store
ca_hgc:
	test	ax, 1
	je	ca_hgc_bank
	add	dx, 4000h
ca_hgc_bank:
	mov	bx, ax
	shl	ax, 1
	shl	ax, 1
	shr	bx, 1
	sbb	ax, bx
	mov	cx, 5Ah
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short ca_store
ca_ega:
	mov	cx, 460h
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short ca_store
ca_cga:
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	ca_store
	add	ax, bx
ca_store:
	mov	word ptr cell_ptr, ax
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret
ca_text:
	mov	cx, 50h
	mov	bx, dx
	mul	cx
	add	ax, bx
	shl	ax, 1
	jmp	short ca_store
cell_addr	endp

; 0F96:2AE2 -- video_mode(card): set the display mode for card: Hercules graphics,
; EGA 10h, text 3, Tandy 9/0Ah or CGA 4/6 (g_2AAC: 640 wide).
_video_mode	proc	far
	push	bp
	mov	bp, sp
	mov	dl, byte ptr [bp+6]
	pop	bp
	cmp	dl, 2
	je	vmode_hgc
	mov	ax, 10h
	cmp	dl, 7
	je	vmode_set
	mov	al, 3
	cmp	dl, 0
	je	vmode_set
	cmp	dl, 6
	je	vmode_set
	cmp	dl, 5
	je	vmode_set
	cmp	dl, 3
	je	vmode_tandy
	mov	al, 4
	cmp	byte ptr _g_hires, 0
	je	vmode_set
	mov	al, 6
vmode_set:
	int	10h
	ret
vmode_hgc:
	push	si
	push	di
	mov	si, offset DGROUP:crtc_hgc_g
	mov	al, 2
	call	hgc_crtc
	xor	di, di
	mov	ax, 0B000h
	mov	es, ax
	mov	cx, 4000h
	xor	ax, ax
	rep stosw
	pop	di
	pop	si
	ret
vmode_tandy:
	mov	al, 9
	cmp	byte ptr _g_hires, 0
	je	vmode_set
	inc	al
	jmp	short vmode_set
pcx_handle	dw	0
pcx_flags	db	0
_video_mode	endp

; 0F96:2B45 -- pcx_load(card, name): load and show the PCX picture name. The file
; is read whole into memory allocated from DOS; on CGA, if there is not
; enough, it is read through the shadow buffer 1 KB at a time
; (pcx_flags bit 3, pcx_handle). Returns -1 or -2 on failure.
_pcx_load	proc	far
	push	bp
	mov	bp, sp
	push	si
	mov	byte ptr pcx_flags, 0
	mov	ah, 48h
	mov	bx, 0D0Fh
	mov	dl, byte ptr [bp+6]
	or	dl, dl
	je	pcx_alloc
	cmp	dl, 7
	je	pcx_alloc
	mov	bx, 539h
	cmp	dl, 2
	je	pcx_alloc
	mov	bx, 300h
pcx_alloc:
	mov	si, bx
	int	21h
	jae	pcx_open
	mov	ax, seg ASM_BUF
	mov	dl, byte ptr [bp+6]
	or	byte ptr pcx_flags, 8
	mov	si, 40h
	cmp	dl, 1
	je	pcx_open
	mov	word ptr buf_seg, 0
	xor	byte ptr pcx_flags, 8
	cmp	dl, 7
	je	pcx_ega_regs
	cmp	dl, 0
	jne	pcx_ret
pcx_ega_regs:
	push	ax
	mov	dx, 3CEh
	mov	al, 5
	out	dx, al
	inc	dx
	mov	al, 2
	out	dx, al
	mov	dx, 3C4h
	mov	al, 2
	out	dx, al
	inc	dx
	mov	ax, 0Fh
	out	dx, al
	pop	ax
pcx_ret:
	pop	si
	pop	bp
	ret
pcx_open:
	mov	word ptr buf_seg, ax
	mov	ax, 3D00h
	mov	dx, word ptr [bp+8]
	int	21h
	jb	pcx_ret
	push	ds
	mov	bx, ax
	mov	ax, word ptr buf_seg
	mov	ds, ax
	mov	ah, 3Fh
	mov	cx, si
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	xor	dx, dx
	int	21h
	pushf
	test	byte ptr pcx_flags, 8
	jne	pcx_stream
	mov	ah, 3Eh
	int	21h
	popf
	jae	pcx_show
	pop	ds
	jmp	short pcx_ret
pcx_stream:
	mov	word ptr pcx_handle, bx
	popf
	jae	pcx_show
	mov	ah, 3Eh
	int	21h
	pop	ds
	jmp	short pcx_ret
pcx_show:
	pop	ds
	mov	al, byte ptr [bp+6]
	call	pcx_decode
	pop	si
	pop	bp
	xor	ax, ax
	dec	ax
	test	byte ptr pcx_flags, 8
	je	pcx_done
	mov	byte ptr pcx_flags, 0
	dec	ax
pcx_done:
	ret
_pcx_load	endp

; 0F96:2C18 -- pcx_refill: read the next 1 KB of the picture when streaming.
pcx_refill	proc	near
	test	byte ptr pcx_flags, 8
	je	refill_ret
	test	si, 3FFh
	jne	refill_ret
	push	dx
	push	cx
	push	bx
	push	ax
	mov	bx, word ptr pcx_handle
	xor	dx, dx
	mov	cx, 400h
	mov	ah, 3Fh
	int	21h
	xor	si, si
	pop	ax
	pop	bx
	pop	cx
	pop	dx
refill_ret:
	ret
; Hercules picture (pcx_decode jumps here; ends at pcx_close)
pcx_hgc:
	mov	ax, 0B000h
	mov	es, ax
	xor	bx, bx
	xor	cx, cx
pcx_hgc_line_loop:
	test	bl, 3
	je	pcx_hgc_line
	add	di, 1FA6h
pcx_hgc_line:
	mov	dh, 5Ah
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	pcx_hgc_run_loop
pcx_hgc_byte_loop:
	lodsb
	cmp	al, 0C0h
	jae	pcx_hgc_run
	stosb
	dec	dh
	jne	pcx_hgc_byte_loop
	jmp	short pcx_hgc_eol
pcx_hgc_run:
	mov	cl, al
	and	cl, 3Fh
	lodsb
pcx_hgc_run_loop:
	stosb
	dec	dh
	loopne	pcx_hgc_run_loop
	or	dh, dh
	jne	pcx_hgc_byte_loop
pcx_hgc_eol:
	inc	bx
	test	bl, 3
	jne	pcx_hgc_next
	sub	di, 6000h
pcx_hgc_next:
	cmp	bx, 15Ch
	jb	pcx_hgc_line_loop
	jmp	short pcx_close
pcx_refill	endp

; 0F96:2C87 -- pcx_decode: unpack the run-length coded picture onto the screen
; (CGA, Hercules or EGA planes).
pcx_decode	proc	near
	push	ds
	push	si
	push	di
	mov	bx, word ptr buf_seg
	mov	ds, bx
	xor	di, di
	mov	si, 80h
	cmp	al, 2
	je	pcx_hgc
	cmp	al, 7
	je	pcx_ega
	mov	ax, 0B800h
	mov	es, ax
	xor	bx, bx
	xor	cx, cx
pcx_cga_line_loop:
	test	bl, 1
	je	pcx_cga_line
	add	di, 1FB0h
pcx_cga_line:
	mov	dh, 50h
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	pcx_cga_run_loop
pcx_cga_byte_loop:
	lodsb
	call	pcx_refill
	cmp	al, 0C0h
	jae	pcx_cga_run
	stosb
	dec	dh
	jne	pcx_cga_byte_loop
	jmp	short pcx_cga_eol
pcx_cga_run:
	mov	cl, al
	and	cl, 3Fh
	lodsb
	call	pcx_refill
pcx_cga_run_loop:
	stosb
	dec	dh
	loopne	pcx_cga_run_loop
	or	dh, dh
	jne	pcx_cga_byte_loop
pcx_cga_eol:
	test	bl, 1
	je	pcx_cga_next
	sub	di, 2000h
pcx_cga_next:
	inc	bx
	cmp	bx, 0C8h
	jb	pcx_cga_line_loop
pcx_close:
	pop	di
	pop	si
	pop	ds
	test	byte ptr pcx_flags, 8
	je	pcx_decode_ret
	mov	word ptr buf_seg, 0
	mov	ah, 3Eh
	mov	bx, word ptr pcx_handle
	int	21h
pcx_decode_ret:
	ret
pcx_ega:
	mov	ax, 0A000h
	mov	es, ax
	mov	dx, 3CEh
	mov	al, 5
	out	dx, al
	inc	dx
	mov	al, 0
	out	dx, al
	dec	dx
	mov	al, 1
	out	dx, al
	inc	dx
	mov	al, 0
	out	dx, al
	dec	dx
	mov	al, 3
	out	dx, al
	inc	dx
	mov	al, 0
	out	dx, al
	dec	dx
	mov	al, 8
	out	dx, al
	inc	dx
	mov	al, 0FFh
	out	dx, al
pcx_ega_line_loop:
	xor	cx, cx
	mov	bl, 1
pcx_ega_plane_loop:
	mov	dx, 3C4h
	mov	al, 2
	out	dx, al
	mov	al, bl
	inc	dx
	out	dx, al
	mov	bh, 50h
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	pcx_ega_run_loop
pcx_ega_byte_loop:
	lodsb
	cmp	al, 0C0h
	jae	pcx_ega_run
	stosb
	dec	bh
	jne	pcx_ega_byte_loop
	jmp	short pcx_ega_eol
pcx_ega_run:
	mov	cl, al
	and	cl, 3Fh
	lodsb
pcx_ega_run_loop:
	stosb
	dec	bh
	loopne	pcx_ega_run_loop
	or	bh, bh
	jne	pcx_ega_byte_loop
pcx_ega_eol:
	cmp	bl, 8
	je	pcx_ega_next
	sub	di, 50h
	shl	bl, 1
	jmp	short pcx_ega_plane_loop
pcx_ega_next:
	cmp	di, 6D60h
	jb	pcx_ega_line_loop
	mov	dx, 3CEh
	mov	al, 5
	out	dx, al
	inc	dx
	mov	al, 2
	out	dx, al
	mov	dx, 3C4h
	mov	al, 2
	out	dx, al
	inc	dx
	mov	ax, 0Fh
	out	dx, al
	pop	di
	pop	si
	pop	ds
	ret
; EGA mode 10h part of under_save (it jumps here)
usave_ega:
	mov	ax, word ptr [bx]
	mov	cx, 460h
	mul	cx
	mov	si, ax
	add	si, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	usave_ega_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
usave_ega_size:
	shl	cx, 1
	mov	di, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, di
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	usave_ega_done
	mov	ax, 0A000h
	mov	ds, ax
	xor	di, di
	push	bx
	mov	bx, dx
	mov	al, 4
	mov	dx, 3CEh
	out	dx, al
	inc	dx
usave_ega_row_loop:
	push	cx
	mov	al, 0
usave_ega_plane_loop:
	out	dx, al
	push	si
	mov	cx, bx
	rep movsb
	pop	si
	inc	al
	cmp	al, 4
	jne	usave_ega_plane_loop
	add	si, 50h
	pop	cx
	loop	usave_ega_row_loop
	pop	bx
usave_ega_done:
	pop	ds
	ret
pcx_decode	endp

; 0F96:2DE9 -- under_save: save the graphics under window bx in buf_seg.
under_save	proc	near
	push	ds
	mov	al, byte ptr _g_card
	cmp	al, 7
	je	usave_ega
	cmp	al, 1
	je	usave_cga
	cmp	al, 2
	je	usave_hgc
usave_cga:
	mov	ax, word ptr [bx]
	mov	cx, 140h
	mul	cx
	mov	si, ax
	add	si, word ptr [bx+2]
	add	si, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	usave_cga_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
usave_cga_size:
	shl	cx, 1
	shl	cx, 1
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	usave_cga_done
	mov	ax, 0B800h
	mov	ds, ax
	xor	di, di
usave_cga_row_loop:
	push	cx
	push	si
	mov	cx, dx
	rep movsw
	pop	si
	push	si
	add	si, 2000h
	mov	cx, dx
	rep movsw
	pop	si
	add	si, 50h
	pop	cx
	loop	usave_cga_row_loop
usave_cga_done:
	pop	ds
	ret
usave_hgc:
	mov	ax, word ptr [bx]
	mov	cx, 276h
	shr	ax, 1
	pushf
	mul	cx
	mov	si, ax
	add	si, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	popf
	jae	usave_hgc_width
	inc	cx
usave_hgc_width:
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	usave_hgc_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
usave_hgc_size:
	mov	ax, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, ax
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	usave_hgc_done
	mov	ax, 0B000h
	mov	ds, ax
	xor	di, di
usave_hgc_row_loop:
	push	cx
	mov	ax, si
	mov	cx, dx
	rep movsb
	mov	si, ax
	add	si, 2000h
	mov	cx, dx
	rep movsb
	mov	si, ax
	add	si, 4000h
	mov	cx, dx
	rep movsb
	mov	si, ax
	add	si, 6000h
	mov	cx, dx
	rep movsb
	mov	si, ax
	add	si, 5Ah
	pop	cx
	dec	cx
	dec	cx
	jns	usave_hgc_row_loop
usave_hgc_done:
	pop	ds
	ret
under_save	endp

; 0F96:2EBF -- under_restore: put back what under_save saved.
under_restore	proc	near
	push	ds
	mov	al, byte ptr _g_card
	cmp	al, 1
	je	urest_cga
	cmp	al, 2
	je	urest_hgc
	jmp	urest_ega
urest_cga:
	mov	ax, word ptr [bx]
	mov	cx, 140h
	mul	cx
	mov	di, ax
	add	di, word ptr [bx+2]
	add	di, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	urest_cga_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
urest_cga_size:
	shl	cx, 1
	shl	cx, 1
	xor	si, si
	mov	ax, word ptr buf_seg
	mov	ds, ax
	or	ax, ax
	jne	urest_cga_go
	dec	si
urest_cga_go:
	mov	ax, 0B800h
	mov	es, ax
	mov	ax, si
	xor	si, si
urest_cga_row_loop:
	push	cx
	push	di
	mov	cx, dx
	or	ah, ah
	jne	urest_cga_clear
	rep movsw
	pop	di
	push	di
	add	di, 2000h
	mov	cx, dx
	rep movsw
urest_cga_next:
	pop	di
	add	di, 50h
	pop	cx
	loop	urest_cga_row_loop
	pop	ds
	ret
urest_cga_clear:
	mov	al, 0
	rep stosw
	pop	di
	push	di
	add	di, 2000h
	mov	cx, dx
	rep stosw
	jmp	short urest_cga_next
urest_hgc:
	mov	ax, word ptr [bx]
	mov	cx, 276h
	shr	ax, 1
	pushf
	mul	cx
	mov	di, ax
	add	di, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	popf
	jae	urest_hgc_width
	inc	cx
urest_hgc_width:
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	urest_hgc_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
urest_hgc_size:
	mov	ax, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, ax
	xor	si, si
	mov	ax, word ptr buf_seg
	mov	ds, ax
	or	ax, ax
	jne	urest_hgc_go
	dec	si
urest_hgc_go:
	mov	ax, 0B000h
	mov	es, ax
	mov	ax, si
	xor	si, si
	or	ah, ah
	jne	urest_hgc_clear_loop
urest_hgc_row_loop:
	push	cx
	mov	ax, di
	mov	cx, dx
	rep movsb
	mov	di, ax
	add	di, 2000h
	mov	cx, dx
	rep movsb
	mov	di, ax
	add	di, 4000h
	mov	cx, dx
	rep movsb
	mov	di, ax
	add	di, 6000h
	mov	cx, dx
	rep movsb
	mov	di, ax
	add	di, 5Ah
	pop	cx
	dec	cx
	dec	cx
	jns	urest_hgc_row_loop
	pop	ds
	ret
urest_hgc_clear_loop:
	push	cx
	mov	al, 0
	mov	si, di
	mov	cx, dx
	rep stosb
	mov	di, si
	add	di, 2000h
	mov	cx, dx
	rep stosb
	mov	di, si
	add	di, 4000h
	mov	cx, dx
	rep stosb
	mov	di, si
	add	di, 6000h
	mov	cx, dx
	rep stosb
	mov	di, si
	add	di, 5Ah
	pop	cx
	dec	cx
	dec	cx
	jns	urest_hgc_clear_loop
	pop	ds
	ret
urest_ega:
	mov	al, 5
	mov	dx, 3CEh
	out	dx, al
	inc	dx
	mov	al, 0
	out	dx, al
	dec	dx
	mov	al, 8
	out	dx, al
	inc	dx
	mov	al, 0FFh
	out	dx, al
	mov	ax, word ptr [bx]
	mov	cx, 460h
	mul	cx
	mov	di, ax
	add	di, word ptr [bx+2]
	mov	cx, word ptr [bx+0Ch]
	sub	cx, word ptr [bx+8]
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	urest_ega_size
	inc	cx
	inc	cx
	inc	dx
	inc	dx
urest_ega_size:
	shl	cx, 1
	mov	si, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, si
	xor	si, si
	mov	ax, word ptr buf_seg
	mov	ds, ax
	or	ax, ax
	jne	urest_ega_go
	dec	si
urest_ega_go:
	mov	ax, 0A000h
	mov	es, ax
	mov	ax, si
	xor	si, si
	push	bx
	mov	bx, dx
	mov	al, 2
	mov	dx, 3C4h
	out	dx, al
	inc	dx
urest_ega_row_loop:
	push	cx
	mov	al, 1
urest_ega_plane_loop:
	out	dx, al
	push	di
	mov	cx, bx
	or	ah, ah
	jne	urest_ega_clear
	rep movsb
urest_ega_next_plane:
	pop	di
	shl	al, 1
	cmp	al, 10h
	jne	urest_ega_plane_loop
	add	di, 50h
	pop	cx
	loop	urest_ega_row_loop
	mov	al, 5
	mov	dx, 3CEh
	out	dx, al
	inc	dx
	mov	al, 2
	out	dx, al
	mov	al, 2
	mov	dx, 3C4h
	out	dx, al
	inc	dx
	mov	al, 0Fh
	out	dx, al
	pop	bx
	pop	ds
	ret
urest_ega_clear:
	push	ax
	mov	al, 0
	rep stosb
	pop	ax
	jmp	short urest_ega_next_plane
under_restore	endp

; 0F96:3081 -- buf_free: free the DOS memory block buf_seg.
_buf_free	proc	far
	mov	ax, word ptr buf_seg
	or	ax, ax
	je	bfree_ret
	mov	es, ax
	mov	ah, 49h
	int	21h
	mov	word ptr buf_seg, 0
bfree_ret:
	ret
_buf_free	endp

; 0F96:3095 -- mem_claim: on machines with up to 256 KB, enlarge the program's
; memory block to all that is free.
_mem_claim	proc	far
	mov	ax, word ptr __psp
	mov	es, ax
	mov	bx, 0FFFFh
	mov	ah, 4Ah
	int	21h
	mov	cx, es
	add	cx, bx
	cmp	cx, 4000h
	ja	claim_ret
	mov	ah, 4Ah
	int	21h
claim_ret:
	ret
_mem_claim	endp

UTIL_TEXT	ends
	end
