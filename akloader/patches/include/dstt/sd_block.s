/*
    sd_block.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r0 - sector, r1 - buffer
	.thumb_func
cardReadBlock:
	push	{r0-r5, lr}
	mov	r5, r1
	bl	cardOpen
	mov	r0, #0x81
	strb	r0, [r4, #8]
	ldr	r0, ROMCTRL_Read
	str	r0, [r4, #4]
	ldr	r2, CARD_DATA_RD
cardReadBlock_loop:
	ldr	r3, [r4, #4]
	lsl	r0, r3, #8		@ CARD_DATA_READY
	bpl	cardReadBlock_skip
	ldr	r0, [r2]
	stmia	r5!, {r0}
cardReadBlock_skip:
	cmp	r3, #0			@ CARD_BUSY
	blt	cardReadBlock_loop
	bl	cardStop
	mov	r3, #0xc0
	strb	r3, [r4, #1]
	pop	{r0-r5, pc}
