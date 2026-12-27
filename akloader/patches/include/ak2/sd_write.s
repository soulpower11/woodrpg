/*
    sd_write.s - Acekard 2, R4iTT and others with the same hardware
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"sd_block.s"

	.thumb_func
lb2pb:
	lsr	r0, #9
	lsl	r0, #9
	bx	lr

@ r0 - offset in the file, r1 - buffer
	.thumb_func
sddReadSingleBlock:
	push	{r0, lr}
	bl	stopSDTransmission
	bl	mapSector
	bl	cardReadBlock
	pop	{r0, pc}

@ r0 - offset in the file, r1 - buffer
	.thumb_func
sddWriteSingleBlock:
	push	{r0, lr}
	bl	stopSDTransmission
	bl	mapSector
	bl	cardWriteBlock
	pop	{r0, pc}

@ r0 - sector, r1 - buffer
	.thumb_func
cardWriteBlock:
	push	{r0-r5, lr}
	mov	r5, r1
	bl	cardSelect
	ldr	r3, sdShift
	lsl	r0, r3
	ldr	r1, cmdWrite		@ CMD24
	bl	cardCommand
	mov	r2, #64
cardWriteBlock_loop:
	ldmia	r5!, {r0, r1}
	str	r0, [r4, #8]
	str	r1, [r4, #12]
	ldr	r3, ROMCTRL_Push
	bl	cardStart
	sub	r2, #1
	bne	cardWriteBlock_loop
	mov	r1, #0			@ waits until the card has written it
	bl	cardState
	mov	r3, #0xc0
	strb	r3, [r4, #1]
	pop	{r0-r5, pc}
