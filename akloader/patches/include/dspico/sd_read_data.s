/*
    sd_read_data.s - DSpico
    Made from the version for Ace3DS+, Copyright (C) 2010 yellow wood goblin
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

CARD_COMMAND_0:
	.word	0x40001a8
CARD_CR1:
	.word	0x40001a0
ROMCTRL_Common:
	.word	0xa0446000
@ check in softreset start
CARD_DATA_RD:
	.word	0x4100010
CARD_ID:
	.word	0xfc2
@ check in softreset finish
sddStop:
	.word	0xd501000c
	.word	0
sddState:
	.word 	0xc0000000
	.word 	0
ROMCTRL_R4:
	.word	0xa7446000
ROMCTRL_Ask:
	.word	0xa0406000
