/*
    sd_write_data.s - Acekard 2, R4iTT and others with the same hardware
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

ROMCTRL_Push:
	.word	0xa0406000
cmdWrite:
	.word	0x180005d5
CARD_COMMAND_0:
	.word	0x40001a8
