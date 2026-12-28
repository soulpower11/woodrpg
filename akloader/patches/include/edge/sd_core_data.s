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
	.word	0x005202a0
cmdNext:
	.word	0x000006a0
cmdStop:
	.word	0x004ca1a0
sdShift:				@ low byte: 0 - sdhc, 9 - address in bytes. Upper half: address of the memory card
	.word	0xdc0defb0
