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
	jcxz	L1CFD
	cmp	cl, 5
	jae	L1CFD
	test	byte ptr _g_page, 1
	jne	L1CFD
	dec	cl
	je	L1CE6
	dec	cl
	je	L1CC8
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	shl	bx, 1
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	L1CF8
	add	ax, bx
	jmp	short L1CF8
L1CC8:
	test	ax, 1
	je	L1CD1
	add	dx, 4000h
L1CD1:
	mov	bx, ax
	shl	ax, 1
	shl	ax, 1
	shr	bx, 1
	sbb	ax, bx
	mov	cx, 5Ah
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short L1CF8
L1CE6:
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	L1CF8
	add	ax, bx
L1CF8:
	mov	word ptr cell_ptr, ax
	pop	bp
	ret
L1CFD:
	mov	cl, 50h
	mov	bx, dx
	mul	cx
	add	ax, bx
	shl	ax, 1
	jmp	short L1CF8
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
	je	L1D3C
	mov	word ptr [si], ax
	test	byte ptr [bx+16h], 0FFh
	je	L1D3C
	call	put_cell
L1D3C:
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
	je	L1D7C
	mov	word ptr [si], ax
	test	byte ptr [bx+16h], 0FFh
	je	L1D7C
	call	put_cell
L1D7C:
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
	jae	L1D9A
	mov	ax, word ptr [bx+24h]
	cmp	ax, word ptr [bx+10h]
	jae	L1D9A
	ret
L1D9A:
	ret
	nop
	nop
	jmp	short L1D9A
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
	je	L1DC2
	jmp	L1DED
	mov	si, word ptr _g_winlist2
	cmp	ch, 1
	je	L1DC2
	mov	si, word ptr _g_winlist1
L1DC2:
	cmp	bx, si
	je	L1DF4
	test	byte ptr [si+16h], 0FFh
	je	L1DEF
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	L1DEF
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	L1DEF
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L1DEF
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	L1DEF
L1DED:
	pop	cx
	ret
L1DEF:
	mov	si, word ptr [si+2Ch]
	jmp	short L1DC2
L1DF4:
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
	je	L1E13
	call	under_save
L1E13:
	push	word ptr [bx+2Ah]
	push	word ptr [bx+28h]
	mov	ax, word ptr [bx+2]
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	mov	word ptr [bx+28h], ax
	cmp	byte ptr [bx+20h], 1
	jne	L1E2D
	call	frame_draw
L1E2D:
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
L1E4E:
	push	word ptr [bx+2Ah]
	push	cx
L1E52:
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
	loop	L1E52
	add	si, dx
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	pop	cx
	pop	word ptr [bx+2Ah]
	dec	di
	jne	L1E4E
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
	jne	L1E99
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	L1E99
	test	byte ptr [bx+1Eh], 10h
	je	L1E99
	mov	al, 0DCh
L1E99:
	call	put_cell
	inc	word ptr [bx+2Ah]
	mov	cx, word ptr [bx+0Eh]
	sub	cx, word ptr [bx+0Ah]
	mov	si, word ptr [bx+14h]
	or	si, si
	je	L1EE4
	mov	al, 0
L1EAE:
	inc	si
	cmp	byte ptr [si-1], al
	loopne	L1EAE
	shr	cx, 1
	mov	al, 0CDh
	test	byte ptr [bx+1Eh], 10h
	je	L1ECA
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	L1ECA
	mov	al, byte ptr _g_focus_ch
L1ECA:
	call	put_cell
	inc	word ptr [bx+2Ah]
	loop	L1ECA
	mov	si, word ptr [bx+14h]
L1ED5:
	lodsb
	cmp	al, 0
	je	L1EE4
	push	si
	call	put_cell
	inc	word ptr [bx+2Ah]
	pop	si
	jmp	short L1ED5
L1EE4:
	mov	cx, word ptr [bx+6]
	dec	cx
	mov	al, 0CDh
	test	byte ptr [bx+1Eh], 10h
	je	L1EFC
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	L1EFC
	mov	al, byte ptr _g_focus_ch
L1EFC:
	cmp	word ptr [bx+2Ah], cx
	jae	L1F09
	call	put_cell
	inc	word ptr [bx+2Ah]
	jmp	short L1EFC
L1F09:
	mov	al, 0BBh
	cmp	word ptr _g_page, 1
	jne	L1F21
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	L1F21
	test	byte ptr [bx+1Eh], 10h
	je	L1F21
	mov	al, 0DCh
L1F21:
	call	put_cell
	ret
frame_top	endp

; 0F96:1F25 -- frame_draw: draw the whole frame of window bx (double lines).
frame_draw	proc	near
	call	frame_top
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	al, 0BAh
L1F2E:
	inc	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jae	L1F3B
	call	put_cell
	jmp	short L1F2E
L1F3B:
	mov	cx, word ptr [bx+2]
	mov	word ptr [bx+2Ah], cx
	mov	cx, word ptr [bx]
L1F43:
	dec	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jbe	L1F50
	call	put_cell
	jmp	short L1F43
L1F50:
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	word ptr [bx+28h], cx
	mov	al, 0C8h
	call	put_cell
	inc	word ptr [bx+2Ah]
	mov	al, 0CDh
	mov	cx, word ptr [bx+6]
	dec	cx
L1F65:
	call	put_cell
	inc	word ptr [bx+2Ah]
	cmp	word ptr [bx+2Ah], cx
	jb	L1F65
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
	je	L1FC4
	call	under_restore
	pop	di
	pop	si
	pop	bp
	ret
L1FC4:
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
	jae	L1FF7
	add	ax, word ptr _g_yinc
	dec	di
L1FF7:
	mov	word ptr [bx+28h], ax
L1FFA:
	push	word ptr [bx+2Ah]
	push	cx
L1FFE:
	push	cx
	push	di
	call	cell_restore
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	cx
	loop	L1FFE
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	pop	cx
	pop	word ptr [bx+2Ah]
	dec	di
	jne	L1FFA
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
	je	L2046
	jmp	L2071
	mov	si, word ptr _g_winlist2
	cmp	ch, 1
	je	L2046
	mov	si, word ptr _g_winlist1
L2046:
	cmp	bx, si
	je	L2077
	test	byte ptr [si+16h], 0FFh
	je	L2072
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	L2072
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	L2072
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L2072
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	L2072
L2071:
	ret
L2072:
	mov	si, word ptr [si+2Ch]
	jmp	short L2046
L2077:
	mov	si, word ptr [si+2Ch]
	or	si, si
	jne	L207F
	ret
L207F:
	test	byte ptr [si+16h], 0FFh
	je	L2077
	mov	cx, word ptr [bx+2Ah]
	cmp	cx, word ptr [si+6]
	jae	L2077
	add	cx, word ptr _g_xinc
	cmp	cx, word ptr [si+2]
	jbe	L2077
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L2077
	add	cx, word ptr _g_yinc
	cmp	cx, word ptr [si]
	jbe	L2077
	xor	cx, cx
	mov	ax, word ptr [bx+2Ah]
	sub	ax, word ptr [si+2]
	sub	al, byte ptr [si+20h]
	adc	cl, 0
	jne	L20C3
	mov	dl, byte ptr [si+0Ah]
	add	dl, al
	cmp	dl, byte ptr [si+0Eh]
	jb	L20C3
	or	cl, 2
L20C3:
	mov	ax, word ptr [bx+28h]
	sub	ax, word ptr [si]
	sub	al, byte ptr [si+20h]
	jb	L20F7
	add	al, byte ptr [si+8]
	cmp	al, byte ptr [si+0Ch]
	jae	L211B
	or	cx, cx
	jne	L20F0
	mul	byte ptr [si+12h]
	mov	dh, 0
	add	ax, dx
	shl	ax, 1
	mov	si, word ptr [si+18h]
	add	si, ax
	mov	ax, word ptr [si]
L20E9:
	call	cell_addr
	jmp	word ptr put_vec
L20F0:
	mov	al, 0BAh
	mov	ah, byte ptr [si+1Ah]
	jmp	short L20E9
L20F7:
	jcxz	L212B
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0C9h
	dec	cx
	je	L2103
	mov	al, 0BBh
L2103:
	cmp	word ptr _g_page, 1
	jne	L2119
	cmp	byte ptr _g_focus_ch, 0DCh
	jne	L2119
	test	byte ptr [si+1Eh], 10h
	je	L2119
	mov	al, 0DCh
L2119:
	jmp	short L20E9
L211B:
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0CDh
	jcxz	L20E9
	mov	al, 0C8h
	dec	cx
	jcxz	L20E9
	mov	al, 0BCh
	jmp	short L20E9
L212B:
	push	bx
	mov	cx, word ptr [si+0Eh]
	sub	cx, word ptr [si+0Ah]
	mov	bx, word ptr [si+14h]
	or	bx, bx
	je	L216B
	xor	dx, dx
	mov	al, dl
	dec	dl
L213F:
	inc	bx
	inc	dl
	cmp	byte ptr [bx-1], al
	loopne	L213F
	shr	cx, 1
	add	dx, cx
	pop	bx
	mov	ax, word ptr [bx+2Ah]
	sub	ax, word ptr [si+2]
	dec	ax
	cmp	ax, cx
	jb	L216C
	cmp	ax, dx
	jae	L216C
	mov	ah, byte ptr [si+1Ah]
	mov	si, word ptr [si+14h]
	sub	al, cl
	xchg	al, cl
	add	si, cx
	lodsb
	jmp	L20E9
L216B:
	pop	bx
L216C:
	mov	ah, byte ptr [si+1Ah]
	mov	al, 0CDh
	test	byte ptr [si+1Eh], 10h
	je	L2183
	mov	al, 0BFh
	cmp	word ptr _g_page, 1
	jne	L2183
	mov	al, byte ptr _g_focus_ch
L2183:
	jmp	L20E9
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
L21B5:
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
L21E0:
	mov	ah, byte ptr rect_fill
	or	ah, ah
	jne	L21EE
	xor	byte ptr [si+1], 80h
	jmp	short L21F1
L21EE:
	mov	byte ptr [si+1], ah
L21F1:
	lodsw
	test	byte ptr [bx+16h], 0FFh
	je	L21FF
	push	si
	push	di
	call	put_cell
	pop	di
	pop	si
L21FF:
	mov	ax, word ptr _g_xinc
	add	word ptr [bx+2Ah], ax
	cmp	word ptr [bx+2Ah], cx
	jb	L21E0
	mov	ax, word ptr [bx]
	sub	word ptr [bx+28h], ax
	pop	word ptr [bx+2Ah]
	mov	ax, word ptr _g_yinc
	add	word ptr [bx+28h], ax
	mov	ax, word ptr [di+4]
	add	ax, word ptr [bx+20h]
	cmp	word ptr [bx+28h], ax
	jb	L21B5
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
	jne	L223D
	cmp	word ptr _g_idle_hook_on, 0
	je	L223D
	call	_idle_hook
L223D:
	mov	ah, 1
	int	16h
	je	L226A
	push	bp
	mov	bp, sp
	mov	ah, 0
	int	16h
	mov	bl, ah
	mov	bh, 1
	mov	ah, 0
	cmp	al, 0
	jne	L2260
	mov	ah, 2
	int	16h
	test	al, 8
	je	L225E
	inc	bh
L225E:
	mov	ax, bx
L2260:
	mov	bx, word ptr [bp+6]
	mov	word ptr [bx], ax
	mov	ax, 1
	pop	bp
	ret
L226A:
	xor	ax, ax
	ret
_poll_event	endp

; 0F96:226D -- kbd_flush: empty the BIOS keyboard buffer.
_kbd_flush	proc	far
	mov	ah, 1
	int	16h
	je	L2279
	mov	ah, 0
	int	16h
	jmp	short _kbd_flush
L2279:
	ret
_kbd_flush	endp

; 0F96:227A -- hgc_clear_bottom: clear the Hercules graphics lines 336-347.
_hgc_clear_bottom	proc	far
	mov	ax, 0B000h
	cld
	push	di
	mov	es, ax
	mov	bx, 150h
L2284:
	xor	di, di
	mov	ax, bx
	shr	ax, 1
	jae	L2290
	add	di, 2000h
L2290:
	shr	ax, 1
	jae	L2298
	add	di, 4000h
L2298:
	mov	cx, 5Ah
	mul	cx
	mov	cx, 2Dh
	add	di, ax
	xor	ax, ax
	rep stosw
	inc	bx
	cmp	bx, 15Ch
	jb	L2284
	pop	di
	ret
_hgc_clear_bottom	endp

; 0F96:22AF -- scr_init: set up the video variables for g_card: the video segment,
; the cell writer (put_tab), the shadow buffer, the 8-line font; load
; the 14-line font into the EGA/VGA character generator (cards 0, 5, 6).
_scr_init	proc	far
	mov	bl, byte ptr _g_card
	cmp	bl, 2
	je	L22BE
	mov	word ptr _g_hgcbuf, 0FA6Eh
L22BE:
	mov	word ptr _g_44D2, 0F000h
	mov	word ptr font8, 6C8h
	mov	word ptr font8+2, seg ASM_TAB
	xor	ax, ax
	mov	word ptr screen, ax
	mov	ax, 0B800h
	cmp	bl, 7
	jne	L2312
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
	jmp	short L2334
L2312:
	cmp	bl, 2
	jne	L2334
	mov	al, 1
	mov	dx, 3BFh
	out	dx, al
	mov	word ptr font8, 0
	mov	ax, ds
	mov	word ptr _g_44D2, ax
	call	far ptr _hgc_clear_bottom
	mov	ax, 0B000h
	mov	bl, byte ptr _g_card
L2334:
	mov	word ptr screen+2, ax
	mov	word ptr cell_ptr+2, ax
	mov	word ptr shadow, 0
	mov	word ptr shadow+2, seg ASM_BUF
	mov	bh, 0
	shl	bx, 1
	mov	ax, put_tab[bx]
	mov	word ptr put_vec, ax
	or	bx, bx
	je	L2371
	cmp	bl, 0Ah
	je	L2371
	cmp	bl, 0Ch
	je	L236A
	cmp	bl, 8
	jne	L2369
	mov	ax, 3
	int	10h
L2369:
	ret
L236A:
	mov	ax, 1201h
	mov	bl, 30h
	int	10h
L2371:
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
	jne	L2398
	mov	ax, 1103h
	mov	bl, 0
	int	10h
L2398:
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
	je	L23C1
	cmp	cl, 5
	je	L23C1
	cmp	cl, 6
	je	L23C1
	mov	dx, 3B8h
	cmp	cl, 2
	je	L23BE
	mov	dx, 3D8h
L23BE:
	mov	al, 0
	out	dx, al
L23C1:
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
	je	L23F2
	cmp	cl, 5
	je	L23F2
	cmp	cl, 6
	je	L23F2
	dec	cl
	je	L23FD
	dec	cl
	je	L23E4
	jmp	L243F
L23E4:
	cmp	byte ptr [bp+6], 1
	je	L23F6
	mov	si, offset DGROUP:crtc_hgc_g
	mov	al, 2
L23EF:
	call	hgc_crtc
L23F2:
	pop	di
	pop	si
	pop	bp
	ret
L23F6:
	mov	si, offset DGROUP:crtc_hgc_t
	mov	al, 20h
	jmp	short L23EF
L23FD:
	cmp	byte ptr [bp+6], 1
	je	L242D
	mov	si, offset DGROUP:crtc_cga_g
	test	byte ptr _g_video_flags, 2
	je	L2410
	mov	si, offset DGROUP:crtc_cga_gc
L2410:
	mov	ax, 3F1Eh
	cmp	byte ptr _g_hires, 1
	je	L241D
	mov	ax, 102Ah
L241D:
	test	byte ptr _g_video_flags, 4
	je	L2426
	or	al, 4
L2426:
	call	crtc_load16
	pop	di
	pop	si
	pop	bp
	ret
L242D:
	mov	si, offset DGROUP:crtc_cga_t
	test	byte ptr _g_video_flags, 2
	je	L243A
	mov	si, offset DGROUP:crtc_cga_tc
L243A:
	mov	ax, 2029h
	jmp	short L241D
L243F:
	mov	al, 0
	mov	dx, 3D8h
	out	dx, al
	cmp	byte ptr [bp+6], 1
	je	L24B9
	mov	si, offset DGROUP:crtc_tdy_g
	test	byte ptr _g_video_flags, 2
	je	L2458
	mov	si, offset DGROUP:crtc_tdy_gc
L2458:
	mov	al, 0F6h
	mov	dx, 3DFh
	out	dx, al
	mov	dx, 3DAh
	mov	al, 3
	out	dx, al
	add	dx, 4
	cmp	byte ptr _g_hires, 1
	je	L2476
	mov	al, 10h
	out	dx, al
	mov	ax, 102Bh
	jmp	short L24A6
L2476:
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
L24A6:
	mov	cx, 0Eh
	test	byte ptr _g_video_flags, 4
	je	L24B2
	or	al, 4
L24B2:
	call	crtc_load
	pop	di
	pop	si
	pop	bp
	ret
L24B9:
	mov	si, offset DGROUP:crtc_tdy_t
	test	byte ptr _g_video_flags, 2
	je	L24C6
	mov	si, offset DGROUP:crtc_tdy_tc
L24C6:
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
	jmp	short L24A6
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
L2516:
	mov	ax, word ptr es:[di]
	movsw
	mov	word ptr [si-2], ax
	loop	L2516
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
L2556:
	mov	al, ah
	out	dx, al
	inc	dx
	lodsb
	out	dx, al
	inc	ah
	dec	dx
	loop	L2556
	test	byte ptr _g_video_flags, 1
	jne	L2570
	mov	dx, 3DAh
L256B:
	in	al, dx
	test	al, 8
	je	L256B
L2570:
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
L2587:
	mov	al, ah
	out	dx, al
	inc	dx
	lodsb
	out	dx, al
	inc	ah
	dec	dx
	loop	L2587
	pop	ax
	add	dx, 4
	or	al, 8
	out	dx, al
	ret
put_cga:
	test	byte ptr _g_page, 1
	je	L25DD
	push	es
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	byte ptr _g_mono, 1
	je	L25C1
	and	ah, 8Fh
	or	ah, 7
	test	ah, 80h
	je	L25C9
	mov	ah, 70h
	jmp	short L25C9
L25C1:
	test	ah, 80h
	je	L25C9
	xor	ah, 0EFh
L25C9:
	mov	si, ax
	mov	dx, 3DAh
L25CE:
	in	al, dx
	test	al, 1
	jne	L25CE
L25D3:
	in	al, dx
	test	al, 1
	je	L25D3
	mov	ax, si
	stosw
	pop	es
	ret
L25DD:
	push	ds
	push	es
	push	ax
	cmp	byte ptr _g_hires, 1
	jne	L2657
	push	cx
	les	di, dword ptr cell_ptr
	inc	word ptr cell_ptr
	test	al, 80h
	je	L25FC
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L2600
L25FC:
	lds	si, dword ptr _g_hgcbuf
L2600:
	xor	dx, dx
	mov	cx, 55AAh
	cmp	ah, 0Dh
	je	L2613
	xor	cx, cx
	dec	cx
	test	ah, 80h
	je	L2613
	dec	dx
L2613:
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
L2657:
	push	bx
	push	cx
	mov	dl, al
	mov	dh, 0
	mov	bx, offset DGROUP:pat_cga
	test	ah, 80h
	je	L2667
	mov	ah, 32h
L2667:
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
	je	L268D
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L2691
L268D:
	lds	si, dword ptr _g_hgcbuf
L2691:
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	bx, offset pix2x
	push	bp
	mov	bp, 4
L26A0:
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
	jne	L26A0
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
	je	L2713
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L2717
L2713:
	lds	si, dword ptr _g_hgcbuf
L2717:
	mov	bl, ah
	test	bl, 80h
	je	L2721
	xor	bl, 0EFh
L2721:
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
L274B:
	stosb
	add	di, 4Fh
	loop	L274B
	sub	di, 460h
	mov	cx, 0Eh
L2758:
	lodsb
	out	dx, al
	mov	al, byte ptr es:[di]
	mov	al, bl
	stosb
	add	di, 4Fh
	loop	L2758
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	es
	pop	ds
	ret
put_text:
	push	es
L276D:
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	byte ptr _g_mono, 1
	je	L278C
	and	ah, 8Fh
	or	ah, 7
	test	ah, 80h
	je	L2794
	mov	ah, 70h
	jmp	short L2794
L278C:
	test	ah, 80h
	je	L2794
	xor	ah, 0EFh
L2794:
	stosw
	pop	es
	ret
put_hgc:
	push	es
	test	word ptr _g_page, 1
	jne	L276D
	push	ds
	push	cx
	push	bx
	push	ax
	mov	bx, word ptr [bx+28h]
	les	di, dword ptr cell_ptr
	inc	word ptr cell_ptr
	test	al, 80h
	je	L27BB
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L27BF
L27BB:
	mov	si, word ptr _g_hgcbuf
L27BF:
	xor	dx, dx
	mov	cx, 55AAh
	cmp	ah, 0Dh
	je	L27D2
	xor	cx, cx
	dec	cx
	test	ah, 80h
	je	L27D2
	dec	dx
L27D2:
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
	je	L27EF
	dec	cl
L27EF:
	pop	bx
L27F0:
	lodsw
	xor	ax, dx
	and	ax, bx
	stosb
	mov	al, ah
	add	di, 1FFFh
	stosb
	add	di, 1FFFh
	dec	ch
	je	L2811
	dec	cl
	jne	L27F0
	sub	di, 7FA6h
	mov	cl, 2
	jmp	short L27F0
L2811:
	pop	ax
	pop	bx
	pop	cx
	pop	ds
	pop	es
	ret
	ret
put_tandy:
	test	byte ptr _g_page, 1
	je	L2838
	push	es
	les	di, dword ptr cell_ptr
	add	word ptr cell_ptr, 2
	test	ah, 80h
	je	L2831
	xor	ah, 0EFh
L2831:
	mov	si, ax
	mov	ax, si
	stosw
	pop	es
	ret
L2838:
	push	ds
	push	es
	push	ax
	push	bx
	push	cx
	cmp	byte ptr _g_hires, 1
	jne	L28BE
	push	bp
	mov	dl, al
	mov	dh, 0
	mov	bx, offset DGROUP:pat_tdy
	test	ah, 80h
	je	L2853
	not	ah
L2853:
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
	je	L288D
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L2891
L288D:
	lds	si, dword ptr _g_hgcbuf
L2891:
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	cl, 2
L289B:
	mov	ch, 4
L289D:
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
	jne	L289D
	sub	di, 7F60h
	dec	cl
	jne	L289B
	pop	bp
	jmp	short L292F
L28BE:
	test	ah, 80h
	je	L28C6
	xor	ah, 0EFh
L28C6:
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
	je	L28EC
	and	al, 7Fh
	lds	si, dword ptr font8
	jmp	short L28F0
L28EC:
	lds	si, dword ptr _g_hgcbuf
L28F0:
	mov	ah, 0
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	bh, 2
L28FC:
	mov	bl, 4
L28FE:
	lodsb
	mov	cx, 4
	mov	ah, al
L2904:
	shl	ah, 1
	mov	al, dl
	jae	L290C
	xor	al, dh
L290C:
	shl	al, 1
	shl	al, 1
	shl	al, 1
	shl	al, 1
	or	al, dl
	shl	ah, 1
	jae	L291C
	xor	al, dh
L291C:
	stosb
	loop	L2904
	add	di, 1FFCh
	dec	bl
	jne	L28FE
	sub	di, 7F60h
	dec	bh
	jne	L28FC
L292F:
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
	je	L2953
	xor	ah, 0EFh
L2953:
	cmp	ah, 7
	jne	L295A
	mov	ah, 0
L295A:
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
L2989:
	jae	L299C
	cmp	ax, 12h
	jne	L2997
	xor	ax, ax
	mov	bx, word ptr [bp+8]
	mov	word ptr [bx], dx
L2997:
	pop	ds
	pop	di
	pop	si
	pop	bp
	ret
L299C:
	inc	dx
	mov	cx, 8
	lea	si, [bx+1Eh]
L29A3:
	lodsb
	cmp	al, 2Eh
	je	L29AD
	stosb
	loop	L29A3
	jmp	short L29B1
L29AD:
	mov	al, 20h
	rep stosb
L29B1:
	mov	al, 0
	stosb
	mov	ah, 4Fh
	int	21h
	jmp	short L2989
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
	je	L29EF
	add	dx, 0B0h
	adc	cx, 18h
L29EF:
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
	jcxz	L2AD5
	cmp	cl, 5
	je	L2AD5
	cmp	cl, 6
	je	L2AD5
	test	byte ptr _g_page, 1
	jne	L2AD5
	dec	cl
	je	L2ABB
	dec	cl
	je	L2A92
	cmp	cl, 5
	je	L2AB0
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	shl	bx, 1
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	L2ACD
	add	ax, bx
	jmp	short L2ACD
L2A92:
	test	ax, 1
	je	L2A9B
	add	dx, 4000h
L2A9B:
	mov	bx, ax
	shl	ax, 1
	shl	ax, 1
	shr	bx, 1
	sbb	ax, bx
	mov	cx, 5Ah
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short L2ACD
L2AB0:
	mov	cx, 460h
	mov	bx, dx
	mul	cx
	add	ax, bx
	jmp	short L2ACD
L2ABB:
	mov	cx, 140h
	mov	bx, dx
	mul	cx
	add	ax, bx
	cmp	byte ptr _g_hires, 1
	je	L2ACD
	add	ax, bx
L2ACD:
	mov	word ptr cell_ptr, ax
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret
L2AD5:
	mov	cx, 50h
	mov	bx, dx
	mul	cx
	add	ax, bx
	shl	ax, 1
	jmp	short L2ACD
cell_addr	endp

; 0F96:2AE2 -- video_mode(card): set the display mode for card: Hercules graphics,
; EGA 10h, text 3, Tandy 9/0Ah or CGA 4/6 (g_2AAC: 640 wide).
_video_mode	proc	far
	push	bp
	mov	bp, sp
	mov	dl, byte ptr [bp+6]
	pop	bp
	cmp	dl, 2
	je	L2B1A
	mov	ax, 10h
	cmp	dl, 7
	je	L2B17
	mov	al, 3
	cmp	dl, 0
	je	L2B17
	cmp	dl, 6
	je	L2B17
	cmp	dl, 5
	je	L2B17
	cmp	dl, 3
	je	L2B35
	mov	al, 4
	cmp	byte ptr _g_hires, 0
	je	L2B17
	mov	al, 6
L2B17:
	int	10h
	ret
L2B1A:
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
L2B35:
	mov	al, 9
	cmp	byte ptr _g_hires, 0
	je	L2B17
	inc	al
	jmp	short L2B17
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
	je	L2B6B
	cmp	dl, 7
	je	L2B6B
	mov	bx, 539h
	cmp	dl, 2
	je	L2B6B
	mov	bx, 300h
L2B6B:
	mov	si, bx
	int	21h
	jae	L2BB5
	mov	ax, seg ASM_BUF
	mov	dl, byte ptr [bp+6]
	or	byte ptr pcx_flags, 8
	mov	si, 40h
	cmp	dl, 1
	je	L2BB5
	mov	word ptr buf_seg, 0
	xor	byte ptr pcx_flags, 8
	cmp	dl, 7
	je	L2B9B
	cmp	dl, 0
	jne	L2BB2
L2B9B:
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
L2BB2:
	pop	si
	pop	bp
	ret
L2BB5:
	mov	word ptr buf_seg, ax
	mov	ax, 3D00h
	mov	dx, word ptr [bp+8]
	int	21h
	jb	L2BB2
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
	jne	L2BED
	mov	ah, 3Eh
	int	21h
	popf
	jae	L2BFC
	pop	ds
	jmp	short L2BB2
L2BED:
	mov	word ptr pcx_handle, bx
	popf
	jae	L2BFC
	mov	ah, 3Eh
	int	21h
	pop	ds
	jmp	short L2BB2
L2BFC:
	pop	ds
	mov	al, byte ptr [bp+6]
	call	pcx_decode
	pop	si
	pop	bp
	xor	ax, ax
	dec	ax
	test	byte ptr pcx_flags, 8
	je	L2C17
	mov	byte ptr pcx_flags, 0
	dec	ax
L2C17:
	ret
_pcx_load	endp

; 0F96:2C18 -- pcx_refill: read the next 1 KB of the picture when streaming.
pcx_refill	proc	near
	test	byte ptr pcx_flags, 8
	je	L2C3E
	test	si, 3FFh
	jne	L2C3E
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
L2C3E:
	ret
L2C3F:
	mov	ax, 0B000h
	mov	es, ax
	xor	bx, bx
	xor	cx, cx
L2C48:
	test	bl, 3
	je	L2C51
	add	di, 1FA6h
L2C51:
	mov	dh, 5Ah
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	L2C6C
L2C5A:
	lodsb
	cmp	al, 0C0h
	jae	L2C66
	stosb
	dec	dh
	jne	L2C5A
	jmp	short L2C75
L2C66:
	mov	cl, al
	and	cl, 3Fh
	lodsb
L2C6C:
	stosb
	dec	dh
	loopne	L2C6C
	or	dh, dh
	jne	L2C5A
L2C75:
	inc	bx
	test	bl, 3
	jne	L2C7F
	sub	di, 6000h
L2C7F:
	cmp	bx, 15Ch
	jb	L2C48
	jmp	short L2CE9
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
	je	L2C3F
	cmp	al, 7
	je	L2D04
	mov	ax, 0B800h
	mov	es, ax
	xor	bx, bx
	xor	cx, cx
L2CA6:
	test	bl, 1
	je	L2CAF
	add	di, 1FB0h
L2CAF:
	mov	dh, 50h
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	L2CD0
L2CB8:
	lodsb
	call	pcx_refill
	cmp	al, 0C0h
	jae	L2CC7
	stosb
	dec	dh
	jne	L2CB8
	jmp	short L2CD9
L2CC7:
	mov	cl, al
	and	cl, 3Fh
	lodsb
	call	pcx_refill
L2CD0:
	stosb
	dec	dh
	loopne	L2CD0
	or	dh, dh
	jne	L2CB8
L2CD9:
	test	bl, 1
	je	L2CE2
	sub	di, 2000h
L2CE2:
	inc	bx
	cmp	bx, 0C8h
	jb	L2CA6
L2CE9:
	pop	di
	pop	si
	pop	ds
	test	byte ptr pcx_flags, 8
	je	L2D03
	mov	word ptr buf_seg, 0
	mov	ah, 3Eh
	mov	bx, word ptr pcx_handle
	int	21h
L2D03:
	ret
L2D04:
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
L2D2B:
	xor	cx, cx
	mov	bl, 1
L2D2F:
	mov	dx, 3C4h
	mov	al, 2
	out	dx, al
	mov	al, bl
	inc	dx
	out	dx, al
	mov	bh, 50h
	mov	al, byte ptr [si-1]
	or	cl, cl
	jne	L2D54
L2D42:
	lodsb
	cmp	al, 0C0h
	jae	L2D4E
	stosb
	dec	bh
	jne	L2D42
	jmp	short L2D5D
L2D4E:
	mov	cl, al
	and	cl, 3Fh
	lodsb
L2D54:
	stosb
	dec	bh
	loopne	L2D54
	or	bh, bh
	jne	L2D42
L2D5D:
	cmp	bl, 8
	je	L2D69
	sub	di, 50h
	shl	bl, 1
	jmp	short L2D2F
L2D69:
	cmp	di, 6D60h
	jb	L2D2B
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
L2D88:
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
	je	L2DAA
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L2DAA:
	shl	cx, 1
	mov	di, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, di
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	L2DE7
	mov	ax, 0A000h
	mov	ds, ax
	xor	di, di
	push	bx
	mov	bx, dx
	mov	al, 4
	mov	dx, 3CEh
	out	dx, al
	inc	dx
L2DD0:
	push	cx
	mov	al, 0
L2DD3:
	out	dx, al
	push	si
	mov	cx, bx
	rep movsb
	pop	si
	inc	al
	cmp	al, 4
	jne	L2DD3
	add	si, 50h
	pop	cx
	loop	L2DD0
	pop	bx
L2DE7:
	pop	ds
	ret
pcx_decode	endp

; 0F96:2DE9 -- under_save: save the graphics under window bx in buf_seg.
under_save	proc	near
	push	ds
	mov	al, byte ptr _g_card
	cmp	al, 7
	je	L2D88
	cmp	al, 1
	je	L2DF9
	cmp	al, 2
	je	L2E4B
L2DF9:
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
	je	L2E1E
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L2E1E:
	shl	cx, 1
	shl	cx, 1
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	L2E49
	mov	ax, 0B800h
	mov	ds, ax
	xor	di, di
L2E32:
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
	loop	L2E32
L2E49:
	pop	ds
	ret
L2E4B:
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
	jae	L2E64
	inc	cx
L2E64:
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	L2E74
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L2E74:
	mov	ax, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, ax
	mov	ax, word ptr buf_seg
	mov	es, ax
	or	ax, ax
	je	L2EBD
	mov	ax, 0B000h
	mov	ds, ax
	xor	di, di
L2E8E:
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
	jns	L2E8E
L2EBD:
	pop	ds
	ret
under_save	endp

; 0F96:2EBF -- under_restore: put back what under_save saved.
under_restore	proc	near
	push	ds
	mov	al, byte ptr _g_card
	cmp	al, 1
	je	L2ECE
	cmp	al, 2
	je	L2F39
	jmp	L2FE9
L2ECE:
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
	je	L2EF3
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L2EF3:
	shl	cx, 1
	shl	cx, 1
	xor	si, si
	mov	ax, word ptr buf_seg
	mov	ds, ax
	or	ax, ax
	jne	L2F03
	dec	si
L2F03:
	mov	ax, 0B800h
	mov	es, ax
	mov	ax, si
	xor	si, si
L2F0C:
	push	cx
	push	di
	mov	cx, dx
	or	ah, ah
	jne	L2F29
	rep movsw
	pop	di
	push	di
	add	di, 2000h
	mov	cx, dx
	rep movsw
L2F20:
	pop	di
	add	di, 50h
	pop	cx
	loop	L2F0C
	pop	ds
	ret
L2F29:
	mov	al, 0
	rep stosw
	pop	di
	push	di
	add	di, 2000h
	mov	cx, dx
	rep stosw
	jmp	short L2F20
L2F39:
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
	jae	L2F52
	inc	cx
L2F52:
	mov	dx, word ptr [bx+0Eh]
	sub	dx, word ptr [bx+0Ah]
	test	byte ptr [bx+20h], 1
	je	L2F62
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L2F62:
	mov	ax, cx
	shl	cx, 1
	shl	cx, 1
	shl	cx, 1
	sub	cx, ax
	xor	si, si
	mov	ax, word ptr buf_seg
	mov	ds, ax
	or	ax, ax
	jne	L2F78
	dec	si
L2F78:
	mov	ax, 0B000h
	mov	es, ax
	mov	ax, si
	xor	si, si
	or	ah, ah
	jne	L2FB6
L2F85:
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
	jns	L2F85
	pop	ds
	ret
L2FB6:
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
	jns	L2FB6
	pop	ds
	ret
L2FE9:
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
	je	L301D
	inc	cx
	inc	cx
	inc	dx
	inc	dx
L301D:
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
	jne	L3035
	dec	si
L3035:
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
L3048:
	push	cx
	mov	al, 1
L304B:
	out	dx, al
	push	di
	mov	cx, bx
	or	ah, ah
	jne	L3079
	rep movsb
L3055:
	pop	di
	shl	al, 1
	cmp	al, 10h
	jne	L304B
	add	di, 50h
	pop	cx
	loop	L3048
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
L3079:
	push	ax
	mov	al, 0
	rep stosb
	pop	ax
	jmp	short L3055
under_restore	endp

; 0F96:3081 -- buf_free: free the DOS memory block buf_seg.
_buf_free	proc	far
	mov	ax, word ptr buf_seg
	or	ax, ax
	je	L3094
	mov	es, ax
	mov	ah, 49h
	int	21h
	mov	word ptr buf_seg, 0
L3094:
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
	ja	L30AF
	mov	ah, 4Ah
	int	21h
L30AF:
	ret
_mem_claim	endp

UTIL_TEXT	ends
	end
