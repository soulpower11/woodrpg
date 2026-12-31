/*
    menu.h - what the files of the menu need from the rest of it: name of the skin and the window with the progress.
    It is included before each of them, see build.sh

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __WOOD_STATES_MENU_H__
#define __WOOD_STATES_MENU_H__
// the windows and texts of the menu are not here
#define _AKUI_H_
#define _GDI_H_
#define _GLOBALSETTINGS_H_
#define _LANGUAGE_H_
#define _PROGRESSWND_H_
#include <nds.h>
#include <time.h>
#include <malloc.h>
#include <string>
#include <elm.h>
#include "systemfilenames.h"

#define COLOR u16
struct cGlobalSettings {std::string uiName;};
cGlobalSettings& gs();

// a bar under "Loading"
class cProgressWnd
{
  public:
    cProgressWnd(): iVisible(false) {};
    void setTipText(const std::string&) {};
    void show();
    void setPercent(u32 aPercent);
    bool isVisible() const {return iVisible;};
  private:
    bool iVisible;
};
cProgressWnd& progressWnd();
#define LANG(i,t) ""
struct cLanguage {std::string GetString(const std::string&,const std::string&,const std::string& aDefault) {return aDefault;}};
static inline cLanguage lang() {return cLanguage();}
#define LANGDEF(i,t,d) ""

bool getDiskSpaceInfo(const std::string& aDisk,u64& aTotal,u64& aUsed,u64& aFree);
enum {LZ77};
static inline void decompress(const void* aFrom,void* aTo,int) {swiDecompressLZSSWram((void*)aFrom,aTo);}

#include "uisettings.h"

extern const char* gCheatFile; // the one of the menu which started the game, not of Wood
#undef SFN_CHEATS
#define SFN_CHEATS gCheatFile
#endif
