;; hardware B
BUS	= 0x80
BUSM	= 0xf9	; 0 - BUS drives, FF - BUS listens
WORKP	= 0x90
BYTE	= 0xe0+2	; bits of P1, looked at in the accumulator
WORK	= 0xe0+3
ASKED	= 0xe0+4
CS	= 0xe0+5
ASKED_BIT = 0x10
CLOCK	= 0x8f
POWER	= 0xa7
	.macro	start_clock
	mov	PCON,#0xd0
	mov	0xa6,#0x04
	mov	0xa5,#0x78
	mov	CLOCK,#0x60
1$:	mov	a,CLOCK
	jnb	acc.7,1$
	orl	CLOCK,#0x02
	mov	CLOCK,#0x4e
	mov	POWER,#0x08
	.endm
	.macro	store_pins
	orl	P1M,#0x08
	.endm
	.macro	fetch_pins
	.endm
