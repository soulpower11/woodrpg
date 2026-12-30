/*
    bootloader.s - N-Card and its clones
    Starts Wood again from a game. The menu has put its own file (xmenu.dat) into a table, so the card shows it like a game and no
    driver is needed here. See NCardPrepare() in the menu.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@ r0 - first byte of the command, r1 - the four bytes after it, r2 - value for the transfer, r3 - memory for the answer. trash: r0-r3
	.thumb_func
cardCommand:
	push	{r4-r7, lr}
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
	strb	r0, [r6, #8]
	lsr	r4, r1, #24
	strb	r4, [r6, #9]
	lsr	r4, r1, #16
	strb	r4, [r6, #10]
	lsr	r4, r1, #8
	strb	r4, [r6, #11]
	strb	r1, [r6, #12]
	mov	r4, #0
	strb	r4, [r6, #13]
	strh	r4, [r6, #14]
	str	r2, [r6, #4]
	ldr	r7, CARD_DATA_RD
cardCommand_busy:
	ldr	r5, [r6, #4]
	lsl	r4, r5, #8	@ data is ready
	bpl	cardCommand_skip
	ldr	r4, [r7]
	stmia	r3!, {r4}
cardCommand_skip:
	cmp	r5, #0		@ busy
	blt	cardCommand_busy
	pop	{r4-r7, pc}

@ r0 - offset in the file, r1 - memory
	.thumb_func
cardReadSector:
	push	{r0-r3, lr}
	mov	r3, r1
	ldr	r1, fileStart
	add	r1, r0
	mov	r0, #0xb7
	ldr	r2, ROMCTRL_Read
	bl	cardCommand
	pop	{r0-r3, pc}

	.thumb_func
ReadBootloader:
	adr	r4, tableCommands
	mov	r5, #4
ReadBootloader_table:
	ldmia	r4!, {r1}
	mov	r0, #0xc1
	ldr	r2, ROMCTRL_Set
	ldr	r3, Header
	bl	cardCommand
	sub	r5, #1
	bne	ReadBootloader_table

.ifdef HOMEBREW
	mov	r5, #0			@ sum
	mov	r11, r5
.endif
	mov	r0, #0
	ldr	r7, Header
	mov	r1, r7
	bl	cardReadSector
	@ arm9, then arm7: source, start, target, size
	mov	r6, #0x20
ReadBootloader_part:
	add	r4, r7, r6
	ldr	r0, [r4]
	ldr	r1, [r4, #8]
	ldr	r2, [r4, #12]
.ifdef HOMEBREW
	lsr	r3, r2, #22		@ 4 MB
	bne	turn_off
.endif
	mov	r3, #0x80
	lsl	r3, #2	@ 0x200
ReadBootloader_loop:
	bl	cardReadSector
.ifdef HOMEBREW
	@ a program can have written to the card, so look if this is still the right file
	push	{r0-r3}
	mov	r0, r11
	mov	r2, #1
ReadBootloader_sum:
	ldmia	r1!, {r4}
	ror	r0, r2
	add	r0, r4
	sub	r3, #4
	bgt	ReadBootloader_sum
	mov	r11, r0
	pop	{r0-r3}
	add	r4, r7, r6
.endif
	add	r0, r3
	add	r1, r3
	sub	r2, r3
	bgt	ReadBootloader_loop
	add	r6, #0x10
	cmp	r6, #0x30
	beq	ReadBootloader_part

.ifdef HOMEBREW
	ldr	r0, fileSum
	cmp	r0, r11
	bne	turn_off
.endif
	ldr	r0, arm9LockAddr2
	ldr	r1, [r7, #0x24]
	str	r1, [r0]
	add	r0, #0x10
	ldr	r1, [r7, #0x34]
	str	r1, [r0]
	mov	r0, #0
ReadBootloader_clear:
	stmia	r7!, {r0}
	sub	r3, #4
	bgt	ReadBootloader_clear
	swi	0

.ifdef HOMEBREW
	@ better than a crash with a black screen
turn_off:
	ldr	r3, SPI_CNT
	ldr	r1, spi_start
	mov	r2, #0
	bl	spi_write
	ldr	r1, spi_end
	mov	r2, #0x40
	bl	spi_write
turn_off_wait:
	b	turn_off_wait
	.thumb_func
spi_write:
	strh	r1, [r3]
	strh	r2, [r3, #2]
spi_wait:
	ldrh	r0, [r3]
	lsl	r0, #24
	bmi	spi_wait
	bx	lr
.endif
