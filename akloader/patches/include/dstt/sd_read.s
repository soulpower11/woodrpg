/*
    sd_read.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

	.include	"sd_read_base.s"
	.include	"ace3dsp/map.s"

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
