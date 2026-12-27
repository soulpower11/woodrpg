;; clone of N5 (r4dsl.net) with hardware like C: BUS and the clock of the worker are at other ports
BUS	= 0xf8
BUSM	= 0xff	; 0 - BUS drives, FF - BUS listens
WORKP	= 0x80
BYTE	= 0xe0+7	; bits of P1, looked at in the accumulator
ASKED	= 0xe0+4
CS	= 0xe0+3
WORK	= 0xe0+5
ASKED_BIT = 0x10
CLOCK	= 0x95
	.macro	start_clock
	mov	0xa4,#0x82
	mov	0xa5,#0x04
	mov	CLOCK,#0x6c
1$:	mov	a,CLOCK
	jnb	acc.7,1$
	orl	CLOCK,#0x02
	mov	0x96,#0x40
	mov	0x97,#0xfc
	.endm
	.macro	store_pins
	.endm
	.macro	fetch_pins
	orl	P1M,#0x08
	.endm
