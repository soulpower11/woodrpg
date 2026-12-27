/*
    sd_core.s - Acekard 2, R4iTT and others with the same hardware
    D5 tt 00 cc pppppppp - sends command cc of the memory card, tt is the kind: 1 - with answer, 4 - read, 5 - write
    C0 .................. - state in bits 4-7: 0 - nothing to do, 7 - a sector is ready
    B7 00 00 00 00130000  - fetches the sector. In a multiple block read the card gets the next one after it
    A write is CMD24, then the data in 64 commands of 8 bytes, then state 0.
    No other command may be sent: some write to the start chip of the card. States and commands follow the code for Acekard R.P.G.,
    (C) 2010 yellow wood goblin, and the zlib licensed drivers of DS-Homebrew/DLDI and LNH-team/pico-loader, see third_party.txt.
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

@ r1 - first word of the command, r0 - parameter. trash: r3
	.thumb_func
cardCommand:
	str	r1, [r4, #8]
	lsr	r3, r0, #24
	strb	r3, [r4, #12]
	lsr	r3, r0, #16
	strb	r3, [r4, #13]
	lsr	r3, r0, #8
	strb	r3, [r4, #14]
	strb	r0, [r4, #15]
	ldr	r3, ROMCTRL_Send
@ r3 - value for the transfer, waits for the end
	.thumb_func
cardStart:
	str	r3, [r4, #4]
cardStart_wait:
	ldr	r3, [r4, #4]
	cmp	r3, #0			@ CARD_BUSY
	blt	cardStart_wait
	bx	lr

@ r1 - waits for this state. trash: r0, r3
	.thumb_func
cardState:
	mov	r0, #0xc0
	str	r0, [r4, #8]
	mov	r0, #0
	str	r0, [r4, #12]
cardState_loop:
	ldr	r3, ROMCTRL_R4
	str	r3, [r4, #4]
cardState_wait:
	ldr	r3, [r4, #4]
	lsl	r3, #8			@ CARD_DATA_READY
	bpl	cardState_wait
	ldr	r3, CARD_DATA_RD
	ldr	r0, [r3]
	lsl	r0, #24			@ id of the card while it is busy: state 12
	lsr	r0, #28
	cmp	r0, r1
	bne	cardState_loop
	bx	lr

@ ends multiple block read (CMD12), it has to be open. trash: r0, r1, r3
	.thumb_func
cardStop:
	push	{lr}
	mov	r1, #7
	bl	cardState
	ldr	r1, cmdStop
	mov	r0, #0
	bl	cardCommand
	lsr	r0, r1, #18		@ 0x300
cardStop_wait:
	sub	r0, #1
	bne	cardStop_wait
	mov	r1, #0
	bl	cardState
	pop	{pc}

@ r0 - sector. starts multiple block read (CMD18), first sector is ready at return. trash: r0, r1, r3
	.thumb_func
cardOpen:
	push	{lr}
	bl	cardSelect
	ldr	r3, sdShift
	lsl	r0, r3
	ldr	r1, cmdRead
	bl	cardCommand
	mov	r1, #7
	bl	cardState
	pop	{pc}

@ the next transfer fetches a sector. trash: r0
.macro	cardFetch
	mov	r0, #0xb7
	str	r0, [r4, #8]
	mov	r0, #0x13
	lsl	r0, #8
	str	r0, [r4, #12]
.endm
