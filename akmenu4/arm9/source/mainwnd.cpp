/*
    mainwnd.cpp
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

#include "dbgtool.h"
#include "windowmanager.h"
#include "mainwnd.h"
#include "msgbox.h"
#include "systemfilenames.h"
#include "timer.h"
#include "../../share/timetool.h"
#include "../../share/fifotool.h"

#include "testcases.h"
#include "datetime.h"

#include "romloader.h"
#include "progresswnd.h"
#include "files.h"
#include "inifile.h"
#include "language.h"
#include "statefile.h"
#include "fontfactory.h"
#include "testcases.h"
#include "rominfownd.h"
#include "helpwnd.h"
#include "toolswnd.h"
#include "gbaloader.h"
#include "romlauncher.h"
#if defined(_STORAGE_ncard)
#include "ncardlauncher.h"
#endif
#include "openwithwnd.h"
#include "sdidentify.h"
#include "favorites.h"

#ifdef DEBUG
#include "iocmn.h"
#endif

#include <sys/iosupport.h>
#include <sys/stat.h>
#include <elm.h>

using namespace akui;

#include "../../../akloader/share/kernelfile.h"

#if defined(_STORAGE_r4)
static const char* KernelFile(void)
{
#if defined(KERNEL_ID)
  const char* name=findWoodFile(SFN_KERNEL,SFN_KERNEL_SECOND);
  if(name) return name;
#endif
#if defined(SFN_KERNEL_2)
  struct stat st;
  if(stat(SFN_KERNEL,&st)!=0) return SFN_KERNEL_2;
#endif
  return SFN_KERNEL;
}
#endif

cMainWnd::cMainWnd( s32 x, s32 y, u32 w, u32 h, cWindow * parent, const std::string & text ):
cForm( x, y, w, h, parent, text ),_mainList(NULL),_startMenu(NULL),_startButton(NULL),
_brightnessButton(NULL),_folderUpButton(NULL),_folderText(NULL),_processL(false),_noticeFrames(0)
{
}

cMainWnd::~cMainWnd()
{
  delete _folderText;
  delete _folderUpButton;
  delete _brightnessButton;
  delete _startButton;
  delete _startMenu;
  delete _mainList;
  windowManager().removeWindow(this);
}

void cMainWnd::init()
{
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    COLOR color = 0;
    std::string file("");
    std::string text("");
    CIniFile ini( SFN_UI_SETTINGS );

    // self init
    dbg_printf( "mainwnd init() %08x\n", this );
    loadAppearance( SFN_LOWER_SCREEN_BG );
    windowManager().addWindow( this );

    // init game file list
    //waitMs( 2000 );
    _mainList = new cMainList( 4, 20, 248, 152, this, "main list" );
    _mainList->setRelativePosition( cPoint(4, 20) );
    _mainList->init();
    _mainList->selectChanged.connect( this, &cMainWnd::listSelChange );
    _mainList->selectedRowClicked.connect( this, &cMainWnd::onMainListSelItemClicked );
    _mainList->selectedRowHeadClicked.connect( this, &cMainWnd::onMainListSelItemHeadClicked );
    _mainList->directoryChanged.connect( this, &cMainWnd::onFolderChanged );
    _mainList->animateIcons.connect( this, &cMainWnd::onAnimation );
    //_mainList->enterDir( "fat0:/" );
    addChildWindow( _mainList );
    dbg_printf( "mainlist %08x\n", _mainList );

    //waitMs( 1000 );

    // init start button
    x = ini.GetInt( "start button", "x", 0 );
    y = ini.GetInt( "start button", "y", 172 );
    w = ini.GetInt( "start button", "w", 48 );
    h = ini.GetInt( "start button", "h", 10 );
    color = ini.GetInt( "start button", "textColor", 0x7fff );
    file = ini.GetString( "start button", "file", "none" );
    text = ini.GetString( "start button", "text", "START" );
    if(file!="none")
    {
      file=SFN_UI_CURRENT_DIRECTORY+file;
    }
    if(text=="ini")
    {
      text=LANG("start menu","START");
    }
    //_startButton = new cButton( 0, 172, 48, 18, this, " Start" );
    _startButton = new cButton( x, y, w, h, this, text );
    _startButton->setStyle(cButton::press);
    _startButton->setRelativePosition( cPoint(x, y) );
    _startButton->loadAppearance( file );
    _startButton->clicked.connect( this, &cMainWnd::startButtonClicked );
    _startButton->setTextColor( color | BIT(15) );
    if(!ini.GetInt( "start button", "show", 1 )) _startButton->hide();
    addChildWindow( _startButton );

    // init brightness button
    x = ini.GetInt( "brightness btn", "x", 240 );
    y = ini.GetInt( "brightness btn", "y", 1 );
    w = ini.GetInt( "brightness btn", "w", 16 );
    h = ini.GetInt( "brightness btn", "h", 16 );
    _brightnessButton = new cButton( x, y, w, h, this, "" );
    _brightnessButton->setRelativePosition( cPoint(x, y) );
    _brightnessButton->loadAppearance( SFN_BRIGHTNESS_BUTTON );
    _brightnessButton->pressed.connect( this, &cMainWnd::brightnessButtonClicked );
    addChildWindow( _brightnessButton );

    x = ini.GetInt( "folderup btn", "x", 0 );
    y = ini.GetInt( "folderup btn", "y", 2 );
    w = ini.GetInt( "folderup btn", "w", 32 );
    h = ini.GetInt( "folderup btn", "h", 16 );
    _folderUpButton = new cButton( x, y, w, h, this, "" );
    _folderUpButton->setRelativePosition( cPoint(x, y) );
    _folderUpButton->loadAppearance( SFN_FOLDERUP_BUTTON );
    _folderUpButton->setSize( cSize(w,h) );
    _folderUpButton->pressed.connect( _mainList, &cMainList::backParentDir );
    addChildWindow( _folderUpButton );


    x = ini.GetInt( "folder text", "x", 20 );
    y = ini.GetInt( "folder text", "y", 2 );
    w = ini.GetInt( "folder text", "w", 160 );
    h = ini.GetInt( "folder text", "h", 16 );
    _folderText    = new cStaticText( x, y, w, h, this, "" );
    _folderText->setRelativePosition( cPoint(x, y) );
    _folderText->setTextColor( ini.GetInt( "folder text", "color", 0 ) );
    addChildWindow( _folderText );

    // init startmenu
    _startMenu = new cStartMenu( 160, 40, 61,108, this, "start menu" );
    //_startMenu->setRelativePosition( cPoint(160, 40) );
    _startMenu->init();
    _startMenu->itemClicked.connect( this, &cMainWnd::startMenuItemClicked );
    _startMenu->hide();
    _startMenu->setRelativePosition( _startMenu->position() );
    addChildWindow( _startMenu );
    //windowManager().addWindow( _startMenu );
    dbg_printf( "startMenu %08x\n", _startMenu );

    arrangeChildren();
}

void cMainWnd::draw()
{
    if(_noticeFrames&&0==--_noticeFrames) _folderText->setText(_folderName);
    cForm::draw();
}

void cMainWnd::listSelChange( u32 i )
{
#ifdef DEBUG
    //dbg_printf( "main list item %d\n", i );
    DSRomInfo info;
    if( _mainList->getRomInfo( i, info ) ) {
        char title[13] = {}; memcpy( title, info.saveInfo().gameTitle, 12 );
        char code[5] = {}; memcpy( code, info.saveInfo().gameCode, 4 );
        u16 crc = swiCRC16( 0xffff, ((unsigned char *)&(info.banner())) + 32, 0x840 - 32);
        dbg_printf( "%s %s %04x %d %04x/%04x\n",
            title, code, info.saveInfo().gameCRC, info.isDSRom(), info.banner().crc,crc );
        //dbg_printf("sizeof banner %08x\n", sizeof( info.banner() ) );
    }
#endif//DEBUG
}

void cMainWnd::startMenuItemClicked( s16 i )
{
    dbg_printf( "start menu item %d\n", i );
    //messageBox( this, "Power Off", "Are you sure you want to turn off ds?", MB_YES | MB_NO );

    if( START_MENU_ITEM_COPY == i ) {
        if( "" == _mainList->getSelectedFullPath() )
            return;
        struct stat st;
        stat( _mainList->getSelectedFullPath().c_str(), &st );
        if( st.st_mode & S_IFDIR ) {
            messageBox( this, LANG("no copy dir", "title"), LANG("no copy dir", "text"), MB_OK );
            return;
        }
        setSrcFile( _mainList->getSelectedFullPath(), SFM_COPY );
        showNotice( "copied", getSrcFile() );
    }

    else if( START_MENU_ITEM_CUT == i ) {
        if( "" == _mainList->getSelectedFullPath() )
            return;
        struct stat st;
        stat( _mainList->getSelectedFullPath().c_str(), &st );
        if( st.st_mode & S_IFDIR ) {
            messageBox( this, LANG("no copy dir", "title"), LANG("no copy dir", "text"), MB_OK );
            return;
        }
        setSrcFile( _mainList->getSelectedFullPath(), SFM_CUT );
        showNotice( "cut", getSrcFile() );
    }

    else if( START_MENU_ITEM_PASTE == i )
    {
        const std::string file=getSrcFile(); // it is empty after pasting
        if(file.empty())
        {
          showNotice("nothing to paste","");
          return;
        }
        bool ret=false;
        if(_mainList->IsFavorites())
        {
          ret=cFavorites::AddToFavorites(getSrcFile());
        }
        else
        {
          ret=copyOrMoveFile(_mainList->getCurrentDir());
        }
        if(ret) // refresh current directory
        {
          _mainList->reloadDir();
          showNotice("pasted",file);
        }
    }

    else if( START_MENU_ITEM_DELETE == i ) {
        std::string fullPath = _mainList->getSelectedFullPath();
        if( "" != fullPath )
        {
          bool ret=false;
          if(_mainList->IsFavorites())
          {
            ret=removeFavorite(fullPath);
          }
          else
          {
            ret=deleteFile(fullPath);
          }
          if(ret)
          {
            const bool favorites=_mainList->IsFavorites();
            _mainList->reloadDir();
            if(favorites) showNotice("removed",fullPath);
          }
        }
    }

    else if( START_MENU_ITEM_SETTING == i ) {
        showSettings();
    }

    else if( START_MENU_ITEM_INFO == i ) {
        showFileInfo();
    }

    else if( START_MENU_ITEM_HELP == i ) {
        cHelpWnd helpWnd;
        helpWnd.doModal();
    }
    else if( START_MENU_ITEM_TOOLS == i ) {
        cToolsWnd toolsWnd(_mainList->getSelectedFullPath(),_mainList->getSelectedShowName());
        toolsWnd.doModal();
    }
}

void cMainWnd::showNotice(const std::string& aKey,const std::string& aFileName)
{
    const size_t slash=aFileName.find_last_of('/');
    _folderText->setText(LANG("notice",aKey)+(aFileName.size()?" "+(aFileName.npos==slash?aFileName:aFileName.substr(slash+1)):""));
    _noticeFrames=120;
}

// adds the selected file, or removes it if it is there
void cMainWnd::switchFavorite(void)
{
    const std::string file=_mainList->getSelectedFullPath();
    if(file.empty()||'/'==file[file.size()-1]) return; // no folders
    if(!_mainList->IsFavorites()&&cFavorites::AddToFavorites(file))
    {
        showNotice("added",file);
        return;
    }
    if(!removeFavorite(file)) return;
    if(_mainList->IsFavorites()) _mainList->reloadDir();
    showNotice("removed",file);
}

bool cMainWnd::removeFavorite(const std::string& aFileName)
{
    if(gs().askFavorites)
    {
        const std::string name=aFileName.substr(aFileName.find_last_of('/')+1);
        const u32 answer=messageBox(this,LANG("remove favorite","title"),formatString(LANG("remove favorite","text").c_str(),name.c_str()),MB_YES_ALWAYS_NO);
        if(ID_NO==answer) return false;
        if(ID_ALWAYS==answer)
        {
            gs().askFavorites=false;
            gs().saveSettings();
        }
    }
    return cFavorites::RemoveFromFavorites(aFileName);
}

void cMainWnd::startButtonClicked()
{
    if( _startMenu->isVisible() )
    {
        _startMenu->hide();
    }
    else {
        if(!gs().lockStartMenu&&!askSafeMode())
        {
            _startMenu->setFavorites(_mainList->IsFavorites());
            _startMenu->show();
        }
    }
}

void cMainWnd::brightnessButtonClicked()
{
    gs().nextBrightness();
}

cWindow& cMainWnd::loadAppearance(const std::string & aFileName )
{
    return *this;
}

bool cMainWnd::process( const cMessage & msg )
{
    if( _startMenu->isVisible() ) return _startMenu->process( msg );

    bool ret = false;

    ret = cForm::process( msg );

    if( !ret ) {
        if( msg.id() > cMessage::keyMessageStart && msg.id()
            < cMessage::keyMessageEnd )
        {
            ret = processKeyMessage( (cKeyMessage &)msg );
        }

        if( msg.id() > cMessage::touchMessageStart && msg.id()
            < cMessage::touchMessageEnd )
        {
            ret = processTouchMessage( (cTouchMessage &)msg );
        }
    }
    return ret;
}

static void saveSettingsChecked()
{
  if(gs().saveSettings()) return;
  messageBox(NULL,LANG("system setting","title"),formatString("Settings were not saved.\nError %d",CIniFile::m_LastError),MB_OK);
}

bool cMainWnd::processKeyMessage( const cKeyMessage & msg )
{
    bool ret = false, isL = msg.shift()&cKeyMessage::UI_SHIFT_L;
    bool allow = !gs().safeMode;
    if( msg.id() == cMessage::keyDown )
    {
        if( isL && gameShortcut( msg.keyCode() ) )
        {
            _processL = false;
            return true;
        }
        switch( msg.keyCode() )
        {
        case cKeyMessage::UI_KEY_DOWN:
            _mainList->selectNext();
            ret = true;
            break;
        case cKeyMessage::UI_KEY_UP:
            _mainList->selectPrev();
            ret = true;
            break;

        case cKeyMessage::UI_KEY_LEFT:
            _mainList->selectRow( _mainList->selectedRowId() - _mainList->visibleRowCount() );
            ret = true;
            break;

        case cKeyMessage::UI_KEY_RIGHT:
            _mainList->selectRow( _mainList->selectedRowId() + _mainList->visibleRowCount() );
            ret = true;
            break;
        case cKeyMessage::UI_KEY_A:
            if(isL)
            {
              if(allow) switchFavorite();
              _processL = false;
            }
            else
            {
              onKeyAPressed();
            }
            ret = true;
            break;
        case cKeyMessage::UI_KEY_B:
            onKeyBPressed();
            ret = true;
            break;
        case cKeyMessage::UI_KEY_Y:
            if(isL)
            {
              showSettings();
              _processL = false;
            }
            else
            {
              onKeyYPressed();
            }
            ret = true;
            break;
        case cKeyMessage::UI_KEY_X: {
            if(isL)
            {
              if(allow)
              {
                DSRomInfo rominfo;
                if(_mainList->getRomInfo(_mainList->selectedRowId(),rominfo)&&rominfo.isDSRom()&&!rominfo.isHomebrew())
                {
                  cRomInfoWnd::showCheats(_mainList->getSelectedFullPath());
                }
              }
              _processL = false;
            }
            else
            {
#if defined(_STORAGE_rpg)
              const std::string dir =  _mainList->getCurrentDir();
              if( dir.length() < 5 ) {
                  _mainList->enterDir( "fat0:/" );
              } else if( dir.substr( 0, 5 ) == "fat0:" ) {
                  _mainList->enterDir( "fat1:/" );
              } else {
                  _mainList->enterDir( "fat0:/" );
              }
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
              _mainList->enterDir( "favorites:/" );
#endif
            }
            ret = true;
            break;
        }
        case cKeyMessage::UI_KEY_START:
            startButtonClicked();
            ret = true;
            break;
        case cKeyMessage::UI_KEY_SELECT:
            if(isL)
            {
              if(allow) _mainList->SwitchShowAllFiles();
              _processL = false;
            }
            else
            {
              if(allow)
              {
                gs().viewMode=(_mainList->getViewMode()+1)%cMainList::VM_COUNT;
                _mainList->setViewMode((cMainList::VIEW_MODE)gs().viewMode);
                saveSettingsChecked();
              }
            }
            ret = true;
            break;
        case cKeyMessage::UI_KEY_L:
            _processL = true;
            ret = true;
            break;
        case cKeyMessage::UI_KEY_R:
            brightnessButtonClicked();
#ifdef DEBUG
            gdi().switchSubEngineMode();gdi().present( GE_SUB );
#endif//DEBUG
            ret = true;
            break;
        default:
            {}
        };
    }
    if( msg.id() == cMessage::keyUp )
    {
        switch( msg.keyCode() )
        {
        case cKeyMessage::UI_KEY_L:
            if(_processL)
            {
              _mainList->backParentDir();
              _processL = false;
            }
            ret = true;
            break;
        }
    }
    return ret;
}

bool cMainWnd::processTouchMessage( const cTouchMessage & msg )
{
    bool ret = false;

    return ret;
}

void cMainWnd::onKeyYPressed()
{
    if(askSafeMode()) return;
#ifdef DEBUG
    // hardware version check
    {
        dbg_printf("HW: %02x\n",ioVersion());
    }
#endif//#ifdef DEBUG
    showFileInfo();
}

void cMainWnd::onMainListSelItemClicked( u32 index )
{

}

void cMainWnd::onMainListSelItemHeadClicked( u32 index )
{
    onKeyAPressed();
}


void cMainWnd::onKeyAPressed()
{
    launchSelected();
}

void cMainWnd::launchSelected()
{
    std::string fullPath = _mainList->getSelectedFullPath();

    if( fullPath[fullPath.size()-1] == '/' ) {
        _mainList->enterDir( fullPath );
        return;
    }

    DSRomInfo rominfo;
    if( !_mainList->getRomInfo( _mainList->selectedRowId(), rominfo ) )
        return;

    //rominfo.loadDSRomInfo( fullPath, false );

    if(!rominfo.isDSRom())
    {
      cOpenWith(fullPath,rominfo.isGbaRom()).open();
      return;
    }

    dbg_printf("(%s)\n", fullPath.c_str() );
    dbg_printf("%d\n", fullPath[fullPath.size()-1] );

    std::string title,text; bool show=true;
    switch(launchRom(fullPath,rominfo,rominfo.isHomebrew()&&"akmenu4.nds"==_mainList->getSelectedShowName()))
    {
#if defined(_STORAGE_rpg)
      case ELaunchSDOnly:
        title=LANG("sd save","title");
        text=LANG("sd save","text");
        break;
      case ELaunchRestoreFail:
        title=LANG("restore save fail","title");
        text=LANG("restore save fail","text");
        break;
#endif
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
      case ELaunchSlowSD:
        {
          std::string model=sdidGetSDManufacturerName()+" "+sdidGetSDName();
          title=LANG("unsupported sd","title");
          text=LANG("unsupported sd","text");
          text=formatString(text.c_str(),model.c_str());
        }
        break;
#endif
#if defined(_STORAGE_ncard)
      case ELaunchTooBig:
        title="N-Card";
        text="This game is bigger than 512 MB, or it has data up to the end of these 512 MB. It does not work on this card.";
        break;
      case ELaunchBigSave:
        title="N-Card";
        text="This game needs a save of 8 Mbit or more. Such games do not work on this card.";
        break;
      case ELaunchNoBanks:
        title="N-Card";
        text="This game has a save of 4 Mbit. Its places in the card could not be prepared.";
        break;
      case ELaunchNotAligned:
        title="N-Card";
        text="The card can not read this file. Format the card with uDisk and copy the game again.";
        break;
      case ELaunchRestoreFail:
        title="N-Card";
        text="Could not copy the save to the card. Is it full? The save file was not changed.";
        break;
      case ELaunchCardError:
        title="N-Card";
        text="Could not prepare the card for this game. Please restart and try again. Code: "+NCardErrorCode();
        break;
#endif
      case ELaunchNoFreeSpace:
        title=LANG("no free space","title");
        text=LANG("no free space","text");
        break;
      case ELaunchFragmented:
        title="Fragmented file";
        text="Save file of this game is in too many pieces on the card, saving would damage other files. Move it to a PC and copy it back.";
        break;
      case ELaunchCancelled:
        return;
      default:
        show=false;
        break;
    }
    if(show) messageBox(this,title,text,MB_OK);
}

void cMainWnd::onKeyBPressed()
{
    _mainList->backParentDir();
}

void cMainWnd::setParam(void)
{
  cSettingWnd settingWnd(0,0,252,188,NULL,LANG("system setting","title"));

  //page 1: system
  std::string currentUIStyle=gs().uiName;
  std::vector<std::string> _values;
  u32 uiIndex=0,langIndex=0;
  //user interface style
  _values.clear();
  std::vector<std::string> uiNames;
  DIR_ITER* dir=diropen(SFN_UI_DIRECTORY);
  if(NULL!=dir)
  {
    struct stat st;
    char longFilename[MAX_FILENAME_LENGTH];
    while(dirnext(dir,longFilename,&st)==0)
    {
      std::string lfn(longFilename);
      if(isSkin(lfn)) _values.push_back(lfn);
    }
    dirclose(dir);
    dir=NULL;
  }
  if(_values.empty()) _values.push_back("Built-in"); //see plainskin.cpp, uiName stays as it is
  std::sort(_values.begin(),_values.end());
  for(size_t ii=0;ii<_values.size();++ii)
  {
    if(0==stricmp(_values[ii].c_str(),gs().uiName.c_str())) uiIndex=ii;
  }
  uiNames=_values;
  settingWnd.addSettingItem(LANG("ui style","text"),_values,uiIndex);

  //language
  _values.clear();
  std::vector<std::string> langNames;
  dir=diropen(SFN_LANGUAGE_DIRECTORY);
  if(NULL!=dir )
  {
    struct stat st;
    char longFilename[MAX_FILENAME_LENGTH];
    while(dirnext(dir,longFilename,&st)==0)
    {
      std::string lfn(longFilename);
      if(lfn!=".."&&lfn!=".") _values.push_back(lfn);
    }
    dirclose(dir);
    dir=NULL;
  }
  std::sort(_values.begin(),_values.end());
  for(size_t ii=0;ii<_values.size();++ii)
  {
    if(0==stricmp(_values[ii].c_str(),gs().langDirectory.c_str())) langIndex=ii;
  }
  langNames=_values;
  if(_values.empty()) //the texts are from language.cpp. Without an item the ones below would move up
  {
    langNames.push_back(gs().langDirectory);
    _values.push_back("English");
  }
  settingWnd.addSettingItem(LANG("language","text"),_values,langIndex);

  //file list type
  _values.clear();
  static const u8 fileListTypes[]={cGlobalSettings::EFilesGames,cGlobalSettings::EFilesSaves,cGlobalSettings::EFilesBackups,cGlobalSettings::EFilesAll};
  size_t fileListIndex=0;
  for(size_t ii=0;ii<sizeof(fileListTypes);++ii)
  {
    if(fileListTypes[ii]==gs().fileListType) fileListIndex=ii;
    _values.push_back(LANG("filelist type",formatString("item%d",fileListTypes[ii])));
  }
  settingWnd.addSettingItem(LANG("filelist type","text"),_values,fileListIndex);

  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("system setting","safe mode"),_values,gs().safeMode);
  settingWnd.addSettingItem(LANG("system setting","autorun"),_values,gs().autorunWithLastRom);

  //page 2: interface
  settingWnd.addSettingTab(LANG("interface settings","title"));
  _values.clear();
  _values.push_back(LANG("interface settings","oldschool"));
  _values.push_back(LANG("interface settings","modern"));
  _values.push_back(LANG("interface settings","internal"));
  _values.push_back(LANG("interface settings","small"));
  settingWnd.addSettingItem(LANG("interface settings","filelist style"),_values,gs().viewMode);
  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("interface settings","animation"),_values,gs().Animation);
  settingWnd.addSettingItem(LANG("interface settings","12 hour"),_values,gs().show12hrClock);
  _values.clear();
  _values.push_back("A-Z");
  _values.push_back("Z-A");
  settingWnd.addSettingItem(LANG("interface settings","sorting"),_values,gs().sortDown);
  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("interface settings","hide extension"),_values,gs().hideExtension);
  settingWnd.addSettingItem(LANG("interface settings","inverted scrolling"),_values,gs().invertedScrolling);

  //page 3: filesystem
  settingWnd.addSettingTab(LANG("file settings","title"));
  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("file settings","show hidden files"),_values,gs().showHiddenFiles);
  settingWnd.addSettingItem(LANG("rom trim","text"),_values,gs().romTrim);
  _values.clear();
  _values.push_back(".nds.sav");
  _values.push_back(".sav");
  settingWnd.addSettingItem(LANG("file settings","save extension"),_values,gs().saveExt);
  _values.clear();
  _values.push_back(LANG("file settings","ask"));
  _values.push_back(LANG("file settings","yes"));
  _values.push_back(LANG("file settings","no"));
  settingWnd.addSettingItem(LANG("file settings","copy saves"),_values,gs().copySaves);
  settingWnd.addSettingItem(LANG("file settings","delete saves"),_values,gs().deleteSaves);
  _values.erase(_values.begin()); // yes or no
  settingWnd.addSettingItem(LANG("file settings","ask favorites"),_values,gs().askFavorites?0:1);

  //page 4: patches
  settingWnd.addSettingTab(LANG("setting window","patches"));
#if defined(_STORAGE_ace3dsp)
  _values.clear();
  _values.push_back(LANG("hotkeys","l-r-a-b-\xe2\x86\x93"));
  _values.push_back(LANG("hotkeys","l-r-b-y-\xe2\x86\x93"));
  _values.push_back(LANG("hotkeys","l-r-a-b-x-y"));
  _values.push_back(LANG("hotkeys","b-y-touch"));
  _values.push_back(LANG("hotkeys","start-r-touch"));
  settingWnd.addSettingItem(LANG("patches","reset hotkey"),_values,gs().resetHotkey);
#endif
  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("patches","cheating system"),_values,gs().cheats);
  settingWnd.addSettingItem(LANG("patches","reset in game"),_values,gs().softreset);
  settingWnd.addSettingItem(LANG("patches","homebrew reset"),_values,gs().homebrewreset);
#if defined(_STORAGE_ncard)
  settingWnd.addSettingItem(LANGDEF("patches","in-game menu","In-Game Menu"),_values,gs().gameMenu);
  settingWnd.addSettingItem(LANGDEF("patches","save states","Save States"),_values,gs().saveStates);
  _values.clear();
  _values.push_back(LANGDEF("patches","warning hidden","Until hidden"));
  _values.push_back(LANGDEF("patches","warning always","Always"));
  _values.push_back(LANGDEF("patches","warning never","Never"));
  settingWnd.addSettingItem(LANGDEF("patches","state warning","Save State Warning"),_values,gs().stateWarning);
#elif defined(_STORAGE_ace3dsp)
  settingWnd.addSettingItem(LANG("patches","rts"),_values,gs().saveStates);
  settingWnd.setNeeds(3,4,3,2);
  settingWnd.addSettingItem(LANG("patches","dma"),_values,gs().dma);
#endif
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
  settingWnd.addSettingItem(LANG("patches","dma"),_values,gs().dma);
#endif
#if defined(_STORAGE_rpg)
  settingWnd.addSettingItem(LANG("patches","sd save"),_values,gs().sdsave);
#endif

  //page 5: menu in the game, only if it is used
#if defined(_STORAGE_ace3dsp)
  const size_t gbaTab=5;
  u8 igm[EIgmCount],igmBefore[EIgmCount];
  InGameSettings(igmBefore);
  const std::string off=LANG("switches","Disable");
  settingWnd.addSettingTab(LANG("help window","igm"));
  if(!saveManager().isStates()) settingWnd.showTabWith(3,4); // Real Time Save
  _values.clear();
  _values.push_back("l-r-select");
  _values.push_back("l-r-start");
  _values.push_back("l-r-\xe2\x86\x93");
  settingWnd.addSettingItem(LANG("in-game menu","open"),_values,igmBefore[EIgmMenu]);
  _values.clear();
  _values.push_back("select-x");
  _values.push_back(off);
  settingWnd.addSettingItem(LANG("help window","quick save"),_values,igmBefore[EIgmSave]);
  _values[0]="select-y";
  settingWnd.addSettingItem(LANG("help window","quick load"),_values,igmBefore[EIgmLoad]);
  _values[0]=LANG("switches","Enable");
  settingWnd.addSettingItem(LANG("in-game menu","ask"),_values,igmBefore[EIgmAsk]);
#else
  const size_t gbaTab=4;
#endif

  //last page: gba
  settingWnd.addSettingTab(LANG("gba settings","title"));
  _values.clear();
  _values.push_back(LANG("switches","Disable"));
  _values.push_back(LANG("switches","Enable"));
  settingWnd.addSettingItem(LANG("gba settings","sleephack"),_values,gs().gbaSleepHack);
  settingWnd.addSettingItem(LANG("gba settings","autosave"),_values,gs().gbaAutoSave);
  _values.clear();
  _values.push_back(LANG("gba settings","modeask"));
  _values.push_back(LANG("gba settings","modegba"));
  _values.push_back(LANG("gba settings","modends"));
  settingWnd.addSettingItem(LANG("gba settings","mode"),_values,gs().slot2mode);

  u32 ret=settingWnd.doModal();
  if(ID_CANCEL==ret) return;

  //page 1: system
  u32 uiIndexAfter=settingWnd.getItemSelection(0,0);
  u32 langIndexAfter=settingWnd.getItemSelection(0,1);
  gs().fileListType=fileListTypes[settingWnd.getItemSelection(0,2)];
  gs().safeMode=settingWnd.getItemSelection(0,3);
  gs().autorunWithLastRom=settingWnd.getItemSelection(0,4);

  //page 2: interface
  gs().viewMode=settingWnd.getItemSelection(1,0);
  gs().Animation=settingWnd.getItemSelection(1,1);
  gs().show12hrClock=settingWnd.getItemSelection(1,2);
  gs().sortDown=settingWnd.getItemSelection(1,3);
  gs().hideExtension=settingWnd.getItemSelection(1,4);
  gs().invertedScrolling=settingWnd.getItemSelection(1,5);

  //page 3: filesystem
  gs().showHiddenFiles=settingWnd.getItemSelection(2,0);
  gs().romTrim=settingWnd.getItemSelection(2,1);
  gs().saveExt=settingWnd.getItemSelection(2,2);
  gs().copySaves=settingWnd.getItemSelection(2,3);
  gs().deleteSaves=settingWnd.getItemSelection(2,4);
  gs().askFavorites=0==settingWnd.getItemSelection(2,5);

  //page 4: patches
#if defined(_STORAGE_ncard)
  gs().resetHotkey=settingWnd.getItemSelection(3,0);
  gs().cheats=settingWnd.getItemSelection(3,1);
  gs().softreset=settingWnd.getItemSelection(3,2);
  gs().homebrewreset=settingWnd.getItemSelection(3,3);
  gs().gameMenu=settingWnd.getItemSelection(3,4);
  gs().saveStates=settingWnd.getItemSelection(3,5);
  gs().stateWarning=settingWnd.getItemSelection(3,6);
  if(gs().saveStates) gs().gameMenu=true; //they are in the menu
#elif defined(_STORAGE_ace3dsp)
  gs().resetHotkey=settingWnd.getItemSelection(3,0);
  gs().cheats=settingWnd.getItemSelection(3,1);
  gs().softreset=settingWnd.getItemSelection(3,2);
  gs().homebrewreset=settingWnd.getItemSelection(3,3);
#if defined(_STORAGE_ace3dsp)
  gs().saveStates=settingWnd.getItemSelection(3,4);
  gs().dma=settingWnd.getItemSelection(3,5);
#endif
#else
  gs().cheats=settingWnd.getItemSelection(3,0);
  gs().softreset=settingWnd.getItemSelection(3,1);
  gs().homebrewreset=settingWnd.getItemSelection(3,2);
#endif
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
  gs().dma=settingWnd.getItemSelection(3,3);
#endif
#if defined(_STORAGE_rpg)
  gs().sdsave=settingWnd.getItemSelection(3,4);
#endif

  //page 5: menu in the game
#if defined(_STORAGE_ace3dsp)
  for(u32 ii=0;ii<EIgmCount;++ii) igm[ii]=settingWnd.getItemSelection(4,ii);
  if(memcmp(igm,igmBefore,sizeof(igm))) SetInGameSettings(igm);
#endif

  //last page: gba
  gs().gbaSleepHack=settingWnd.getItemSelection(gbaTab,0);
  gs().gbaAutoSave=settingWnd.getItemSelection(gbaTab,1);
  gs().slot2mode=settingWnd.getItemSelection(gbaTab,2);

  if( uiIndex != uiIndexAfter )
  {
      u32 ret = messageBox( this,
          LANG("ui style changed", "title"),
          LANG("ui style changed", "text"), MB_YES | MB_NO );
      if( ID_YES == ret ) {
          gs().uiName = uiNames[uiIndexAfter];
          gs().langDirectory = langNames[langIndexAfter];
          saveSettingsChecked();
#if defined(_STORAGE_rpg)
          loadRom( "fat0:/akmenu4.nds", 0, 0, 0 );
#elif defined(_STORAGE_r4)
          loadRom( KernelFile(), "", 0, 0, 0 );
#elif defined(_STORAGE_ak2i)
          loadRom( "fat0:/akmenu4.nds", "", 0, 0, 0 );
#elif defined(_STORAGE_r4idsn)
          loadRom( "fat0:/_dsmenu.dat", "", 0, 0, 0 );
#endif

      }
  }


  if( langIndex != langIndexAfter )
  {
      u32 ret = messageBox( this,
          LANG("language changed", "title"),
          LANG("language changed", "text"), MB_YES | MB_NO );
      if( ID_YES == ret )
      {
          gs().langDirectory = langNames[langIndexAfter];
          saveSettingsChecked();
#if defined(_STORAGE_rpg)
          loadRom( "fat0:/akmenu4.nds", 0, 0, 0 );
#elif defined(_STORAGE_r4)
          loadRom( KernelFile(), "", 0, 0, 0 );
#elif defined(_STORAGE_ak2i)
          loadRom( "fat0:/akmenu4.nds", "", 0, 0, 0 );
#elif defined(_STORAGE_r4idsn)
          loadRom( "fat0:/_dsmenu.dat", "", 0, 0, 0 );
#endif
      }
  }

  saveSettingsChecked();
  _mainList->setViewMode((cMainList::VIEW_MODE)gs().viewMode);
}

static std::string settingText(const std::string& aName,bool aOn)
{
  return aName+": "+LANG("switches",aOn?"Enable":"Disable")+"\n";
}

bool cMainWnd::gameShortcut(u32 aKey)
{
  switch(aKey)
  {
    case cKeyMessage::UI_KEY_UP:
    case cKeyMessage::UI_KEY_DOWN:
    case cKeyMessage::UI_KEY_LEFT:
    case cKeyMessage::UI_KEY_RIGHT:
#if defined(_STORAGE_ace3dsp)
    case cKeyMessage::UI_KEY_START:
#endif
      break;
    default:
      return false;
  }
  const u32 row=_mainList->selectedRowId();
  DSRomInfo rominfo;
  if(gs().safeMode||!_mainList->getRomInfo(row,rominfo)||!rominfo.isDSRom()||rominfo.isHomebrew()) return true;
  SAVE_INFO_EX& info=rominfo.saveInfo();
  std::string text;
  switch(aKey)
  {
    case cKeyMessage::UI_KEY_UP:
    case cKeyMessage::UI_KEY_DOWN:
      info.setCheat(cKeyMessage::UI_KEY_UP==aKey);
      text=settingText(LANG("cheats","title"),info.isCheat());
      break;
    case cKeyMessage::UI_KEY_LEFT:
    case cKeyMessage::UI_KEY_RIGHT:
      info.setSoftReset(cKeyMessage::UI_KEY_LEFT==aKey);
      text=settingText(LANG("patches","reset in game"),info.isSoftReset());
#if defined(_STORAGE_ace3dsp)
      if(!info.isSoftReset()&&info.isStates()) // it needs the reset
      {
        info.setStates(0);
        text+=settingText(LANG("patches","rts"),false);
      }
#endif
      break;
#if defined(_STORAGE_ace3dsp)
    case cKeyMessage::UI_KEY_START:
      info.setStates(info.isStates()&&info.isSoftReset()?0:1);
      text=settingText(LANG("patches","rts"),info.isStates());
      if(info.isStates()&&!info.isSoftReset())
      {
        info.setSoftReset(true);
        text+=settingText(LANG("patches","reset in game"),true);
      }
      break;
#endif
  }
  saveManager().updateCustomSaveList(info);
  _mainList->setRomInfo(row,rominfo);
  std::string name=_mainList->getSelectedShowName();
  name=name.substr(0,name.find_last_of('.'));
  if(font().getStringScreenWidth(name.c_str(),name.length())>170) // title of the window
  {
    std::string line=font().breakLine(name,160);
    name=line.substr(0,line.find('\n'))+"…";
  }
  messageBox(this,name,text,MB_OK);
  return true;
}

// true: Safe Mode is on, so the key does nothing else
bool cMainWnd::askSafeMode(void)
{
  if(!gs().safeMode) return false;
  if(ID_YES!=messageBox(this,LANG("system setting","safe mode"),LANG("system setting","safe mode text"),MB_YES_NO)) return true;
  const bool saved=gs().leaveSafeMode();
  _mainList->setViewMode((cMainList::VIEW_MODE)gs().viewMode);
  _mainList->reloadDir();
  if(!saved) messageBox(this,LANG("system setting","title"),formatString("Settings were not saved.\nError %d",CIniFile::m_LastError),MB_OK);
  return true;
}

void cMainWnd::showSettings(void)
{
  if(askSafeMode()) return;
  u8 currentFileListType = gs().fileListType,currentShowHiddenFiles=gs().showHiddenFiles;
  const bool currentSortDown=gs().sortDown,currentHideExtension=gs().hideExtension;
  setParam();
  if(gs().fileListType!=currentFileListType||gs().showHiddenFiles!=currentShowHiddenFiles||gs().sortDown!=currentSortDown||gs().hideExtension!=currentHideExtension)
  {
    _mainList->reloadDir();
  }
}

void cMainWnd::showFileInfo()
{
    DSRomInfo rominfo;
    if( !_mainList->getRomInfo( _mainList->selectedRowId(), rominfo ) ) {
        return;
    }

    dbg_printf("show '%s' info\n", _mainList->getSelectedFullPath().c_str() );

    CIniFile ini(SFN_UI_SETTINGS); //(256-)/2,(192-128)/2, 220, 128
    u32 w = 240;
    u32 h = 144;
    w = ini.GetInt( "rom info window", "w", w );
    h = ini.GetInt( "rom info window", "h", h );

    if( rominfo.isDSRom() && !rominfo.isHomebrew() && w < 252 ) w = 252; // four buttons, skins have less

    cRomInfoWnd * romInfoWnd = new cRomInfoWnd( (256-w)/2, (192-h)/2, w, h, this, LANG("rom info", "title" ) );
    std::string showName = _mainList->getSelectedShowName();
    std::string fullPath = _mainList->getSelectedFullPath();
    romInfoWnd->setFileInfo( fullPath, showName );
    romInfoWnd->setRomInfo( rominfo );
    romInfoWnd->doModal();
    rominfo = romInfoWnd->getRomInfo();
    _mainList->setRomInfo( _mainList->selectedRowId(), rominfo );

    const bool reload = romInfoWnd->savesChanged() && !_mainList->IsFavorites();
    delete romInfoWnd;
    if( reload ) _mainList->reloadDir();
}

void cMainWnd::onFolderChanged()
{
    resetInputIdle();
    std::string dirShowName = _mainList->getCurrentDir();
#if defined(_STORAGE_rpg)
    if( dirShowName.substr( 0, 5 ) == "fat0:" )
        dirShowName.replace( 0, 4, "Flash" );
    else
#endif
    if( dirShowName.substr( 0, 5 ) == SD_ROOT_0 )
#if defined(_STORAGE_ncard)
        dirShowName.replace( 0, 4, "Flash" );
#else
        dirShowName.replace( 0, 4, "SD" );
#endif
    else if( "favorites:/" != dirShowName && "slot2:/" == _mainList->getSelectedFullPath() )
    {
      u8 chk = 0;
      for( u32 i = 0xA0; i < 0xBD; ++i ) {
          chk = chk - *(u8*)(0x8000000+i);
      }
      chk = (chk- 0x19) & 0xff;
      if( chk != GBA_HEADER.complement ) {
          dbg_printf("chk %02x header checksum %02x\n", chk, GBA_HEADER.complement );
          std::string title = LANG("no gba card", "title");
          std::string text = LANG("no gba card", "text");
          messageBox( NULL, title, text, MB_OK );
          _mainList->enterDir( "..." );
          _mainList->selectRow( _mainList->Slot2() );
          return;
      }

      int mode=gs().slot2mode;
      if(mode==cGlobalSettings::ESlot2Ask)
      {
        const u32 answer=messageBox(NULL,LANG("gba settings","mode"),LANG("gba settings","modetext"),MB_NDS_GBA);
        if(ID_CANCEL==answer)
        {
          _mainList->enterDir("...");
          _mainList->selectRow(_mainList->Slot2());
          return;
        }
        mode=(ID_GBA==answer)?cGlobalSettings::ESlot2Gba:cGlobalSettings::ESlot2Nds;
      }
      if(mode==cGlobalSettings::ESlot2Nds)
      {
#if defined(_STORAGE_rpg)
        loadRom("slot2:/",0,0,0);
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
        loadRom("slot2:/","",0,0,0);
#endif
      }
      else
      {
        CGbaLoader::StartGBA();
      }
    }

    dbg_printf("%s\n", _mainList->getSelectedFullPath().c_str() );

    _folderName=dirShowName;
    _noticeFrames=0;
    _folderText->setText( dirShowName );
}

void cMainWnd::onAnimation(bool& anAllow)
{
  if(_startMenu->isVisible()) anAllow=false;
  else if(windowManager().currentWindow()!=this) anAllow=false;
}

cWindow* cMainWnd::windowBelow(const cPoint & p)
{
  cWindow* wbp=cForm::windowBelow(p);
  if(_startMenu->isVisible()&&wbp!=_startButton) wbp=_startMenu;
  return wbp;
}
