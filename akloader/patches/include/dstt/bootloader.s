/*
    bootloader.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ runs on arm7
	.include	"sd_core.s"
	.include	"ace3dsp/map.s"

@ r0 - offset in the file, r1 - memory. Multiple block read goes on while sectors are neighbours.
@ r8 - sector that comes next, 0 - no transfer. r4 - CARD_CR1 after the first one
	.thumb_func
cardReadSector:
	push	{r0-r3, r5, lr}
	mov	r5, r1
	bl	mapSector
	mov	r3, r8
	add	r1, r0, #1
	mov	r8, r1
	cmp	r0, r3
	beq	cardReadSector_next
	cmp	r3, #0
	beq	cardReadSector_open
	push	{r0}
	bl	cardStop
	pop	{r0}
cardReadSector_open:
	bl	cardOpen
	b	cardReadSector_data
cardReadSector_next:
	mov	r1, #0x51
	str	r1, [r4, #8]
	mov	r1, #7
	lsl	r1, #16
	str	r1, [r4, #12]
	bl	cardTransfer4
	mov	r1, #0x80
	bl	cardPoll
cardReadSector_data:
	mov	r0, #0x81
	strb	r0, [r4, #8]
	ldr	r0, ROMCTRL_Read
	str	r0, [r4, #4]
	ldr	r2, CARD_DATA_RD
cardReadSector_loop:
	ldr	r3, [r4, #4]
	lsl	r0, r3, #8		@ CARD_DATA_READY
	bpl	cardReadSector_skip
	ldr	r0, [r2]
	stmia	r5!, {r0}
cardReadSector_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardReadSector_loop
	pop	{r0-r3, r5, pc}

@ r7 - three words: source, entry, target, size
	.thumb_func
ReadProgram:
	push	{lr}
	ldr	r5, [r7]
	ldr	r1, [r7, #8]
	ldr	r6, [r7, #12]
ReadProgram_loop:
	mov	r0, r5
	bl	cardReadSector
	mov	r0, #0x80
	lsl	r0, #2			@ 0x200
	add	r5, r0
	add	r1, r0
	sub	r6, r0
	bgt	ReadProgram_loop
	ldr	r0, [r7, #4]
	add	r7, #0x10
	pop	{pc}

	.thumb_func
ReadBootloader:
	mov	r0, #0
	mov	r8, r0
	ldr	r7, Header
	mov	r1, r7
	bl	cardReadSector
	add	r7, #0x20
	bl	ReadProgram
	ldr	r2, arm9LockAddr2
	str	r0, [r2]
	bl	ReadProgram
	ldr	r2, arm9LockAddr2
	str	r0, [r2, #0x10]
	bl	cardStop
	mov	r0, #0
	mov	r3, #0x80
	sub	r7, #0x40
ReadBootloader_clear:
	stmia	r7!, {r0}
	sub	r3, #1
	bgt	ReadBootloader_clear
	swi	0
