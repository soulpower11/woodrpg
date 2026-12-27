/*
    sd_read_data.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

CARD_CR1:
	.word	0x40001a0
CARD_DATA_RD:
	.word	0x4100010
ROMCTRL_R4:
	.word	0xa7180000
cmdStop:
	.word	0x00010c00
sdShift:				@ 0 - sdhc, 9 - address in bytes
	.word	0xdc0defb0
sdState:
	.word	0x027fff64
