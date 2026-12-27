/*
    request.s - DSpico
    E3 00 00 00 ssssssss - ask for a sector
    E4 00 00 00 00000000 - is it there? repeated until the answer is not 0
    E5 00 00 00 00000000 - fetch it. The card reads the next sector already: asking for that one costs nothing
    F6 E1 0D 9B ssssssss - write a sector, repeat E4 after it
    A command which comes while the memory card is busy stops the firmware of the card. So E4 comes first every time. But after
    the end of a write is known, E4 never says "ready" again until something is read: every write ends with E3.
    Then the rule is the same everywhere: E4, command, and what was asked for can wait.
    The game starts a transfer itself (E5), and nobody waits after it. This is no problem with that rule.
    See docs/commands.md and src/ntrCardRomGameSd.cpp of LNH-team/dspico-firmware, zlib license like the driver for games in
    LNH-team/pico-loader. (C) 2025 LNH team, see third_party.txt.
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.equ	CMD_ASK, 0xe3
	.equ	CMD_FETCH, 0xe5

@ r0 - place for the command, r1 - sector, r2 - first byte. trash: r2
	.thumb_func
makeCommand:
	lsl	r2, #24
	str	r2, [r0]
	str	r1, [r0, #4]
	bx	lr

@ Waits until the card can take the next command. returns r6 - 0x40001a0. trash: r1-r5
	.thumb_func
cardPoll:
	ldr	r6, CARD_CR1
	mov	r4, #0x80
	strb	r4, [r6, #1]
	ldr	r5, ROMCTRL_R4
	ldr	r1, CARD_DATA_RD
cardPoll_again:
	ldr	r3, [r6, #4]
	cmp	r3, #0	@ CARD_BUSY
	blt	cardPoll_again
	mov	r3, #0xe4
	str	r3, [r6, #8]
	mov	r3, #0
	str	r3, [r6, #12]
	str	r5, [r6, #4]
	mov	r2, #0
cardPoll_busy:
	ldr	r3, [r6, #4]
	lsl	r4, r3, #8	@ CARD_DATA_READY
	bpl	cardPoll_skip
	ldr	r2, [r1]
cardPoll_skip:
	cmp	r3, #0
	blt	cardPoll_busy
	cmp	r2, #0
	beq	cardPoll_again
	bx	lr

@ r0 - command to ask for a sector. It can be fetched after this
	.thumb_func
cardWaitReady:
	push	{r0-r7, lr}
	bl	cardPoll
	bl	ioRpgSendCommand_init
	ldr	r5, ROMCTRL_Ask
	str	r5, [r6, #4]
	bl	cardPoll
	mov	r5, #0xc0
	strb	r5, [r6, #1]
	pop	{r0-r7, pc}
