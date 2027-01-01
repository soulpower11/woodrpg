/*
    stub.s - save states, the part that always stays in the memory of the game
    resetpatch9 jumps to it in each interrupt of arm9: r0 - keys, r2 - 0x4000208. IME is off.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
	.cpu	arm946e-s
	.section .head,"ax"
	.ifdef	NCARD
	.equ	HOLD, 5			@ the same in stub.c
	.else
	.equ	HOLD, 8
	.endif
	.arm
start:
	stmfd	sp!, {r3, r4}
	adr	r1, config
	ldmia	r1, {r3, r4}
	cmp	r0, r3
	cmpne	r0, r4
	ldrne	r3, [r1, #8]
	cmpne	r0, r3
	.ifdef	NCARD
	ldrne	r3, [r1]		@ the menu also opens while an arrow is held, a player can be on the way
	orrne	r4, r0, #0xf0
	cmpne	r4, r3
	.endif
	beq	1f
	ldr	r3, [r1, #12]		@ time the keys are held
	cmp	r3, #HOLD		@ long enough: the game was busy, the next free moment is used
	movlo	r3, #0
	strlo	r3, [r1, #12]
	cmphs	r3, r3
1:	ldmfd	sp!, {r3, r4}
	ldrne	pc, back
	stmfd	sp!, {r0-r12, lr}
	mov	r2, sp			@ the engine changes r0 there to start the reset
	blx	rtsMain
2:	ldmfd	sp!, {r0-r12, lr}
	ldr	pc, back
config:
	.word	0xefc0de26		@ keys: menu
	.word	0xefc0de22		@ save
	.word	0xefc0de23		@ load. N-Card: table of the game, it is never the same as keys
	.word	0			@ time the keys are held
fileStart:
	.word	0xefc0de24		@ sector of the state file
sdShift:
	.word	0xdc0defb0
	.word	arm7-config		@ entry of arm7
	.word	arm7back-config		@ and the way out
	.word	0xefc0de25		@ keys for reset
	.word	0xefc0de27		@ table of cheats, 0 - no cheats
	.word	0xefc0de28		@ end of memory for it
	.word	0			@ slot
	.word	0			@ keys which were held
	.word	0xefc0de29		@ shared words
	.word	0			@ 0x4000204 and 0x40001a0 of the game
	.word	finish-config
	.word	0xefc0de2a, 0xefc0de2b, 0xefc0de2c, 0xefc0de2d
back:
	.word	0xefc0de21
	.ifdef	NCARD
	.word	0			@ sum of the code, see StoreCode() in the loader
	.word	0xefc0de2e, 0xefc0de2f	@ memory for changes in it, and how many
	.endif

@ The engine goes here in the end: r0 - config, r1 - frame. After a load the frame is of the time of the save
finish:
	mov	sp, r1
	blx	rtsEnd
	b	2b

@ cleans and invalidates caches
	.global	flushAll
	.type	flushAll, %function
flushAll:
	mov	r1, #0
1:	mov	r0, #0
2:	orr	r2, r1, r0
	mcr	p15, 0, r2, c7, c14, 2
	add	r0, r0, #0x20
	cmp	r0, #0x400
	bne	2b
	adds	r1, r1, #0x40000000
	bne	1b
	mcr	p15, 0, r1, c7, c10, 4
	mcr	p15, 0, r1, c7, c5, 0
	bx	lr

@ arm7 comes here from its handler (patch7wram_sr.s) and goes to the engine. This place is always valid, so an
@ interrupt between the two is harmless: state is checked again with interrupts disabled. r3 - 0x27fff60
	.align	2
	.thumb
	.thumb_func
arm7:
	bx	pc
	nop
	.arm
	mrs	r0, cpsr
	orr	r1, r0, #0xc0
	msr	cpsr_c, r1
	ldr	r1, [r3, #0xc]
	cmp	r1, #-20
	cmnne	r1, #2
	ldrne	pc, engine7
@ The engine comes back here too: an interrupt can wait and return to this code when the memory of the engine is
@ used by the game again. r0 - cpsr of the game
arm7back:
	msr	cpsr_c, r0
	ldr	r1, [r3, #0x10]
	sub	r1, r1, #13		@ start of the handler, thumb
	bx	r1
engine7:
	.word	RTS_X+4
