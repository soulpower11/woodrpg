/*
    bootloader.s - Acekard 2, R4iTT and others with the same hardware
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ runs on arm7
	.include	"sd_core.s"
	.include	"sd_take.s"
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
	mov	r1, #7
	bl	cardState
cardReadSector_data:
	bl	cardTake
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
