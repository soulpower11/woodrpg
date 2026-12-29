@ start of the code for games of more than 256 MB, see dual.c. PatchDual() copies it to any address and knows this order
	.text
	.arm
	.global	_start
_start:
	b	func_2
	b	func_6
	b	func_3
	b	func_4
state:	@ TState in dual.c
	.word	0, 0, 0, 0

@ functions of the game which write the command to read the card. The names are the same as in dma4.s
func_2:	@ r0 - first 4 bytes of the command, highest one first, r1 - the other ones
	mov	r2, r1, lsr #24
	orr	r1, r2, r0, lsl #8	@ address
	mov	r0, r0, lsr #24
	b	func
func_6:	@ sdk of dsi, r0 - first byte of the command, r1 - address
func:
	adr	r2, state
	b	dual

@ the next two are for the restart of the game, in the middle of a function. r0 - address
func_3:
	stmfd	sp!, {r0-r3, r12, lr}
	bl	restart
	ldmfd	sp!, {r0-r3, r12, lr}
	bx	r5
func_4:
	stmfd	sp!, {r0-r3, r12, lr}
	bl	restart
	ldmfd	sp!, {r0-r3, r12, lr}
	bx	lr
restart:
	mov	r1, r0
	mov	r0, #0xb7
	b	func
