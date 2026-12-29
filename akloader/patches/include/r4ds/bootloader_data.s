/*
    bootloader_data.s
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

BootLoader_arm7_target:
	.word	0x23fc000
arm9LockAddr2:
	.word	0x27ffe24
SetMap:
	.word	0xdc0defb1	@ see acemaps.cpp
	.word	0xdc0defb2
ReadCommand:
	.word	0xdc0defb3	@ 0xbf or 0xb7, the kernel is encrypted or not
Header:	
	.word	0x027ff100
CARD_COMMAND_0:
	.word	0x40001a8
CARD_CR1:
	.word	0x40001a0
ROMCTRL_Common:
.ifdef PLAIN @ r4-dsl.net
	.word	0xa0184000
.else
	.word	0xa0586000
.endif
CARD_DATA_RD:
	.word	0x4100010
ROMCTRL_R4:
.ifdef PLAIN @ r4-dsl.net
	.word	0xa7184000
.else
	.word	0xa7586000
.endif
