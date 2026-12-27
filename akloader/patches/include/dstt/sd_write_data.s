/*
    sd_write_data.s - DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI and LNH-team/pico-loader for this hardware.
    (C) 2023 lifehackerhansol, 2025 LNH team, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

ROMCTRL_Read:
	.word	0xa1180000
ROMCTRL_Write:
	.word	0xe1180000
cmdWrite:
	.word	0x00011800
CARD_COMMAND_0:
	.word	0x40001a8
