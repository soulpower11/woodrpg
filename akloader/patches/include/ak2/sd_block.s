/*
    sd_block.s - Acekard 2, R4iTT and others with the same hardware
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
