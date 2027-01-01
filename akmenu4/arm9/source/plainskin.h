/*
    plainskin.h

    This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
*/

#ifndef _PLAINSKIN_H_
#define _PLAINSKIN_H_

#include <nds.h>

// The look without a skin on the memory card: the colors of zelda, but to read without its pictures.
// The menu has it from plainskin.cpp, the in-game menu from statefile.cpp. Raise "look" if the in-game menu changes, then the files of all games get it
static const struct
{
  u16 frame,body,brown,grey,button,focus,bar,white,look;
} KPlain={RGB15(23,25,4),RGB15(30,29,22),RGB15(17,12,0),RGB15(8,8,8),RGB15(31,25,2),RGB15(17,12,0),RGB15(0,11,11),RGB15(31,31,31),2};
enum {KPlainBarY=172,KPlainStartW=56};

// from now on uisettings.ini and the pictures of the skin are made here if they are missing
void usePlainSkin();
bool isPlainSkin();

#endif
