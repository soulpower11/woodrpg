@ in the place of the code for the save in games, fast.c follows. The first instruction is searched by repatch.s, thumb code enters at 8
	.text
	.arm
	.global	_start
_start:
	adr	r12, (enter+1)
	bx	r12
	.thumb_func
enter:
	push	{r0-r3, lr}
	mov	r2, pc
	sub	r2, #14		@ _start
	ldr	r3, main
	bl	jump
	pop	{r0-r3}
	pop	{r0}
	bx	r0
jump:
	bx	r3
	.align	2
main:
	.word	0xefc0de20 @ start.s

@ u32 sramPart(u32* aData,bool aCompare): 256 bytes from the save memory after the command for them, for sramRead in fast.c.
@ Each byte is in 16 bits. The card sends a word each 32 cycles, thumb code is too slow for that
	.thumb
	.global	sramPart
	.thumb_func
sramPart:
	bx	pc
	nop
	.arm
	push	{r4-r7, lr}
	mov	r2, #0			@ different bits
	mov	r3, #0x4000000
	add	r12, r3, #0x100000
	mov	r7, #0xff
	orr	r7, r7, #0xff0000
	mov	lr, #64
1:	ldr	r4, [r3, #0x1a4]
	tst	r4, #0x800000
	beq	1b
	ldr	r5, [r12, #0x10]
	and	r5, r7, r5
	orr	r5, r5, r5, lsr #8
	mov	r5, r5, lsl #16
2:	ldr	r4, [r3, #0x1a4]
	tst	r4, #0x800000
	beq	2b
	ldr	r6, [r12, #0x10]
	and	r6, r7, r6
	orr	r6, r6, r6, lsr #8
	mov	r6, r6, lsl #16
	orr	r5, r6, r5, lsr #16
	cmp	r1, #0
	streq	r5, [r0], #4
	ldrne	r4, [r0], #4
	eorne	r4, r4, r5
	orrne	r2, r2, r4
	subs	lr, lr, #1
	bne	1b
	mov	r0, r2
	pop	{r4-r7, lr}
	bx	lr

@ u32 eccPart(const u32* aData,u32* aAll): the loop of ecc() in bank.c. Returns the xor of the places of all words with an odd
@ number of bits, aAll is the xor of all words
	.thumb
	.global	eccPart
	.thumb_func
eccPart:
	bx	pc
	nop
	.arm
	push	{r1, r4-r6}
	mov	r2, #0
	mov	r3, #0
	mov	r12, #0
	mov	r4, #0x6900
	orr	r4, r4, #0x96
1:	ldr	r5, [r0, r12]
	eor	r2, r2, r5
	eor	r5, r5, r5, lsr #16
	eor	r5, r5, r5, lsr #8
	eor	r5, r5, r5, lsr #4
	and	r5, r5, #15
	mov	r6, r4, lsr r5
	tst	r6, #1
	eorne	r3, r3, r12
	add	r12, r12, #4
	cmp	r12, #512
	bne	1b
	mov	r0, r3
	pop	{r1, r4-r6}
	str	r2, [r1]
	bx	lr
