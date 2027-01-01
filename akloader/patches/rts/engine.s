/*
    engine.s - save states, entry points of the engine. It runs at RTS_X, see stub.c

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
	.cpu	arm946e-s

@ Registers of all modes: sp, lr, spsr. r3 - buffer, 22 words. trash: r0-r3. Interrupts are disabled.
	.macro	bankedMode op, mode
	orr	r1, r2, #\mode
	msr	cpsr_c, r1
	.ifc	\op,save
	str	sp, [r3], #4
	str	lr, [r3], #4
	.if	\mode != 0x1f
	mrs	r1, spsr
	str	r1, [r3], #4
	.endif
	.else
	ldr	sp, [r3], #4
	ldr	lr, [r3], #4
	.if	\mode != 0x1f
	ldr	r1, [r3], #4
	msr	spsr_fsxc, r1
	.endif
	.endif
	.endm

	.macro	bankedAll op
	mrs	r2, cpsr
	bic	r2, r2, #0x1f
	bankedMode \op, 0x1f
	bankedMode \op, 0x13
	bankedMode \op, 0x17
	bankedMode \op, 0x1b
	bankedMode \op, 0x11
	.ifc	\op,save
	stmia	r3!, {r8-r12}
	.else
	ldmia	r3!, {r8-r12}		@ registers of fiq
	.endif
	bankedMode \op, 0x12
	.endm

	.macro	bankedSave		@ goes back to the mode it was in
	mrs	r12, cpsr
	str	r12, [r3, #22*4]
	bankedAll save
	ldr	r1, [r3]
	msr	cpsr_c, r1
	.endm

	.macro	bankedLoad		@ stays in irq mode. r0 is kept
	bankedAll load
	.endm
	.section .head,"ax"
	.arm
	b	engine9			@ RTS_X
	b	engine7			@ RTS_X+4

@ arm9: r0 - load, r1 - config of the stub. Comes back with stack of the time of the save after a load.
@ irq mode, interrupts are disabled
engine9:
	stmfd	sp!, {r2, r4-r11, lr}	@ r2 - frame of the stub. The first word is taken from the state after a load
	@ variables: there is still memory of the game
	ldr	r4, =bssStart
	ldr	r5, =bssEnd
	mov	r6, #0
1:	str	r6, [r4], #4
	cmp	r4, r5
	blo	1b
	ldr	r12, =wayOut
	stmia	r12, {r1, r3}
	@ protection unit and caches of the game are replaced. Only the engine is cached, writes go
	@ to memory at once. Data that arm7 changes is used at an uncached address, see engine.h
	ldr	r2, =cp15
	mrc	p15, 0, r3, c1, c0, 0
	str	r3, [r2], #4
	mrc	p15, 0, r4, c2, c0, 0
	mrc	p15, 0, r5, c2, c0, 1
	mrc	p15, 0, r6, c3, c0, 0
	mrc	p15, 0, r7, c5, c0, 2
	mrc	p15, 0, r8, c5, c0, 3
	mrc	p15, 0, r9, c6, c0, 0
	mrc	p15, 0, r10, c6, c1, 0
	mrc	p15, 0, r11, c6, c2, 0
	mrc	p15, 0, r12, c6, c3, 0
	stmia	r2!, {r4-r12}
	mrc	p15, 0, r4, c6, c4, 0
	mrc	p15, 0, r5, c6, c5, 0
	mrc	p15, 0, r6, c6, c6, 0
	mrc	p15, 0, r7, c6, c7, 0
	stmia	r2!, {r4-r7}
	bl	cacheClean
	bic	r3, r3, #0x1000
	bic	r3, r3, #5
	mcr	p15, 0, r3, c1, c0, 0
	mov	r4, #0
	mcr	p15, 0, r4, c3, c0, 0
	mcr	p15, 0, r4, c6, c2, 0
	mcr	p15, 0, r4, c6, c3, 0
	mcr	p15, 0, r4, c6, c4, 0
	mcr	p15, 0, r4, c6, c5, 0
	mcr	p15, 0, r4, c6, c6, 0
	mcr	p15, 0, r4, c6, c7, 0
	mov	r4, #2
	mcr	p15, 0, r4, c2, c0, 0	@ region 1
	mcr	p15, 0, r4, c2, c0, 1
	mov	r4, #0x3f
	mcr	p15, 0, r4, c6, c0, 0	@ everything
	ldr	r4, =RTS_X+0x1f
	mcr	p15, 0, r4, c6, c1, 0	@ engine, 64K
	ldr	r4, =0x33333333
	mcr	p15, 0, r4, c5, c0, 2
	mcr	p15, 0, r4, c5, c0, 3
	orr	r3, r3, #0x1000
	orr	r3, r3, #5
	mcr	p15, 0, r3, c1, c0, 0

	mov	r4, r0
	mov	r5, r1
	ldr	r6, [sp]
	ldr	r3, =banks9
	bankedSave
	mov	r0, r4
	mov	r1, r5
	mov	r2, r6
	ldr	sp, =stack9
	bl	main9
	ldr	r3, =banks9
	bankedLoad
	msr	cpsr_c, #0xd2
	ldr	r2, =cp15
	ldr	r3, [r2], #4
	bic	r1, r3, #0x1000
	bic	r1, r1, #5
	mcr	p15, 0, r1, c1, c0, 0
	mov	r1, #0
	mcr	p15, 0, r1, c7, c10, 4
	mcr	p15, 0, r1, c7, c5, 0
	mcr	p15, 0, r1, c7, c6, 0
	ldmia	r2!, {r4-r12}
	mcr	p15, 0, r4, c2, c0, 0
	mcr	p15, 0, r5, c2, c0, 1
	mcr	p15, 0, r6, c3, c0, 0
	mcr	p15, 0, r7, c5, c0, 2
	mcr	p15, 0, r8, c5, c0, 3
	mcr	p15, 0, r9, c6, c0, 0
	mcr	p15, 0, r10, c6, c1, 0
	mcr	p15, 0, r11, c6, c2, 0
	mcr	p15, 0, r12, c6, c3, 0
	ldmia	r2!, {r4-r7}
	mcr	p15, 0, r4, c6, c4, 0
	mcr	p15, 0, r5, c6, c5, 0
	mcr	p15, 0, r6, c6, c6, 0
	mcr	p15, 0, r7, c6, c7, 0
	mcr	p15, 0, r3, c1, c0, 0
	@ only the frame is used from the stack of the state, so states do not depend on the code of the stub
	ldr	r1, [sp]
	ldr	r3, =wayOut
	ldmia	r3, {r0, r3}
	bx	r3

cacheClean:
	mov	r5, #0
1:	mov	r4, #0
2:	orr	r6, r5, r4
	mcr	p15, 0, r6, c7, c14, 2
	add	r4, r4, #0x20
	cmp	r4, #0x400
	bne	2b
	adds	r5, r5, #0x40000000
	bne	1b
	mcr	p15, 0, r5, c7, c10, 4
	mcr	p15, 0, r5, c7, c5, 0
	bx	lr

@ r0 - value, r1 - memory, r2 - end of it. Comes back after 8 words with the value, or at the end
	.global	scan
	.type	scan, %function
scan:
	stmfd	sp!, {r4-r10, lr}
1:	ldmia	r1!, {r3-r10}
	cmp	r3, r0
	cmpne	r4, r0
	cmpne	r5, r0
	cmpne	r6, r0
	cmpne	r7, r0
	cmpne	r8, r0
	cmpne	r9, r0
	cmpne	r10, r0
	cmpne	r1, r2
	bne	1b
	mov	r0, r1
	ldmfd	sp!, {r4-r10, pc}

	.global	getDtcm
	.type	getDtcm, %function
getDtcm:
	mrc	p15, 0, r0, c9, c1, 0
	bx	lr

@ arm7: comes from the stub with interrupts disabled, r0 - cpsr of the game, r3 - 0x27fff60
engine7:
	ldr	r1, =context7
	str	r0, [r1], #4
	stmia	r1!, {r4-r11}
	ldr	r0, [r3, #0x10]
	str	r0, [r1]
	ldr	r3, =banks7
	bankedSave
	ldr	sp, =stack7
	ldr	r0, =main7		@ thumb, arm7 has no blx
	mov	lr, pc
	bx	r0
	@ registers can be of the loaded state now. Back to the loop of the handler
	ldr	r3, =banks7
	bankedLoad
	ldr	r1, =context7
	ldr	r0, [r1], #4
	orr	r2, r0, #0xc0
	msr	cpsr_c, r2		@ mode of the game
	ldmia	r1!, {r4-r11}
	ldr	r3, =0x27fff60
	mvn	r1, #19
	str	r1, [r3, #0xc]
	ldr	r1, =shareData
	ldr	r1, [r1, #20]		@ share.back
	ldr	r2, =resumeCode
	@ The card is still needed for memory at the place of the engine. Sounds which are held would be heard as a buzz in this time
	@ and the game would lose alarms. So the sound, and its clock if needed, start after it. This code waits below the stack,
	@ interrupts are disabled
	str	r1, [r2, #resumeBack-resumeCode]
	sub	r3, sp, #resumeEnd-resumeCode
	ldr	r1, =resumeEnd
1:	ldr	r12, [r2], #4
	str	r12, [r3], #4
	cmp	r2, r1
	blo	1b
	sub	r2, sp, #resumeEnd-resumeCode
	bx	r2
	.pool

	.global	resume
resumeCode:				@ it is copied
	ldr	r3, 5f
	ldr	r12, 5f+4
1:	ldrh	r1, [r12, #0x36]	@ as the handler: keys show that it is there
	str	r1, [r3]
	ldr	r1, [r3, #0xc]
	cmn	r1, #20
	beq	1b
	ldr	r3, resumeTimer
	ldr	r1, resumeCapture
	cmp	r1, #0
	beq	4f
	@ the echo starts here: left, right, both captures. The clock waits until it is at its place
	ldr	r2, resumeEcho
	str	r2, [r12, #0x310]
	ldr	r2, resumeEcho+4
	str	r2, [r12, #0x330]
	add	r2, r12, #0x400
	strh	r1, [r2, #8]
	ldrh	r1, [r3]
	ldr	r2, 6f
	add	r2, r1, r2
	str	r2, 6f
4:	ldr	r1, 6f+4		@ 0: the clock does not have to wait
	cmp	r1, #0
	beq	3f
2:	ldrh	r1, [r3]		@ timer 3, or 0 if the game uses it. The sound is at the place for the time of the clock now?
	ldr	r2, 6f
	sub	r1, r1, r2
	ldr	r2, 6f+4
	tst	r1, r2
	bne	2b
	mov	r2, #0
	strh	r2, [r12, #2]		@ it can still count
	cmp	r3, r12
	strneh	r2, [r12, #0xa]
	strneh	r2, [r12, #0xe]
	ldrne	r1, resumeTimers	@ the state can be of a time when the game used them
	strne	r1, [r12, #8]
	ldrne	r1, resumeTimers+4
	strne	r1, [r12, #0xc]
	strneh	r2, [r12, #8]
	strneh	r2, [r12, #0xc]
	ldr	r1, resumeFlags
	str	r1, [r12, #0x114]
	ldr	r1, 6f+8
	str	r1, [r12]
	strh	r2, [r12]
	ldr	r1, 6f+12
	str	r1, [r12, #4]
	strh	r2, [r12, #4]
3:	ldr	r3, 5f			@ the stub needs it
	ldr	r1, resumeSound
	str	r1, [r12, #0x400]	@ 0x4000500
	ldr	pc, resumeBack
5:	.word	0x27fff60, 0x4000100
resumeBack: .word 0
resume:					@ order as in engine7.c
resumeSound: .word 0
resumeTimer: .word 0x400010c
resumeFlags: .word 0
resumeCapture: .word 0
resumeEcho: .word 0, 0
resumeTimers: .word 0, 0
6:	.word	0, 0, 0, 0		@ time, length of the loop-1, timers 0 and 1
resumeEnd:

	.section .bss
	.align	3
	.global	banks9, banks7, context7
cp15:	.space	14*4
wayOut:	.space	2*4			@ config of the stub, its end
banks9:	.space	23*4
banks7:	.space	23*4
context7: .space 10*4
	.space	0xc00
stack9:
	.space	0x400
stack7:
