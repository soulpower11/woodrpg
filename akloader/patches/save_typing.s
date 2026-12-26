/*
    save_typing.s
    Pokemon Typing DS keeps its save in the memory of the cartridge, this replaces its functions.
    Recovered from the official Wood 1.62 kernel for Ace3DS+. Other cards use the same with their own driver

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.arm
	bx	lr		@ functions that are not needed
	.thumb
	b	loadAll		@ +4
	.thumb_func
saveBlock:			@ +6
	push	{r5, r6}
	bl	cardAcquire
	ldr	r1, gameData
	ldr	r0, [r1]
	add	r1, #16
	ldr	r2, [r1]
	mov	r1, #0xf0
	lsl	r1, #1		@ 0x1e0
	ldrb	r2, [r2, r1]	@ number of the block
	lsl	r2, #2
	mov	r1, #0x90
	lsl	r1, #8		@ 0x9000
	add	r0, r1
	ldr	r1, [r0, r2]
	lsl	r0, r2, #10
	mov	r2, #1
	bl	processBlock
	bl	cardRelease
	pop	{r5, r6}
	bx	r3

loadAll:
	mov	r0, #0
	mov	r6, #0
	push	{r0-r6, lr}
	cmp	r1, #2
	bne	loadAll_end
	bl	cardAcquire
	ldr	r1, gameData
	ldr	r4, [r1]
	mov	r1, #0x90
	lsl	r1, #8
	add	r4, r1
	mov	r3, #0
	mov	r2, #0
loadAll_loop:
	lsl	r0, r3, #10
	ldr	r1, [r4, r3]
	bl	processBlock
	add	r3, #4
	cmp	r3, #16
	bne	loadAll_loop
	bl	cardRelease
loadAll_end:
	pop	{r0-r6, pc}

/*
r0 - offset in the save
r1 - memory
r2 - 0 read, 1 write
size of the block is 4096
*/
	.thumb_func
processBlock:
	push	{r3-r5, lr}
	mov	r3, #0x80
	lsl	r5, r3, #2	@ 0x200
	lsl	r3, #5		@ 0x1000
	mov	r4, r0
processBlock_loop:
	mov	r0, r4
	bl	lb2pb
	cmp	r2, #0
	bne	processBlock_write
	bl	sddReadSingleBlock
	b	processBlock_next
processBlock_write:
	bl	sddWriteSingleBlock
processBlock_next:
	add	r1, r5
	add	r4, r5
	sub	r3, r5
	bne	processBlock_loop
	pop	{r3-r5, pc}

	.thumb_func
cardAcquire:			@ no interrupts, card belongs to arm9
	ldr	r0, REG_EXMEMCNT
	ldr	r5, [r0, #4]
	mov	r1, #0
	str	r1, [r0, #4]
	ldr	r6, [r0]
	mov	r1, #1
	lsl	r1, #11
	mov	r2, r6
	bic	r2, r1
	str	r2, [r0]
	bx	lr

	.thumb_func
cardRelease:
	ldr	r0, REG_EXMEMCNT
	str	r6, [r0]
	str	r5, [r0, #4]
	bx	lr

.ifdef CARD_ace3dsp
	.include	"sd_read_base.s"
	.include	"sd_write.s"
	.include	"checksum.s"
	.include	"map.s"
.else
	.include	"sd_read.s"
	.include	"sd_write.s"
.endif

	.align	2
REG_EXMEMCNT:
	.word	0x4000204
gameData:
	.word	0xefc0de80
	.include	"sd_read_data.s"
	.include	"sd_write_data.s"
.ifdef CARD_ace3dsp
fileMap:
	.word	0xdc0defa2
	.space	28
fileMap_shift:				@ log2 of sectors per cluster
	.word	0xdc0defac
fileMap_mask:				@ sectors per cluster - 1
	.word	0xdc0defad
fileMap_base:				@ sector of cluster 2
	.word	0xdc0defae
.endif
