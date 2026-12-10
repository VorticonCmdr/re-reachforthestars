; asm.asm -- the hand-written assembly of segment 0F96 (generated draft)

UTIL_TEXT	segment byte public 'CODE'
UTIL_TEXT	ends
_DATA	segment word public 'DATA'
	extrn	__psp:word
	extrn	_g_2956:byte
	extrn	_g_2AAC:byte
	extrn	_g_2D96:word
	extrn	_g_3296:byte
	extrn	_g_32D0:word
	extrn	_g_44D2:word
	extrn	_g_5804:byte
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
	public	_f_0F96_2186
	public	_rect_invert
	public	_poll_event
	public	_f_0F96_226D
	public	_f_0F96_227A
	public	_scr_init
	public	_scr_23A1
	public	_scr_23C2
	public	_scr_2507
	public	_f_0F96_2524
	public	_f_0F96_253A
	public	_dir_list
	public	_spk_on
	public	_spk_off
	public	_spk_freq
	public	_bios_ticks
	public	_f_0F96_29F4
	public	_f_0F96_2A06
	public	_f_0F96_2A1C
	public	_f_0F96_2A38
	public	_f_0F96_2AE2
	public	_f_0F96_2B45
	public	_f_0F96_3081
	public	_f_0F96_3095

_DATA	segment
D0FD2	label	byte
	db	0, 0
D0FD4	label	byte
	db	0, 0
D0FD6	label	byte
	db	0, 0
D0FD8	label	byte
	db	0, 0
D0FDA	label	byte
	db	0, 0
D0FDC	label	byte
	db	0, 0
D0FDE	label	byte
	db	0, 0
D0FE0	label	byte
	db	0, 0
D0FE2	label	byte
	db	0, 0
D0FE4	label	byte
	db	0
D0FE5	label	byte
	db	0, 0
D0FE7	label	byte
	db	0, 0
D0FE9	label	byte
	db	0, 0
D0FEB	dw	offset L276C
	dw	offset L259A
	dw	offset L2797
	dw	offset L2818
	dw	offset L2935
	dw	offset L276C
	dw	offset L276C
	dw	offset L26F9
	db	38h, 28h, 2Dh, 0Ah, 7Fh, 6, 64h, 70h
	db	2, 1, 6, 7, 0, 0, 0, 0
	db	38h, 28h, 2Ch, 8, 7Fh, 6, 64h, 70h
	db	2, 1, 6, 7, 0, 0, 0, 0
	db	71h, 50h, 5Ah, 0Ah, 1Fh, 6, 19h, 1Ch
	db	2, 7, 20h, 20h, 0, 0, 0, 0
	db	71h, 50h, 58h, 10h, 1Fh, 6, 19h, 1Ch
	db	2, 7, 20h, 20h, 0, 0, 0, 0
	db	35h, 2Dh, 2Eh, 7, 5Bh, 2, 57h, 57h
	db	2, 3, 0, 0, 61h, 50h, 52h, 0Fh
	db	19h, 6, 19h, 19h, 2, 0Dh, 20h, 20h
	db	71h, 50h, 5Ah, 0Ah, 1Ch, 1, 19h, 1Ah
	db	2, 8, 20h, 20h, 0, 0, 71h, 50h
	db	5Ah, 0Ah, 3Fh, 6, 32h, 38h, 2, 3
	db	6, 7, 0, 0, 71h, 50h, 58h, 10h
	db	1Fh, 6, 19h, 1Ch, 2, 7, 20h, 20h
	db	0, 0, 71h, 50h, 58h, 10h, 3Fh, 6
	db	32h, 38h, 2, 3, 6, 7, 0, 0
	db	0, 0FFh, 55h, 0AAh, 0, 0, 0AAh, 0FFh
	db	0, 55h, 0, 0, 0AAh, 0, 0, 0AAh
	db	0, 0FFh, 0FFh, 0, 0, 0, 0, 0FFh
	db	0, 0FFh, 0, 0, 0, 0, 0, 0
	db	0, 0FFh, 0, 0FFh, 0, 0, 0FFh, 0FFh
	db	0, 0, 0, 0, 0FFh, 0, 0, 0FFh
	db	0, 0, 0
_DATA	ends

ASM_BUF	segment para 'FAR_DATA'
	db	1000h dup (0)
ASM_BUF	ends

ASM_TAB	segment para 'FAR_DATA'
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 9, 3, 7, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 20h, 80h, 0C0h, 0F0h, 0Fh, 3, 1, 4
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0E0h, 0C0h, 90h, 80h, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 4, 1, 3, 0Fh, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	80h, 90h, 0C0h, 0E0h, 0Eh, 3, 9, 1, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 70h, 0C0h, 80h, 20h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0Bh, 7, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 40h, 80h, 50h, 0E0h, 7, 0Bh, 1, 2
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0E0h, 0D0h, 80h, 40h, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 2, 0, 3, 16h, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40h
	db	0, 0C0h, 0E8h, 0E0h, 7, 17h, 3, 0, 2, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0E0h, 0E8h, 0C0h, 0, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0Bh, 7, 7, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 20h, 0C0h, 60h, 0E8h, 26h, 7, 3, 4
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0E0h, 0E0h, 0D0h, 0, 80h, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 4, 3, 7, 17h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80h
	db	0, 0D0h, 0E0h, 60h, 7, 7, 0Bh, 0, 1, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0E8h, 0E0h, 0C0h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 3, 7, 1Fh, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 80h, 80h, 0D0h, 0E0h, 0F0h, 0Fh, 6, 0Bh, 1
	db	1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0F8h, 0E0h, 0C0h, 0A0h, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 2, 1, 3, 17h, 0Eh, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40h
	db	80h, 0C0h, 0E8h, 0B0h, 0Fh, 17h, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0F0h, 0E8h, 0C0h, 80h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0Bh, 7, 0Fh, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0A0h, 0C0h, 0E0h, 0F8h, 1Fh, 7, 3, 5
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0F0h, 0A0h, 0D0h, 80h, 80h, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	2, 10h, 3, 7, 2Fh, 0Fh, 0, 0, 0, 0, 0, 0, 0, 0, 40h, 8
	db	0C0h, 0E0h, 0F4h, 70h, 0Fh, 2Dh, 7, 3, 10h, 2, 0, 0, 0, 0, 0, 0
	db	0, 0, 0B0h, 0F4h, 0E0h, 0C0h, 8, 40h, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 9, 0, 3, 27h, 0Fh, 0Fh, 0, 0
	db	0, 0, 0, 0, 0, 0, 20h, 0, 0C4h, 0E0h, 0F0h, 0D4h, 2Fh, 0Fh, 7, 23h
	db	0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0F0h, 0F0h, 64h, 0C0h, 0, 0A0h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	4, 0, 23h, 7, 0Fh, 2Fh, 0, 0, 0, 0, 0, 0, 0, 0, 90h, 0
	db	0C0h, 0E4h, 0F0h, 70h, 0Fh, 0Fh, 27h, 3, 0, 9, 0, 0, 0, 0, 0, 0
	db	0, 0, 0F4h, 0F0h, 0E0h, 0C4h, 0, 20h, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 2, 11h, 7, 1Eh, 7Fh, 3Bh, 0, 0
	db	0, 0, 0, 0, 0, 0, 40h, 88h, 0E0h, 0F8h, 0FCh, 0DCh, 3Fh, 7Fh, 1Dh, 7
	db	11h, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0FCh, 0FEh, 0F8h, 0E0h, 88h, 40h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	9, 1, 7, 5Fh, 3Dh, 3Fh, 0, 0, 0, 0, 0, 0, 0, 0, 20h, 80h
	db	0E4h, 0F8h, 0BCh, 0FCh, 7Fh, 3Eh, 1Fh, 27h, 1, 4, 0, 0, 0, 0, 0, 0
	db	0, 0, 0FCh, 0FCh, 0FAh, 0E0h, 80h, 90h, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 36h, 36h, 36h, 36h
	db	36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 0, 0, 0, 0, 0, 0FEh
	db	6, 0F6h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 36h, 0F6h, 6, 0FEh
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 4, 1, 27h, 1Fh, 3Fh, 7Fh, 0, 0
	db	0, 0, 0, 0, 0, 0, 90h, 80h, 0E0h, 0FAh, 0BCh, 0ECh, 37h, 3Fh, 5Fh, 7
	db	1, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0FEh, 0FCh, 0B8h, 0E4h, 80h, 20h
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 78h
	db	10h, 1Dh, 1Dh, 10h, 78h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13h, 7Eh
	db	78h, 0, 0, 0, 0, 0, 0, 0F7h, 24h, 78h, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0B0h, 88h, 0FEh, 88h, 0B0h, 0, 0, 0, 0, 0, 0, 0, 0
	db	36h, 36h, 36h, 36h, 36h, 37h, 30h, 3Fh, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 3Fh, 30h, 37h, 36h, 36h, 36h, 36h, 36h, 36h, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0FFh, 0, 0FFh, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2
	db	4, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0C0h, 40h, 30h, 10h
	db	8, 4, 2, 11h, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10h, 0A0h
	db	40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 1, 2, 4, 8, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 10h, 80h, 48h, 20h, 10h, 8, 0Ch, 2, 3, 10h, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 50h, 20h, 40h, 80h, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2
	db	4, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20h, 88h, 40h, 20h, 30h
	db	8, 4, 13h, 1, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10h, 20h
	db	40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 2, 10h, 5, 0Ah, 25h, 0Bh, 0, 0, 0, 0, 0, 0
	db	0, 0, 40h, 8, 0A0h, 50h, 0A4h, 0D0h, 0Bh, 25h, 0Ah, 5, 20h, 2, 0, 0
	db	0, 0, 0, 0, 0, 0, 0D0h, 0A4h, 50h, 0A0h, 8, 40h, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 25h, 50h, 20h, 40h, 4Ah
	db	0, 81h, 0, 0, 0, 0, 0, 0, 0, 20h, 0Ah, 94h, 2, 20h, 1, 4
	db	21h, 0, 2Ch, 90h, 21h, 0, 29h, 2, 0, 0, 0, 0, 0, 0, 80h, 1
	db	20h, 2, 8, 94h, 28h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 40h, 1
	db	10h, 80h, 0, 49h, 0, 0, 6, 10h, 1, 42h, 0, 0, 2, 8, 4, 20h
	db	0, 2, 10h, 0C2h, 20h, 40h, 8, 60h, 9, 1, 4, 24h, 9, 2, 8, 50h
	db	0Ah, 30h, 80h, 1, 0, 10h, 0, 48h, 80h, 10h, 40h, 0, 48h, 10h, 0, 0
	db	20h, 4, 0, 0, 0, 0, 0, 0, 7Eh, 42h, 42h, 42h, 42h, 42h, 7Eh, 0
	db	0, 0, 0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 0, 0, 42h, 0
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 0, 0, 42h, 0, 0, 0
	db	0, 66h, 66h, 66h, 0, 0, 0, 0, 0, 0, 42h, 0, 0, 0, 0, 42h
	db	0, 0, 0, 0, 0, 0, 6, 6, 46h, 0, 0, 0, 0, 62h, 60h, 60h
	db	0, 0, 0, 0, 6, 6, 46h, 0, 0, 0, 0, 46h, 6, 6, 0, 0
	db	0, 0, 6, 6, 46h, 0, 0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0
	db	6, 6, 46h, 0, 0, 0, 0, 42h, 0, 0, 0, 0, 0, 0, 60h, 60h
	db	62h, 0, 0, 0, 0, 62h, 60h, 60h, 0, 0, 0, 0, 60h, 60h, 62h, 0
	db	0, 0, 0, 46h, 6, 6, 0, 0, 0, 0, 60h, 60h, 62h, 0, 0, 0
	db	0, 66h, 66h, 66h, 0, 0, 0, 0, 60h, 60h, 62h, 0, 0, 0, 0, 42h
	db	0, 0, 0, 0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 62h, 60h, 60h
	db	0, 0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 46h, 6, 6, 0, 0
	db	0, 0, 66h, 66h, 66h, 0, 0, 0, 0, 66h, 66h, 66h, 0, 0, 0, 0
	db	66h, 66h, 66h, 0, 0, 0, 0, 0, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 18h, 0, 0, 0, 0, 0, 0, 0, 0Fh, 0Ch, 0Ch, 0Ch, 0Ch
	db	0Ch, 0ECh, 6Ch, 3Ch, 1Ch, 0, 0, 0, 0, 0, 0, 0, 1, 9, 3, 7
	db	0, 0, 0, 0, 20h, 80h, 0C0h, 0F0h, 0Fh, 3, 1, 4, 0, 0, 0, 0
	db	0E0h, 0C0h, 90h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 4, 1, 3, 0Fh
	db	0, 0, 0, 0, 80h, 90h, 0C0h, 0E0h, 0Eh, 3, 9, 1, 0, 0, 0, 0
	db	70h, 0C0h, 80h, 20h, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0Bh, 7
	db	0, 0, 0, 0, 40h, 80h, 50h, 0E0h, 7, 0Bh, 1, 2, 0, 0, 0, 0
	db	0E0h, 0D0h, 80h, 40h, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3, 16h, 7
	db	0, 0, 0, 40h, 0, 0C0h, 0E8h, 0E0h, 7, 17h, 3, 0, 2, 0, 0, 0
	db	0E0h, 0E8h, 0C0h, 0, 40h, 0, 0, 0, 0, 0, 0, 1, 0, 0Bh, 7, 7
	db	0, 0, 0, 0, 20h, 0C0h, 60h, 0E8h, 26h, 7, 3, 4, 0, 0, 0, 0
	db	0E0h, 0E0h, 0D0h, 0, 80h, 0, 0, 0, 0, 0, 0, 0, 4, 3, 7, 17h
	db	0, 0, 0, 80h, 0, 0D0h, 0E0h, 60h, 7, 7, 0Bh, 0, 1, 0, 0, 0
	db	0E8h, 0E0h, 0C0h, 40h, 0, 0, 0, 0, 0, 0, 0, 0, 5, 3, 7, 1Fh
	db	0, 0, 0, 80h, 80h, 0D0h, 0E0h, 0F0h, 0Fh, 6, 0Bh, 1, 1, 0, 0, 0
	db	0F8h, 0E0h, 0C0h, 0A0h, 0, 0, 0, 0, 0, 0, 0, 2, 1, 3, 17h, 0Eh
	db	0, 0, 0, 40h, 80h, 0C0h, 0E8h, 0B0h, 0Fh, 17h, 3, 1, 2, 0, 0, 0
	db	0F0h, 0E8h, 0C0h, 80h, 40h, 0, 0, 0, 0, 0, 0, 1, 1, 0Bh, 7, 0Fh
	db	0, 0, 0, 0, 0A0h, 0C0h, 0E0h, 0F8h, 1Fh, 7, 3, 5, 0, 0, 0, 0
	db	0F0h, 0A0h, 0D0h, 80h, 80h, 0, 0, 0, 0, 0, 2, 10h, 3, 7, 2Fh, 0Fh
	db	0, 0, 40h, 8, 0C0h, 0E0h, 0F4h, 70h, 0Fh, 2Dh, 7, 3, 10h, 2, 0, 0
	db	0B0h, 0F4h, 0E0h, 0C0h, 8, 40h, 0, 0, 0, 0, 9, 0, 3, 27h, 0Fh, 0Fh
	db	0, 0, 20h, 0, 0C4h, 0E0h, 0F0h, 0D4h, 2Fh, 0Fh, 7, 23h, 0, 4, 0, 0
	db	0F0h, 0F0h, 64h, 0C0h, 0, 0A0h, 0, 0, 0, 0, 4, 0, 23h, 7, 0Fh, 2Fh
	db	0, 0, 90h, 0, 0C0h, 0E4h, 0F0h, 70h, 0Fh, 0Fh, 27h, 3, 0, 9, 0, 0
	db	0F4h, 0F0h, 0E0h, 0C4h, 0, 20h, 0, 0, 0, 0, 2, 11h, 7, 1Eh, 7Fh, 3Bh
	db	0, 0, 40h, 88h, 0E0h, 0F8h, 0FCh, 0DCh, 3Fh, 7Fh, 1Dh, 7, 11h, 2, 0, 0
	db	0FCh, 0FEh, 0F8h, 0E0h, 88h, 40h, 0, 0, 0, 0, 9, 1, 7, 5Fh, 3Dh, 3Fh
	db	0, 0, 20h, 80h, 0E4h, 0F8h, 0BCh, 0FCh, 7Fh, 3Eh, 1Fh, 27h, 1, 4, 0, 0
	db	0FCh, 0FCh, 0FAh, 0E0h, 80h, 90h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 14h, 14h, 14h, 14h, 14h, 14h, 14h, 14h
	db	0, 0, 0FCh, 4, 0F4h, 14h, 14h, 14h, 14h, 14h, 0F4h, 4, 0FCh, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0FFh, 0, 0FFh, 0, 0FFh, 0, 0FFh, 0, 0, 0, 4, 1, 27h, 1Fh, 3Fh, 7Fh
	db	0, 0, 90h, 80h, 0E0h, 0FAh, 0BCh, 0ECh, 37h, 3Fh, 5Fh, 7, 1, 9, 0, 0
	db	0FEh, 0FCh, 0B8h, 0E4h, 80h, 20h, 0, 0, 0, 78h, 10h, 1Dh, 1Dh, 10h, 78h, 0
	db	0, 0, 13h, 7Eh, 78h, 0, 0, 0, 0, 0, 0, 0F7h, 24h, 78h, 0, 0
	db	0, 0B0h, 88h, 0FEh, 88h, 0B0h, 0, 0, 14h, 14h, 17h, 10h, 1Fh, 0, 0, 0
	db	0, 0, 1Fh, 10h, 17h, 14h, 14h, 14h, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0FFh, 0, 0FFh, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8
	db	0, 0, 0, 8, 0C0h, 40h, 30h, 10h, 8, 4, 2, 11h, 4, 0, 0, 0
	db	10h, 0A0h, 40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8
	db	0, 0, 0, 10h, 80h, 48h, 20h, 10h, 8, 0Ch, 2, 3, 10h, 0, 0, 0
	db	50h, 20h, 40h, 80h, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 4, 8
	db	0, 0, 0, 20h, 88h, 40h, 20h, 30h, 8, 4, 13h, 1, 8, 0, 0, 0
	db	10h, 20h, 40h, 80h, 0, 0, 0, 0, 0, 0, 2, 10h, 5, 0Ah, 25h, 0Bh
	db	0, 0, 40h, 8, 0A0h, 50h, 0A4h, 0D0h, 0Bh, 25h, 0Ah, 5, 20h, 2, 0, 0
	db	0D0h, 0A4h, 50h, 0A0h, 8, 40h, 0, 0, 0, 25h, 50h, 20h, 40h, 4Ah, 0, 81h
	db	0, 20h, 0Ah, 94h, 2, 20h, 1, 4, 21h, 0, 2Ch, 90h, 21h, 0, 29h, 2
	db	80h, 1, 20h, 2, 8, 94h, 28h, 80h, 0, 8, 4, 1, 0, 54h, 2Ah, 43h
	db	0, 2, 50h, 8, 2, 60h, 88h, 30h, 28h, 7, 18h, 2, 20h, 0C3h, 28h, 0
	db	80h, 22h, 10h, 0C0h, 4, 0, 10h, 0, 0, 7Eh, 42h, 42h, 42h, 42h, 7Eh, 0
	db	0, 62h, 60h, 60h, 0, 0, 0, 42h, 0, 46h, 6, 6, 0, 0, 0, 42h
	db	0, 66h, 66h, 66h, 0, 0, 0, 42h, 0, 42h, 0, 0, 0, 6, 6, 46h
	db	0, 62h, 60h, 60h, 0, 6, 6, 46h, 0, 46h, 6, 6, 0, 6, 6, 46h
	db	0, 66h, 66h, 66h, 0, 6, 6, 46h, 0, 42h, 0, 0, 0, 60h, 60h, 62h
	db	0, 62h, 60h, 60h, 0, 60h, 60h, 62h, 0, 46h, 6, 6, 0, 60h, 60h, 62h
	db	0, 66h, 66h, 66h, 0, 60h, 60h, 62h, 0, 42h, 0, 0, 0, 66h, 66h, 66h
	db	0, 62h, 60h, 60h, 0, 66h, 66h, 66h, 0, 46h, 6, 6, 0, 66h, 66h, 66h
	db	0, 66h, 66h, 66h, 0, 66h, 66h, 66h, 0, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 7Eh, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	db	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 18h, 0, 0, 0
	db	0Fh, 0Ch, 0Ch, 0Ch, 0ECh, 6Ch, 3Ch, 1Ch, 0, 0, 0, 0, 0, 0, 0, 0
ASM_TAB	ends

UTIL_TEXT	segment
	assume	cs:UTIL_TEXT, ds:DGROUP

; 0F96:1C63 -- pixel doubling table: 2 bits -> 4 bits
L1C63	db	0, 3, 0Ch, 0Fh, 30h, 33h, 3Ch, 3Fh
	db	0C0h, 0C3h, 0CCh, 0CFh, 0F0h, 0F3h, 0FCh, 0FFh

; 0F96:1C73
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
	cmp	byte ptr _g_2AAC, 1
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
	cmp	byte ptr _g_2AAC, 1
	je	L1CF8
	add	ax, bx
L1CF8:
	mov	word ptr D0FDE, ax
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

; 0F96:1D09
_win_putc	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr _g_curwin
	call	L1D89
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
	call	L1D9F
L1D3C:
	inc	word ptr [bx+26h]
	mov	ax, word ptr _g_32D0
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	si
	pop	bp
	ret
_win_putc	endp

; 0F96:1D49
_win_putca	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr _g_curwin
	call	L1D89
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
	call	L1D9F
L1D7C:
	inc	word ptr [bx+26h]
	mov	ax, word ptr _g_32D0
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	si
	pop	bp
	ret
_win_putca	endp

; 0F96:1D89
L1D89	proc	near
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
L1D89	endp

; 0F96:1D9F
L1D9F	proc	near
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
	add	cx, word ptr _g_32D0
	cmp	cx, word ptr [si+2]
	jbe	L1DEF
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L1DEF
	add	cx, word ptr _g_2D96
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
	call	L2A4C
	jmp	word ptr D0FE9
L1D9F	endp

; 0F96:1DFC
_win_show	proc	far
	push	bp
	mov	bp, sp
	push	si
	push	di
	mov	bx, word ptr [bp+6]
	mov	word ptr [bx+16h], 1
	test	byte ptr _g_flags_0F5C, 1
	je	L1E13
	call	L2DE9
L1E13:
	push	word ptr [bx+2Ah]
	push	word ptr [bx+28h]
	mov	ax, word ptr [bx+2]
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	mov	word ptr [bx+28h], ax
	cmp	byte ptr [bx+20h], 1
	jne	L1E2D
	call	L1F25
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
	call	L1D9F
	mov	dx, word ptr _g_32D0
	add	word ptr [bx+2Ah], dx
	pop	dx
	pop	di
	pop	si
	loop	L1E52
	add	si, dx
	mov	ax, word ptr _g_2D96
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

; 0F96:1E7E
L1E7E	proc	near
	mov	ah, byte ptr [bx+1Ah]
	mov	al, 0C9h
	cmp	word ptr _g_page, 1
	jne	L1E99
	cmp	byte ptr _g_2956, 0DCh
	jne	L1E99
	test	byte ptr [bx+1Eh], 10h
	je	L1E99
	mov	al, 0DCh
L1E99:
	call	L1D9F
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
	mov	al, byte ptr _g_2956
L1ECA:
	call	L1D9F
	inc	word ptr [bx+2Ah]
	loop	L1ECA
	mov	si, word ptr [bx+14h]
L1ED5:
	lodsb
	cmp	al, 0
	je	L1EE4
	push	si
	call	L1D9F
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
	mov	al, byte ptr _g_2956
L1EFC:
	cmp	word ptr [bx+2Ah], cx
	jae	L1F09
	call	L1D9F
	inc	word ptr [bx+2Ah]
	jmp	short L1EFC
L1F09:
	mov	al, 0BBh
	cmp	word ptr _g_page, 1
	jne	L1F21
	cmp	byte ptr _g_2956, 0DCh
	jne	L1F21
	test	byte ptr [bx+1Eh], 10h
	je	L1F21
	mov	al, 0DCh
L1F21:
	call	L1D9F
	ret
L1E7E	endp

; 0F96:1F25
L1F25	proc	near
	call	L1E7E
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	al, 0BAh
L1F2E:
	inc	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jae	L1F3B
	call	L1D9F
	jmp	short L1F2E
L1F3B:
	mov	cx, word ptr [bx+2]
	mov	word ptr [bx+2Ah], cx
	mov	cx, word ptr [bx]
L1F43:
	dec	word ptr [bx+28h]
	cmp	word ptr [bx+28h], cx
	jbe	L1F50
	call	L1D9F
	jmp	short L1F43
L1F50:
	mov	cx, word ptr [bx+4]
	dec	cx
	mov	word ptr [bx+28h], cx
	mov	al, 0C8h
	call	L1D9F
	inc	word ptr [bx+2Ah]
	mov	al, 0CDh
	mov	cx, word ptr [bx+6]
	dec	cx
L1F65:
	call	L1D9F
	inc	word ptr [bx+2Ah]
	cmp	word ptr [bx+2Ah], cx
	jb	L1F65
	mov	al, 0BCh
	call	L1D9F
	mov	ax, word ptr [bx+2]
	inc	ax
	mov	word ptr [bx+2Ah], ax
	mov	ax, word ptr [bx]
	inc	ax
	mov	word ptr [bx+28h], ax
	ret
L1F25	endp

; 0F96:1F83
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
	call	L1E7E
	pop	word ptr [bx+28h]
	pop	word ptr [bx+2Ah]
	pop	di
	pop	si
	pop	bp
	ret
_win_redraw	endp

; 0F96:1FA9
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
	call	L2EBF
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
	sub	ax, word ptr _g_2D96
	jae	L1FF7
	add	ax, word ptr _g_2D96
	dec	di
L1FF7:
	mov	word ptr [bx+28h], ax
L1FFA:
	push	word ptr [bx+2Ah]
	push	cx
L1FFE:
	push	cx
	push	di
	call	L2024
	mov	ax, word ptr _g_32D0
	add	word ptr [bx+2Ah], ax
	pop	di
	pop	cx
	loop	L1FFE
	mov	ax, word ptr _g_2D96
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

; 0F96:2024
L2024	proc	near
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
	add	cx, word ptr _g_32D0
	cmp	cx, word ptr [si+2]
	jbe	L2072
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L2072
	add	cx, word ptr _g_2D96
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
	add	cx, word ptr _g_32D0
	cmp	cx, word ptr [si+2]
	jbe	L2077
	mov	cx, word ptr [bx+28h]
	cmp	cx, word ptr [si+4]
	jae	L2077
	add	cx, word ptr _g_2D96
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
	call	L2A4C
	jmp	word ptr D0FE9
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
	cmp	byte ptr _g_2956, 0DCh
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
	mov	al, byte ptr _g_2956
L2183:
	jmp	L20E9
L2024	endp

; 0F96:2186
_f_0F96_2186	proc	far
	push	bp
	mov	bp, sp
	mov	al, byte ptr [bp+8]
	mov	byte ptr D0FE4, al
	jmp	short L2199
_f_0F96_2186	endp

; 0F96:2191
_rect_invert	proc	far
	push	bp
	mov	bp, sp
	mov	byte ptr D0FE4, 0
L2199:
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
	mov	ah, byte ptr D0FE4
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
	call	L1D9F
	pop	di
	pop	si
L21FF:
	mov	ax, word ptr _g_32D0
	add	word ptr [bx+2Ah], ax
	cmp	word ptr [bx+2Ah], cx
	jb	L21E0
	mov	ax, word ptr [bx]
	sub	word ptr [bx+28h], ax
	pop	word ptr [bx+2Ah]
	mov	ax, word ptr _g_2D96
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

; 0F96:222A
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

; 0F96:226D
_f_0F96_226D	proc	far
	mov	ah, 1
	int	16h
	je	L2279
	mov	ah, 0
	int	16h
	jmp	short _f_0F96_226D
L2279:
	ret
_f_0F96_226D	endp

; 0F96:227A
_f_0F96_227A	proc	far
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
_f_0F96_227A	endp

; 0F96:22AF
_scr_init	proc	far
	mov	bl, byte ptr _g_card
	cmp	bl, 2
	je	L22BE
	mov	word ptr _g_hgcbuf, 0FA6Eh
L22BE:
	mov	word ptr _g_44D2, 0F000h
	mov	word ptr D0FE5, 6C8h
	mov	word ptr D0FE7, seg ASM_TAB
	xor	ax, ax
	mov	word ptr D0FDA, ax
	mov	ax, 0B800h
	cmp	bl, 7
	jne	L2312
	mov	word ptr D0FE5, 0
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
	mov	word ptr D0FE5, 0
	mov	ax, ds
	mov	word ptr _g_44D2, ax
	call	far ptr _f_0F96_227A
	mov	ax, 0B000h
	mov	bl, byte ptr _g_card
L2334:
	mov	word ptr D0FDC, ax
	mov	word ptr D0FE0, ax
	mov	word ptr D0FD6, 0
	mov	word ptr D0FD8, seg ASM_BUF
	mov	bh, 0
	shl	bx, 1
	mov	ax, word ptr [bx+0FEBh]
	mov	word ptr D0FE9, ax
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

; 0F96:23A1
_scr_23A1	proc	far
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
_scr_23A1	endp

; 0F96:23C2
_scr_23C2	proc	far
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
	mov	si, 103Bh
	mov	al, 2
L23EF:
	call	L257A
L23F2:
	pop	di
	pop	si
	pop	bp
	ret
L23F6:
	mov	si, 1047h
	mov	al, 20h
	jmp	short L23EF
L23FD:
	cmp	byte ptr [bp+6], 1
	je	L242D
	mov	si, 0FFBh
	test	byte ptr _g_5804, 2
	je	L2410
	mov	si, 100Bh
L2410:
	mov	ax, 3F1Eh
	cmp	byte ptr _g_2AAC, 1
	je	L241D
	mov	ax, 102Ah
L241D:
	test	byte ptr _g_5804, 4
	je	L2426
	or	al, 4
L2426:
	call	L2549
	pop	di
	pop	si
	pop	bp
	ret
L242D:
	mov	si, 101Bh
	test	byte ptr _g_5804, 2
	je	L243A
	mov	si, 102Bh
L243A:
	mov	ax, 2029h
	jmp	short L241D
L243F:
	mov	al, 0
	mov	dx, 3D8h
	out	dx, al
	cmp	byte ptr [bp+6], 1
	je	L24B9
	mov	si, 1061h
	test	byte ptr _g_5804, 2
	je	L2458
	mov	si, 107Dh
L2458:
	mov	al, 0F6h
	mov	dx, 3DFh
	out	dx, al
	mov	dx, 3DAh
	mov	al, 3
	out	dx, al
	add	dx, 4
	cmp	byte ptr _g_2AAC, 1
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
	test	byte ptr _g_5804, 4
	je	L24B2
	or	al, 4
L24B2:
	call	L254C
	pop	di
	pop	si
	pop	bp
	ret
L24B9:
	mov	si, 1053h
	test	byte ptr _g_5804, 2
	je	L24C6
	mov	si, 106Fh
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
_scr_23C2	endp

; 0F96:2507
_scr_2507	proc	far
	push	es
	push	ds
	push	di
	push	si
	mov	cx, 800h
	les	di, dword ptr D0FDA
	lds	si, dword ptr D0FD6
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
_scr_2507	endp

; 0F96:2524
_f_0F96_2524	proc	far
	push	es
	push	ds
	push	di
	push	si
	mov	cx, 800h
	les	di, dword ptr D0FD6
	lds	si, dword ptr D0FDA
	rep movsw
	pop	si
	pop	di
	pop	ds
	pop	es
	ret
_f_0F96_2524	endp

; 0F96:253A
_f_0F96_253A	proc	far
	push	di
	mov	cx, 780h
	les	di, dword ptr D0FD6
	mov	ax, 720h
	rep stosw
	pop	di
	ret
_f_0F96_253A	endp

; 0F96:2549
L2549	proc	near
	mov	cx, 10h
L2549	endp

; 0F96:254C
L254C	proc	near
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
	test	byte ptr _g_5804, 1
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
L254C	endp

; 0F96:257A
L257A	proc	near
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
L259A:
	test	byte ptr _g_page, 1
	je	L25DD
	push	es
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 2
	test	byte ptr _g_3296, 1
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
	cmp	byte ptr _g_2AAC, 1
	jne	L2657
	push	cx
	les	di, dword ptr D0FDE
	inc	word ptr D0FDE
	test	al, 80h
	je	L25FC
	and	al, 7Fh
	lds	si, dword ptr D0FE5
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
	mov	bx, 108Bh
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
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 2
	test	al, 80h
	je	L268D
	and	al, 7Fh
	lds	si, dword ptr D0FE5
	jmp	short L2691
L268D:
	lds	si, dword ptr _g_hgcbuf
L2691:
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	add	si, ax
	mov	bx, offset L1C63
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
L26F9:
	push	ds
	push	es
	push	ax
	push	bx
	push	cx
	push	dx
	les	di, dword ptr D0FDE
	inc	word ptr D0FDE
	test	al, 80h
	je	L2713
	and	al, 7Fh
	lds	si, dword ptr D0FE5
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
L276C:
	push	es
L276D:
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 2
	test	byte ptr _g_3296, 1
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
L2797:
	push	es
	test	word ptr _g_page, 1
	jne	L276D
	push	ds
	push	cx
	push	bx
	push	ax
	mov	bx, word ptr [bx+28h]
	les	di, dword ptr D0FDE
	inc	word ptr D0FDE
	test	al, 80h
	je	L27BB
	and	al, 7Fh
	lds	si, dword ptr D0FE5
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
L2818:
	test	byte ptr _g_page, 1
	je	L2838
	push	es
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 2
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
	cmp	byte ptr _g_2AAC, 1
	jne	L28BE
	push	bp
	mov	dl, al
	mov	dh, 0
	mov	bx, 109Bh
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
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 2
	test	al, 80h
	je	L288D
	and	al, 7Fh
	lds	si, dword ptr D0FE5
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
	les	di, dword ptr D0FDE
	add	word ptr D0FDE, 4
	test	al, 80h
	je	L28EC
	and	al, 7Fh
	lds	si, dword ptr D0FE5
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
L2935:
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
L257A	endp

; 0F96:2964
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

; 0F96:29BA
_spk_on	proc	far
	in	al, 61h
	or	al, 3
	out	61h, al
	ret
_spk_on	endp

; 0F96:29C1
_spk_off	proc	far
	in	al, 61h
	and	al, 0FCh
	out	61h, al
	ret
_spk_off	endp

; 0F96:29C8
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

; 0F96:29E0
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

; 0F96:29F4
_f_0F96_29F4	proc	far
	push	bp
	mov	bp, sp
	mov	dl, byte ptr [bp+6]
	sub	dl, 41h
	and	dl, 0DFh
	mov	ah, 0Eh
	int	21h
	pop	bp
	ret
_f_0F96_29F4	endp

; 0F96:2A06
_f_0F96_2A06	proc	far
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
_f_0F96_2A06	endp

; 0F96:2A1C
_f_0F96_2A1C	proc	far
	push	ds
	mov	ax, 3524h
	int	21h
	mov	word ptr D0FD2, bx
	mov	word ptr D0FD4, es
	mov	ax, 2524h
	mov	dx, cs
	mov	ds, dx
	mov	dx, offset L2A49
	int	21h
	pop	ds
	ret
_f_0F96_2A1C	endp

; 0F96:2A38
_f_0F96_2A38	proc	far
	push	ds
	mov	ax, 2524h
	lds	dx, dword ptr D0FD2
	int	21h
	pop	ds
	mov	ax, 3
	int	10h
	ret
L2A49:
	mov	al, 3
	iret
_f_0F96_2A38	endp

; 0F96:2A4C
L2A4C	proc	near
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
	cmp	byte ptr _g_2AAC, 1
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
	cmp	byte ptr _g_2AAC, 1
	je	L2ACD
	add	ax, bx
L2ACD:
	mov	word ptr D0FDE, ax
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
L2A4C	endp

; 0F96:2AE2
_f_0F96_2AE2	proc	far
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
	cmp	byte ptr _g_2AAC, 0
	je	L2B17
	mov	al, 6
L2B17:
	int	10h
	ret
L2B1A:
	push	si
	push	di
	mov	si, 103Bh
	mov	al, 2
	call	L257A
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
	cmp	byte ptr _g_2AAC, 0
	je	L2B17
	inc	al
	jmp	short L2B17
C2B42	dw	0
C2B44	db	0
_f_0F96_2AE2	endp

; 0F96:2B45
_f_0F96_2B45	proc	far
	push	bp
	mov	bp, sp
	push	si
	mov	byte ptr C2B44, 0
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
	or	byte ptr C2B44, 8
	mov	si, 40h
	cmp	dl, 1
	je	L2BB5
	mov	word ptr D0FE2, 0
	xor	byte ptr C2B44, 8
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
	mov	word ptr D0FE2, ax
	mov	ax, 3D00h
	mov	dx, word ptr [bp+8]
	int	21h
	jb	L2BB2
	push	ds
	mov	bx, ax
	mov	ax, word ptr D0FE2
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
	test	byte ptr C2B44, 8
	jne	L2BED
	mov	ah, 3Eh
	int	21h
	popf
	jae	L2BFC
	pop	ds
	jmp	short L2BB2
L2BED:
	mov	word ptr C2B42, bx
	popf
	jae	L2BFC
	mov	ah, 3Eh
	int	21h
	pop	ds
	jmp	short L2BB2
L2BFC:
	pop	ds
	mov	al, byte ptr [bp+6]
	call	L2C87
	pop	si
	pop	bp
	xor	ax, ax
	dec	ax
	test	byte ptr C2B44, 8
	je	L2C17
	mov	byte ptr C2B44, 0
	dec	ax
L2C17:
	ret
_f_0F96_2B45	endp

; 0F96:2C18
L2C18	proc	near
	test	byte ptr C2B44, 8
	je	L2C3E
	test	si, 3FFh
	jne	L2C3E
	push	dx
	push	cx
	push	bx
	push	ax
	mov	bx, word ptr C2B42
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
L2C18	endp

; 0F96:2C87
L2C87	proc	near
	push	ds
	push	si
	push	di
	mov	bx, word ptr D0FE2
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
	call	L2C18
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
	call	L2C18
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
	test	byte ptr C2B44, 8
	je	L2D03
	mov	word ptr D0FE2, 0
	mov	ah, 3Eh
	mov	bx, word ptr C2B42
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
	mov	ax, word ptr D0FE2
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
L2C87	endp

; 0F96:2DE9
L2DE9	proc	near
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
	mov	ax, word ptr D0FE2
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
	mov	ax, word ptr D0FE2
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
L2DE9	endp

; 0F96:2EBF
L2EBF	proc	near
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
	mov	ax, word ptr D0FE2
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
	mov	ax, word ptr D0FE2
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
	mov	ax, word ptr D0FE2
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
L2EBF	endp

; 0F96:3081
_f_0F96_3081	proc	far
	mov	ax, word ptr D0FE2
	or	ax, ax
	je	L3094
	mov	es, ax
	mov	ah, 49h
	int	21h
	mov	word ptr D0FE2, 0
L3094:
	ret
_f_0F96_3081	endp

; 0F96:3095
_f_0F96_3095	proc	far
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
_f_0F96_3095	endp

UTIL_TEXT	ends
	end
