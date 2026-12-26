/*
    associations.cpp - opens files with homebrew listed in __rpg/associations.ini

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "associations.h"
#include <nds.h>
#include "systemfilenames.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

static std::string trim(const std::string& aText)
{
  const char* spaces=" \t\r\n";
  size_t begin=aText.find_first_not_of(spaces),end=aText.find_last_not_of(spaces);
  return aText.npos==begin?std::string(""):aText.substr(begin,end-begin+1);
}

static std::string lower(std::string aText)
{
  for(size_t ii=0;ii<aText.size();++ii) aText[ii]=tolower((u8)aText[ii]);
  return aText;
}

cAssociations::cAssociations()
{
  FILE* f=fopen(SFN_ASSOCIATIONS,"rb");
  if(!f) return;
  static char buffer[1024];
  std::string section;
  while(fgets(buffer,sizeof(buffer),f))
  {
    std::string line=trim(buffer);
    if(!line.size()||';'==line[0]||'#'==line[0]) continue;
    if('['==line[0])
    {
      size_t end=line.find(']');
      section=line.npos==end?std::string(""):"."+lower(trim(line.substr(1,end-1)));
      if("."==section||".nds"==section||".gba"==section) section=""; //these are started by the menu itself
      continue;
    }
    size_t pos=line.find('=');
    if(line.npos==pos||!section.size()) continue;
    std::string key=lower(trim(line.substr(0,pos))),value=trim(line.substr(pos+1));
    if("launcher"==key)
    {
      cItems::iterator it=_items.find(section);
      if(it==_items.end())
      {
        sItem item;
        item.show=false;
        it=_items.insert(std::make_pair(section,item)).first;
      }
      it->second.launcher=value;
    }
    else if("show"==key)
    {
      cItems::iterator it=_items.find(section);
      if(it==_items.end())
      {
        sItem item;
        it=_items.insert(std::make_pair(section,item)).first;
      }
      it->second.show=(0!=atoi(value.c_str()));
    }
  }
  fclose(f);
}

std::string cAssociations::Launcher(const std::string& aFileName) const
{
  size_t dot=aFileName.find_last_of("./");
  if(aFileName.npos==dot||'.'!=aFileName[dot]) return "";
  cItems::const_iterator it=_items.find(lower(aFileName.substr(dot)));
  return it==_items.end()?std::string(""):it->second.launcher;
}

void cAssociations::AddVisible(std::vector<std::string>& aExtensions) const
{
  for(cItems::const_iterator it=_items.begin();it!=_items.end();++it)
  {
    if(it->second.show&&it->second.launcher.size()) aExtensions.push_back(it->first);
  }
}
