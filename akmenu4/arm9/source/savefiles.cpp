/*
    savefiles.cpp - save files and backups which belong to a game

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include <nds.h>
#include <string>
#include <vector>
#include <algorithm>
#include <elm.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#include <sys/stat.h>
#include <sys/iosupport.h>
#include "savefiles.h"
#include "files.h"
#include "statefile.h"
#include "dsrom.h"
#include "savemngr.h"
#include "globalsettings.h"
#include "language.h"
#include "msgbox.h"

using namespace akui;

static std::string Folder(const std::string& aPath)
{
  return aPath.substr(0,aPath.find_last_of('/')+1);
}

static std::string Name(const std::string& aPath)
{
  return aPath.substr(aPath.find_last_of('/')+1);
}

static bool IsGame(const std::string& aName)
{
  if(aName.size()<=4) return false;
  const char* ext=aName.c_str()+aName.size()-4;
  return !strcasecmp(ext,".nds")||!strcasecmp(ext,".ids")||!strcasecmp(ext,".gba");
}

static bool Exists(const std::string& aName)
{
  struct stat st;
  return 0==stat(aName.c_str(),&st);
}

static const char* SkipNumber(const char* aText)
{
  return ('.'==aText[0]&&aText[1]>='1'&&aText[1]<='3'&&'.'==aText[2])?aText+2:aText;
}

// "Game" and "Game.2.sav.1.bak": true
static bool Fits(const std::string& aBase,const std::string& aName)
{
  if(strncasecmp(aBase.c_str(),aName.c_str(),aBase.size())) return false;
  const char* rest=SkipNumber(aName.c_str()+aBase.size());
  if(strncasecmp(rest,".sav",4)) return false;
  rest+=4;
  return !*rest||!strcasecmp(SkipNumber(rest),".bak");
}

static bool IsGba(const std::string& aGame) // its save is always Game.gba.sav
{
  return !strcasecmp(aGame.c_str()+aGame.size()-4,".gba");
}

static bool FitsShort(const std::string& aGame,const std::string& aName)
{
  return !IsGba(aGame)&&Fits(aGame.substr(0,aGame.size()-4),aName);
}

static std::string Base(const std::string& aGame,bool aShort)
{
  return aShort?aGame.substr(0,aGame.size()-4):aGame;
}

struct SSaveFile
{
  std::string name;
  bool isShort; // Game.sav, not Game.nds.sav
  bool shared; // can be the one of other game in this folder too
};

// Looks at the folder once: it can be a big one
static void Find(const std::string& aFolder,const std::string& aGame,std::vector<SSaveFile>& aFiles)
{
  aFiles.clear();
  if(!IsGame(aGame)) return;
  DIR_ITER* dir=diropen(aFolder.c_str());
  if(NULL==dir) return;
  std::vector<std::string> games;
  static char name[MAX_FILENAME_LENGTH];
  struct stat st;
  while(0==dirnext(dir,name,&st))
  {
    if(st.st_mode&S_IFDIR) continue;
    const std::string file=name;
    if(IsGame(file))
    {
      // only names that begin in the same way can have the same save file
      if(strcasecmp(name,aGame.c_str())&&(!strncasecmp(name,aGame.c_str(),std::min(file.size(),aGame.size())-4))) games.push_back(file);
    }
    else if(Fits(aGame,file)) aFiles.push_back({file,false,false});
    else if(FitsShort(aGame,file)) aFiles.push_back({file,true,false});
  }
  dirclose(dir);
  for(size_t ii=0;ii<aFiles.size();++ii)
  {
    for(size_t jj=0;jj<games.size();++jj)
    {
      if(Fits(games[jj],aFiles[ii].name)||FitsShort(games[jj],aFiles[ii].name)) aFiles[ii].shared=true;
    }
  }
}

std::string BackupName(const std::string& aSaveName,u32 aNumber)
{
  std::string name=aSaveName;
  if(aNumber)
  {
    name+='.';
    name+=(char)('0'+aNumber);
  }
  return name+".bak";
}

std::string FileDate(const std::string& aName)
{
  struct stat st;
  if(stat(aName.c_str(),&st)) return "";
  const struct tm* date=gmtime(&st.st_mtime);
  std::string months=LANG("saves","months")+" "; // twelve names
  for(int ii=0;ii<date->tm_mon&&months.find(' ')!=months.npos;++ii) months.erase(0,months.find(' ')+1);
  return formatString("%d %s %d, %02d:%02d",date->tm_mday,months.substr(0,months.find(' ')).c_str(),date->tm_year+1900,date->tm_hour,date->tm_min);
}

void CopyDate(const std::string& aSource,const std::string& aDest)
{
  struct stat st;
  if(stat(aSource.c_str(),&st)) return;
  struct utimbuf times;
  times.actime=times.modtime=st.st_mtime;
  utime(aDest.c_str(),&times);
}

// aSource gets the name aDest. The file which was there is only deleted if this works
static bool Swap(const std::string& aSource,const std::string& aDest)
{
  const std::string old=aDest+".old";
  const bool replace=Exists(aDest);
  if(replace)
  {
    unlink(old.c_str());
    if(rename(aDest.c_str(),old.c_str())) return false;
  }
  if(rename(aSource.c_str(),aDest.c_str()))
  {
    if(replace) rename(old.c_str(),aDest.c_str());
    return false;
  }
  if(replace) unlink(old.c_str());
  return true;
}

// EZ-Flash Parallel writes slowly, and its driver leaves out what is on the card already. Most of a save is the same as in an older one: so
// aOld, a backup which is deleted anyway, gets the name aPart and the new data is written over it. Other cards make a new file, aOld stays until the end
static bool Reuse(const std::string& aOld,const std::string& aPart,const std::string& aSource)
{
#if defined(_STORAGE_ezp)
  if(aOld==aSource||!Exists(aOld)||getFileSize(aOld)!=getFileSize(aSource)||!getFileSize(aOld)||cSaveManager::TooManyPieces(aOld)) return false;
  unlink(aPart.c_str());
  return 0==rename(aOld.c_str(),aPart.c_str());
#else
  return false;
#endif
}

static bool CopyTo(const std::string& aSource,const std::string& aDest,const std::string& aOld)
{
  const std::string part=aDest+".tmp";
  const bool over=Reuse(aOld,part,aSource);
  if(copyFile(aSource,part,true,0,over)&&getFileSize(part)==getFileSize(aSource))
  {
    CopyDate(aSource,part);
    if(Swap(part,aDest)) return true;
  }
  unlink(part.c_str());
  return false;
}

bool ReplaceFile(const std::string& aSource,const std::string& aDest)
{
  const bool backup=aDest.size()>4&&!strcasecmp(aDest.c_str()+aDest.size()-4,".bak"); // never a save which is in use
  return CopyTo(aSource,aDest,backup?aDest:"");
}

bool RestoreSave(const std::string& aSaveName,u32 aNumber)
{
  const std::string source=BackupName(aSaveName,aNumber),old=BackupName(aSaveName,0),part=aSaveName+".tmp";
  unlink(part.c_str());
  if(aNumber?!CopyTo(source,part,Exists(aSaveName)?old:""):0!=rename(source.c_str(),part.c_str())) return false;
  const bool replace=Exists(aSaveName);
  bool res=!replace||Swap(aSaveName,old);
  if(res)
  {
    res=0==rename(part.c_str(),aSaveName.c_str());
    if(!res&&replace) rename(old.c_str(),aSaveName.c_str());
  }
  if(!res)
  {
    if(aNumber) unlink(part.c_str()); else rename(part.c_str(),old.c_str());
  }
  return res;
}

static bool Allowed(u8 aSetting,const char* aSection,const char* aTitle,const std::string& aText,u32 aStyle)
{
  if(cGlobalSettings::ESavesAsk!=aSetting) return cGlobalSettings::ESavesYes==aSetting;
  return ID_YES==messageBox(NULL,LANG(aSection,aTitle),aText,aStyle);
}

void PasteSaves(const std::string& aRom,const std::string& aNewRom,bool aMove)
{
  const std::string from=Folder(aRom),to=Folder(aNewRom);
  if(IsGame(Name(aRom))&&!StateFile(aRom).empty()) // save from before a loaded state: both games have the same state file
  {
    DSRomInfo info;
    info.MayBeDSRom(aNewRom);
    if(info.isDSRom()) WriteStateBackup(aRom,cSaveManager::generateSaveName(aRom,info.saveInfo().getSlot()));
  }
  std::vector<SSaveFile> files;
  Find(from,Name(aRom),files);
  if(files.empty()) return;
  if(!Allowed(gs().copySaves,"saves","title",LANG("saves",aMove?"move":"copy"),MB_YES|MB_NO)) return;
  for(size_t ii=0;ii<files.size();++ii)
  {
    if(!Exists(to+files[ii].name)) continue;
    if(ID_YES!=messageBox(NULL,LANG("saves","title"),LANG("saves",aMove?"replace move":"replace copy"),MB_YES|MB_NO)) return;
    break;
  }
  for(size_t ii=0;ii<files.size();++ii)
  {
    const std::string source=from+files[ii].name,dest=to+files[ii].name;
    const bool res=(aMove&&!files[ii].shared)?Swap(source,dest):ReplaceFile(source,dest);
    if(!res)
    {
      messageBox(NULL,LANG("saves","title"),formatString(LANG("saves","failed").c_str(),files[ii].name.c_str()),MB_OK);
      return;
    }
  }
}

void DeleteSaves(const std::string& aRom)
{
  const std::string folder=Folder(aRom);
  std::vector<SSaveFile> files;
  Find(folder,Name(aRom),files);
  u32 count=0;
  for(size_t ii=0;ii<files.size();++ii) if(!files[ii].shared) ++count;
  if(count&&Allowed(gs().deleteSaves,"saves","title",formatString(LANG("saves","delete").c_str(),count),MB_DELETE_KEEP))
  {
    for(size_t ii=0;ii<files.size();++ii) if(!files[ii].shared) unlink((folder+files[ii].name).c_str());
  }
  if(!IsGame(Name(aRom))) return;
  const std::string states=StateFile(aRom);
#if defined(_STORAGE_ncard)
  if(!states.empty()) unlink(states.c_str()); //no states in it, only what the in-game menu reads
  return;
#endif
  if(!states.empty()&&Allowed(gs().deleteSaves,"patches","rts",formatString(LANG("saves","delete states").c_str(),(getFileSize(states)+524288)>>20),MB_DELETE_KEEP)) unlink(states.c_str());
}

bool HasOldNames(const std::string& aRom)
{
  std::vector<SSaveFile> files;
  Find(Folder(aRom),Name(aRom),files);
  for(size_t ii=0;ii<files.size();++ii) if(files[ii].isShort!=gs().saveExt&&!files[ii].shared) return true;
  return false;
}

bool RenameSaves(const std::string& aRom)
{
  const std::string folder=Folder(aRom),game=Name(aRom);
  std::vector<SSaveFile> files;
  Find(folder,game,files);
  for(int pass=0;pass<2;++pass) // first look, then rename: all of them or nothing
  {
    for(size_t ii=0;ii<files.size();++ii)
    {
      if(files[ii].isShort==gs().saveExt||files[ii].shared) continue;
      const std::string dest=folder+Base(game,gs().saveExt)+files[ii].name.substr(Base(game,files[ii].isShort).size());
      if(!pass)
      {
        if(!Exists(dest)) continue;
        messageBox(NULL,LANG("saves","title"),formatString(LANG("saves","rename exists").c_str(),Name(dest).c_str()),MB_OK);
        return false;
      }
      if(rename((folder+files[ii].name).c_str(),dest.c_str()))
      {
        messageBox(NULL,LANG("saves","title"),formatString(LANG("saves","failed").c_str(),files[ii].name.c_str()),MB_OK);
        return true; // some can have the new name
      }
    }
  }
  return true;
}
