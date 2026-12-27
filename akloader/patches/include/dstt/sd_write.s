/*
    sd_write.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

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
	mov	r1, #0x51
	ldr	r2, cmdWrite		@ CMD24
	bl	cardSetSector
	bl	hostCommand
	mov	r0, #0x82
	strb	r0, [r4, #8]
	ldr	r0, ROMCTRL_Write
	str	r0, [r4, #4]
	ldr	r2, CARD_DATA_RD
cardWriteBlock_loop:
	ldr	r3, [r4, #4]
	lsl	r0, r3, #8		@ CARD_DATA_READY
	bpl	cardWriteBlock_skip
	ldmia	r5!, {r0}
	str	r0, [r2]
cardWriteBlock_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardWriteBlock_loop
	mov	r1, #0x50
	bl	cardPoll
	mov	r0, #0x56		@ waits until the card has written it
	strb	r0, [r4, #8]
	bl	cardTransfer4
	bl	cardPoll
	mov	r3, #0xc0
	strb	r3, [r4, #1]
	pop	{r0-r5, pc}
