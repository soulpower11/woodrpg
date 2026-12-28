/*
    bootloader_data.s - EDGE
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
	.include	"sd_core_data.s"
ROMCTRL_Read:
	.word	0xa1406000
fileMap:
	.word	0xdc0defa2
	.space	28
fileMap_shift:				@ log2 of sectors per cluster
	.word	0xdc0defac
fileMap_mask:				@ sectors per cluster - 1
	.word	0xdc0defad
fileMap_base:				@ sector of cluster 2
	.word	0xdc0defae
