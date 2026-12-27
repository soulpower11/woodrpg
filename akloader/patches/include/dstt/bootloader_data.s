/*
    bootloader_data.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

BootLoader_arm7_target:
	.word	0x23fc000
arm9LockAddr2:
	.word	0x27ffe24
Header:
	.word	0x027ff100
CARD_CR1:
	.word	0x40001a0
CARD_DATA_RD:
	.word	0x4100010
ROMCTRL_R4:
	.word	0xa7180000
ROMCTRL_Read:
	.word	0xa1180000
cmdStop:
	.word	0x00010c00
sdShift:				@ 0 - sdhc, 9 - address in bytes
	.word	0xdc0defb0
fileMap:
	.word	0xdc0defa2
	.space	28
fileMap_shift:				@ log2 of sectors per cluster
	.word	0xdc0defac
fileMap_mask:				@ sectors per cluster - 1
	.word	0xdc0defad
fileMap_base:				@ sector of cluster 2
	.word	0xdc0defae
