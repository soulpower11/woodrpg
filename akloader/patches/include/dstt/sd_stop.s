/*
    sd_stop.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@must be 1st function, called by soft reset and repatch9.
@ The card stays in multiple block read after a transfer of the game, sdState has the last sector then.
@ sdState may only be changed after cardSelect: the reset waits while the card is selected, see resetpatch9.s
	.thumb_func
stopSDTransmission:
	push	{r0-r4, lr}
	ldr	r2, sdState
	ldr	r0, [r2]
	cmp	r0, #0
	beq	stopSDTransmission_return
	bl	cardSelect
	mov	r0, #0
	str	r0, [r2]
	bl	cardStop
	mov	r3, #0xc0
	strb	r3, [r4, #1]
stopSDTransmission_return:
	pop	{r0-r4, pc}
