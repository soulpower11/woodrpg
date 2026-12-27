/*
    card_dma.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r0 - offset in the rom. Next transfer of the game gets the data. trash: r0-r2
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
setupTransfer_next:			@ read is open, only next block is needed
	bl	cardSelect
	str	r0, [r2]
	mov	r1, #0x51
	str	r1, [r4, #8]
	mov	r1, #7
	lsl	r1, #16
	str	r1, [r4, #12]
	bl	cardTransfer4
	mov	r1, #0x80
	bl	cardPoll
setupTransfer_ready:
	mov	r0, #0x81
	strb	r0, [r4, #8]
	mov	r0, #0xc0
	strb	r0, [r4, #1]
	pop	{r3-r4, pc}
