/*
    sd_block.s - EDGE
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"sd_take.s"

@ r0 - sector, r1 - buffer
	.thumb_func
cardReadBlock:
	push	{r0-r5, lr}
	mov	r5, r1
	bl	cardOpen
	bl	cardTake
	bl	cardStop
	mov	r3, #0xc0
	strb	r3, [r4, #1]
	pop	{r0-r5, pc}

@ r0 - address, r1 - command. Waits until the card is ready, but does not ask all the time: at full speed about one of 100
@ writes gets no answer with a memory card of 2 GB. trash: r0, r1, r3
	.thumb_func
cardRunSlow:
	push	{lr}
	lsr	r3, r0, #24		@ top byte is in the first word
	lsl	r3, #24
	orr	r1, r3
	lsr	r3, r0, #16
	strb	r3, [r4, #12]
	lsr	r3, r0, #8
	strb	r3, [r4, #13]
	strb	r0, [r4, #14]
	mov	r3, #0
	strb	r3, [r4, #15]
	bl	cardTransfer4
	mov	r1, #0
	str	r1, [r4, #12]
	mov	r1, #EC_STATUS
cardRunSlow_wait:
	mov	r3, #0xff
cardRunSlow_pause:
	sub	r3, #1
	bne	cardRunSlow_pause
	bl	cardTransfer4
	ldr	r3, cardReadyMask
	tst	r0, r3
	beq	cardRunSlow_wait
	pop	{pc}

@ r0 - sector, r1 - buffer. The card gets the data first, then the command. CMD24: the memory card takes one sector and
@ no more. The memory card has to say itself that it is ready (CMD13), without this some writes later get no answer
	.thumb_func
cardWriteBlock:
	push	{r0-r5, lr}
	bl	cardSelect
	mov	r5, #EC_GIVE
	str	r5, [r4, #8]
	ldr	r5, ROMCTRL_Write
	str	r5, [r4, #4]
	ldr	r2, CARD_DATA_RD
cardWriteBlock_loop:
	ldr	r3, [r4, #4]
	lsl	r5, r3, #8		@ CARD_DATA_READY
	bpl	cardWriteBlock_skip
	ldmia	r1!, {r5}
	str	r5, [r2]
cardWriteBlock_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardWriteBlock_loop
	ldr	r3, sdShift
	lsl	r0, r3
	ldr	r1, cmdWrite
	bl	cardRunSlow
cardWriteBlock_status:
	ldr	r0, sdShift
	lsr	r0, r0, #16
	lsl	r0, r0, #16
	ldr	r1, cmdStatus
	bl	cardRunSlow
	mov	r0, #EC_ANSWER		@ fetch the answer
	str	r0, [r4, #8]
	ldr	r0, ROMCTRL_Read
	str	r0, [r4, #4]
cardWriteBlock_answer:
	ldr	r3, [r4, #4]
	lsl	r5, r3, #8		@ CARD_DATA_READY
	bpl	cardWriteBlock_answer_skip
	ldr	r5, [r2]
	cmp	r0, #0
	beq	cardWriteBlock_answer_skip
	lsl	r1, r5, #3		@ only the first word: ready, state "transfer"
	lsr	r1, r1, #27
	mov	r0, #0
cardWriteBlock_answer_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardWriteBlock_answer
	cmp	r1, #9
	bne	cardWriteBlock_status
	mov	r3, #0xc0
	strb	r3, [r4, #1]
	pop	{r0-r5, pc}
