/*
    request.s - EZ-Flash Parallel
    Commands have the number of sectors in the 4th byte and the sector in the last four:
    B9 00 00 nn ssssssss - prepare a read, repeated until the answer is 0. A request that has not been fetched yet stays,
                           the card ignores a new one until then
    BA 00 00 00 00000000 - fetch it
    BB 00 00 01 000000ii - data to buffer ii of the card
    BC 00 00 nn ssssssss - write the buffers, repeated until the answer is 0, about 10 ms for 1 to 4 sectors.
                           Needs a pause before the next command, see sd_write.s
    Commands follow the zlib licensed code of LNH-team/pico-loader for this card, (C) 2025 LNH team, see third_party.txt.
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.equ	CMD_ASK, 0xb9
	.equ	CMD_FETCH, 0xba

@ r0 - place for the command, r1 - sector, r2 - first byte. trash: r2
	.thumb_func
makeCommand:
	lsl	r2, #24
	add	r2, #1
	str	r2, [r0]
	str	r1, [r0, #4]
	bx	lr
