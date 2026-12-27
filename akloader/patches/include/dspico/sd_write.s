/*
    sd_write.s - DSpico
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
    One sector for each command, see request.s
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.thumb_func
lb2pb:
	lsr	r0, #9
	lsl	r0, #9
	bx	lr

@ r0 - offset in the file, r1 - buffer
	.thumb_func
sddReadSingleBlock:
	push	{r0, lr}
	bl	mapSector
	bl	sectorRead
	pop	{r0, pc}

@ r0 - offset in the file, r1 - buffer
	.thumb_func
sddWriteSingleBlock:
	push	{r0, lr}
	bl	mapSector
	bl	sectorWrite
	pop	{r0, pc}

@ r0 - place for the command, r1 - sector. trash: r2
	.thumb_func
sectorAsk:
	push	{lr}
	mov	r2, #CMD_ASK
	bl	makeCommand
	bl	cardWaitReady
	pop	{pc}

@ r0 - sector of the card, r1 - buffer
	.thumb_func
sectorRead:
	push	{r0-r2, r7, lr}
	sub	sp, #8
	mov	r1, r0
	mov	r0, sp
	bl	sectorAsk
	mov	r2, #CMD_FETCH
	mov	r1, #0
	bl	makeCommand
	ldr	r7, ROMCTRL_R4_Pull
	ldr	r1, [sp, #12]
	bl	cardTransfer
	add	sp, #8
	pop	{r0-r2, r7, pc}

@ r0 - sector of the card, r1 - buffer
	.thumb_func
sectorWrite:
	push	{r0-r7, lr}
	sub	sp, #8
	bl	cardPoll
	ldr	r1, [sp, #8]
	ldr	r0, CMD_WRITE
	str	r0, [sp]
	str	r1, [sp, #4]
	mov	r0, sp
	ldr	r1, [sp, #12]
	ldr	r7, ROMCTRL_R4_Push
	bl	cardTransfer
	ldr	r1, [sp, #8]
	bl	sectorAsk	@ waits for the end of the write first
	add	sp, #8
	pop	{r0-r7, pc}

@ r0 - command, r1 - buffer, r7 - value for the transfer: writes the buffer, or reads it
	.thumb_func
cardTransfer:
	push	{r0, r1, r3-r6, lr}
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
	bl	ioRpgSendCommand_init
	str	r7, [r6, #4]
	ldr	r5, CARD_DATA_RD
cardTransfer_busy:
	ldr	r3, [r6, #4]
	lsl	r0, r3, #8	@ CARD_DATA_READY
	bpl	cardTransfer_skip
	lsl	r4, r7, #1	@ write
	bmi	cardTransfer_write
	ldr	r4, [r5]
	stmia	r1!, {r4}
	b	cardTransfer_skip
cardTransfer_write:
	ldmia	r1!, {r4}
	str	r4, [r5]
cardTransfer_skip:
	cmp	r3, #0	@ CARD_BUSY
	blt	cardTransfer_busy
	mov	r5, #0xc0
	strb	r5, [r6, #1]
	pop	{r0, r1, r3-r6, pc}
