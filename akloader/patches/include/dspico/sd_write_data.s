/*
    sd_write_data.s - DSpico
        This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

ROMCTRL_R4_Push:
	.word	0xe1486000
ROMCTRL_R4_Pull:
	.word	0xa1446000
CMD_WRITE:	@ one sector, the first and the last one
	.word	0xf6e10d9b
