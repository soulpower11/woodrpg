/*
    associations.h - opens files with homebrew listed in __rpg/associations.ini

    [txt]
    launcher = fat0:/homebrew/reader.nds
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
    // path of the program for this file or empty string
    std::string Launcher(const std::string& aFileName) const;
    // extensions that are listed even in "nds only" mode
    void AddVisible(std::vector<std::string>& aExtensions) const;
  private:
    struct sItem
    {
      std::string launcher;
      bool show;
    };
    typedef std::map<std::string,sItem> cItems;
    cItems _items;
};

typedef t_singleton<cAssociations> associations_s;
inline cAssociations& associations() {return associations_s::instance();}

#endif
