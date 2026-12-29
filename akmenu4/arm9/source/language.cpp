/*
    language.cpp
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
    Copyright (C) 2009 yellow wood goblin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include <nds.h>
#include "language.h"
#include "english_bin.h"

// language/English/language.txt is a part of the menu, for a memory card without the folder of languages
class cEnglish: public CIniFile
{
  public:
    cEnglish()
    {
      m_bReadOnly=true;
      const u32 size=*(const u32*)english_bin>>8; //packed by lz.py
      char* text=new char[size+4];
      decompress(english_bin,text,LZ77);
      for(u32 start=0,ii=0;ii<=size;++ii)
      {
        if(ii<size&&'\n'!=text[ii]&&'\r'!=text[ii]) continue;
        if(ii>start) m_FileContainer.push_back(std::string(text+start,ii-start));
        start=ii+1;
      }
      delete[] text;
    }
    bool Find(const std::string& aSection,const std::string& aItem,std::string& aText)
    {
      aText=GetString(aSection,aItem);
      return m_bLastResult;
    }
};

std::string cLanguageFile::Text(const std::string& aSection,const std::string& aItem)
{
  std::string text=CIniFile::GetString(aSection,aItem);
  if(m_bLastResult) return text;
  static cEnglish* english=NULL; //only if it is needed
  if(NULL==english) english=new cEnglish;
  return english->Find(aSection,aItem,text)?text:aItem;
}

bool stringComp(const std::string& item1,const std::string& item2)
{
  return strcasecmp(item1.c_str(),item2.c_str())<0;
}
