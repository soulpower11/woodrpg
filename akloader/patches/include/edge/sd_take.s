/*
    sd_take.s - EDGE
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ fetches 512 bytes. r5 - buffer, moves on. trash: r0, r2, r3
	.thumb_func
cardTake:
	mov	r0, #EC_TAKE
	str	r0, [r4, #8]
	ldr	r0, ROMCTRL_Read
	str	r0, [r4, #4]
	ldr	r2, CARD_DATA_RD
cardTake_loop:
	ldr	r3, [r4, #4]
	lsl	r0, r3, #8		@ CARD_DATA_READY
	bpl	cardTake_skip
	ldr	r0, [r2]
	stmia	r5!, {r0}
cardTake_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardTake_loop
	bx	lr
