/*
    mainlist.cpp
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

//�

#include <sys/dir.h>
#include <elm.h>
#define ATTRIB_HID 0x02
#include "mainlist.h"
#include "files.h"
#include "dbgtool.h"
#include "startmenu.h"
#include "systemfilenames.h"
#include "romloader.h"
#include "windowmanager.h"
#include "../../share/timetool.h"
#include "../../share/memtool.h"
#include "inifile.h"
#include "unknown_banner_bin.h"
#include "nds_banner_bin.h"
#include "unknown_nds_banner_bin.h"
#include "nds_save_banner_bin.h"
#include "txt_banner_bin.h"
#include "music_banner_bin.h"
#include "picture_banner_bin.h"
#include "video_banner_bin.h"
#include "nes_banner_bin.h"
#include "snes_banner_bin.h"
#include "gb_banner_bin.h"
#include "gbc_banner_bin.h"
#include "md_banner_bin.h"
#include "zip_banner_bin.h"
#include "nand_banner_bin.h"
#include "microsd_banner_bin.h"
#include "gba_banner_bin.h"
#include "folder_banner_bin.h"
#include "progresswnd.h"
#include "language.h"
#include "unicode.h"
#include "fontfactory.h"
#include "associations.h"

#include "../../../akloader/share/kernelfile.h"

using namespace akui;

cMainList::cMainList( s32 x, s32 y, u32 w, u32 h, cWindow * parent, const std::string & text )
: cListView( x, y, w, h, parent, text ),_showAllFiles(false),
#if defined(_STORAGE_rpg)
_topCount(4),_topuSD(1),_topSlot2(2),_topFavorites(3)
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
_topCount(3),_topuSD(0),_topSlot2(1),_topFavorites(2)
#endif
{
    _viewMode = VM_LIST;
    _activeIconScale = 1;
    _activeIcon.hide();
    _activeIcon.update();
    animationManager().addAnimation( &_activeIcon );
    dbg_printf("_activeIcon.init\n");
#if defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
  fifoSendValue32(FIFO_USER_01,MENU_MSG_SYSTEM);
  while(!fifoCheckValue32(FIFO_USER_02));
  u32 system=fifoGetValue32(FIFO_USER_02);
  if(2==system) //dsi
  {
    _topCount=2;
    _topSlot2=2;
    _topFavorites=1;
  }
#endif
}

cMainList::~cMainList()
{}

int cMainList::init()
{
  CIniFile ini(SFN_UI_SETTINGS);
  _textColor=ini.GetInt("main list","textColor",RGB15(7,7,7));
  _textColorHilight=ini.GetInt("main list","textColorHilight",RGB15(31,0,31));
  _selectionBarColor1=ini.GetInt("main list","selectionBarColor1",RGB15(16,20,24));
  _selectionBarColor2=ini.GetInt("main list","selectionBarColor2",RGB15(20,25,0));
  _selectionBarOpacity=ini.GetInt("main list","selectionBarOpacity",100);

  //selectedRowClicked.connect(this,&cMainList::executeSelected);

  insertColumn(ICON_COLUMN,"icon",0);
  insertColumn(SHOWNAME_COLUMN,"showName",0);
  insertColumn(INTERNALNAME_COLUMN,"internalName",0);
  insertColumn(REALNAME_COLUMN,"realName",0); // hidden column for contain real filename
  insertColumn(SAVETYPE_COLUMN,"saveType",0);
  insertColumn(FILESIZE_COLUMN,"fileSize",0);
  insertColumn(SINGLELINE_COLUMN,"singleLine",0);

  setViewMode((cMainList::VIEW_MODE)gs().viewMode);

  _activeIcon.hide();

  return 1;
}

// name in the list, the ending of games can be hidden
static std::string listName(const std::string& aName)
{
    const size_t pos=aName.find_last_of('.');
    if(!gs().hideExtension||aName.npos==pos||0==pos) return aName;
    const char* ext=aName.c_str()+pos;
    return (strcasecmp(ext,".nds")&&strcasecmp(ext,".ids")&&strcasecmp(ext,".gba"))?aName:aName.substr(0,pos);
}

static bool nameComp( const std::string & item1, const std::string & item2 )
{
    int ret = strcasecmp( item1.c_str(), item2.c_str() );
    if( 0 == ret ) ret = item1.compare( item2 );
    return gs().sortDown ? ret > 0 : ret < 0;
}

static bool itemSortComp( const cListView::itemVector & item1, const cListView::itemVector & item2 ) {
    const std::string & fn1 = item1[cMainList::SHOWNAME_COLUMN].text();
    const std::string & fn2 = item2[cMainList::SHOWNAME_COLUMN].text();
    if( "../" == fn1 )
        return true;
    if( "../" == fn2 )
        return false;
    if( '/' == fn1[fn1.size()-1] && '/' == fn2[fn2.size()-1] )
        return nameComp( fn1, fn2 );
    if( '/' == fn1[fn1.size()-1] )
        return true;
    if( '/' == fn2[fn2.size()-1] )
        return false;

    return nameComp( fn1, fn2 );
}

static bool extnameFilter( const std::vector<std::string> & extNames, std::string extName )
{
    if( 0 == extNames.size() )
        return true;

    for( size_t i = 0; i < extName.size(); ++i )
        extName[i] = tolower( extName[i] );

    for( size_t i = 0; i < extNames.size(); ++i ) {
        if( extName == extNames[i] ) {
            return true;
        }
    }
    return false;
}

// files which only programs can open, see associations.h
static const struct {const char* extensions; const u8* banner;} knownFiles[]=
{
  {".mp3.ogg.wav.flac.aac.m4a.",music_banner_bin},
  {".jpg.jpeg.png.bmp.gif.",picture_banner_bin},
  {".avi.dpg.fv.mp4.",video_banner_bin},
  {".nes.fds.",nes_banner_bin},
  {".sfc.smc.",snes_banner_bin},
  {".gb.",gb_banner_bin},
  {".gbc.",gbc_banner_bin},
  {".gen.md.smd.",md_banner_bin},
  {".zip.",zip_banner_bin}
};

static const u8* knownFile(const std::string& aExtension)
{
  if(aExtension.length()<2) return NULL;
  for(size_t ii=0;ii<sizeof(knownFiles)/sizeof(knownFiles[0]);++ii)
  {
    if(strstr(knownFiles[ii].extensions,(aExtension+".").c_str())) return knownFiles[ii].banner;
  }
  return NULL;
}

bool cMainList::enterDir( const std::string & dirName )
{
    if( "..." == dirName ) // select RPG or SD card
    {
        removeAllRows();
        _romInfoList.clear();
        for( size_t i = 0; i < _topCount; ++i ) {
            std::vector< std::string > a_row;
            a_row.push_back( "" ); // make a space for icon
            DSRomInfo rominfo;
#if defined(_STORAGE_rpg)
            if( 0 == i ) {
                a_row.push_back( LANG("mainlist","flash memory") );
                a_row.push_back( "" );
                a_row.push_back( "fat0:/" );
                rominfo.setBanner("nand",nand_banner_bin);
            }
            else
#endif
            if( _topuSD == i ) {
#if defined(_STORAGE_ncard) //no microSD card, the files are in the card itself. The same names as for the Acekard R.P.G.
                a_row.push_back( LANG("mainlist","flash memory") );
                a_row.push_back( "" );
                a_row.push_back( SD_ROOT );
                rominfo.setBanner("nand",nand_banner_bin);
#else
                a_row.push_back( LANG("mainlist","microsd card") );
                a_row.push_back( "" );
                a_row.push_back( SD_ROOT );
                rominfo.setBanner("usd",microsd_banner_bin);
#endif
            } else if( _topSlot2 == i ) {
                a_row.push_back( LANG("mainlist","slot2 card") );
                a_row.push_back( "" );
                a_row.push_back( "slot2:/" );
                rominfo.setBanner("slot2",gba_banner_bin);
            } else if( _topFavorites == i ) {
                a_row.push_back( LANG("mainlist","favorites") );
                a_row.push_back( "" );
                a_row.push_back( "favorites:/" );
                rominfo.setBanner("folder",folder_banner_bin);
            }
            insertRow( i, a_row );
            _romInfoList.push_back( rominfo );
        }
        _currentDir = "";
        directoryChanged();
        return true;
    }

    if( "slot2:/" == dirName ) {
        _currentDir = "";
        directoryChanged();
        return true;
    }

    bool favorites=("favorites:/"==dirName);
    DIR_ITER* dir=NULL;

    if(!favorites)
    {
      dir = diropen( dirName.c_str() );

      if (dir == NULL) {
          if( SD_ROOT == dirName ) {
              std::string title = LANG( "sd card error", "title" );
              std::string sdError = LANG( "sd card error", "text" );
              messageBox( NULL, title, sdError, MB_OK );
          }
          dbg_printf ("Unable to open directory<%s>.\n", dirName.c_str() );
          return false;
      }
    }

    removeAllRows();
    _romInfoList.clear();

    std::vector< std::string > extNames;
    extNames.push_back( ".nds" );
    extNames.push_back( ".ids" );
    extNames.push_back( ".txt" );
    if( gs().showGbaRoms > 0 )
        extNames.push_back( ".gba" );
    if( gs().fileListType > 0 ) {
        extNames.push_back( ".sav" );
        if( cGlobalSettings::EFilesBackups == gs().fileListType ) extNames.push_back( ".bak" );
    }
    associations().AddVisible( extNames );
    if( _showAllFiles || cGlobalSettings::EFilesAll == gs().fileListType )
        extNames.clear();

    // insert 一堆文件, 两列，一列作为显示，一列作为真实文件名
    struct stat st;
    char longFilename[MAX_FILENAME_LENGTH];
    std::string extName;
    u8 attr=0;

    // list dir
    {
        cwl();
        if(favorites)
        {
          CIniFile ini(SFN_FAVORITES);

          std::vector<std::string> items;
          ini.GetStringVector("main","list",items,'|');
          for(size_t ii=0;ii<items.size();++ii)
          {
            u32 row_count=getRowCount();
            std::vector<std::string> a_row;
            a_row.push_back(""); // make a space for icon

            size_t pos=items[ii].rfind('/',items[ii].length()-2);
            if(pos==items[ii].npos)
            {
              a_row.push_back(listName(items[ii])); //show name
            }
            else
            {
              a_row.push_back(listName(items[ii].substr(pos+1,items[ii].npos))); //show name
            }
            a_row.push_back(""); // make a space for internal name

            a_row.push_back(items[ii]); //real name
            size_t insertPos(row_count);
            insertRow(insertPos,a_row);
            DSRomInfo rominfo;
            _romInfoList.push_back(rominfo);
          }
        }
        else if(dir)
        {
          while(dirnext(dir,longFilename,&st)==0)
          {
#ifdef __BLOCKSDS__
              attr=st.st_fat_attributes;
#else
              attr=st.st_spare4[0];
#endif
              std::string lfn( longFilename );

              // st.st_mode & S_IFDIR indicates a directory
              size_t lastDotPos = lfn.find_last_of( '.' );
              if( lfn.npos != lastDotPos )
                  extName = lfn.substr( lastDotPos );
              else
                  extName = "";

              dbg_printf( "%s: %s %s\n", (st.st_mode & S_IFDIR ? " DIR" : "FILE"), longFilename, extName.c_str() );
              bool showThis=(st.st_mode & S_IFDIR)?(strcmp(longFilename,".")&&strcmp(longFilename,"..")):extnameFilter( extNames, extName );
              showThis=showThis&&(_showAllFiles||gs().showHiddenFiles||(!(attr&ATTRIB_HID)&&!gs().isHiddenName(lfn)));
#if defined(_STORAGE_dspico) || defined(_STORAGE_ak2) || defined(_STORAGE_edge)
              // the kernel can not start itself from here
              if(!_showAllFiles&&!gs().showHiddenFiles&&dirName=="fat0:/"&&(!strcasecmp(longFilename,"_picoboot.nds")||!strcasecmp(longFilename,"akmenu4.nds")||!strcasecmp(longFilename,"wood.nds"))) showThis=false;
#endif
#if defined(KERNEL_ID)
              if(showThis&&!_showAllFiles&&!gs().showHiddenFiles)
              {
                const char* kernel=findWoodFile(SFN_KERNEL,SFN_KERNEL_SECOND);
                if(kernel&&!strcasecmp((dirName+longFilename).c_str(),kernel)) showThis=false;
              }
#endif

              // 如果有后缀名，或者是个目录，就push进去
              if(showThis) {
                  u32 row_count = getRowCount();
                  std::vector< std::string > a_row;
                  a_row.push_back( "" ); // make a space for icon
                  a_row.push_back((st.st_mode&S_IFDIR)?lfn:listName(lfn)); //show name
                  a_row.push_back( "" ); // make a space for internal name

                  a_row.push_back(dirName+lfn); //real name
                  if( st.st_mode & S_IFDIR ) {
                      a_row[SHOWNAME_COLUMN] += "/";
                      a_row[REALNAME_COLUMN] += "/";
                  }
                  size_t insertPos( row_count );
                  insertRow( insertPos, a_row );
                  DSRomInfo rominfo;
                  _romInfoList.push_back( rominfo );

              }
          }
          dirclose( dir );
        }
        std::sort( _rows.begin(), _rows.end(), itemSortComp );

        for( size_t ii = 0; ii < _rows.size(); ++ii )
        {
            ////_romInfoList.push_back( rominfo );

            // 这段代码会引起拷贝文件完成后的图标显示不正确，因为图标的内容还没有被读入，就去更新了active icon的内容
            //u8 percent = ii * 100 / _rows.size();
            //if( !(percent & 0x07) )
            //    progressWnd().setPercent( percent );


            DSRomInfo & rominfo = _romInfoList[ii];
            std::string filename = _rows[ii][REALNAME_COLUMN].text();
            size_t lastDotPos = filename.find_last_of( '.' );
            if( filename.npos != lastDotPos )
                extName = filename.substr( lastDotPos );
            else
                extName = "";
            for( size_t jj = 0; jj < extName.size(); ++jj )
                extName[jj] = tolower( extName[jj] );


            if( '/' == filename[filename.size()-1] )
            {
                rominfo.setBanner("folder",folder_banner_bin);
            }
            else
            {
              bool allowExt=true,allowUnknown=false;
              if( ".sav" == extName ) {
                  rominfo.setBanner( nds_save_banner_bin );
              } else if( ".gba" == extName ) {
                  rominfo.MayBeGbaRom(filename);
              } else if( ".txt" == extName ) {
                  rominfo.setBanner( txt_banner_bin );
              } else if( knownFile( extName ) ) {
                  rominfo.setBanner( knownFile( extName ) );
              } else if( ".nds" != extName && ".ids" != extName ) {
                  rominfo.setBanner( unknown_banner_bin );
                  allowUnknown=true;
              } else {
                  rominfo.MayBeDSRom(filename);
                  allowExt=false;
              }
              rominfo.setExtIcon(filename.substr(filename.find_last_of('/')+1));
              if(allowExt&&extName.length()&&!rominfo.isExtIcon()) rominfo.setExtIcon(extName.substr(1));
              if(allowUnknown&&!rominfo.isExtIcon()) rominfo.setExtIcon("unknown");
            }
        }
        _currentDir = dirName;
    }

    directoryChanged();

    return true;
}

void cMainList::onSelectChanged( u32 index )
{
    dbg_printf( "%s\n", _rows[index][3].text().c_str() );
}

void cMainList::onSelectedRowClicked( u32 index )
{
    const INPUT & input = getInput();
    //dbg_printf("%d %d", input.touchPt.px, _position.x );
    if( input.touchPt.px > _position.x && input.touchPt.px < _position.x + 32 )
        selectedRowHeadClicked( index );
}

void cMainList::onScrolled( u32 index )
{
    _activeIconScale = 1;
    //updateActiveIcon( CONTENT );
}

void cMainList::backParentDir()
{
    if( "..." == _currentDir )
        return;

    bool fat1=(SD_ROOT==_currentDir),favorites=("favorites:/"==_currentDir);
    if( "fat0:/" == _currentDir || fat1 || favorites || "/" == _currentDir ) {
        enterDir( "..." );
        if(fat1) selectRow(_topuSD);
        if(favorites) selectRow(_topFavorites);
        return;
    }

    size_t pos = _currentDir.rfind( "/", _currentDir.size() - 2 );
    std::string parentDir = _currentDir.substr( 0, pos + 1 );
    dbg_printf( "%s->%s\n", _currentDir.c_str(), parentDir.c_str() );

    std::string oldCurrentDir = _currentDir;

    if( enterDir( parentDir ) ) { // select last entered director
        for( size_t i = 0; i < _rows.size(); ++i ){
            if( parentDir + _rows[i][SHOWNAME_COLUMN].text() == oldCurrentDir ) {
                selectRow( i );
            }
        }
    }
}

std::string cMainList::getSelectedFullPath()
{
    if( !_rows.size() )
        return std::string("");
    return _rows[_selectedRowId][REALNAME_COLUMN].text();
}

std::string cMainList::getSelectedShowName()
{
    if( !_rows.size() )
        return std::string("");
    const std::string name=_rows[_selectedRowId][REALNAME_COLUMN].text(); // always with the ending
    if(name.size()&&'/'!=name[name.size()-1]) return name.substr(name.find_last_of('/')+1);
    return _rows[_selectedRowId][SHOWNAME_COLUMN].text();
}

bool cMainList::selectByPath( const std::string & fullPath )
{
    for( size_t i = 0; i < _rows.size(); ++i ) {
        if( _rows[i][REALNAME_COLUMN].text() == fullPath ) {
            selectRow( i );
            return true;
        }
    }
    return false;
}

void cMainList::reloadDir( void )
{
    const u32 first = _firstVisibleRowId, selected = _selectedRowId;
    const std::string path = getSelectedFullPath();
    if( !enterDir( getCurrentDir() ) || !_rows.size() ) return;
    scrollTo( first );
    _selectedRowId = _firstVisibleRowId;
    if( !selectByPath( path ) ) selectRow( selected );
}

bool cMainList::getRomInfo( u32 rowIndex, DSRomInfo & info ) const
{
    if( rowIndex < _romInfoList.size() ) {
        info = _romInfoList[rowIndex];
        return true;
    }
    else {
        return false;
    }
}

void cMainList::setRomInfo( u32 rowIndex, const DSRomInfo & info )
{
    if( !_romInfoList[rowIndex].isDSRom() )
        return;

    if( rowIndex < _romInfoList.size() ) {
        _romInfoList[rowIndex] = info;
    }
}

void cMainList::draw()
{
    updateInternalNames();
    cListView::draw();
    updateMovingIcons();
    updateActiveIcon( POSITION );
    drawIcons();
}

static void clippedBlt( const u16 * icon, s32 x, s32 y, s32 size, s32 clipTop, s32 clipBottom, GRAPHICS_ENGINE engine )
{
    const s32 skip = std::max( clipTop - y, (s32)0 ), height = std::min( size, clipBottom - y ) - skip;
    if( height > 0 ) gdi().maskBlt( icon + skip * size, x, y + skip, size, height, engine );
}

// half size icon, every pixel is the average of opaque pixels in 2x2 block
void drawSmallIcon( DSRomInfo & info, s32 x, s32 y, s32 clipTop, s32 clipBottom, GRAPHICS_ENGINE engine )
{
    static ALIGN(4) u16 icon[32*32];
    static ALIGN(4) u16 small[16*16];
    memset( icon, 0, sizeof(icon) );
    info.drawDSRomIconMem( icon );
    for( u32 row = 0; row < 16; ++row ) {
        for( u32 col = 0; col < 16; ++col ) {
            const u16 * src = icon + row * 64 + col * 2;
            const u16 pixels[4] = { src[0], src[1], src[32], src[33] };
            u32 r = 0, g = 0, b = 0, count = 0;
            for( u32 i = 0; i < 4; ++i ) {
                if( pixels[i] & BIT(15) ) {
                    r += pixels[i] & 31;
                    g += (pixels[i] >> 5) & 31;
                    b += (pixels[i] >> 10) & 31;
                    ++count;
                }
            }
            small[row*16+col] = count < 2 ? 0 : ( RGB15(r/count,g/count,b/count) | BIT(15) );
        }
    }
    clippedBlt( small, x, y, 16, clipTop, clipBottom, engine );
}

void cMainList::drawIcons()         // 直接画家算法画 icons
{
    if( VM_LIST != _viewMode ) {
        size_t total = drawnRowCount();
        const s32 clipTop = _position.y - 1, clipBottom = _position.y + _size.y;

        for( size_t i = 0; i < total; ++i ) {
            // 这里图像呈现比真正的 MAIN buffer 翻转要早，所以会闪一下
            // 解决方法是在 gdi().present 里边统一呈现翻转
            if( _firstVisibleRowId + i == _selectedRowId ) {
                if( _activeIcon.visible() ) {
                    continue;
                }
            }
            if( VM_SMALL == _viewMode ) {
                drawSmallIcon( _romInfoList[_firstVisibleRowId+i], _position.x, _position.y + (s32)i * _rowHeight - _scrollOffset + ((_rowHeight-16)>>1) - 1, clipTop, clipBottom, _engine );
                continue;
            }
            s32 itemX = _position.x + 1;
            s32 itemY = _position.y + (s32)i * _rowHeight - _scrollOffset + ((_rowHeight-32)>>1)  - 1;
            if( itemY < clipTop || itemY + 32 > clipBottom ) {
                static ALIGN(4) u16 icon[32*32];
                memset( icon, 0, sizeof(icon) );
                _romInfoList[_firstVisibleRowId+i].drawDSRomIconMem( icon );
                clippedBlt( icon, itemX, itemY, 32, clipTop, clipBottom, _engine );
                continue;
            }
            _romInfoList[_firstVisibleRowId+i].drawDSRomIcon( itemX, itemY, _engine );
        }
    }
}

void cMainList::setViewMode(VIEW_MODE mode)
{
  if(!_columns.size()) return;
  _viewMode=mode;
  _columns[SINGLELINE_COLUMN].width=0;
  switch(_viewMode)
  {
    case VM_LIST:
      _columns[ICON_COLUMN].width=0;
      _columns[SHOWNAME_COLUMN].width=250;
      _columns[INTERNALNAME_COLUMN].width=0;
      arangeColumnsSize();
      setRowHeight(15);
      break;
    case VM_ICON:
      _columns[ICON_COLUMN].width=36;
      _columns[SHOWNAME_COLUMN].width=214;
      _columns[INTERNALNAME_COLUMN].width=0;
      arangeColumnsSize();
      setRowHeight(38);
      break;
    case VM_INTERNAL:
      _columns[ICON_COLUMN].width=36;
      _columns[SHOWNAME_COLUMN].width=0;
      _columns[INTERNALNAME_COLUMN].width=214;
      arangeColumnsSize();
      setRowHeight(38);
      break;
    case VM_SMALL:
      _columns[ICON_COLUMN].width=20;
      _columns[SHOWNAME_COLUMN].width=0;
      _columns[INTERNALNAME_COLUMN].width=0;
      _columns[SINGLELINE_COLUMN].width=230;
      arangeColumnsSize();
      setRowHeight(19);
      break;
    default:
      break;
  }
  scrollTo(_selectedRowId-_visibleRowCount+1);
}

// after scrolling, only one for each picture of the screen so keys do not wait. The selected one is the first
void cMainList::updateMovingIcons(void)
{
    const INPUT & input = getInput();
    if( !gs().Animation || VM_LIST == _viewMode || _scrolling || input.keysHeld || input.touchHeld || getInputIdleMs() < 300 || !_romInfoList.size() ) return;
    if( _romInfoList[_selectedRowId].needsMovingIcon() ) {
        _romInfoList[_selectedRowId].startMovingIcon();
        return;
    }
    const size_t total = drawnRowCount();
    for( size_t i = 0; i < total; ++i ) {
        DSRomInfo & info = _romInfoList[_firstVisibleRowId+i];
        if( !info.needsMovingIcon() ) continue;
        info.startMovingIcon();
        return;
    }
}

void cMainList::updateActiveIcon( bool updateContent )
{
    const INPUT & temp =  getInput();
    bool allowAnimation = true;
    animateIcons(allowAnimation);

    //do not show active icon when hold key to list files. Otherwise the icon will not show correctly.
    if( getInputIdleMs() > 1000 && VM_LIST != _viewMode && VM_SMALL != _viewMode && allowAnimation && !_scrolling && _romInfoList.size() && 0 == temp.keysHeld && gs().Animation)
    {
        const bool visible = _activeIcon.visible();
        if( !visible || _romInfoList[_selectedRowId].isMoving() ) { // a moving icon has a new picture each time
            u8 backBuffer[32*32*2];
            zeroMemory( backBuffer, 32 * 32 * 2 );
            _romInfoList[_selectedRowId].drawDSRomIconMem( backBuffer );
            memcpy( _activeIcon.buffer(), backBuffer, 32 * 32 * 2 );
            _activeIcon.setBufferChanged();
            if( visible ) return;

            s32 itemX = _position.x;
            s32 itemY = _position.y + (_selectedRowId - _firstVisibleRowId) * _rowHeight + ((_rowHeight-32)>>1) - 1;
            _activeIcon.setPosition( itemX, itemY );
            _activeIcon.show();
            dbg_printf("sel %d ac ico x %d y %d\n", _selectedRowId, itemX, itemY );
            for( u8 i = 0; i < 8; ++i )
                dbg_printf("%02x", backBuffer[i] );
            dbg_printf("\n");
        }
    } else {
        if( _activeIcon.visible() ) {
            _activeIcon.hide();
            cwl();
        }
    }
}

std::string cMainList::getCurrentDir()
{
    return _currentDir;
}

// title from the banner that can be shown on the screen, or empty string
static std::string readableTitle(const tNDSBanner& banner)
{
  static const u8 order[]={0,1,0,2,3,4,5}; //[0] is replaced with current language, then english, japanese...
  for(size_t ii=0;ii<sizeof(order);++ii)
  {
    const u32 language=ii?order[ii]:gs().language;
    if(language>5) continue;
    const u16* title=banner.titles[language];
    u32 total=0,visible=0;
    for(size_t jj=0;jj<128&&title[jj];++jj)
    {
      if(title[jj]<=0x20||title[jj]==0x3000) continue;
      ++total;
      if(font().HasGlyph(title[jj])) ++visible;
    }
    if(visible&&visible*2>=total) return unicode_to_local_string(title,128,NULL);
  }
  return "";
}

static std::string joinLines(const std::string& text)
{
  std::string result; bool gap=false;
  for(size_t ii=0;ii<text.size();++ii)
  {
    if('\n'==text[ii]||'\r'==text[ii])
    {
      gap=true;
      continue;
    }
    if(gap&&result.size()) result+=" \xc2\xb7 ";
    gap=false;
    result+=text[ii];
  }
  return result;
}

void cMainList::updateInternalNames(void)
{
  if(_viewMode==VM_INTERNAL||_viewMode==VM_SMALL)
  {
    size_t total=drawnRowCount();
    for(size_t ii=0;ii<total;++ii)
    {
      if(0==_rows[_firstVisibleRowId+ii][INTERNALNAME_COLUMN].text().length())
      {
        std::string name;
        if(_romInfoList[_firstVisibleRowId+ii].isDSRom()&&_romInfoList[_firstVisibleRowId+ii].isOwnBanner()) name=readableTitle(_romInfoList[_firstVisibleRowId+ii].banner());
        if(!name.size()) name=_rows[_firstVisibleRowId+ii][SHOWNAME_COLUMN].text();
        _rows[_firstVisibleRowId+ii][INTERNALNAME_COLUMN].setText(name);
        _rows[_firstVisibleRowId+ii][SINGLELINE_COLUMN].setText(joinLines(_rows[_firstVisibleRowId+ii][INTERNALNAME_COLUMN].text()));
      }
    }
  }
}

bool cMainList::IsFavorites(void)
{
  return ("favorites:/"==_currentDir);
}


void cMainList::SwitchShowAllFiles(void)
{
  _showAllFiles=!_showAllFiles;
  reloadDir();
}
