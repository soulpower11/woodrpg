/*
    ds_arm7_crt0.s
    Start of the arm7 part. Program is loaded to the main memory and runs from there,
    so there is nothing to copy. Same as in the official Wood kernels, new devkitPro has no such file.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.arch	armv4t
	.section ".init", "ax", %progbits
	.global	_start
	.type	_start, %function
	.align	2
	.arm
_start:
	mov	r0, #0x04000000
	str	r0, [r0, #0x208]	@ IME = 0
	mov	r0, #0x12		@ irq
	msr	cpsr_fc, r0
	ldr	sp, =__sp_irq
	mov	r0, #0x13		@ supervisor
	msr	cpsr_fc, r0
	ldr	sp, =__sp_svc
	mov	r0, #0x1f		@ system
	msr	cpsr_fc, r0
	ldr	sp, =__sp_usr

	ldr	r0, =__bss_start__
	ldr	r1, =__bss_end__
	mov	r2, #0
clear:
	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	clear

	ldr	r3, =__libc_init_array
	mov	lr, pc
	bx	r3
	mov	r0, #0
	mov	r1, #0
	ldr	r3, =main
	mov	lr, pc
	bx	r3
stop:
	b	stop
	.pool
