/*
    sd_core.s - EDGE
    Commands are in libioedge/README.md
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"commands.s"

@ r4 is always address of CARD_CR1, 0x40001a0

@ card in rom mode, no interrupt at the end of transfer
	.thumb_func
cardSelect:
	ldr	r4, CARD_CR1
	mov	r3, #0x80
	strb	r3, [r4, #1]
	bx	lr

@ sends a command, r1 - its first four bytes. out: r0 - answer. trash: r3
	.thumb_func
cardTransfer4:
	str	r1, [r4, #8]
	ldr	r3, ROMCTRL_R4
	str	r3, [r4, #4]
cardTransfer4_wait:
	ldr	r3, [r4, #4]
	lsl	r3, #8			@ CARD_DATA_READY
	bpl	cardTransfer4_wait
	ldr	r3, CARD_DATA_RD
	ldr	r0, [r3]
cardTransfer4_end:
	ldr	r3, [r4, #4]
	cmp	r3, #0			@ CARD_BUSY
	blt	cardTransfer4_end
	bx	lr

@ sends a command, r1 - its first four bytes, and waits until the card is ready. trash: r0, r1, r3
	.thumb_func
cardRun:
	push	{lr}
	bl	cardTransfer4
	mov	r1, #0
	str	r1, [r4, #12]		@ no address in the commands after it
	mov	r1, #EC_STATUS
cardRun_wait:
	bl	cardTransfer4
	ldr	r3, cardReadyMask
	tst	r0, r3
	beq	cardRun_wait
	pop	{pc}

@ r0 - sector, r1 - command: CMD18 or CMD24. It is ready at return. trash: r0, r1, r3
	.thumb_func
cardRunSector:
	ldr	r3, sdShift		@ only its low byte counts
	lsl	r0, r3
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
	b	cardRun

@ ends a read (CMD12). trash: r0, r1, r3
	.thumb_func
cardStop:
	mov	r1, #0
	str	r1, [r4, #12]
	ldr	r1, cmdStop
	b	cardRun

@ r0 - sector. starts multiple block read (CMD18), first sector is ready at return. trash: r0, r1, r3
	.thumb_func
cardOpen:
	push	{lr}
	bl	cardSelect
	ldr	r1, cmdRead
	bl	cardRunSector
	pop	{pc}

@ the next sector of an open read. trash: r0, r1, r3
	.thumb_func
cardNext:
	ldr	r1, cmdNext
	b	cardRun
