/*
    sd_write_data.s
    Copyright (C) 2010 yellow wood goblin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

.ifdef WOOD162
	.equ	READ, 0xab030011
	.equ	WRITE, 0xab050018
	.include	"include/ak_core/sd_write_data.s"
saveSdhc:
	.word	0xEFC0DE91	@ 0 - sdhc, 9 - sd
saveClusterShift:
	.word	0xEFC0DE92
saveClusterMask:
	.word	0xEFC0DE93
.else
	.equ	READ, 0xab230011
	.equ	WRITE, 0xab250018
	.include	"include/ak_core/sd_write_data.s"
.endif
