/*
    sd_read_base.s - DSpico
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

@must be 1st function, called by soft reset and repatch9.
	.thumb_func
stopSDTransmission:
	bx	lr

/*
r0 - ptr to command
*/
	.thumb_func
ioRpgSendCommand_init:
	push	{r1-r3}
	ldr	r1, CARD_COMMAND_0
	ldr	r2, [r0]
ioRpgSendCommand_init_fill:
	mov	r3, #24
	ror	r2, r3
	strb	r2, [r1]
	add	r1, #1
	mov	r3, #3
	tst	r1, r3
	bne	ioRpgSendCommand_init_fill
	mov	r3, #0x10
	ldr	r2, [r0, #4]
	tst	r1, r3
	beq	ioRpgSendCommand_init_fill
	pop	{r1-r3}
	bx	lr	@ decrease stack usage

	.include	"request.s"
