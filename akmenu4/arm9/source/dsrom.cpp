/*
    dsrom.cpp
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

#include "dsrom.h"
#include "dbgtool.h"
#include "fileicons.h"
#include "icons.h"
#include "nds_banner_bin.h"
#include "unknown_nds_banner_bin.h"
#include "gbarom_banner_bin.h"
#include "icon_bg_bin.h"
#include "../../../akloader/share/gamecode.h"
#include "fileicons.h"
#include "globalsettings.h"
#include "timer.h"

// A picture with titles is 2 KB, too much for each game of a big folder. The last ones are kept, others are read again
static struct {u32 id; tNDSBanner* banner;} bannerCache[48];
static size_t bannerNext=0;

static tNDSBanner* findBanner(u32 aId)
{
  for(size_t ii=0;aId&&ii<sizeof(bannerCache)/sizeof(bannerCache[0]);++ii)
  {
    if(aId==bannerCache[ii].id) return bannerCache[ii].banner;
  }
  return NULL;
}

// Pictures that are part of the menu are packed by lz.py, they come to the same place. The address is the id
static const tNDSBanner& builtinBanner(const u8* aBanner)
{
#ifdef __BLOCKSDS__
  tNDSBanner* res=findBanner((u32)aBanner);
  if(res) return *res;
  static tNDSBanner spare;
  tNDSBanner*& banner=bannerCache[bannerNext].banner;
  if(!banner) banner=(tNDSBanner*)malloc(sizeof(tNDSBanner));
  bannerCache[bannerNext].id=banner?(u32)aBanner:0;
  res=banner?banner:&spare;
  bannerNext=(bannerNext+1)%(sizeof(bannerCache)/sizeof(bannerCache[0]));
  decompress(aBanner,res,LZ77);
  return *res;
#else
  return *(const tNDSBanner*)aBanner;
#endif
}

void DSRomInfo::useBanner(const u8* aBanner)
{
  _banner=aBanner;
}

bool DSRomInfo::loadBanner(FILE* aFile)
{
  static u32 lastId=0;
  const size_t place=bannerNext;
  tNDSBanner*& banner=bannerCache[place].banner;
  if(!banner) banner=(tNDSBanner*)malloc(sizeof(tNDSBanner));
  if(!banner) return false;
  bannerCache[place].id=0;
  if(fseek(aFile,_bannerOffset,SEEK_SET)||sizeof(tNDSBanner)!=fread(banner,1,sizeof(tNDSBanner),aFile)) return false;
  if(swiCRC16(0xffff,banner->icon,sizeof(tNDSBanner)-32)!=banner->crc) return false;
  if(!_bannerId) _bannerId=++lastId;
  bannerCache[place].id=_bannerId;
  bannerNext=(place+1)%(sizeof(bannerCache)/sizeof(bannerCache[0]));
  return true;
}

// Moving icon of the DSi, after the titles in the banner: up to 8 pictures, 8 palettes and 64 steps.
// Only the last ones are kept, there are never more on the screen
struct SMovingData
{
  u8 icons[8][512];
  u16 palettes[8][16];
  u16 steps[64]; // frames, bits 8-10 picture, 11-13 palette, 14 flip x, 15 flip y. 0: end
};
struct SMovingIcon
{
  u32 id;
  u32 frames; // all steps together
  double start;
  SMovingData data;
};
static SMovingIcon* movingCache[10];
static size_t movingNext=0;
enum {EMovingVersion=0x0103,EMovingOffset=0x1240,EMovingCrc=8};

static SMovingIcon* findMoving(u32 aId)
{
  for(size_t ii=0;aId&&ii<sizeof(movingCache)/sizeof(movingCache[0]);++ii)
  {
    if(movingCache[ii]&&aId==movingCache[ii]->id) return movingCache[ii];
  }
  return NULL;
}

static bool samePicture(const SMovingData& aData,u16 aStep1,u16 aStep2)
{
  if((aStep1^aStep2)&0xc000) return false;
  return 0==memcmp(aData.icons[(aStep1>>8)&7],aData.icons[(aStep2>>8)&7],sizeof(aData.icons[0]))
    &&0==memcmp(aData.palettes[(aStep1>>11)&7],aData.palettes[(aStep2>>11)&7],sizeof(aData.palettes[0]));
}

bool DSRomInfo::loadMovingIcon(void)
{
  SMovingIcon*& icon=movingCache[movingNext];
  if(!icon) icon=(SMovingIcon*)malloc(sizeof(SMovingIcon));
  if(!icon) return false;
  icon->id=0;
  FILE* f=fopen(_fileName.c_str(),"rb");
  if(!f) return false;
  SMovingData& data=icon->data;
  u16 crc=0;
  const bool read=0==fseek(f,_bannerOffset+EMovingCrc,SEEK_SET)&&sizeof(crc)==fread(&crc,1,sizeof(crc),f)
    &&0==fseek(f,_bannerOffset+EMovingOffset,SEEK_SET)&&sizeof(data)==fread(&data,1,sizeof(data),f);
  fclose(f);
  if(!read||swiCRC16(0xffff,&data,sizeof(data))!=crc) return false;
  bool moves=false; // some games have steps that all look the same
  icon->frames=0;
  for(size_t ii=0;ii<64&&data.steps[ii];++ii)
  {
    icon->frames+=data.steps[ii]&0xff;
    if(!samePicture(data,data.steps[0],data.steps[ii])) moves=true;
  }
  if(!moves||!icon->frames) return false;
  icon->start=timer().getTime();
  icon->id=_bannerId;
  movingNext=(movingNext+1)%(sizeof(movingCache)/sizeof(movingCache[0]));
  return true;
}

bool DSRomInfo::needsMovingIcon(void)
{
  if(EFalse==_isMoving||_extIcon>=0) return false;
  const tNDSBanner& still=banner();
  if(_banner||!_bannerId||still.version<EMovingVersion) _isMoving=EFalse;
  return EFalse!=_isMoving&&!findMoving(_bannerId);
}

bool DSRomInfo::startMovingIcon(void)
{
  if(needsMovingIcon()) _isMoving=loadMovingIcon()?ETrue:EFalse;
  return ETrue==_isMoving;
}

bool DSRomInfo::isMoving(void)
{
  return gs().Animation&&_extIcon<0&&!_banner&&findMoving(_bannerId);
}

DSRomInfo::SPicture DSRomInfo::picture(void)
{
  const tNDSBanner& still=banner();
  SPicture res={still.icon,still.palette,0,0};
  const SMovingIcon* icon=isMoving()?findMoving(_bannerId):NULL;
  if(!icon) return res;
  u32 frame=(u32)((timer().getTime()-icon->start)*60)%icon->frames;
  const u16* step=icon->data.steps;
  while(frame>=(*step&0xffu)) frame-=*step++&0xff;
  res.icon=icon->data.icons[(*step>>8)&7];
  res.palette=icon->data.palettes[(*step>>11)&7];
  res.flipX=(*step&BIT(14))?31:0;
  res.flipY=(*step&BIT(15))?31:0;
  return res;
}

bool DSRomInfo::loadDSRomInfo( const std::string & filename, bool loadBanner )
{
    _isDSRom = EFalse;
    _isHomebrew = EFalse;
    _bannerId = 0;
    _isMoving = EMayBe;
    useBanner( unknown_nds_banner_bin );
    FILE * f = fopen( filename.c_str(), "rb" );
    if( NULL == f )// 打开文件失败
    {
        return false;
    }


    union { tNDSHeader header; u8 sector[512]; }; // tNDSHeader has only 352 bytes
    if( 512 != fread( sector, 1, 512, f ) ) // 读文件头失败
    {
        dbg_printf( "read rom header fail\n" );
        fclose( f );
        return false;
    }

    ///////// ROM Header /////////
    u16 crc = swiCRC16( 0xFFFF, &header, 0x15E );
    if( crc != header.headerCRC16 ) // 文件头 CRC 错误，不是nds游戏
    {
        dbg_printf( "%s rom header crc error\n", filename.c_str() );
        fclose( f );
        return true;
    } else {
        _isDSRom = ETrue;
        _banner = NULL;
        if( header.arm7destination >= 0x037F8000 || 0x23232323 == gamecode(header.gameCode) ) {//23->'#'
            _isHomebrew = ETrue;
        }

    }

    ///////// saveInfo /////////
    memcpy( _saveInfo.gameTitle, header.gameTitle, 12 );
    memcpy( _saveInfo.gameCode, header.gameCode, 4 );
    _saveInfo.gameCRC = header.headerCRC16;
    saveManager().updateSaveInfoByInfo( _saveInfo, header.romversion );
    _romVersion=header.romversion;

    //dbg_printf( "save type %d\n", _saveInfo.saveType );

    ///////// banner /////////
    _bannerOffset = header.bannerOffset;
    if( 0 == _bannerOffset || !this->loadBanner( f ) ) useBanner( nds_banner_bin );

    fclose( f );
    return true;
}


void DSRomInfo::drawDSRomIcon( u8 x, u8 y, GRAPHICS_ENGINE engine )
{
    if(_extIcon>=0)
    {
      fileIcons().Draw(_extIcon,x,y,engine);
      return;
    }
    const SPicture picture = this->picture();
    bool skiptransparent=false;
    switch(_saveInfo.getIcon())
    {
      case SAVE_INFO_EX_ICON_TRANSPARENT:
        break;
      case SAVE_INFO_EX_ICON_AS_IS:
        skiptransparent=true;
        break;
      case SAVE_INFO_EX_ICON_FIRMWARE:
        gdi().maskBlt(icon_bg_bin,x,y,32,32,engine);
        break;
    }
    for( int tile=0; tile < 16; ++tile )
    {
        for( int pixel=0; pixel < 32; ++pixel )
        {
            u8 a_byte = picture.icon[(tile<<5)+pixel];

            //int px = (tile & 3) * 8 + (2 * pixel & 7);
            //int py = (tile / 4) * 8 + (2 * pixel / 8);
            int px = ((tile & 3) << 3) + ((pixel<<1) & 7);
            int py = ((tile >> 2) << 3) + (pixel >> 2);


            u8 idx1 = (a_byte & 0xf0) >> 4;
            if(skiptransparent||0!=idx1)
            {
                gdi().setPenColor( picture.palette[idx1], engine );
                gdi().drawPixel( ((px+1)^picture.flipX)+x, (py^picture.flipY)+y, engine );
            }

            u8 idx2 = (a_byte & 0x0f);
            if(skiptransparent||0!=idx2)
            {
                gdi().setPenColor( picture.palette[idx2], engine );
                gdi().drawPixel( (px^picture.flipX)+x, (py^picture.flipY)+y, engine );
            }
        }
    }
}

void DSRomInfo::drawDSRomIconMem( void * mem )
{
    if(_extIcon>=0)
    {
      fileIcons().DrawMem(_extIcon,mem);
      return;
    }
    const SPicture picture = this->picture();
    u16 * pmem = (u16 *)mem;
    bool skiptransparent=false;
    switch(_saveInfo.getIcon())
    {
      case SAVE_INFO_EX_ICON_TRANSPARENT:
        break;
      case SAVE_INFO_EX_ICON_AS_IS:
        skiptransparent=true;
        break;
      case SAVE_INFO_EX_ICON_FIRMWARE:
        cIcons::maskBlt((const u16*)icon_bg_bin,pmem);
        break;
    }
    for( int tile=0; tile < 16; ++tile )
    {
        for( int pixel=0; pixel < 32; ++pixel )
        {
            u8 a_byte = picture.icon[(tile<<5)+pixel];

            //int px = (tile & 3) * 8 + (2 * pixel & 7);
            //int py = (tile / 4) * 8 + (2 * pixel / 8);
            int px = ((tile & 3) << 3) + ((pixel<<1) & 7);
            int py = ((tile >> 2) << 3) + (pixel >> 2);


            u8 idx1 = (a_byte & 0xf0) >> 4;
            if(skiptransparent||0!=idx1)
            {
                pmem[(py^picture.flipY)*32+((px+1)^picture.flipX)] = picture.palette[idx1] | BIT(15);
                //gdi().setPenColor( picture.palette[idx1] );
                //gdi().drawPixel( px+1+x, py+y, engine );
            }

            u8 idx2 = (a_byte & 0x0f);
            if(skiptransparent||0!=idx2)
            {
                pmem[(py^picture.flipY)*32+(px^picture.flipX)] = picture.palette[idx2] | BIT(15);
                //gdi().setPenColor( picture.palette[idx2] );
                //gdi().drawPixel( px+x, py+y, engine );
            }
        }
    }
}

bool DSRomInfo::loadGbaRomInfo(const std::string& filename)
{
  _isGbaRom=EFalse;
  FILE* gbaFile=fopen(filename.c_str(),"rb");
  if(gbaFile)
  {
    sGBAHeader header;
    fread(&header,1,sizeof(header),gbaFile);
    fclose(gbaFile);
    if(header.is96h==0x96)
    {
      _isGbaRom=ETrue;
      memcpy(_saveInfo.gameCode,header.gamecode,4);
      _romVersion=header.version;
      useBanner(gbarom_banner_bin);
      return true;
    }
  }
  return false;
}

void DSRomInfo::load(void)
{
  if(_isDSRom==EMayBe) loadDSRomInfo(_fileName,true);
  if(_isGbaRom==EMayBe) loadGbaRomInfo(_fileName);
}

const tNDSBanner& DSRomInfo::banner(void)
{
  load();
  if(!_banner&&!_bannerId) useBanner(unknown_nds_banner_bin);
  if(_banner) return builtinBanner(_banner);
  const tNDSBanner* res=findBanner(_bannerId);
  if(res) return *res;
  FILE* f=fopen(_fileName.c_str(),"rb");
  if(f)
  {
    if(loadBanner(f)) res=findBanner(_bannerId);
    fclose(f);
  }
  return res?*res:builtinBanner(nds_banner_bin);
}

SAVE_INFO_EX& DSRomInfo::saveInfo(void)
{
  load();
  return _saveInfo;
}

u8 DSRomInfo::version(void)
{
  load();
  return _romVersion;
}

bool DSRomInfo::isDSRom(void)
{
  load();
  return (_isDSRom==ETrue)?true:false;
}

bool DSRomInfo::isHomebrew(void)
{
  load();
  return (_isHomebrew==ETrue)?true:false;
}

bool DSRomInfo::isGbaRom(void)
{
  load();
  return (_isGbaRom==ETrue)?true:false;
}

void DSRomInfo::setExtIcon(const std::string& aValue)
{
  _extIcon=fileIcons().Icon(aValue);
};

void DSRomInfo::setBanner(const std::string& anExtIcon,const u8* aBanner)
{
  setExtIcon(anExtIcon);
  useBanner(aBanner);
}
