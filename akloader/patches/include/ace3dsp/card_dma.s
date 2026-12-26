/*
    card_dma.s
    Copyright (C) 2010 yellow wood goblin
    Ace3DS+ version recovered from the official Wood 1.62 kernel for Ace3DS+

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

	.thumb_func
setupTransfer:
	push	{lr}
	bl	sddReadSingleBlock
	mov	r1, #0xba
	lsl	r1, #24	@ 0xba000000
	lsr	r2, r0, #8
	orr	r1, r1, r2
	lsl	r2, r0, #24
	adr	r0, buffer
	str	r1, [r0]
	str	r2, [r0, #4]
	bl	ioRpgSendCommand_init
	@ mark for save states (rts/stub.c): the command waits for the game to start it. Commands can not be read
	@ everywhere, this register can. Nothing starts without bit 31
	ldr	r1, CARD_CR1
	ldr	r2, ROMCTRL_R4
	lsl	r2, #1
	lsr	r2, #1
	add	r2, #1	@ 0x27586001
	str	r2, [r1, #4]
	pop	{pc}

	.thumb_func
sddReadSingleBlock:
	push	{r0-r2, lr}
	bl	stopSDTransmission
	bl	mapSector
	mov	r1, #0xb9
	lsl	r1, #24
	lsr	r2, r0, #8
	orr	r1, r2
	lsl	r2, r0, #24
	adr	r0, buffer
	str	r1, [r0]
	str	r2, [r0, #4]
	bl	cardWaitReady
	pop	{r0-r2, pc}
