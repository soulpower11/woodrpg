;; R4 SDHC with hardware B or C and clones of N5, program for the controller: everything with a wire. The pins are in pins_*.asm
;;   BUS     data, shared between the DS, the worker chip (it drives the memory card) and the selection of the path
;;   BYTE    the DS clocks a data byte   ASKED  the DS clocks a byte of the command   CS  0 - the DS uses the card
;;   WORK    clock of the worker: it takes or gives a byte on BUS for each high phase, looked at in WORKP
;; The path is taken from BUS at the moment when CS goes low:
	.module	bus
	.globl	_start,_program
	.globl	_boot,_receive,_say,_busy,_done,_done_bytes,_done_direct,_take,_fetch,_store
	.globl	_cmd,_req

PATH_CHIP	= 3	; this program listens and answers
PATH_BUSY	= 4	; the DS gets FF
PATH_DIRECT	= 7	; the DS gets the sector which the worker holds
PATH_WORKER	= 8	; BUS belongs to the worker until it is done
READY		= 0x99	; answer of the worker

P1	= 0x90
P1M	= 0xfa
DPS	= 0x86		; bit 4: DPTR counts by itself after each movx
FLAGS	= 0x9a		; a bit for each pin of P1, set by its edge
BUF	= 0x0800	; one sector

	.area	HOME (CODE)
	ljmp	_start

	.area	REG_BANK_0 (REL,OVR,DATA)
	.ds	8
	.area	DSEG (DATA)
_cmd::	.ds	5
_req::	.ds	6		; sector (high byte first), what to do, how it follows the last one

	.area	SSEG
STACK:	.ds	1

	.area	CSEG (CODE)
;; the worker needs some time after its edge until BUS is right, and until it has taken BUS
	.macro	settle
	.rept	12
	nop
	.endm
	.endm
_start:
	mov	sp,#STACK-1
	ljmp	_program

_boot::				; clock and power, values which this controller needs
	start_clock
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
listen:
	mov	BUS,#PATH_CHIP
	mov	BUSM,#0
	acall	cs_low
	anl	FLAGS,#0xff-ASKED_BIT
	mov	BUSM,#0xff
	mov	r0,#_cmd
	mov	r7,#5
1$:	mov	a,FLAGS
	jnb	ASKED,1$
	anl	FLAGS,#0xff-ASKED_BIT
	mov	@r0,BUS
	inc	r0
	djnz	r7,1$
	ret

;; 4 bytes for the DS: r4 is first
byte:	mov	a,FLAGS		; wait for the clock of the DS
	jnb	BYTE,byte
	mov	FLAGS,#0
	ret
_say::				; dpl, dph, b, acc
	mov	BUS,dpl
	mov	BUSM,#0
	mov	FLAGS,#0
	mov	r6,a
	acall	byte
	acall	byte
	mov	BUS,dph
	acall	byte
	mov	BUS,b
	acall	byte
	mov	BUS,r6
	ret

;; the DS gets FF from now on
_busy::
	mov	BUS,#0xff
	mov	BUSM,#0
	acall	cs_high
	mov	BUS,#PATH_BUSY
	ret

;; the DS asks again and again: let one question end, answer the next one with 0
_done::
	acall	cs_low
	acall	cs_high
	mov	BUS,#PATH_CHIP
	mov	BUSM,#0
	acall	cs_low
	acall	cs_high
	acall	listen
	clr	a
	mov	BUS,a
	mov	BUSM,a
	ret

;; ... and the data comes from the worker
_done_direct::
	acall	_done
	acall	cs_high
	mov	BUS,#PATH_DIRECT
	mov	BUSM,#0
	acall	cs_low
	mov	BUS,#PATH_CHIP
	ajmp	cs_high

;; ... and the data comes from the buffer
_done_bytes::
	acall	_done
	acall	cs_high
	acall	listen
	orl	DPS,#0x10
	mov	dptr,#BUF
	movx	a,@dptr
	mov	BUS,a
	mov	BUSM,#0
	mov	FLAGS,#0
	movx	a,@dptr		; always one byte ahead
	mov	r6,a
1$:	mov	a,FLAGS
	jnb	BYTE,1$
	mov	FLAGS,#0
	mov	r7,#0xff	; 511 bytes: 255 pairs and one
2$:	mov	a,FLAGS
	jnb	BYTE,2$
	mov	FLAGS,#0
	mov	BUS,r6
	movx	a,@dptr
	mov	r6,a
3$:	mov	a,FLAGS
	jnb	BYTE,3$
	mov	FLAGS,#0
	mov	BUS,r6
	movx	a,@dptr
	mov	r6,a
	djnz	r7,2$
4$:	mov	a,FLAGS
	jnb	BYTE,4$
	mov	FLAGS,#0
	mov	BUS,r6
	anl	DPS,#0xef
	ret

;; a sector from the DS to the buffer
_take::
	orl	DPS,#0x10
	mov	dptr,#BUF
	mov	r7,#0		; 256 pairs
	mov	FLAGS,#0
1$:	mov	a,FLAGS
	jnb	BYTE,1$
	mov	FLAGS,#0
2$:	mov	a,FLAGS
	jnb	BYTE,2$
	mov	FLAGS,#0
	mov	a,BUS
	movx	@dptr,a
3$:	mov	a,FLAGS
	jnb	BYTE,3$
	mov	FLAGS,#0
	mov	a,BUS
	movx	@dptr,a
	djnz	r7,2$
	anl	DPS,#0xef
	ajmp	_busy

;; the six bytes of _req to the worker
request:
	acall	cs_low
	acall	cs_high
	mov	BUS,#PATH_WORKER
	mov	BUSM,#0
	acall	cs_low
	mov	r0,#_req
	mov	r7,#6
1$:	mov	a,WORKP
	jb	WORK,1$
2$:	mov	a,WORKP
	jnb	WORK,2$
	nop
	nop
	nop
	nop
	mov	BUS,@r0
	inc	r0
	djnz	r7,1$
3$:	mov	a,WORKP
	jb	WORK,3$
4$:	mov	a,WORKP
	jnb	WORK,4$
	ret

;; until the worker says that it is ready
answer:	mov	BUSM,#0xff
1$:	mov	a,WORKP
	jb	WORK,1$
2$:	mov	a,WORKP
	jnb	WORK,2$
	mov	a,BUS
	cjne	a,#READY,1$
	ret

;; read: the sector stays at the worker (3), or comes to the buffer (4)
_fetch::
	acall	request
	acall	answer
	mov	a,_req+4
	cjne	a,#4,5$
	fetch_pins
	orl	DPS,#0x10
	mov	dptr,#BUF
	mov	r7,#0
1$:	mov	a,WORKP
	jb	WORK,1$
2$:	mov	a,WORKP
	jnb	WORK,2$
	settle
	mov	a,BUS
	movx	@dptr,a
3$:	mov	a,WORKP
	jb	WORK,3$
4$:	mov	a,WORKP
	jnb	WORK,4$
	settle
	mov	a,BUS
	movx	@dptr,a
	djnz	r7,1$
	anl	DPS,#0xef
5$:	mov	BUS,#0xff
	mov	BUSM,#0
	ret

;; write the buffer
_store::
	acall	request
	acall	answer
	store_pins
	mov	BUSM,#0
	orl	DPS,#0x10
	mov	dptr,#BUF
	mov	r7,#0
1$:	mov	a,WORKP
	jb	WORK,1$
2$:	mov	a,WORKP
	jnb	WORK,2$
	settle
	movx	a,@dptr
	mov	BUS,a
3$:	mov	a,WORKP
	jb	WORK,3$
4$:	mov	a,WORKP
	jnb	WORK,4$
	settle
	movx	a,@dptr
	mov	BUS,a
	djnz	r7,1$
	anl	DPS,#0xef
5$:	mov	a,WORKP
	jb	WORK,5$
6$:	mov	a,WORKP
	jnb	WORK,6$
	nop
	nop
	mov	BUS,#0xff
	acall	answer
	mov	BUS,#0xff
	mov	BUSM,#0
	ret
