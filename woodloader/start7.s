@ start7.s - arm7 side, starts at 0x06000000 (VRAM C and D)
@ Wood as a loader for Pico Launcher, see README.md
@
@ This program is free software: you can redistribute it and/or modify
@ it under the terms of the GNU General Public License as published by
@ the Free Software Foundation, either version 3 of the License, or
@ (at your option) any later version.
@ The first part is the header of woodloader7.bin in the form of Pico Loader (include/picoLoader7.h there, zlib license), the launcher fills it.
@ Copies the names to the main memory, see SPicoParams in akloader/arm9/source/pico.cpp, and the loader of Wood to its place

	.arch	armv4t
	.arm
	.section .text
	.global	_start
_start:
	.word	entry
	.word	0				@ driver of the launcher, Wood has its own
	.hword	0				@ drive
	.hword	3				@ version of the interface
game:	.space	256
save:	.space	256
	.word	0				@ length of the arguments
	.space	256				@ arguments
launcher: .space 256
cheats:	.word	0

entry:
	mov	r12, #0x04000000
	str	r12, [r12, #0x208]		@ no interrupts
	msr	cpsr_c, #0xd3
	ldr	sp, =0x0380fd80
	mov	r0, #0
	str	r0, [r12, #0x210]
	mvn	r1, #0
	str	r1, [r12, #0x214]
	add	r1, r12, #0xb0			@ dma
	mov	r2, #12
0:	str	r0, [r1], #4
	subs	r2, r2, #1
	bne	0b
	add	r1, r12, #0x100			@ timers
	str	r0, [r1]
	str	r0, [r1, #4]
	str	r0, [r1, #8]
	str	r0, [r1, #12]
	add	r1, r12, #0x400			@ sound
	mov	r2, #16
1:	str	r0, [r1], #16
	subs	r2, r2, #1
	bne	1b

	add	r11, r12, #0x180		@ r11 - IPC sync, +4 - FIFO control, +8 - send
	ldr	r0, =0xc008
	strh	r0, [r11, #4]
	add	r10, r12, #0x100000		@ receive
2:	ldrh	r0, [r11, #4]
	tst	r0, #0x100
	ldreq	r1, [r10]
	beq	2b
	mov	r0, #0xa			@ see start9.s
	strb	r0, [r11, #1]
	bl	wait
	ldr	r0, cheats
	str	r0, [r11, #8]
	mov	r0, #0xb
	strb	r0, [r11, #1]
	mov	r0, #0xc			@ arm9 has the cheats
	bl	wait

	ldr	r1, =0x023fd900
	ldr	r0, =0x444f4f57			@ "WOOD"
	str	r0, [r1], #4
	ldr	r0, =game
	mov	r2, #1024			@ game to launcher
	add	r2, r2, #4
3:	ldr	r3, [r0], #4
	str	r3, [r1], #4
	subs	r2, r2, #4
	bne	3b
	ldr	r0, =loader
	ldr	r1, =0x023fa000
	ldr	r2, size
4:	ldr	r3, [r0], #4
	str	r3, [r1], #4
	subs	r2, r2, #4
	bgt	4b

	mov	r0, #0xc
	strb	r0, [r11, #1]
	mov	r0, #0xd
	bl	wait
	mov	r0, #0
	strb	r0, [r11, #1]
	strh	r0, [r11, #4]
	swi	0x000000			@ soft reset

wait:	ldrb	r1, [r11]			@ until the other one says r0
	and	r1, r1, #15
	cmp	r1, r0
	bne	wait
	bx	lr
	.pool
size:	.word	loader_end-loader
	.balign	4
loader:	.incbin	"loader7.bin"
	.balign	4
loader_end:
