/*
    card_dma.s - EZ-Flash Parallel, DSpico
    One sector for each read of the game. The game starts the transfer itself.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r0 - offset in the rom
	.thumb_func
setupTransfer:
	push	{lr}
	bl	mapSector
	mov	r1, r0
	adr	r0, buffer
	mov	r2, #CMD_ASK
	bl	makeCommand
	bl	cardWaitReady
	mov	r2, #CMD_FETCH
	mov	r1, #0
	bl	makeCommand
	bl	ioRpgSendCommand_init
	@ mark for save states (rts/stub.c): the command waits for the game to start it, see the file for Ace3DS+
	ldr	r1, CARD_CR1
	ldr	r2, ROMCTRL_R4
	lsl	r2, #1
	lsr	r2, #1
	add	r2, #1	@ 0x27586001, DSpico: 0x27446001
	str	r2, [r1, #4]
	pop	{pc}
