/*
    sd_take.s - Acekard 2, R4iTT and others with the same hardware
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ after cardState. r5 - buffer, moves behind the data. trash: r0, r2, r3
	.thumb_func
cardTake:
	cardFetch
	mov	r0, #0xa1		@ the rest is there from cardState: 0xa1406004
	strb	r0, [r4, #7]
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
