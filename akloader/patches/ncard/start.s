@ start of the code for saves of 4 Mbit and more, see bank.c and pages.c. r0 - data of the call, r1 - type, r2 - sd_save.s in the game. Changes r3 only
	.include "fast.inc"	@ places of the functions in fast.c, made by build.sh
	.text
	.thumb
	.global	_start
	.thumb_func
_start:
	push	{r0-r2, lr}
	mov	r3, r9
	push	{r3}
	mov	r9, r2
	mov	r2, r1
	mov	r1, r0
	adr	r0, state
	bl	bankMain
	pop	{r3}
	mov	r9, r3
	pop	{r0-r2}
	pop	{r3}
	bx	r3
	.align	2
state:	@ TState in bank.c, KState in patches_sd.cpp
	.word	0, 0, 0, 0, 0, 0

	.macro	fast name
	.global	\name
	.thumb
	.thumb_func
\name:
	bx	pc
	nop
	.arm
	add	r12, r9, #(p_\name & 0xf00)
	add	r12, r12, #((p_\name & 0xff) + 1)
	bx	r12
	.endm
	.align	2
	fast	word
	fast	eccPart
	fast	readSector
	fast	sendSector
	fast	sramRead
	fast	sramWrite
