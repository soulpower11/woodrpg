;; R4 SDHC with hardware A, program for the controller: the side of the DS
;;   P0.6  0 - the DS uses the card. The hardware takes the 8 bytes of a command and moves the data, both to and from the external
;;   memory: the program says where, and which way
	.module	bus
	.globl	_start,_program
	.globl	_boot,_receive,_busy,_done,_done_bytes,_take
	.globl	_cmd,_req

VERSION	= 0x3a
P0	= 0x80
SERIAL	= 0x9b
OUT	= 0xac		; FF - the DS drives the data, 0 - this controller
STATE	= 0xd9		; read: bit 7 the first byte of a command is here, bit 6 the hardware is ready, all is here   write: how
WAY	= 0xda
WHERE	= 0xdb		; address, high byte first
CS	= 0xe6		; bits, looked at in the accumulator
HERE	= 0xe7
READY	= 0xe6
ANSWER	= 0x0008	; 4 bytes for the DS
GIVEN	= 0x000c	; a sector from the DS
BUF	= 0x6d90

	.area	HOME (CODE)
	ljmp	_start
	.area	REG_BANK_0 (REL,OVR,DATA)
	.ds	8
	.area	DSEG (DATA)
_cmd::	.ds	5
_req::	.ds	1
junk:	.ds	1		; how often something came that was not for this card
	.area	SSEG
STACK:	.ds	1
	.area	CSEG (CODE)
_start:
	mov	sp,#STACK-1
	ljmp	_program

_boot::
	mov	SERIAL,#0x03
	mov	junk,#0
	ret

cs_low:	mov	a,P0
	jb	CS,cs_low
	ret
cs_high:
	mov	a,P0
	jnb	CS,cs_high
	ret
ready:	mov	a,STATE
	jnb	READY,ready
	ret

;; the DS is done with the card: take its next command
listen:
	acall	cs_high
arm:	mov	STATE,#0x0b
	mov	WAY,#0x27
	clr	a
	mov	WHERE,a
	mov	WHERE,a
	mov	OUT,#0xff
;; the DS talks with the chip for the save file on the same clock, the hardware takes this for a command too. As long as CS is
;; high it is not for this card: start anew. The state is read first, so a real command is never thrown away
1$:	mov	b,STATE
	mov	a,P0
	jnb	CS,2$
	mov	a,b
	jnb	HERE,1$
	inc	junk
	sjmp	arm
2$:	ret

;; next command. After BB the data comes at once, so its way is opened first
_receive::
	acall	listen
1$:	mov	a,STATE
	jnb	HERE,1$
	mov	dptr,#0
	movx	a,@dptr
	mov	_cmd,a
	cjne	a,#0xb0,3$
	acall	ready		; the other bytes come after the first one
	mov	dptr,#4
	movx	a,@dptr
	cjne	a,#0x57,2$
	mov	r4,#VERSION	; which version of this program
	mov	r5,#0x04
	mov	r6,#0x4f
	mov	r7,#0x57
	sjmp	5$
2$:	cjne	a,#0x58,6$
	mov	r4,junk
	mov	r5,#0
	mov	r6,#0x4a
	mov	r7,#0x57
	sjmp	5$
6$:	mov	r4,#0xf4	; Wood: addresses are sectors
	mov	r5,#0x01
	mov	r6,#0x68
	mov	r7,#0xb5
	sjmp	5$
3$:	cjne	a,#0xb8,4$
	mov	r4,#0xc2	; chip id
	mov	r5,#0x0f
	mov	r6,#0
	mov	r7,#0
5$:	acall	say
	sjmp	_receive
4$:	cjne	a,#0xbb,address
	acall	ready
	anl	WAY,#0xfb
	mov	WHERE,#>GIVEN
	mov	WHERE,#<GIVEN
	mov	STATE,#0x03
	mov	WAY,#0x23
	mov	OUT,#0xff
	ret
address:
	acall	ready
	mov	dptr,#1
	mov	r0,#_cmd+1
	mov	r7,#4
1$:	movx	a,@dptr
	mov	@r0,a
	inc	dptr
	inc	r0
	djnz	r7,1$
	ret

;; the sector is here when the DS asks if it is written, this question has the same address
_take::
	acall	_busy
	ajmp	address

;; the DS gets this byte four times
four:	mov	dptr,#ANSWER
	movx	@dptr,a
	inc	dptr
	movx	@dptr,a
	inc	dptr
	movx	@dptr,a
	inc	dptr
	movx	@dptr,a
	ret

;; the DS gets FF from now on, for each question
_busy::
	acall	listen
	mov	a,#0xff
	acall	four
	acall	ready
	anl	WAY,#0xfb
	acall	answer
	mov	WAY,#0x33
	mov	WAY,#0x3b
	mov	OUT,a
	ret
answer:	clr	a
	mov	WHERE,a
	mov	WHERE,#<ANSWER
	mov	STATE,#0x0b
	ret

;; the DS asks again and again: let one question end, answer the next one with 0
_done::
	acall	cs_low
	acall	listen
1$:	mov	a,STATE
	jnb	HERE,1$
	clr	a
	acall	four
once:	acall	ready
	anl	WAY,#0xfb
	acall	answer
	mov	WAY,#0x23
	mov	WAY,#0x2b
	mov	OUT,a
	ret

;; ... and it gets the sector with the next one
_done_bytes::
	acall	_done
	acall	listen
	acall	ready
	mov	WHERE,#>BUF
	mov	WHERE,#<BUF
	mov	STATE,#0x0b
	mov	WAY,#0xa3
	mov	WAY,#0xab
	clr	a
	mov	OUT,a
	ret

;; 4 bytes for the DS, once. There is not much time
say:	mov	dptr,#ANSWER
	mov	a,r4
	movx	@dptr,a
	inc	dptr
	mov	a,r5
	movx	@dptr,a
	inc	dptr
	mov	a,r6
	movx	@dptr,a
	inc	dptr
	mov	a,r7
	movx	@dptr,a
	ajmp	once
