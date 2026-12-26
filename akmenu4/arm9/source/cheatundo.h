// see cheatundo.cpp
#ifndef _CHEATUNDO_H_
#define _CHEATUNDO_H_
#include <nds.h>
#include <string>
bool WriteCheatUndo(int aFile,const std::string& aRomPath,u32 aCheatOffset,u32 aCheatSize);
#endif
