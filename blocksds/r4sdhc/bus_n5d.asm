;; N5 whose controller drives the memory card by itself (SPI): everything with a wire
;;   PORT    data for the DS and from it
;;   P1.5    0 - the DS uses the card    P1.4  the DS clocks a data byte    P1.3  the DS clocks a byte of the command
;;   P1.1    takes what is on PORT into the logic: P1.2 = 1 the data the DS gets, 0 the path. P1.2 = 0 also lets data of the DS in
;;   P0.5    0 - memory card selected
	.module	bus
	.globl	_start,_program
	.globl	_boot,_receive,_say,_busy,_done,_done_bytes,_take,_fetch,_store
	.globl	_cmd,_req,_open

PATH_CHIP	= 0x03	; this program listens and answers
PATH_BUSY	= 0x0f	; the DS gets FF

PORT	= 0xf8
PORTM	= 0xff		; 0 - the port drives, FF - it listens
P1	= 0x90
P1M	= 0xfa
DPS	= 0x86		; bit 4: DPTR counts by itself after each movx
FLAGS	= 0x9a		; a bit for each pin of P1, set by its edge
BYTE	= 0xe0+4	; bits of P1, looked at in the accumulator
ASKED	= 0xe0+3
CS	= 0xe0+5
SDCS	= 0x85
SECOND	= 0xd1		; 1 - second set of the registers below
SPISTA	= 0xa1		; bit 7 byte done, bit 5 data comes in, bit 3 block runs
SPIDAT	= 0xa3
BLOCKS	= 0x8e		; length/4-1, address/32, start with bit 1 = 0
BLOCKA	= 0x8f
BLOCKGO	= 0xaa
BUF	= 0x0800	; one sector
WAIT	= 24

	.area	HOME (CODE)
	ljmp	entry
	.area	REG_BANK_0 (REL,OVR,DATA)
	.ds	8
	.area	DSEG (DATA)
_cmd::	.ds	5
_req::	.ds	6		; address for the memory card, high byte first
_open::	.ds	1		; 0 - nothing, 1 - a read goes on, 2 - a write goes on
	.area	SSEG
STACK:	.ds	1
	.area	CSEG (CODE)
;; the start program in this card does not jump to 0 but to 000F
entry:
	sjmp	begin
	.ds	10
begin:	mov	sp,#STACK-1	; 000F
	mov	psw,#0
	ljmp	_program

_boot::	mov	0xa7,#0x0c
	mov	_open,#0
	ret

cs_low:	mov	a,P1
	jb	CS,cs_low
	ret
cs_high:
	mov	a,P1
	jnb	CS,cs_high
	ret

;; next command
_receive::
	acall	cs_high
	mov	PORTM,#0xff
	mov	r2,#0
	mov	r3,#0
	mov	r4,#0
2$:	mov	a,P1
	jnb	CS,3$
	djnz	r2,2$
	djnz	r3,2$
	acall	idle
	sjmp	2$
3$:	anl	FLAGS,#0xf7
	mov	r0,#_cmd
	mov	r7,#5
1$:	mov	a,FLAGS
	jnb	ASKED,1$
	anl	FLAGS,#0xf7
	mov	@r0,PORT
	inc	r0
	djnz	r7,1$
	mov	PORT,#0xff
	ret

byte:	mov	a,FLAGS		; the DS has taken a byte
	jnb	BYTE,byte
	mov	FLAGS,#0
	ret
;; 4 bytes for the DS: dpl is first
_say::				; dpl, dph, b, acc
	mov	PORT,dpl
	mov	PORTM,#0
	mov	FLAGS,#0
	mov	r6,a
	acall	byte
	mov	PORT,dph
	acall	byte
	mov	PORT,b
	acall	byte
	mov	PORT,r6
	ret

;; r2 into the logic, carry: the data (1) or the path (0)
latch:	anl	P1M,#0xf7
	anl	P1M,#0xef
	mov	P1.2,c
	clr	P1.3
	clr	P1.4
	mov	PORTM,#0
	mov	PORT,r2
	.rept	8
	nop
	.endm
	setb	P1.1
	.rept	12
	nop
	.endm
	clr	P1.1
	setb	P1.2
	orl	P1M,#0x08
	orl	P1M,#0x10
	mov	PORTM,#0xff
	ret

;; the DS gets FF from now on
_busy::
	mov	PORT,#0xff
	mov	PORTM,#0
	acall	cs_high
	mov	r2,#0xff
	setb	c
	acall	latch
	mov	r2,#PATH_BUSY
	clr	c
	ajmp	latch

;; the DS asks again and again: let one question end, answer the next one with 0
_done::
	acall	cs_low
	acall	cs_high
	mov	r2,#PATH_CHIP
	clr	c
	acall	latch
	acall	_receive
	clr	a
	mov	PORT,a
	mov	PORTM,a
	ret

;; ... and the data comes from the buffer
_done_bytes::
	acall	_done
	acall	_receive
	orl	DPS,#0x10
	mov	dptr,#BUF
	movx	a,@dptr
	mov	PORT,a
	mov	PORTM,#0
	mov	r7,#0xff	; 511 bytes more: one and 255 pairs
	mov	FLAGS,#0
	movx	a,@dptr		; always one byte ahead
	mov	r6,a
1$:	mov	a,FLAGS
	jnb	BYTE,1$
	mov	PORT,r6
	mov	FLAGS,#0
	movx	a,@dptr
	mov	r6,a
2$:	mov	a,FLAGS
	jnb	BYTE,2$
	mov	PORT,r6
	mov	FLAGS,#0
	movx	a,@dptr
	mov	r6,a
3$:	mov	a,FLAGS
	jnb	BYTE,3$
	mov	PORT,r6
	mov	FLAGS,#0
	movx	a,@dptr
	mov	r6,a
	djnz	r7,2$
	anl	DPS,#0xef
	ret

;; a sector from the DS to the buffer
_take::
	mov	r7,#WAIT	; the rest of the command has to be through
0$:	djnz	r7,0$
	clr	P1.2
	orl	DPS,#0x10
	mov	dptr,#BUF
	mov	r7,#0		; 256 pairs
	mov	FLAGS,#0
1$:	mov	a,FLAGS
	jnb	BYTE,1$
	mov	FLAGS,#0
	mov	a,PORT
	movx	@dptr,a
2$:	mov	a,FLAGS
	jnb	BYTE,2$
	mov	FLAGS,#0
	mov	a,PORT
	movx	@dptr,a
	djnz	r7,1$
	anl	DPS,#0xef
	setb	P1.2
	ajmp	_busy

;; a byte to the memory card, and the one it gives back
get:	mov	a,#0xff
spi:	setb	SECOND
	mov	SPIDAT,a
1$:	mov	a,SPISTA
	jnb	acc.7,1$
	mov	a,SPIDAT
	clr	SECOND
	ret
;; until the memory card is not busy
free:	acall	get
	cjne	a,#0xff,free
	ret
;; The DS has asked nothing for some time: end a write, so the memory card keeps nothing back. This is short because a command of the DS can come
;; at any time: one byte each time, and nothing waits for it. r4: 0 - ask if the memory card is busy, 1 - look at the answer
idle:	mov	a,_open
	cjne	a,#2,2$
	setb	SECOND
	djnz	r4,1$		; 0 -> ff: ask
	mov	a,SPIDAT
	cjne	a,#0xff,3$
	mov	SPIDAT,#0xfd	; the end of the write
	clr	SECOND
	mov	_open,#0
	ret
3$:	mov	SPIDAT,#0xff	; still busy, ask again
	clr	SECOND
	mov	r4,#1
	ret
1$:	mov	SPIDAT,#0xff
	clr	SECOND
	mov	r4,#1
2$:	ret

;; 6 bytes: command acc, the address in _req
send:	acall	spi
	mov	r0,#_req
	mov	r7,#4
1$:	mov	a,@r0
	acall	spi
	inc	r0
	djnz	r7,1$
	mov	a,#0xff
	ajmp	spi
;; its answer in acc
answer:	mov	r7,#100
1$:	acall	get
	cjne	a,#0xff,2$
	djnz	r7,1$
2$:	ret
;; ends what goes on. The memory card can be busy after it
stop:	mov	a,_open
	mov	_open,#0
	cjne	a,#2,1$
	acall	free
	mov	a,#0xfd
	acall	spi
	ajmp	get		; it is not busy yet for one byte
1$:	cjne	a,#1,2$
	mov	a,#0x40+12
	acall	send
	acall	get		; this byte is not the answer
	acall	answer
2$:	ret
;; command dpl (18 or 25) with the address in _req, until the memory card takes it
_start::
	acall	stop
1$:	setb	SECOND
	orl	SPISTA,#0x20
	clr	SECOND
	clr	SDCS
	acall	free
	setb	SDCS
	acall	get
	clr	SDCS
	acall	free
	mov	a,dpl
	orl	a,#0x40
	acall	send
	acall	answer
	jnz	1$
	mov	_open,#1
	mov	a,dpl
	cjne	a,#25,2$
	mov	_open,#2
2$:	ret
;; 512 bytes between the buffer and the memory card
block:	mov	BLOCKA,#BUF/32	; second set
	mov	BLOCKS,#0x7f
	anl	BLOCKGO,#0xfd
1$:	mov	a,SPISTA
	jb	acc.3,1$
	orl	SPISTA,#0x20
	clr	SECOND
	acall	get		; checksum
	ajmp	get

;; the next sector, dpl = 0: it did not work, nothing goes on any more
_fetch::
	acall	get
	cjne	a,#0xff,1$
	sjmp	_fetch
1$:	cjne	a,#0xfe,failed
	setb	SECOND
	orl	SPISTA,#0x20
	acall	block
	mov	dpl,#1
	ret
failed:	acall	stop
	mov	dpl,#0
	ret

_store::
	acall	free		; the one before
	acall	get
	mov	a,#0xfc
	acall	spi
	setb	SECOND
	anl	SPISTA,#0xdf
	acall	block
	acall	get
	anl	a,#0x1f
	cjne	a,#0x05,failed
	mov	dpl,#1
	ret
