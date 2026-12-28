/*
    sd_write_data.s - EDGE
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

ROMCTRL_Read:
	.word	0xa1406000
ROMCTRL_Write:
	.word	0xe1406000
cmdWrite:
	.word	0x005803a0
cmdStatus:
	.word	0x004d01a0
CARD_COMMAND_0:
	.word	0x40001a8
