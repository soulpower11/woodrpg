/*
    sd_write.s - EDGE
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
