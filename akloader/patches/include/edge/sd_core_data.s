/*
    sd_core_data.s - EDGE
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

CARD_CR1:
	.word	0x40001a0
CARD_DATA_RD:
	.word	0x4100010
ROMCTRL_R4:
	.word	0xa7406000
cardReadyMask:
	.word	0x01010101
cmdRead:
	.word	0x00520200 + EC_SD
cmdNext:
	.word	0x00000600 + EC_SD
cmdStop:
	.word	0x004c0000 + (EC_ANSWER << 8) + EC_SD
sdShift:				@ low byte: 0 - sdhc, 9 - address in bytes. Upper half: address of the memory card
	.word	0xdc0defb0
