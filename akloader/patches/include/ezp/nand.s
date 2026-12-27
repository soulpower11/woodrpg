/*
    nand.s - EZ-Flash Parallel
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
    The save file is found with a table of sectors in its first part.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"sd_read.s"
	.include	"sd_write.s"

@ r0 - flash address, r1 - buffer with 512 bytes. Returns r0 - sector of the card
	.thumb_func
nandSector:
	push	{r2, lr}
	lsr	r0, #9
	lsl	r2, r0, #25
	lsr	r2, #23
	lsr	r0, #7
	lsl	r0, #9
	bl	sddReadSingleBlock
	ldr	r0, [r1, r2]
	pop	{r2, pc}

@ r0 - flash address, r1 - buffer
	.thumb_func
sddReadSingleBlock_nand:
	push	{r0, lr}
	bl	nandSector
	bl	sectorRead
	pop	{r0, pc}

@ r0 - flash address, r1 - buffer
	.thumb_func
sddWriteSingleBlock_nand:
	push	{r0-r2, lr}
	mov	r2, r1
	sub	sp, #508
	sub	sp, #4
	mov	r1, sp
	bl	nandSector
	mov	r1, r2
	bl	sectorWrite
	add	sp, #508
	add	sp, #4
	pop	{r0-r2, pc}
