/*
    read_bootloader.s - EZ-Flash Parallel and DSpico: loads the boot file, which is not encrypted
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.thumb_func
ReadBootloader:
	bl	cardDrop
	mov	r0, #0
	ldr	r7, Header
	mov	r1, r7
	bl	cardReadSector
	@ arm9
	ldr	r0, [r7, #0x20]	@ source
	ldr	r1, [r7, #0x28]	@ targe
	ldr	r2, [r7, #0x2c]	@ size
	mov	r3, #0x80
	lsl	r3, #2	@ #0x200
ReadBootloader_arm9_loop:
	bl	cardReadSector
	add	r0, r3
	add	r1, r3
	sub	r2, r3
	bgt	ReadBootloader_arm9_loop
	@ arm7
	ldr	r0, [r7, #0x30]	@ source
	ldr	r1, [r7, #0x38]	@ targe
	ldr	r2, [r7, #0x3c]	@ size
ReadBootloader_arm7_loop:
	bl	cardReadSector
	add	r0, r3
	add	r1, r3
	sub	r2, r3
	bgt	ReadBootloader_arm7_loop
	ldr	r0, arm9LockAddr2
	ldr	r1, [r7, #0x24]
	str	r1, [r0]
	add	r0, #0x10
	ldr	r1, [r7, #0x34]
	str	r1, [r0]
	mov	r0, #0
ReadBootloader_clear:
	str	r0, [r7]
	stmia	r7!, {r0}
	sub	r3, #4
	bgt	ReadBootloader_clear
	swi	0
