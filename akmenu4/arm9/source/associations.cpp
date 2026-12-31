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
#include <algorithm>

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
  static char buffer[1024];
  std::string section;
  while(f&&fgets(buffer,sizeof(buffer),f))
  {
    std::string line=trim(buffer);
    if(!line.size()||';'==line[0]||'#'==line[0]) continue;
    if('['==line[0])
    {
      size_t end=line.find(']');
      section=line.npos==end?std::string(""):"."+lower(trim(line.substr(1,end-1)));
      if("."==section||".nds"==section||".ids"==section) section=""; //these are started by the menu itself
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
      if(value.size()&&it->second.launchers.end()==std::find(it->second.launchers.begin(),it->second.launchers.end(),value)) it->second.launchers.push_back(value);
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
  if(f) fclose(f);
  // file|program, | is never a part of a name
  f=fopen(SFN_OPEN_WITH,"rb");
  while(f&&fgets(buffer,sizeof(buffer),f))
  {
    const std::string line=trim(buffer);
    const size_t pos=line.find('|');
    if(line.npos!=pos&&pos&&pos+1<line.size()) _choices[line.substr(0,pos)]=line.substr(pos+1);
  }
  if(f) fclose(f);
}

std::string cAssociations::Extension(const std::string& aFileName)
{
  const size_t dot=aFileName.find_last_of("./");
  return aFileName.npos==dot||'.'!=aFileName[dot]?std::string(""):lower(aFileName.substr(dot));
}

std::vector<std::string> cAssociations::Launchers(const std::string& aFileName) const
{
  cItems::const_iterator it=_items.find(Extension(aFileName));
  return it==_items.end()?std::vector<std::string>():it->second.launchers;
}

const std::string& cAssociations::Choice(const std::string& aFileOrExtension) const
{
  static const std::string none;
  cChoices::const_iterator it=_choices.find(aFileOrExtension);
  return it==_choices.end()?none:it->second;
}

void cAssociations::SetChoice(const std::string& aFileOrExtension,const std::string& aProgram)
{
  if(Choice(aFileOrExtension)==aProgram) return;
  if(aProgram.empty()) _choices.erase(aFileOrExtension); else _choices[aFileOrExtension]=aProgram;
  SaveChoices();
}

static std::string noSlash(const std::string& aName)
{
  return aName.size()&&'/'==aName[aName.size()-1]?aName.substr(0,aName.size()-1):aName;
}

void cAssociations::Moved(const std::string& aOldName,const std::string& aNewName)
{
  const std::string from=noSlash(aOldName),to=noSlash(aNewName);
  cChoices choices;
  bool changed=false;
  for(cChoices::const_iterator it=_choices.begin();it!=_choices.end();++it)
  {
    if(it->first==from||0==it->first.compare(0,from.size()+1,from+"/"))
    {
      changed=true;
      if(to.size()) choices[to+it->first.substr(from.size())]=it->second;
    }
    else choices.insert(*it);
  }
  if(!changed) return;
  _choices.swap(choices);
  SaveChoices();
}

void cAssociations::SaveChoices(void) const
{
  FILE* f=fopen(SFN_OPEN_WITH,"wb");
  if(!f) return;
  for(cChoices::const_iterator it=_choices.begin();it!=_choices.end();++it) fprintf(f,"%s|%s\r\n",it->first.c_str(),it->second.c_str());
  fclose(f);
}

void cAssociations::AddVisible(std::vector<std::string>& aExtensions) const
{
  for(cItems::const_iterator it=_items.begin();it!=_items.end();++it)
  {
    if(it->second.show&&it->second.launchers.size()) aExtensions.push_back(it->first);
  }
}
