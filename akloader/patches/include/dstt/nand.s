/*
    nand.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"sd_read.s"
	.include	"sd_write.s"

@ save file is a table with sectors of the real one
@ r0 - flash address, r1 - temporary buffer. out: r0 - sector. trash: r2
	.thumb_func
lookupSector:
	push	{lr}
	lsr	r0, #9
	lsl	r2, r0, #25
	lsr	r2, #23
	lsr	r0, #7
	lsl	r0, #9
	bl	sddReadSingleBlock
	ldr	r0, [r1, r2]
	pop	{pc}

@ r0 - flash address, r1 - buffer
	.thumb_func
sddReadSingleBlock_nand:
	push	{r0-r2, lr}
	bl	lookupSector
	bl	cardReadBlock
	pop	{r0-r2, pc}

@ r0 - flash address, r1 - buffer
	.thumb_func
sddWriteSingleBlock_nand:
	push	{r0-r2, r5, lr}
	sub	sp, #508
	sub	sp, #4
	mov	r5, r1
	mov	r1, sp
	bl	lookupSector
	mov	r1, r5
	bl	cardWriteBlock
	add	sp, #508
	add	sp, #4
	pop	{r0-r2, r5, pc}
