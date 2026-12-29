/*
    resetpatch9.s
    Copyright (C) 2008 somebody
    Copyright (C) 2009 yellow wood goblin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

.arm

start:
	stmfd	sp!, {r0-r4}
	ldr	r0, pirqHandler9
	ldr	r1, irqHandler9
	str	r1, [r0]
	mov	r3, #0x2800000
@r0 - value
@r1 - reset state
@r2 - 0x4000208
@r3 - 0x2800000
@r4 - old ime state
reset_wait:
	ldr	r1, [r3,#-0x94]
.ifdef WOOD162
	cmn	r1, #2
	bne	reseting
.else
	cmp	r1, #1
	bne	reseting
.endif
	ldr	r2, REG_IME
	ldr	r4, [r2]
	str	r3, [r2]	@ disable interrupts
	ldrh	r0, [r2, #-0xd8]
.ifdef WOOD162
	ldr	r1, [r3, #-0xa0]	@ keys from arm7
	orr	r0, r0, r1, lsl #10
.ifdef RTS
	ldr	pc, rts			@ save states, or next line
rts_back:
.endif
	ldr	r1, hotkey
	cmp	r0, r1
.else
	cmp	r0, #0x7c
.endif
.ifdef NCARD
	@ arm7 stores a save of 4 Mbit in the flash memory now, see bankMain() in ncard/bank.c
	ldreq	r1, [r3, #-0x9c]
	cmpeq	r1, #0
.endif
	@ is card ready?
	ldreq	r0, [r2, #-0x64]
	@is swap buffers finished?
	ldreq	r1, [r2, #0x3fc]
	orreqs	r0, r1, r0, lsr #31
	beq	reset_card
reset_return:
	str	r4, [r2]	@ restore interrupts
	ldmfd	sp!, {r0-r4}
	ldr	pc, irqHandler9
reset_card:
	@ The driver clears these bits of 0x40001a1 while it uses the card, also if a thread is stopped in it. sdState can be
	@ wrong then, a read stays open and arm7 waits forever for the menu: white screen. 0x2000 is there after infrared.
	@ They are not visible if the card belongs to arm7 (0x800 of 0x4000204), the driver does not run then
	ldrh	r0, [r2, #-0x68]
	ldrh	r1, [r2, #-4]
	orr	r0, r0, r1, lsl #2
	tst	r0, #0x6000
	beq	reset_return
	mov	r0, #0x90000	@ wait 35ms
	swi	0x030000
	@check swap buffers again
	ldr	r0, [r2, #0x3fc]
	cmp	r0, #0
	bne	reset_return
.ifdef NCARD
	ldr	r0, [r3, #-0x9c]
	cmp	r0, #0
	bne	reset_return
.endif
	@ set state
	mov	r1, #0
	str	r1, [r3, #-0x94]
reseting:
	cmp	r1, #0
	beq	reset_wait

reset_stage_2:
	mov	r4, #0x4000000
	mov	r0, #0
	@str	r0, [r4, #0x208]
	str	r0, [r4, #0x210]
	sub	r2, r0, #1
	str	r2, [r4, #0x214]
reset_dma:
	add	r1, r4, #0xb0
	mov	r2, #0x0c
	blx	memset
reset_master_brightness:
	str	r0, [r4, #0x6c]
	add	r1, r4, #0x1000
	str	r0, [r1, #0x6c]
	@ r0 is 0 and stays so
DC_loop:
	mcr	p15, 0, r0, c7, c14, 2
	add	r0, r0, #0x20
	tst	r0, #0x400
	beq	DC_loop
	sub	r0, r0, #0x400
	adds	r0, r0, #0x40000000
	bne	DC_loop
	@ code of the game must not stay there, the menu comes to the same addresses
	mcr	p15, 0, r0, c7, c5, 0
	@ caches, memory protection and dtcm of the game off: writes go to memory at once, code can run at 0x23c0000 and 0x27ffe04.
	@ Kim Possible has its dtcm at 0x23c0000: the copy went there and not to the memory
	mov	r1, #0x42000
	orr	r1, r1, #0x78
	mcr	p15, 0, r1, c1, c0, 0
copy_arm9:
	adr	r1, reset_extra
.ifdef WOOD162
	mov	r3, #0x23c0000
	add	r2, r3, #0x340	@ a bit more than the size, build_card.sh checks it
.else
	ldr	r3, reset_extra_address
	ldr	r2, reset_extra_size
.endif
copy_arm9_loop:
	cmp	r3, r2
	ldmltia	r1!, {r12}
	stmltia	r3!, {r12}
	blt	copy_arm9_loop
	add	sp, r3, #0x1000	@ it was in the dtcm. arm7 clears the memory below the copy

.ifdef WOOD162
	mov	pc, #0x23c0000
.else
	ldr	pc, reset_extra_address

reset_extra_address:
	.word	0x23b0000
.endif
irqHandler9:
	.word	0xefc0de01
pirqHandler9:
	.word	0xefc0de02
.ifdef WOOD162
hotkey:
	.word	0xefc0de03
.ifdef RTS
rts:
	.word	0xefc0de04, rts_back-start
.endif
.endif

reset_extra:
@copied to 0x23b0000
@r4 - #0x4000000
@r0 - #0
.ifdef WOOD162
	@ arm9: mov lr, #x (not used). arm7 comes here in thumb mode, for it this is "b reset_stage_3"
	.word	0xe3a0e000|((reset_stage_3-reset_extra-4)>>1)
.endif
	mov	r1, #0x4000
	str	r1, [r4,#0x204]
	ldr	r1, stopSD
	.word	0xefc0de10
	mov	r1, #0xe800
	str	r1, [r4,#0x204]

	ldr	r1, VRAM_value
	str	r1, [r4,#0x240]
	mov	r1, #0x5000000
	mov	r2, #0x800
	blx	memset
	mov	r1, #0x7000000
	blx	memset
.ifdef NCARD
	mov	r2, #0x10000	@ black until Wood is loaded. Without this bit the screens are white
	str	r2, [r4]
	mov	r1, #0x1000
	str	r2, [r4,r1]
.else
	str	r0, [r4]
	mov	r1, #0x1000
	str	r0, [r4,r1]
.endif
	str	r0, [r4,#0x240]
	ldr	r1, Power_value
	str	r1, [r4,#0x304]
	@ magic of wood goblins
	str	r0, [r4,#0x500]	
	mov	r1, #6
reset_extra_triangle:
	str	r0, [r4,#0x48c]	
	subs	r1, #1
	bne	reset_extra_triangle
	str	r0, [r4,#0x504]	
	str	r0, [r4,#0x540]	

	mov	r0, #3
	strb	r0, [r4,#0x247]

	ldr	r0, arm9LockAddr2
	sub	r1, r0, #0x1c
	str	r1, [r0]
	ldr	r0, arm9LockCode1
	str	r0, [r1]

.ifdef WOOD162
	mov	r0, #0x16
.else
	mov	r0, #3
.endif
	str	r0, [r1,#0x164]	@ state, 0x27fff6c

	swi	0

	.include	"bootloader.s"
	.thumb_func
@ in:
@ r0 - fill byte
@ r1 - destination
@ r2 - length in words
@ out:
@ r1 = r1 + 4 * r2
memset:
	push	{r2, lr}
memset_loop:
	stmia	r1!, {r0}
	sub	r2, #1
	bgt	memset_loop
	pop	{r2, pc}

	.align	2
.ifndef WOOD162
	.word	0xefc0de03
.endif
	.thumb_func
reset_stage_3:
	mov	r0, #0
	ldr	r4, REG_IME
	str	r0, [r4]
	str	r0, [r4, #8]
	sub	r1, r0, #1
	str	r1, [r4,#0xc]

	mov	r1, #1
	lsl	r1, #0x19	@ 0x2000000
.ifdef WOOD162
	mov	r2, #0xf0
	lsl	r2, #0x0c	@ 0xf0000
.else
	mov	r2, #0x3b
	lsl	r2, #0x0e	@ 0xec000
.endif
	bl	memset	@ r1 = 0x23b0000
	ldr	r1, BootLoader_arm7_target
	mov	r2, #1
	lsl	r2, #0x0b	@ 0x800
	bl	memset

	ldr	r1, mem_area1	@0x27ffc08: games shared data1, 0x27ffc20 - reset parameter.
	mov	r2, #0x18
	bl	memset	@ r1 = 0x27ffc80
	sub	r1, #0x40	@ r1 = 0x27ffc40
	mov	r3, #1
	strb	r3, [r1]
	strh	r4, [r1, #2]	@ 0x208: a reset, not power on. The menu does not start the last game then
	add	r1, #0xc0
	add	r1, #0x80	@0x27ffd80: games shared data2
	bl	memset	@ r1 = 0x27ffe00
	add	r1, #0xc0
	add	r1, #0xc0	@0x27fff80: games ipc area.
	bl	memset	@ r1 = 0x2800000
	mov	r3, #0x7	@0x27ff200: r.p.g. bootloader ipc area.
	lsl	r3, #9
	sub	r1, r3
	mov	r2, #0x40
	bl	memset
	mov	r1, #0x3f
	lsl	r1, #3
	add	r1, r4	@ r1 = 0x4000400
	add	r2, #8
	bl	memset	@ r1 = 0x4000520
	sub	r1, #0x1c
	mov	r0, #2
	lsl	r0, #8
	str	r0, [r1]

	b	ReadBootloader

	.align	2
	.include	"bootloader_data.s"
Power_value:
	.word	0x820f
VRAM_value:
	.word	0x80808080
stopSD:
	.word	0xefc0de11
arm9LockCode1:
	.word	0xe59ff014
mem_area1:
	.word	0x27ffc20
REG_IME:
	.word	0x4000208

	.arm
.ifndef WOOD162
reset_extra_size:
	.word	.-reset_extra+0x23b0000
.endif

.end
