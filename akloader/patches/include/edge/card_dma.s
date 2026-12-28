/*
    card_dma.s - EDGE
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r0 - offset in the rom. Next transfer of the game gets the data. trash: r0-r2
@ The read stays open, so the next sector comes three times as fast
	.thumb_func
setupTransfer:
	push	{r3-r4, lr}
	bl	mapSector
	ldr	r2, sdState
	ldr	r1, [r2]
	cmp	r1, #0
	beq	setupTransfer_open
	add	r1, #1
	cmp	r0, r1
	beq	setupTransfer_next
	bl	stopSDTransmission
setupTransfer_open:
	bl	cardSelect		@ before the change of sdState
	str	r0, [r2]
	bl	cardOpen
	b	setupTransfer_ready
setupTransfer_next:
	bl	cardSelect
	str	r0, [r2]
	bl	cardNext
setupTransfer_ready:
	mov	r0, #EC_TAKE
	str	r0, [r4, #8]
	mov	r0, #0xc0
	strb	r0, [r4, #1]
	pop	{r3-r4, pc}
