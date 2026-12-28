@ return9.s - arm9 side of woodReturn.bin, starts at 0x02000000
@ Wood as a loader for Pico Launcher, see README.md
@
@ This program is free software: you can redistribute it and/or modify
@ it under the terms of the GNU General Public License as published by
@ the Free Software Foundation, either version 3 of the License, or
@ (at your option) any later version.
@ Unpacks the loader of Wood to its place in the main memory. The code for the reset is there when this program is loaded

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

	@ arm7 reads its own program after this one, with code at the same place. It writes the start address when it is done, and stops the card then
	ldr	r1, =0x027ffe34
	ldr	r2, =0x023fa000
2:	ldr	r0, [r1]
	cmp	r0, r2
	bne	2b
	mov	r0, #0x100000			@ 30 ms or more
3:	subs	r0, r0, #1
	bne	3b

	adr	r0, loader
	ldr	r1, =0x023c0000
	swi	0x110000			@ LZ77
	ldr	pc, =0x023c0000
	.pool
	.balign	4
loader:	.incbin	"loader9.lz"
	.balign	4
