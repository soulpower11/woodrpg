/*
    checksum.s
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

/*
r0 - ptr to command, xor of all bytes is put to the last one
*/
	.thumb_func
commandChecksum:
	push	{r1-r5, lr}
	mov	r1, #0
	ldr	r2, [r0]
	mov	r5, #2
commandChecksum_word:
	mov	r4, #4
commandChecksum_byte:
	sub	r4, #1
	lsr	r3, r2, #24
	lsl	r2, #8
	eor	r1, r3
	cmp	r4, #0
	bne	commandChecksum_byte
	sub	r5, #1
	ldr	r2, [r0, #4]
	cmp	r5, #0
	bne	commandChecksum_word
	strb	r1, [r0, #4]
	pop	{r1-r5, pc}
