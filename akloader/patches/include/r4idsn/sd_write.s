/*
    sd_write.s
    Copyright (C) 2010 yellow wood goblin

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
.ifdef WOOD162
@ r0 - offset in the save. returns address for the sd card, all other registers stay
@ the map of the save is in flash memory at 0x30000, see r4idsnmaps.h
lb2pb:
	push	{r1, r2, lr}
	sub	sp, #4
	bl	stopSDTransmission
	lsr	r2, r0, #9	@ sector of the save
	mov	r0, r2
	ldr	r1, saveClusterShift
	lsr	r0, r1
	lsl	r0, #2
	mov	r1, #3
	lsl	r1, #16
	add	r0, r1
	mov	r1, sp
	bl	ioRpgReadSram
	ldr	r1, saveClusterMask
	and	r2, r1
	ldr	r1, saveSdhc
	lsl	r2, r1
	ldr	r0, [sp]
	add	r0, r2
	add	sp, #4
	pop	{r1, r2, pc}

	.equ	SRAM_FLAGS, 0x10
	.include	"include/ak_core/sram.s"
.else
lb2pb:	@ ***
	lsr	r0, #9
	lsl	r0, #9
	bx	lr
.endif

	.include	"include/ak_core/sd_write.s"
