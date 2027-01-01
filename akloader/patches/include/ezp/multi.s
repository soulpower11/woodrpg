/*
    multi.s - EZ-Flash Parallel: up to 4 sectors for one read of a game
    The card needs about 510 us for a sector, and 970 us for 4 of them in one request. All of a request has to be fetched in one
    transfer, so the game can not take the sectors one by one. Calls of the game go to code which the loader makes, see
    PatchMulti in patches_da.cpp:
    - read with the processor: this code reads straight to the target, and the loop of the game for the data is left out
    - read with dma: dma of the sdk works until the end of a transfer, whatever its size is. This code starts a longer one and
      moves the numbers of the game to the last sector of it, so the handler of the game does the rest as always
    It is at the end: the loader leaves it out if the game is not known, or if there is no place.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.align	2
	.word	0xEFC0DEE1
multi:						@ offsets for the loader
	.word	func_2-multi
	.word	multiCount-multi
	.word	multiRead-multi
	.word	multiCountDma-multi
	.word	multiReadDma-multi
	.word	multiCode-multi

	.arm
@ r0 - offset in the rom, r2 - size which is left. returns r0 - offset, r3 - sectors, never over the end of a cluster. trash: r1
multiCount:
	ldr	r1, sizeMask
	and	r0, r0, r1
	ldr	r3, fileMap_mask
	and	r1, r3, r0, lsr #9
	sub	r3, r3, r1
	add	r3, r3, #1
	cmp	r3, r2, lsr #9
	movhi	r3, r2, lsr #9
	cmp	r3, #4
	movhi	r3, #4
	cmp	r3, #0
	moveq	r3, #1
	bx	lr

@ the same for dma: a transfer can have 1, 2 or 4 sectors. trash: r1, r2, r12
multiCountDma:
	stmfd	sp!, {lr}
	bl	multiCount
	cmp	r3, #3
	moveq	r3, #2
	mov	r12, #0x4000000
	add	r12, r12, #0xc4
multiCountDma_find:
	ldr	r1, [r12]
	and	r2, r1, #0x38000000
	cmp	r2, #0x28000000
	beq	multiCountDma_found
	add	r12, r12, #12
	and	r2, r12, #0xff
	cmp	r2, #0xe8
	bne	multiCountDma_find
	mov	r12, #0
	mov	r1, #0
multiCountDma_found:
	@ one word each time, from one address, until it is stopped. With other values only one sector
	bic	r2, r1, #0xf8000000
	sub	r2, r2, #1
	cmp	r2, #0x07000000
	movne	r3, #1
	str	r12, multiChannel
	ldmfd	sp!, {pc}

@ r0 - offset in the rom, r3 - sectors: the command to fetch them is there after this. trash: r0-r2
multiPrepare:
	stmfd	sp!, {lr}
	mov	r1, #0x4000000
multiPrepare_busy:
	ldr	r2, [r1, #0x1a4]
	tst	r2, #0x80000000
	bne	multiPrepare_busy
	ldr	r1, fixed
	cmp	r1, #0
	ldrne	r2, fixed+4
	strne	r2, [r1]
	blx	multiRequest
	ldmfd	sp!, {pc}

@ r0 - offset in the rom, r1 - target, r3 - sectors. trash: r0-r3, r12
multiRead:
	stmfd	sp!, {r4, r5, lr}
	mov	r4, r1
	add	r5, r1, r3, lsl #9
	cmp	r3, #3
	moveq	r3, #4			@ there is no transfer for 3, the last one is ignored
	bl	multiPrepare
	mov	r2, #0x4000000
	bl	multiStart
	mov	r3, #0x4100000
multiRead_busy:
	ldr	r1, [r2, #0x1a4]
	tst	r1, #0x800000
	beq	multiRead_skip
	ldr	r0, [r3, #0x10]
	cmp	r4, r5
	strlo	r0, [r4], #4
multiRead_skip:
	tst	r1, #0x80000000
	bne	multiRead_busy
	ldmfd	sp!, {r4, r5, pc}

@ r0 - offset in the rom, r1 - target or 0 if it is in dma already, r3 - sectors. trash: r0-r3, r12
multiReadDma:
	stmfd	sp!, {r4-r7, lr}
	mrs	r5, cpsr
	orr	r2, r5, #0x80
	msr	cpsr_c, r2
	@ answers of the card are not for dma
	ldr	r6, multiChannel
	cmp	r6, #0
	ldrne	r7, [r6]
	bicne	r2, r7, #0x80000000
	strne	r2, [r6]
	cmpne	r1, #0
	strne	r1, [r6, #-4]
	bl	multiPrepare
	cmp	r6, #0
	strne	r7, [r6]
	mov	r2, #0x4000000
	bl	multiStart
	msr	cpsr_c, r5
	ldmfd	sp!, {r4-r7, pc}

@ r2 - 0x4000000, r3 - 1, 2 or 4 sectors. trash: r0, r3
multiStart:
	cmp	r3, #4
	moveq	r3, #3
	ldr	r0, multiRomCtrl
	orr	r0, r0, r3, lsl #24
	str	r0, [r2, #0x1a4]
	bx	lr

multiRomCtrl:
	.word	0xa05a6000
multiChannel:
	.word	0

	.thumb_func
multiRequest:
	push	{lr}
	bl	mapSector
	mov	r1, r0
	adr	r0, multiCommand
	mov	r2, #CMD_ASK
	lsl	r2, #24
	add	r2, r3
	str	r2, [r0]
	str	r1, [r0, #4]
	bl	cardWaitReady
	mov	r2, #CMD_FETCH
	mov	r1, #0
	bl	makeCommand
	bl	ioRpgSendCommand_init
	pop	{pc}
	.align	2
multiCommand:
	.space	8
multiCode:					@ the loader makes it
	.space	62*4
