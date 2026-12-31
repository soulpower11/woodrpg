/*
    associations.h - opens files with homebrew listed in __rpg/associations.ini

    [txt]
    launcher = fat0:/homebrew/reader.nds    (more lines: the menu asks)
    show = 1

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __ASSOCIATIONS_H__
#define __ASSOCIATIONS_H__

#include <string>
#include <map>
#include <vector>
#include "singleton.h"

class cAssociations
{
  public:
    cAssociations();
  public:
    // paths of the programs for this file
    std::vector<std::string> Launchers(const std::string& aFileName) const;
    // ending in small letters, ".gba", or empty string
    static std::string Extension(const std::string& aFileName);
    // extensions that are listed even in "nds only" mode
    void AddVisible(std::vector<std::string>& aExtensions) const;
  public:
    // what the user has chosen in the window "Open with", for one file or for all of an ending. It is in openwith.lst
    const std::string& Choice(const std::string& aFileOrExtension) const;
    void SetChoice(const std::string& aFileOrExtension,const std::string& aProgram); // empty: ask
    void Moved(const std::string& aOldName,const std::string& aNewName); // file or folder, new name is empty if it was deleted
  private:
    void SaveChoices(void) const;
  private:
    struct sItem
    {
      std::vector<std::string> launchers;
      bool show;
    };
    typedef std::map<std::string,sItem> cItems;
    cItems _items;
    typedef std::map<std::string,std::string> cChoices;
    cChoices _choices;
};

typedef t_singleton<cAssociations> associations_s;
inline cAssociations& associations() {return associations_s::instance();}

#endif
