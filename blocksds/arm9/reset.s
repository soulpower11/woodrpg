@ Leaves the processor in the state the loader is used to: caches and protection unit are off,
@ ITCM and DTCM are at the addresses set by the old libnds. Then BIOS soft reset.
@ Must run from main memory: code in ITCM would lose itself when ITCM is reconfigured.
	.syntax	unified
	.arch	armv5te
	.arm
	.section .text.woodSoftReset,"ax"
	.balign	32
	.global	woodSoftReset
	.type	woodSoftReset, %function
woodSoftReset:
	msr	cpsr_c, #0xd3			@ supervisor mode, no interrupts
	@ write back and flush data cache
	mov	r1, #0
0:	mov	r0, #0
1:	orr	r2, r1, r0
	mcr	p15, 0, r2, c7, c14, 2
	add	r0, r0, #32
	cmp	r0, #0x400
	bne	1b
	adds	r1, r1, #0x40000000
	bne	0b
	mov	r0, #0
	mcr	p15, 0, r0, c7, c10, 4		@ drain write buffer
	ldr	r0, =0x00052078			@ protection unit and caches off, both tcm stay on, vectors in bios
	mcr	p15, 0, r0, c1, c0, 0
	mov	r0, #0
	mcr	p15, 0, r0, c7, c5, 0
	mcr	p15, 0, r0, c7, c6, 0
	ldr	r0, =0x0b00000a			@ dtcm: 0x0b000000, 16K
	mcr	p15, 0, r0, c9, c1, 0
	ldr	sp, =0x0b003fc0			@ stack for bios call, the old one was in the moved dtcm
	swi	0x00000
	.pool
