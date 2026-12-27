/*
    sd_read_data.s - Acekard 2, R4iTT and others with the same hardware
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
	.word	0xa7406004
ROMCTRL_Send:
	.word	0xa0406050
cmdRead:
	.word	0x120004d5
cmdStop:
	.word	0x0c0001d5
sdShift:				@ 0 - sdhc, 9 - address in bytes
	.word	0xdc0defb0
sdState:
	.word	0x027fff64
