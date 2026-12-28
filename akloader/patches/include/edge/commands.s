/*
    commands.s - EDGE and CycloDS Evolution, see libioedge/include/edge_commands.h
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.ifndef	EC_SD
	.ifdef	CYCLODS
	.equ	EC_SD, 0xc0
	.equ	EC_ANSWER, 0xc1
	.equ	EC_TAKE, 0xc2
	.equ	EC_GIVE, 0xc6
	.equ	EC_STATUS, 0xc7
	.else
	.equ	EC_SD, 0xa0
	.equ	EC_ANSWER, 0xa1
	.equ	EC_TAKE, 0xa2
	.equ	EC_GIVE, 0xa3
	.equ	EC_STATUS, 0xb1
	.endif
	.endif
