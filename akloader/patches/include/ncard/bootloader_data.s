/*
    bootloader_data.s - N-Card and its clones
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

BootLoader_arm7_target:
	.word	0x23fc000
arm9LockAddr2:
	.word	0x27ffe24
Header:
	.word	0x027ff100
CARD_CR1:
	.word	0x40001a0
CARD_DATA_RD:
	.word	0x4100010
ROMCTRL_Set:
	.word	0xaf000000	@ as KSetTiming in libioncard
ROMCTRL_Read:
	.word	0xb11802fe	@ KNCardTimingGame
fileStart:
	.word	0xdc0defa4	@ where the file starts in the table, see InstallReset()
tableCommands:
	.word	0x07000000
	.word	0xdc0defa3	@ 0x08000000 and the place of the table, see InstallReset()
	.word	0x09000000
	.word	0x0fb40000
.ifdef HOMEBREW
fileSum:
	.word	0xdc0defa5	@ see InstallExit()
SPI_CNT:
	.word	0x40001c0
spi_start:
	.word	0x8802		@ power management, one more byte follows
spi_end:
	.word	0x8002
.endif
