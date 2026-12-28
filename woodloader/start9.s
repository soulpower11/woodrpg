@ start9.s - arm9 side, starts at 0x06800000 (VRAM A and B)
@ Wood as a loader for Pico Launcher, see README.md
@
@ This program is free software: you can redistribute it and/or modify
@ it under the terms of the GNU General Public License as published by
@ the Free Software Foundation, either version 3 of the License, or
@ (at your option) any later version.
@ Copies the cheats to VRAM E and the loader of Wood to its place in the main memory. Then both processors start it together

	.arch	armv5te
	.arm
	.section .text
	.global	_start
_start:
	mov	r12, #0x04000000
	str	r12, [r12, #0x208]		@ no interrupts
	msr	cpsr_c, #0xd3
	@ as in blocksds/arm9/reset.s: write back the data cache, caches and protection unit off, dtcm away from the main memory
	mov	r1, #0
0:	mov	r0, #0
1:	orr	r2, r1, r0
	mcr	p15, 0, r2, c7, c14, 2
	add	r0, r0, #32
	cmp	r0, #0x400
	bne	1b
	adds	r1, r1, #0x40000000
	bne	0b
	mov	r0, #0
	mcr	p15, 0, r0, c7, c10, 4
	ldr	r0, =0x00052078
	mcr	p15, 0, r0, c1, c0, 0
	mov	r0, #0
	mcr	p15, 0, r0, c7, c5, 0
	mcr	p15, 0, r0, c7, c6, 0
	ldr	r0, =0x0b00000a
	mcr	p15, 0, r0, c9, c1, 0
	ldr	sp, =0x0b003fc0

	str	r0, [r12, #0x210]
	mvn	r0, #0
	str	r0, [r12, #0x214]
	mov	r0, #0
	str	r0, [r12, #0x210]
	add	r1, r12, #0x100			@ timers
	str	r0, [r1]
	str	r0, [r1, #4]
	str	r0, [r1, #8]
	str	r0, [r1, #12]

	add	r11, r12, #0x180		@ r11 - IPC sync, +4 - FIFO control, +8 - send
	ldr	r0, =0xc008
	strh	r0, [r11, #4]
	add	r10, r12, #0x100000		@ receive
2:	ldrh	r0, [r11, #4]
	tst	r0, #0x100
	ldreq	r1, [r10]
	beq	2b
	@ one speaks, then the other: arm7 A, arm9 A, arm7 B (address of the cheats), arm9 C, arm7 C (all is copied), arm9 D, arm7 0, arm9 0
	mov	r0, #0xa
	bl	wait
	strb	r0, [r11, #1]
	mov	r0, #0xb
	bl	wait

3:	ldrh	r0, [r11, #4]			@ address of the cheats
	tst	r0, #0x100
	bne	3b
	ldr	r0, [r10]
	mov	r1, #0x80
	strb	r1, [r12, #0x244]		@ VRAM E at 0x06880000
	ldr	r1, =0x06880000
	mov	r2, #0
	str	r2, [r1]
	cmp	r0, #0
	beq	5f
	ldr	r2, [r0]
	add	r2, r2, #3
	bic	r2, r2, #3
	cmp	r2, #0x10000			@ more has no place there
	bhi	5f
	cmp	r2, #8
	blo	5f
4:	ldr	r3, [r0], #4
	str	r3, [r1], #4
	subs	r2, r2, #4
	bne	4b
5:	mov	r0, #0xc			@ now arm7 may write to the main memory
	strb	r0, [r11, #1]

	adr	r0, loader			@ packed: the launcher maps only VRAM A for it, 128 KB
	ldr	r1, =0x023c0000
	swi	0x110000			@ LZ77

	ldr	r1, =0x027ffe00			@ header: start addresses and speed of the card, same as in the menu of Wood
	ldr	r0, =0x023c0000
	str	r0, [r1, #0x24]
	ldr	r0, =0x023fa000
	str	r0, [r1, #0x34]
	ldr	r0, =0x00406000
	str	r0, [r1, #0x60]

	mov	r0, #0xc
	bl	wait
	mov	r0, #0				@ screens off, all settings of the backgrounds and the fading too: they would hide "Loading"
	mov	r1, r12
6:	add	r3, r1, #0x1000
	str	r0, [r3]
	cmp	r1, r12
	streq	r0, [r1], #8			@ +4 is for the interrupts, not for the screen
	strne	r0, [r1], #4
	sub	r2, r1, r12
	cmp	r2, #0x58
	blo	6b
	mov	r0, #0xd			@ arm7 answers with 0 and leaves
	strb	r0, [r11, #1]
7:	ldrb	r0, [r11]
	ands	r0, r0, #15
	bne	7b
	strb	r0, [r11, #1]
	strh	r0, [r11, #4]
	swi	0x00000				@ soft reset, goes to the start address

wait:	ldrb	r1, [r11]			@ until the other one says r0
	and	r1, r1, #15
	cmp	r1, r0
	bne	wait
	bx	lr
	.pool
	.balign	4
loader:	.incbin	"loader9.lz"
	.incbin	"version"			@ text, to see it in the file
	.balign	4
