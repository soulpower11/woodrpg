/*
    edge_commands.h - EDGE and CycloDS Evolution. The same hardware for the console, only the first bytes of the commands are different

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __EDGE_COMMANDS_H__
#define __EDGE_COMMANDS_H__

#ifdef _KERNEL_cyclods
#define EC_SD 0xc0 // SD command
#define EC_ANSWER 0xc1 // fetch the answer, also the form of an SD command that ends a read
#define EC_TAKE 0xc2 // fetch 512 bytes
#define EC_GIVE 0xc6 // 512 bytes to the card
#define EC_STATUS 0xc7
#define EC_SPEED 0xc3
#define EC_STOP_WRITE 0xc5 // form of an SD command that ends a write
#else
#define EC_SD 0xa0
#define EC_ANSWER 0xa1
#define EC_TAKE 0xa2
#define EC_GIVE 0xa3
#define EC_STATUS 0xb1
#define EC_SPEED 0xb2
#define EC_STOP_WRITE 0xa5
#endif

#endif
