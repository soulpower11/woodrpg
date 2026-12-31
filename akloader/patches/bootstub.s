/*
    bootstub.s
    "Exit to menu" for homebrew. libnds looks for this at the end of the main memory when a program ends.
    Protocol is the same as in Wood R.P.G. 1.62, files are read as in the in-game reset.
    "Reset in Homebrew": the loader puts jumps to hook9 and hook7 at the start of the interrupt handlers of a program.
    Everything except the table at the start works at any address.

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
@ for the loader, see patches_hb.cpp
	.word	hook9-stub
	.word	hook7-stub
	.word	hook_data-stub
	.word	arm7_answer-stub	@ parts for programs without exit start here
	.word	loader-stub

@ arm7 wants to leave: arm9 is reset first, then it resets arm7
start_arm7:
	mov	r3, #0x04000000
	mov	r0, #0
	str	r0, [r3, #0x208]
	ldr	r0, arm9_entry
	adr	r1, start_arm9
	str	r1, [r0]
	bl	request_reset
arm7_answer:
	mov	r0, #0x100		@ request from arm9, normally handled by libnds
	strh	r0, [r3, r1]
arm7_wait:
	ldrh	r0, [r3, r1]
	and	r0, r0, #0xf
	cmp	r0, #1
	bne	arm7_wait
	mov	r0, #0
	strh	r0, [r3, r1]
	@ messages must not wait for the next program: both queues are made empty
	mov	r0, #0xc000
	orr	r0, r0, #8
	add	r1, r3, #0x180
	strh	r0, [r1, #4]
	add	r2, r3, #0x100000
	mov	r12, #16
arm7_messages:
	ldr	r0, [r2]
	subs	r12, r12, #1
	bne	arm7_messages
	mov	r0, #0
	strh	r0, [r1, #4]
	ldr	r0, loader_target	@ the same place as in the reset of games. Bios is not needed
	bx	r0
@ asks other processor to do a soft reset. r3 - 0x4000000, returns r1 - 0x180
request_reset:
	mov	r1, #0x180
	mov	r0, #0x0d00		@ for hook7, it waits already
	strh	r0, [r3, r1]
	ldr	r0, fifo_reset
	str	r0, [r3, #0x188]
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
	add	r1, r3, #0x1000000	@ both screens are black
	strh	r0, [r1]
	add	r1, r1, #0x400
	strh	r0, [r1]
	mov	r2, #0x10000
	str	r2, [r3]
	add	r1, r3, #0x1000
	str	r2, [r1]
	ldr	r0, loader_start
	ldr	r1, loader_target
	ldr	r2, loader_end
copy_loader:
	ldr	r12, [r0], #4
	str	r12, [r1], #4
	cmp	r0, r2
	blo	copy_loader
	mov	r0, #3
	strb	r0, [r3, #0x247]	@ shared memory belongs to arm7
	mov	r1, #0x204		@ card and slot2 too, and it comes first in main memory: arm9 waits there
	mov	r0, #0xe800
	orr	r0, r0, #0x80
	strh	r0, [r3, r1]
	ldr	r0, arm7_entry
	ldr	r1, loader_target
	str	r1, [r0]
	@ wait place for arm9. it is ready before arm7 starts to clear memory
	ldr	r0, lock_address
	ldr	r1, lock_code
	str	r1, [r0]
	str	r0, [r0, #0x20]
	bl	request_reset
	ldr	pc, lock_address

@ ---- reset with keys
@ Written by the loader. Order is known in patches_hb.cpp
hook_data:
loader_start:	.word	loader-stub+BASE
loader_end:	.word	stub_end-stub+BASE
hotkey:		.word	0
dldi_start:	.word	0		@ driver of the card: no reset while it works
dldi_end:	.word	0
fixed9:		.word	0		@ address after the replaced instructions of arm9, 0 - handler is called by bios
pc_offset:	.word	44		@ stack: address of the interrupted code
slots9:	@ replaced instructions
slots9_run:
	nop
	nop
	nop
	ldr	pc, return9
slots7:
slots7_run:
	nop
	nop
	nop
	ldr	pc, return7

@ Written by arm9 only. A cache line must not have words that both processors write: arm9 would write old values back
return9:	.word	0
	.align	5
return7:	.word	0		@ written by arm7, so it is in other cache line

hook9:
	stmfd	sp!, {r0-r3, r12, lr}
	mov	r3, #0x04000000
	add	r1, r3, #0x130
	ldrh	r0, [r1, #0x50]		@ 0xe from arm7: it has seen the keys and waits
	ldrh	r1, [r1]
	and	r0, r0, #0xf
	cmp	r0, #0xe
	ldreq	r0, hotkey
	eoreq	r0, r0, r1
	moveqs	r0, r0, lsl #22		@ keys of arm9 have to be right as well
	bne	hook9_return
	ldr	r0, pc_offset
	ldr	r0, [sp, r0]
	ldr	r1, dldi_start
	ldr	r2, dldi_end
	cmp	r0, r1
	blo	hook9_card
	cmp	r0, r2
	bls	hook9_return
hook9_card:
	ldr	r0, [r3, #0x1a4]
	cmp	r0, #0
	bpl	reset9
hook9_return:
	ldr	r0, fixed9
	cmp	r0, #0
	mrceq	p15, 0, r0, c9, c1, 0	@ place of the handler is at the end of dtcm
	biceq	r0, r0, #0xff
	biceq	r0, r0, #0xf00
	addeq	r0, r0, #0x3f00
	ldreq	r0, [r0, #0xfc]
	addeq	r0, r0, #8
	str	r0, return9
	ldmfd	sp!, {r0-r3, r12, lr}
	b	slots9_run

arm9_entry:
	.word	0x02fffe24
loader_target:
	.word	0x023c0000
lock_code:
	.word	0xe59ff018		@ ldr pc, [pc, #0x18]: jumps to the address at 0x2fffe24
arm7_entry:
	.word	0x02fffe34
fifo_reset:
	.word	0x0c04000c
cp15_value:
	.word	0x00002078		@ no caches, no protection unit, no tcm
lock_address:
	.word	0x02fffe04
irq_vector7:
	.word	0x0380fffc

reset9:
	mov	r0, #0
	@ the menu turns the console off if polygons are left
	mov	r2, #0x304
	ldrh	r1, [r3, r2]
	tst	r1, #8
	beq	reset9_go
	mov	r2, #4
reset9_gx:
	bl	wait_frame
	ldr	r1, [r3, #0x600]
	tst	r1, #0x08000000
	beq	reset9_polygon
	subs	r2, r2, #1
	bne	reset9_gx
reset9_polygon:
	str	r0, [r3, #0x500]
	mov	r2, #6
reset9_vertex:
	str	r0, [r3, #0x48c]
	subs	r2, r2, #1
	bne	reset9_vertex
	str	r0, [r3, #0x504]
	str	r0, [r3, #0x540]
	bl	wait_frame
	str	r0, [r3, #0x540]
	bl	wait_frame
	bl	wait_frame
reset9_go:
	b	start_arm9

@ r3 - 0x4000000. trash: r1
wait_frame:
	ldrh	r1, [r3, #6]
	cmp	r1, #192
	beq	wait_frame
wait_frame_start:
	ldrh	r1, [r3, #6]
	cmp	r1, #192
	bne	wait_frame_start
	bx	lr

@ r0-r3, r12 are saved by bios
hook7:
	ldr	r0, [sp, #20]
	ldr	r1, dldi_start
	ldr	r2, dldi_end
	mov	r3, #0x04000000
	cmp	r0, r1
	cmphs	r2, r0
	bhs	hook7_return
	add	r1, r3, #0x130
	ldrh	r0, [r1]
	ldrh	r2, [r1, #6]		@ X, Y, touch
	orr	r0, r0, r2, lsl #10
	ldr	r2, hotkey
	cmp	r0, r2
	bne	hook7_return
	@ arm7 stops first and arm9 follows when it can: never the other way, so none waits for a program that is gone
	mov	r1, #0x180
	ldrh	r12, [r3, r1]
	mov	r0, #0x0e00
	strh	r0, [r3, r1]
	mov	r2, #0x200000		@ about 2 seconds
hook7_wait:
	ldrh	r0, [r3, r1]
	and	r0, r0, #0xf
	cmp	r0, #0xd
	beq	arm7_answer
	subs	r2, r2, #1
	bne	hook7_wait
	strh	r12, [r3, r1]
hook7_return:
	ldr	r0, irq_vector7
	ldr	r0, [r0]
	add	r0, r0, #8
	str	r0, return7
	b	slots7_run

	.align	2
loader:					@ 0x23c0000, arm7. Starts in arm mode
	.arm
	add	r0, pc, #1
	bx	r0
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
	ldr	r1, returned
	strh	r4, [r1]		@ 0x208: a reset, see resetpatch9.s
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
returned:
	.word	0x27ffc42
stub_end:
.end
