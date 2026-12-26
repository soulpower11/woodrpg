/*
    bootstub.s
    "Exit to menu" for homebrew. libnds looks for this at the end of the main memory when a program ends.
    Protocol is the same as in Wood R.P.G. 1.62, files are read as in the in-game reset.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.equ	BASE, 0x023f4000

	.arm
stub:
	.ascii	"bootstub"
	.word	start_arm9-stub+BASE
	.word	start_arm7-stub+BASE
	.word	stub_end-stub

@ arm7 wants to leave: arm9 is reset first, then it resets arm7
start_arm7:
	mov	r3, #0x04000000
	mov	r0, #0
	str	r0, [r3, #0x208]
	ldr	r0, arm9_entry
	adr	r1, start_arm9
	str	r1, [r0]
	bl	request_reset
	mov	r0, #0x100		@ request from arm9, normally handled by libnds
	strh	r0, [r3, r1]
arm7_wait:
	ldrh	r0, [r3, r1]
	and	r0, r0, #0xf
	cmp	r0, #1
	bne	arm7_wait
	mov	r0, #0
	strh	r0, [r3, r1]
	swi	0x000000

@ asks other processor to do a soft reset. r3 - 0x4000000, returns r1 - 0x180
request_reset:
	ldr	r0, fifo_reset
	str	r0, [r3, #0x188]
	mov	r1, #0x180
	mov	r2, lr
	mov	r12, #1
	bl	sync
	mov	r0, #0x100
	strh	r0, [r3, r1]
	mov	r12, #0
	bl	sync
	mov	r0, #0
	strh	r0, [r3, r1]
	bx	r2
sync:
	ldrh	r0, [r3, r1]
	and	r0, r0, #0xf
	cmp	r0, r12
	bne	sync
	bx	lr

arm9_entry:
	.word	0x02fffe24
arm7_entry:
	.word	0x02fffe34
fifo_reset:
	.word	0x0c04000c
cp15_value:
	.word	0x00002078		@ no caches, no protection unit, no tcm
lock_address:
	.word	0x02fffe04
lock_code:
	.word	0xe59ff018		@ ldr pc, [pc, #0x18]: jumps to the address at 0x2fffe24

start_arm9:
	msr	cpsr_c, #0xd3
	mov	r3, #0x04000000
	mov	r0, #0
	str	r0, [r3, #0x208]
	str	r0, [r3, #0x210]
	mvn	r1, #0
	str	r1, [r3, #0x214]
	add	r1, r3, #0xb0
	add	r2, r3, #0xf0
stop_dma:
	str	r0, [r1], #4
	cmp	r1, r2
	blo	stop_dma
	@ write back data cache
	mov	r1, #0
flush_segment:
	mov	r0, #0
flush_line:
	orr	r2, r1, r0
	mcr	p15, 0, r2, c7, c14, 2
	add	r0, r0, #32
	cmp	r0, #0x400
	bne	flush_line
	adds	r1, r1, #0x40000000
	bne	flush_segment
	mov	r0, #0
	mcr	p15, 0, r0, c7, c10, 4
	ldr	r1, cp15_value
	mcr	p15, 0, r1, c1, c0, 0
	mcr	p15, 0, r0, c7, c5, 0
	mcr	p15, 0, r0, c7, c6, 0
	@ program for arm7 goes to vram c, both screens are off
	str	r0, [r3]
	add	r1, r3, #0x1000
	str	r0, [r1]
	mov	r0, #0x80
	strb	r0, [r3, #0x242]
	adr	r0, loader
	mov	r1, #0x06800000
	add	r1, r1, #0x40000
	adr	r2, stub_end
copy_loader:
	ldr	r12, [r0], #4
	str	r12, [r1], #4
	cmp	r0, r2
	blo	copy_loader
	mov	r0, #0x82
	strb	r0, [r3, #0x242]
	mov	r1, #0x204		@ card and slot2 belong to arm7
	ldrh	r0, [r3, r1]
	orr	r0, r0, #0x880
	strh	r0, [r3, r1]
	ldr	r0, arm7_entry
	mov	r1, #0x06000000
	add	r1, r1, #1
	str	r1, [r0]
	@ wait place for arm9. it is ready before arm7 starts to clear memory
	ldr	r0, lock_address
	ldr	r1, lock_code
	str	r1, [r0]
	str	r0, [r0, #0x20]
	bl	request_reset
	ldr	pc, lock_address

	.align	2
loader:					@ 0x6000000, arm7
	.thumb
	ldr	r4, REG_IME
	mov	r0, #0
	str	r0, [r4]
	str	r0, [r4, #8]
	sub	r1, r0, #1
	str	r1, [r4, #0xc]
	mov	r1, #1
	lsl	r1, #0x19		@ 0x2000000
	mov	r2, #0xf0
	lsl	r2, #0x0c
	bl	memset			@ up to 0x23c0000
	mov	r1, r4
	sub	r1, #0xff
	sub	r1, #0x59		@ 0x40000b0
	mov	r2, #0xc
	bl	memset
	mov	r1, #0x3f
	lsl	r1, #3
	add	r1, r4			@ 0x4000400
	mov	r2, #0x48
	bl	memset
	sub	r1, #0x1c
	mov	r0, #2
	lsl	r0, #8
	str	r0, [r1]
	b	ReadBootloader

	.include	"bootloader.s"

	.thumb_func
memset:
	push	{r2, lr}
memset_loop:
	stmia	r1!, {r0}
	sub	r2, #1
	bgt	memset_loop
	pop	{r2, pc}

	.align	2
	.include	"bootloader_data.s"
REG_IME:
	.word	0x4000208
stub_end:
.end
