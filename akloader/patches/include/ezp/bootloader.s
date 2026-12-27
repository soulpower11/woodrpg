/*
    bootloader.s - EZ-Flash Parallel
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
    The boot file (EZDS.dat) is not encrypted, it is read like other files.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

/*
r0 - ptr to command
dont' call from arm
*/
	.thumb_func
ioRpgSendCommand_init:
	push	{r0-r3, lr}
	ldr	r1, CARD_COMMAND_0
	ldr	r2, [r0]
ioRpgSendCommand_init_fill:
	lsr	r3, r2, #24
	strb	r3, [r1]
	lsr	r3, r2, #16
	strb	r3, [r1, #1]
	lsr	r3, r2, #8
	strb	r3, [r1, #2]
	strb	r2, [r1, #3]
	cmp	r0, #0
	beq	rpgSendCommand_init_end
	ldr	r2, [r0, #4]
	add	r1, #4
	mov	r0, #0
	b	ioRpgSendCommand_init_fill
rpgSendCommand_init_end:
	pop	{r0-r3, pc}

	.thumb_func
ioRpgSendCommand:
	push	{r0-r6, lr}
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
	bl	ioRpgSendCommand_init
	ldr	r5, ROMCTRL_Common	@ here always 0x200 bytes
	@add	r5, r5, #0x16
	str	r5, [r6, #4]
	ldr	r1, CARD_DATA_RD
	mov	r4, #0x80
	lsl	r4, #16	@ 0x800000 / CARD_DATA_READY
ioRpgSendCommand_busy:
	ldr	r0, [r6, #4]
	tst	r0, r4	@ CARD_DATA_READY
	beq	ioRpgSendCommand_skip
	ldr	r2, [r1]
	cmp	r3, #0
	beq	ioRpgSendCommand_skip
	stmia	r3!, {r2}
ioRpgSendCommand_skip:
	cmp	r0, #0	@ CARD_BUSY
	blt	ioRpgSendCommand_busy
	mov	r5, #0xc0
	strb	r5, [r6, #1]
	pop	{r0-r6, pc}
/*
r0 - command
*/
	.thumb_func
cardWaitReady:
	push	{r0-r7, lr}
	mov	r7, #0
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
cardWaitReady_mainloop:
	bl	ioRpgSendCommand_init
	ldr	r5, ROMCTRL_R4
	str	r5, [r6, #4]
	ldr	r1, CARD_DATA_RD
	mov	r4, #0x80
	lsl	r4, #16	@ 0x800000 / CARD_DATA_READY
cardWaitReady_busy:
	ldr	r3, [r6, #4]
	tst	r3, r4	@ CARD_DATA_READY
	beq	cardWaitReady_skip
	ldr	r2, [r1]
	cmp	r2, #0
	bne	cardWaitReady_skip
	mov	r7, #1
cardWaitReady_skip:
	cmp	r3, #0	@ CARD_BUSY
	blt	cardWaitReady_busy
	cmp	r7, #0
	beq	cardWaitReady_mainloop
	mov	r5, #0xc0
	strb	r5, [r6, #1]
	pop	{r0-r7, pc}

	.include	"map.s"

	.include	"request.s"

/*
r0 - offset in the file
r1 - memory
*/
	.thumb_func
cardReadSector:
	push	{r0-r5, lr}
	sub	sp, #8
	mov	r5, r1
	bl	mapSector
	mov	r1, r0
	mov	r0, sp
	mov	r2, #CMD_ASK
	bl	makeCommand
	bl	cardWaitReady
	mov	r3, r5
	b	cardFetch

@ The game can be stopped between the request and its transfer. The card gives that sector first, so it is thrown away
	.thumb_func
cardDrop:
	push	{r0-r5, lr}
	sub	sp, #8
	mov	r0, sp
	mov	r3, #0
cardFetch:
	mov	r2, #CMD_FETCH
	mov	r1, #0
	bl	makeCommand
	bl	ioRpgSendCommand
	add	sp, #8
	pop	{r0-r5, pc}

	.include	"read_bootloader.s"
