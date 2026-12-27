/*
    map.s
    Copyright (C) 2010 yellow wood goblin
    Original R4: Ace3DS+ version, recovered from the official Wood 1.62 kernel for Ace3DS+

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
in: r0 - offset in the file (rom or save)
out: r0 - address on the card, in bytes on the original R4
The file can be in several pieces, fileMap has a pair for each: {first cluster of file, cluster of card}.
The loader fills it, see MapBuilder in rpgmaps.cpp.
*/
	.thumb_func
mapSector:
	push	{r1-r7, lr}
	mov	r4, r0
	adr	r1, fileMap
	lsr	r5, r0, #9
	adr	r3, fileMap_mask
	mov	r4, r5
	ldr	r6, [r3]
	adr	r3, fileMap_shift
	mov	r0, #0x80
	ldr	r7, [r3]
	mov	r2, #8
	lsr	r4, r7			@ cluster of the file
	lsl	r0, #2			@ 0x200, size of map
	b	mapSector_find
mapSector_next:
	add	r2, #8
	cmp	r2, r0
	beq	mapSector_found
mapSector_find:
	add	r1, #8
	ldr	r3, [r1]
	cmp	r4, r3
	bhs	mapSector_next
mapSector_found:
	mov	r0, r5
	adr	r3, fileMap_base
	and	r0, r6
	sub	r1, #8
	ldr	r3, [r3]
	lsl	r0, #24
	ldr	r2, [r1, #4]
	lsr	r0, #24			@ sector in the cluster
	add	r0, r3
	sub	r3, r4, #2
	add	r3, r2
	ldr	r2, [r1]
	sub	r3, r2
	lsl	r3, r7
	add	r0, r3
	ldr	r1, fileMap_address
	lsl	r0, r1
	pop	{r1-r7, pc}
	.align	2
fileMap_address:			@ 9 - bytes, 0 - R4 SDHC with numbers of sectors
	.word	0xdc0defb0
