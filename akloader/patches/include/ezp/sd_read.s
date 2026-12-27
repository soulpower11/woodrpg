/*
    sd_read.s - EZ-Flash Parallel
    Transfers are the same as on Ace3DS+, commands are in request.s
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.equ	NO_SEND, 1	@ ioRpgSendCommand is not used, there is little place
	.include	"sd_read_base.s"
	.include	"map.s"
	.align	2
fileMap:
	.word	0xdc0defa2
	.space	44
fileMap_shift:				@ log2 of sectors per cluster
	.word	0xdc0defac
fileMap_mask:				@ sectors per cluster - 1
	.word	0xdc0defad
fileMap_base:				@ sector of cluster 2
	.word	0xdc0defae
