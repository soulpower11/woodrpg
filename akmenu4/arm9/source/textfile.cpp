/*
    textfile.cpp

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

#include "textfile.h"
#include <string.h>
#include <algorithm>

cTextFile::cTextFile(const std::string& aFileName,u32 aWidth,TWidth aSymbolWidth):
  _file(fopen(aFileName.c_str(),"rb")),_start(0),_size(0),_begin(0),_end(0),_width(aWidth),_symbolWidth(aSymbolWidth),_step(1),_big(false)
{
  if(!_file) return;
  setvbuf(_file,NULL,_IONBF,0); // there is a buffer here
  if(!fseek(_file,0,SEEK_END)) _end=ftell(_file);
  _buffer.resize(EBuffer);
  if(_end>=3&&0xef==at(0)&&0xbb==at(1)&&0xbf==at(2)) _begin=3;
  else if(_end>=2&&((0xff==at(0)&&0xfe==at(1))||(0xfe==at(0)&&0xff==at(1))))
  {
    _big=0xfe==at(0);
    _step=_begin=2;
    _end&=~1;
  }
}

cTextFile::~cTextFile()
{
  if(_file) fclose(_file);
}

u8 cTextFile::at(u32 aPosition)
{
  if(aPosition>=_end) return 0;
  if(aPosition<_start||aPosition>=_start+_size)
  {
    // a part before the position too, going up reads backwards
    const u32 page=aPosition&~(EBuffer/4-1);
    _start=page>=EBuffer/2?page-EBuffer/2:0;
    _size=std::min<u32>(EBuffer,_end-_start);
    size_t size=0;
    if(!fseek(_file,_start,SEEK_SET)) size=fread(&_buffer[0],1,_size,_file);
    if(size<_size) memset(&_buffer[size],0,_size-size);
  }
  return _buffer[aPosition-_start];
}

u32 cTextFile::unit(u32 aPosition)
{
  if(1==_step) return at(aPosition);
  const u32 first=at(aPosition),second=at(aPosition+1);
  return _big?(first<<8|second):(second<<8|first);
}

u32 cTextFile::symbol(u32 aPosition,u32& aNext)
{
  // 0x80 to 0x9f of Windows-1252
  static const u16 windows[32]=
  {
    0x20ac,'?',0x201a,0x0192,0x201e,0x2026,0x2020,0x2021,0x02c6,0x2030,0x0160,0x2039,0x0152,'?',0x017d,'?',
    '?',0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x02dc,0x2122,0x0161,0x203a,0x0153,'?',0x017e,0x0178
  };
  const u32 code=unit(aPosition);
  aNext=aPosition+_step;
  if(2==_step)
  {
    if((code&0xf800)!=0xd800) return code;
    if((code&0xfc00)==0xd800&&aNext<_end&&(unit(aNext)&0xfc00)==0xdc00) aNext+=2;
    return '?';
  }
  if(code<0x80) return code;
  const u32 count=code>=0xf0&&code<0xf5?3:code>=0xe0&&code<0xf0?2:code>=0xc2&&code<0xe0?1:0;
  u32 value=code&(0x3f>>count);
  for(u32 ii=1;ii<=count;++ii)
  {
    const u8 more=at(aPosition+ii);
    if((more&0xc0)!=0x80) return code<0xa0?windows[code-0x80]:code;
    value=value<<6|(more&0x3f);
  }
  if(!count) return code<0xa0?windows[code-0x80]:code;
  aNext=aPosition+1+count;
  return value>0xffff||(value&0xf800)==0xd800?'?':value;
}

bool cTextFile::newLine(u32 aPosition,u32& aNext)
{
  const u32 code=unit(aPosition);
  if('\n'!=code&&'\r'!=code) return false;
  aNext=aPosition+_step;
  if('\r'==code&&aNext<_end&&'\n'==unit(aNext)) aNext+=_step;
  return true;
}

static std::string Utf8(u32 aCode)
{
  std::string res;
  if(aCode<0x80) res+=(char)aCode;
  else if(aCode<0x800)
  {
    res+=(char)(0xc0|aCode>>6);
    res+=(char)(0x80|(aCode&0x3f));
  }
  else
  {
    res+=(char)(0xe0|aCode>>12);
    res+=(char)(0x80|(aCode>>6&0x3f));
    res+=(char)(0x80|(aCode&0x3f));
  }
  return res;
}

u32 cTextFile::show(u32 aCode,std::string& aSymbol)
{
  static const struct {u16 code;char text[4];} similar[]=
  {
    {0x00a0," "},{0x2018,"'"},{0x2019,"'"},{0x201a,","},{0x201c,"\""},{0x201d,"\""},{0x201e,"\""},{0x2010,"-"},{0x2011,"-"},
    {0x2012,"-"},{0x2013,"-"},{0x2014,"-"},{0x2015,"-"},{0x2022,"*"},{0x2026,"..."},{0x2212,"-"}
  };
  aSymbol=Utf8(aCode);
  u32 width=_symbolWidth(aSymbol.c_str());
  if(width) return width;
  aSymbol="?";
  for(size_t ii=0;ii<sizeof(similar)/sizeof(similar[0]);++ii)
  {
    if(similar[ii].code==aCode) aSymbol=similar[ii].text;
  }
  return _symbolWidth(aSymbol.substr(0,1).c_str())*aSymbol.length();
}

u32 cTextFile::line(u32 aPosition,std::string* aText)
{
  std::string text,symbolText;
  u32 position=aPosition,width=0,breakPosition=0,next;
  size_t breakLength=0;
  bool word=false; // spaces at the start are no place for a break
  while(position<_end)
  {
    if(newLine(position,next))
    {
      position=next;
      break;
    }
    u32 code=symbol(position,next);
    if('\t'==code||0x3000==code) code=' ';
    if(code<' '||0x7f==code||0xfeff==code)
    {
      position=next;
      if(position-aPosition<ELine) continue;
      break;
    }
    u32 symbolWidth=show(code,symbolText);
    if('\t'==unit(position))
    {
      symbolText="    ";
      symbolWidth*=4;
    }
    if((width+symbolWidth>_width||position-aPosition>=ELine)&&text.length())
    {
      if(' '==code)
      {
        // the spaces between two lines are not shown
        while(next<_end&&(' '==unit(next)||'\t'==unit(next))&&next-position<ELine) next+=_step;
        position=next;
        if(position<_end&&newLine(position,next)) position=next;
      }
      else if(breakPosition)
      {
        text.resize(breakLength);
        position=breakPosition;
      }
      break;
    }
    text+=symbolText;
    width+=symbolWidth;
    position=next;
    if(' '!=code) word=true;
    if(word&&(' '==code||'-'==code||code>=0x2e80))
    {
      breakPosition=position;
      breakLength=text.length();
    }
  }
  if(aText) aText->swap(text);
  return position;
}

// start of the paragraph in which the unit before the position is
u32 cTextFile::paragraph(u32 aPosition)
{
  u32 position=aPosition;
  if(position>_begin&&'\n'==unit(position-_step)) position-=_step;
  if(position>_begin&&'\r'==unit(position-_step)) position-=_step;
  while(position>_begin&&aPosition-position<EParagraph)
  {
    const u32 code=unit(position-_step);
    if('\n'==code||'\r'==code) return position;
    position-=_step;
  }
  if(1==_step&&position>_begin) while(position<aPosition-1&&(at(position)&0xc0)==0x80) ++position;
  return position;
}

u32 cTextFile::back(u32 aPosition,u32 aLines)
{
  std::vector<u32> lines;
  u32 position=std::min(aPosition,_end);
  while(aLines&&position>_begin)
  {
    lines.clear();
    const u32 start=paragraph(position);
    for(u32 ii=start;ii<position;ii=line(ii,NULL)) lines.push_back(ii);
    if(lines.size()>=aLines) return lines[lines.size()-aLines];
    aLines-=lines.size();
    position=start;
  }
  return position;
}

u32 cTextFile::lineAt(u32 aPosition)
{
  if(aPosition<=_begin) return _begin;
  if(aPosition>=_end) return back(_end,1);
  if(2==_step) aPosition&=~1;
  return back(aPosition+_step,1);
}
