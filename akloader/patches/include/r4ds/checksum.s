/*
    checksum.s - original R4: commands have no checksum, only Ace3DS+ needs it

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.thumb_func
commandChecksum:
	bx	lr
