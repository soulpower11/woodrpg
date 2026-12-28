@ start.s - start of woodStates.bin. It is called like a function: own stack, own memory
@
@ This program is free software: you can redistribute it and/or modify
@ it under the terms of the GNU General Public License as published by
@ the Free Software Foundation, either version 3 of the License, or
@ (at your option) any later version.
	.arch	armv5te
	.arm
	.section .start,"ax"
	.global	_start
_start:
	b	0f
	.word	0x32545357			@ STATES_MAGIC
0:	push	{r4-r11, lr}
	mov	r4, r0
	mov	r5, sp
	ldr	sp, =__stack
	ldr	r0, =__bss_start
	ldr	r1, =__bss_end
	mov	r2, #0
1:	cmp	r0, r1
	strlo	r2, [r0], #4
	blo	1b
	ldr	r0, =fake_heap_end
	ldr	r1, =__heap_end
	str	r1, [r0]
	ldr	r6, =__init_array_start
	ldr	r7, =__init_array_end
2:	cmp	r6, r7
	ldrlo	r0, [r6], #4
	blxlo	r0
	blo	2b
	mov	r0, r4
	ldr	r1, =statesMain
	blx	r1
	mov	sp, r5
	pop	{r4-r11, pc}
	.pool
