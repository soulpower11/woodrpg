/*
    sd_core.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r4 is always address of CARD_CR1, 0x40001a0

@ card in rom mode, no interrupt at the end of transfer
	.thumb_func
cardSelect:
	ldr	r4, CARD_CR1
	mov	r3, #0x80
	strb	r3, [r4, #1]
	bx	lr

@ sends 4 bytes command in registers. out: r0 - answer. trash: r3
	.thumb_func
cardTransfer4:
	ldr	r3, ROMCTRL_R4
	str	r3, [r4, #4]
cardTransfer4_wait:
	ldr	r3, [r4, #4]
	lsl	r3, #8			@ CARD_DATA_READY
	bpl	cardTransfer4_wait
	ldr	r3, CARD_DATA_RD
	ldr	r0, [r3]
	bx	lr

@ r1 - first byte of command, repeats it until the answer is 0. trash: r0, r3
	.thumb_func
cardPoll:
	push	{lr}
	strb	r1, [r4, #8]
cardPoll_loop:
	bl	cardTransfer4
	cmp	r0, #0
	bne	cardPoll_loop
	pop	{pc}

@ r0 - sector, r1 - first byte of command, r2 - upper bytes of the second word. trash: r0, r3
	.thumb_func
cardSetSector:
	ldr	r3, sdShift
	lsl	r0, r3
	strb	r1, [r4, #8]
	lsr	r3, r0, #24
	strb	r3, [r4, #9]
	lsr	r3, r0, #16
	strb	r3, [r4, #10]
	lsr	r3, r0, #8
	strb	r3, [r4, #11]
	lsl	r0, #24
	lsr	r0, #24
	orr	r0, r2
	str	r0, [r4, #12]
	bx	lr

@ sends command of sd host, waits for it and takes the answer. trash: r0, r1, r3
	.thumb_func
hostCommand:
	push	{lr}
	bl	cardTransfer4
	mov	r1, #0x50
	bl	cardPoll
	mov	r1, #0x52
	strb	r1, [r4, #8]
	bl	cardTransfer4
	pop	{pc}

@ ends multiple block read (CMD12). trash: r0, r1, r3
	.thumb_func
cardStop:
	push	{lr}
	mov	r1, #0x51
	str	r1, [r4, #8]
	ldr	r1, cmdStop
	str	r1, [r4, #12]
	bl	hostCommand
	pop	{pc}

@ r0 - sector. starts multiple block read (CMD18), first sector is ready at return. trash: r0-r3
	.thumb_func
cardOpen:
	push	{lr}
	bl	cardSelect
	mov	r1, #0x54
	mov	r2, #0
	bl	cardSetSector
	bl	cardTransfer4
	mov	r1, #0x80
	bl	cardPoll
	pop	{pc}
