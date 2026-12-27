/*
    sd_write.s - EZ-Flash Parallel
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
    One sector for each command, see request.s
    For a short time after a write the card still answers "ready", also when it is not. A read which comes then gets data of
    the read before, and a write is lost. So there is a pause, and every sector is read back and written again if it is wrong.
    It is also read before the first write: nothing is written if it is the same already. This takes 0.6 ms, a write 12 ms.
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

@ r0 - place for the command, r1 - sector. The command to fetch it is there after this. trash: r1, r2
@ Only one sector: every fetch starts at the first sector of the request again, so more can not be fetched one by one
	.thumb_func
sectorRequest:
	push	{lr}
	mov	r2, #CMD_ASK
	bl	makeCommand
	bl	cardWaitReady
	mov	r2, #CMD_FETCH
	mov	r1, #0
	bl	makeCommand
	pop	{pc}

@ r0 - sector of the card, r1 - buffer
	.thumb_func
sectorRead:
	push	{r0-r2, r7, lr}
	sub	sp, #8
	mov	r1, r0
	mov	r0, sp
	bl	sectorRequest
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
	mov	r4, r0
	mov	r5, r1
	mov	r6, #1
	lsl	r6, #13		@ pause, twice as long with each try
	mov	r0, sp
sectorWrite_again:
	mov	r1, r4
	bl	sectorRequest
	ldr	r7, ROMCTRL_R4_Pull
	add	r7, #1		@ only compare
	mov	r1, r5
	bl	cardTransfer
	cmp	r2, #0
	beq	sectorWrite_end
	lsr	r2, r6, #20
	bne	sectorWrite_end
	mov	r1, #0
	mov	r2, #0xbb
	bl	makeCommand
	mov	r1, r5
	ldr	r7, ROMCTRL_R4_Push
	bl	cardTransfer
	mov	r1, r4
	mov	r2, #0xbc
	bl	makeCommand
	bl	cardWaitReady
	mov	r2, r6
sectorWrite_pause:
	sub	r2, #1
	bne	sectorWrite_pause
	lsl	r6, #1
	b	sectorWrite_again
sectorWrite_end:
	add	sp, #8
	pop	{r0-r7, pc}

@ r0 - command, r1 - buffer, r7 - value for the transfer: writes the buffer, or reads it. Bit 0: only compares it with the
@ answer (it is a part of the pause, which does not matter). returns r2 - 0 if both were the same
	.thumb_func
cardTransfer:
	push	{r0, r1, r3-r6, lr}
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
	bl	ioRpgSendCommand_init
	mov	r2, #0
	str	r7, [r6, #4]
	ldr	r5, CARD_DATA_RD
cardTransfer_busy:
	ldr	r3, [r6, #4]
	lsl	r0, r3, #8	@ CARD_DATA_READY
	bpl	cardTransfer_skip
	ldr	r0, [r1]
	lsl	r4, r7, #1	@ write
	bmi	cardTransfer_write
	ldr	r4, [r5]
	eor	r0, r4
	orr	r2, r0
	lsr	r0, r7, #1	@ carry - only compare
	bcs	cardTransfer_next
	str	r4, [r1]
	b	cardTransfer_next
cardTransfer_write:
	str	r0, [r5]
cardTransfer_next:
	add	r1, #4
cardTransfer_skip:
	cmp	r3, #0	@ CARD_BUSY
	blt	cardTransfer_busy
	mov	r5, #0xc0
	strb	r5, [r6, #1]
	pop	{r0, r1, r3-r6, pc}
