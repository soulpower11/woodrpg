/*
    rominfownd.cpp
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

#include <sys/stat.h>
#include "rominfownd.h"
#include "systemfilenames.h"
#include "msgbox.h"
#include "windowmanager.h"
#include "globalsettings.h"
#include "uisettings.h"
#include "language.h"
#include "unicode.h"
#include "files.h"
#include "openwithwnd.h"
#include "cheatwnd.h"
#include "saveswnd.h"
#include "savefiles.h"
#include "statefile.h"
#include "ui/binaryfind.h"
#include "../../../akloader/share/nodma.h"
#if defined(_STORAGE_ncard)
#include "statefile.h"
#include <unistd.h>
#endif

using namespace akui;

cRomInfoWnd::cRomInfoWnd( s32 x, s32 y, u32 w, u32 h, cWindow * parent, const std::string & text )
: cForm( x, y, w, h, parent, text ),
_buttonOK(0,0,46,18,this,"\x01 OK"),
_buttonSaveType(0,0,76,18,this,"\x04 Save Type"),
_buttonOpen(0,0,76,18,this,""),
_buttonCheats(0,0,46,18,this,"\x03 Cheats"),
_buttonSaves(0,0,46,18,this,"\x05 Saves"),
_cheatRow(0),
_savesChanged(false)
{
    s16 buttonY = size().y - _buttonOK.size().y - 4;

    _buttonOK.setStyle( cButton::press );
    _buttonOK.setText( "\x01 " + LANG( "setting window", "ok" ) );
    _buttonOK.setTextColor( uis().buttonTextColor );
    _buttonOK.loadAppearance( SFN_BUTTON3 );
    _buttonOK.clicked.connect( this, &cRomInfoWnd::onOK );
    addChildWindow( &_buttonOK );

    s16 nextButtonX = size().x;

    s16 buttonPitch = _buttonOK.size().x + 8;
    nextButtonX -= buttonPitch;

    _buttonOK.setRelativePosition( cPoint(nextButtonX, buttonY) );

    _buttonSaveType.setStyle( cButton::press );
    _buttonSaveType.setText( "\x04 " + LANG( "setting window", "savetype" ) );
    _buttonSaveType.setTextColor( uis().buttonTextColor );
    _buttonSaveType.loadAppearance( SFN_BUTTON4 );
    _buttonSaveType.clicked.connect( this, &cRomInfoWnd::pressSaveType );
    addChildWindow( &_buttonSaveType );

    buttonPitch = _buttonSaveType.size().x + 8;
    s16 nextButtonXone = nextButtonX - buttonPitch;

    _buttonSaveType.setRelativePosition( cPoint(nextButtonXone, buttonY) );

    _buttonCheats.setStyle( cButton::press );
    _buttonCheats.setText( "\x03 " + LANG( "cheats", "title" ) );
    _buttonCheats.setTextColor( uis().buttonTextColor );
    _buttonCheats.loadAppearance( SFN_BUTTON3 );
    _buttonCheats.clicked.connect( this, &cRomInfoWnd::pressCheats );
    addChildWindow( &_buttonCheats );

    buttonPitch = _buttonCheats.size().x + 8;
    nextButtonXone -= buttonPitch;

    _buttonCheats.setRelativePosition( cPoint(nextButtonXone, buttonY) );

    _buttonSaves.setStyle( cButton::press );
    _buttonSaves.setText( "\x05 " + LANG( "saves", "title" ) );
    _buttonSaves.setTextColor( uis().buttonTextColor );
    _buttonSaves.loadAppearance( SFN_BUTTON3 );
    _buttonSaves.clicked.connect( this, &cRomInfoWnd::pressSaves );
    addChildWindow( &_buttonSaves );
    _buttonSaves.hide();

    _buttonOpen.setStyle( cButton::press );
    _buttonOpen.setText( "\x04 " + LANG( "open with", "title" ) );
    _buttonOpen.setTextColor( uis().buttonTextColor );
    _buttonOpen.loadAppearance( SFN_BUTTON4 );
    _buttonOpen.clicked.connect( this, &cRomInfoWnd::pressOpen );
    addChildWindow( &_buttonOpen );
    _buttonOpen.hide();

    loadAppearance( "" );
    arrangeChildren();
}

cRomInfoWnd::~cRomInfoWnd()
{}


void cRomInfoWnd::draw()
{
    _renderDesc.draw( windowRectangle(), _engine );

    if( gs().Animation ) _romInfo.startMovingIcon();
    _romInfo.drawDSRomIcon( position().x + 8, position().y + 24, selectedEngine() );

    gdi().setPenColor( uiSettings().formTextColor, selectedEngine() );
    gdi().textOutRect( position().x + 48, position().y + 22, size().x - 40, 40, _romInfoText.c_str(), selectedEngine() );

    gdi().textOutRect( position().x + 8, position().y + 64 , size().x - 8, 40, _filenameText.c_str(), selectedEngine() );
    gdi().textOutRect( position().x + 8, position().y + 64 + 14, size().x - 8, 40, (_slotText.empty() ? _fileDateText : _fileSizeText).c_str(), selectedEngine() );
    gdi().textOutRect( position().x + 8, position().y + 64 + 14 + 14, size().x - 8, 40, (_slotText.empty() ? _fileSizeText : _saveTypeText).c_str(), selectedEngine() );
    gdi().textOutRect( position().x + 8, position().y + 64 + 14 + 14 + 14, size().x - 8, 40, (_slotText.empty() ? _saveTypeText : _slotText).c_str(), selectedEngine() );

    cForm::draw();

}

bool cRomInfoWnd::process( const akui::cMessage & msg )
{
    bool ret = false;

    ret = cForm::process( msg );

    if( !ret ) {
        if( msg.id() > cMessage::keyMessageStart && msg.id()
            < cMessage::keyMessageEnd )
        {
            ret = processKeyMessage( (cKeyMessage &)msg );
        }
    }
    return ret;
}

bool cRomInfoWnd::processKeyMessage( const cKeyMessage & msg )
{
    bool ret = false;
    if( msg.id() == cMessage::keyDown )
    {
        switch( msg.keyCode() )
        {
        case cKeyMessage::UI_KEY_A:
        case cKeyMessage::UI_KEY_B:
            onOK();
            ret = true;
            break;
        case cKeyMessage::UI_KEY_Y:
            if(_buttonOpen.isVisible()) pressOpen(); else pressSaveType();
            ret = true;
            break;
        case cKeyMessage::UI_KEY_X:
            if(_buttonCheats.isVisible())
            {
              pressCheats();
            }
            ret = true;
            break;
        case cKeyMessage::UI_KEY_L:
            if(_buttonSaves.isVisible()) pressSaves();
            ret = true;
            break;
        default:
            {}
        };
    }

    return ret;
}


cWindow& cRomInfoWnd::loadAppearance(const std::string& aFileName )
{
    _renderDesc.loadData( SFN_FORM_TITLE_L, SFN_FORM_TITLE_R, SFN_FORM_TITLE_M );
    _renderDesc.setTitleText( _text );
    return *this;
}

static std::string getFriendlyFileSizeString( u64 size )
{
  std::string fileSize;
  std::string sizeUnit;
  if( size<1024)
  {
    fileSize=formatString( "%d", size);
    sizeUnit=" Byte";
  }
  else
  {
    u32 divider;
    if(size<1024*1024)
    {
      divider=1024;
      sizeUnit=" KB";
    }
    else if(size<1024*1024*1024)
    {
        divider=1024*1024;
        sizeUnit=" MB";
    }
    else
    {
      divider=1024*1024*1024;
      sizeUnit=" GB";
    }
    fileSize=formatString("%d.%02d",(u32)(size/divider),(u32)((size*100+(divider>>1))/divider%100));
  }
  return fileSize+sizeUnit;
}

void cRomInfoWnd::setDiskInfo(void)
{
    u64 total = 0;
    u64 used = 0;
    u64 freeSpace = 0;

    if( !getDiskSpaceInfo( _fullName, total, used, freeSpace ) )
        return;

    _filenameText = formatString( LANG("disk info", "total").c_str(), getFriendlyFileSizeString(total).c_str() );
    _fileDateText = formatString( LANG("disk info", "used").c_str(), getFriendlyFileSizeString(used).c_str() );
    _fileSizeText = formatString( LANG("disk info", "free").c_str(), getFriendlyFileSizeString(freeSpace).c_str() );

}

void cRomInfoWnd::setFileInfo( const std::string & fullName, const std::string & showName )
{
    _fullName=fullName;

    if( "" == showName ) {
        dbg_printf("show name %s\n", showName.c_str() );
        return;
    }

    struct stat st;
    if( -1 == stat( fullName.c_str(), &st ) ) {
        return;
    }

    if( "fat0:/" == fullName || "fat1:/" == fullName ) {
        setDiskInfo();
        return;
    }

    if( showName.size() > 0 && '/' == showName[showName.size()-1] )
        _filenameText = showName.substr( 0, showName.size() - 1 );
    else
        _filenameText = showName;

    //dbg_printf("st.st_mtime %d\n", st.st_mtime );
    //struct tm * filetime = localtime(&st.st_mtime);

    struct tm * filetime = gmtime(&st.st_mtime);

    _fileDateText = formatString( LANG("rom info", "file date").c_str(),
        filetime->tm_year + 1900, filetime->tm_mon+1, filetime->tm_mday,
        filetime->tm_hour, filetime->tm_min, filetime->tm_sec );

    dbg_printf("st.st_mtime %d\n", (u32)st.st_mtime );
    dbg_printf( "%d-%d-%d %02d:%02d:%02d\n",
        filetime->tm_year + 1900, filetime->tm_mon+1, filetime->tm_mday,
        filetime->tm_hour, filetime->tm_min, filetime->tm_sec );

    u64 size = (u32)st.st_size;
    if( st.st_mode & S_IFDIR ) getDirSize( fullName, true, &size );
    _fileSizeText = formatString( LANG("rom info", "file size").c_str(), getFriendlyFileSizeString(size).c_str() );
    _size = st.st_size;
}

void cRomInfoWnd::setRomInfo( const DSRomInfo & romInfo )
{
    _romInfo = romInfo;

    _romInfoText = unicode_to_local_string( _romInfo.banner().titles[gs().language], 128, NULL );

    _buttonSaveType.hide();
    _buttonCheats.hide();
    if( _romInfo.isDSRom()&&!_romInfo.isHomebrew()  )
    {
        const char * stLangStrings[] = { "Unknown", "No Save", "4K", "64K", "512K", "2M", "4M", "8M", "Unknown", "Unknown", "1M", "16M", "32M", "64M" };
        if( _romInfo.saveInfo().saveType < sizeof(stLangStrings)/sizeof(char*) )
        {
            _saveTypeText = formatString( LANG("rom info", "save type").c_str(),
                LANG("save type", stLangStrings[_romInfo.saveInfo().saveType]).c_str() );
        }
        else _saveTypeText = "";
        addCode();
        _buttonSaveType.show();
        _cheatRow=(gs().cheatDB&&cCheatWnd::hasCheats(_fullName))?1:0;
        if(_cheatRow) _buttonCheats.show();
        _buttonSaves.show();
        _buttonOK.loadAppearance( SFN_BUTTON2 );
        showSlot();
        placeButtons();
    }
    else if(!_romInfo.isDSRom())
    {
        if(_romInfo.isGbaRom()) addCode();
        if(cOpenWith(_fullName,_romInfo.isGbaRom()).size()>1) _buttonOpen.show();
        placeButtons();
    }
}

const DSRomInfo & cRomInfoWnd::getRomInfo()
{
    return _romInfo;
}

void cRomInfoWnd::onOK()
{
    cForm::onOK();
}


#if defined(_STORAGE_ncard)
#define STATES_TEXT LANGDEF("patches","in-game menu","In-Game Menu")
#define STATES_GLOBAL gs().gameMenu
#else
#define STATES_GLOBAL gs().saveStates
#define STATES_TEXT LANGDEF("patches","save states","Save States")
#endif

#define ADD_LANGUAGE \
    _values.clear(); \
    _values.push_back( LANG("save type", "default" ) ); \
    _values.push_back( LANG("language", "ja" ) ); \
    _values.push_back( LANG("language", "en" ) ); \
    _values.push_back( LANG("language", "fr" ) ); \
    _values.push_back( LANG("language", "de" ) ); \
    _values.push_back( LANG("language", "it" ) ); \
    _values.push_back( LANG("language", "es" ) ); \
    settingWnd.addSettingItem( LANG("language", "text" ), _values, _romInfo.saveInfo().getLanguage() );

void cRomInfoWnd::onShow()
{
    centerScreen();
}

#if defined(_STORAGE_rpg)
#define ITEM_SAVETYPE     0,0
#define ITEM_DOWNLOADPLAY 0,1
#define ITEM_DMA          0,2
#define ITEM_PROTECTION   0,3
#define ITEM_LINKAGE      0,4
#define ITEM_RUMBLE       0,5

#define ITEM_CHEATS       1,0
#define ITEM_SOFTRESET    1,_cheatRow+0
#define ITEM_SDSAVE       1,_cheatRow+1
#define ITEM_ICON         1,_cheatRow+2
#define ITEM_LANGUAGE     1,_cheatRow+3
#elif defined(_STORAGE_ncard)
#define ITEM_SAVETYPE     0,0
#define ITEM_LINKAGE      0,1
#define ITEM_RUMBLE       0,2
#define ITEM_LANGUAGE     0,3 //the other page is full

#define ITEM_CHEATS       1,0
#define ITEM_SOFTRESET    1,_cheatRow+0
#define ITEM_STATES       1,_cheatRow+1
#define ITEM_SLOTS        1,_cheatRow+2
#define ITEM_SAVESLOT     1,_cheatRow+3
#define ITEM_ICON         1,_cheatRow+4
#elif defined(_STORAGE_ace3dsp)
#define ITEM_SAVETYPE     0,0
#define ITEM_DMA          0,1
#define ITEM_LINKAGE      0,_dmaRow+1
#define ITEM_RUMBLE       0,_dmaRow+2

#define ITEM_CHEATS       1,0
#define ITEM_SOFTRESET    1,_cheatRow+0
#define ITEM_STATES       1,_cheatRow+1
#define ITEM_ICON         1,_cheatRow+2
#define ITEM_LANGUAGE     1,_cheatRow+3
#elif defined(_STORAGE_r4) || defined(_STORAGE_r4idsn)
#define ITEM_SAVETYPE     0,0
#define ITEM_LINKAGE      0,1
#define ITEM_RUMBLE       0,2

#define ITEM_CHEATS       1,0
#define ITEM_SOFTRESET    1,_cheatRow+0
#define ITEM_ICON         1,_cheatRow+1
#define ITEM_LANGUAGE     1,_cheatRow+2
#elif defined(_STORAGE_ak2i)
#define ITEM_SAVETYPE     0,0
#define ITEM_DOWNLOADPLAY 0,1
#define ITEM_DMA          0,2
#define ITEM_PROTECTION   0,3
#define ITEM_LINKAGE      0,4
#define ITEM_RUMBLE       0,5

#define ITEM_CHEATS       1,0
#define ITEM_SOFTRESET    1,_cheatRow+0
#define ITEM_ICON         1,_cheatRow+1
#define ITEM_LANGUAGE     1,_cheatRow+2
#endif

void cRomInfoWnd::pressSaveType(void)
{
    if(!_romInfo.isDSRom()||_romInfo.isHomebrew()) return;

    cSettingWnd settingWnd( 0,0, 252, 188, this, LANG("save type", "tab1" ) );
    std::vector< std::string > _values;
    _values.push_back( LANG("save type", "Unknown" ) );
    _values.push_back( LANG("save type", "No Save" ) );
    _values.push_back( LANG("save type", "4K" ) );
    _values.push_back( LANG("save type", "64K" ) );
    _values.push_back( LANG("save type", "512K" ) );
    _values.push_back( LANG("save type", "1M" ) );
    _values.push_back( LANG("save type", "2M" ) );
    _values.push_back( LANG("save type", "4M" ) );
    _values.push_back( LANG("save type", "8M" ) );
    _values.push_back( LANG("save type", "16M" ) );
    _values.push_back( LANG("save type", "32M" ) );
    _values.push_back( LANG("save type", "64M" ) );
    settingWnd.addSettingItem( LANG("save type", "text" ), _values, cSaveManager::SaveTypeToDisplaySaveType((SAVE_TYPE)_romInfo.saveInfo().saveType) );

#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
    settingWnd.addSettingItem( LANG("patches", "download play" ), _values, _romInfo.saveInfo().getDownloadPlay() );

    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
    _values.push_back(formatString(LANG("switches","Global").c_str(),gs().dma?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
    settingWnd.addSettingItem( LANG("patches", "dma" ), _values, _romInfo.saveInfo().getDMA() );
#elif defined(_STORAGE_ace3dsp)
    const u32 _dmaRow=canTurnDmaOff(_fullName.c_str())?1:0;
    if(_dmaRow)
    {
      _values.clear();
      _values.push_back( LANG("switches", "Disable" ) );
      _values.push_back( LANG("switches", "Enable" ) );
      _values.push_back(formatString(LANG("switches","Global").c_str(),gs().dma?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
      settingWnd.addSettingItem( LANG("patches", "dma" ), _values, _romInfo.saveInfo().getDMA() );
    }
#endif

    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
    settingWnd.addSettingItem( LANG("patches", "protection" ), _values, _romInfo.saveInfo().getProtection() );
#endif
    settingWnd.addSettingItem( LANG("patches", "linkage" ), _values, _romInfo.saveInfo().getLinkage() );

    _values.clear();
    const char* rumbleLang[]={"off","low","mid","high"};
    for( size_t i = 0; i < 4; ++i ) {
        _values.push_back( LANG( "exp window", rumbleLang[i] ) );
    }
    settingWnd.addSettingItem( LANG( "exp window","strength"), _values, _romInfo.saveInfo().getRumble() );

#if defined(_STORAGE_ncard)
    ADD_LANGUAGE
#endif

    settingWnd.addSettingTab(LANG("save type","tab2"));

    if(_cheatRow)
    {
      _values.clear();
      _values.push_back( LANG("switches", "Disable" ) );
      _values.push_back( LANG("switches", "Enable" ) );
      _values.push_back(formatString(LANG("switches","Global").c_str(),gs().cheats?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
      settingWnd.addSettingItem( LANG("patches", "cheating system" ), _values, _romInfo.saveInfo().getCheat() );
    }

    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
    _values.push_back(formatString(LANG("switches","Global").c_str(),gs().softreset?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
    settingWnd.addSettingItem( LANG("patches", "reset in game" ), _values, _romInfo.saveInfo().getSoftReset() );

#if defined(_STORAGE_ace3dsp)
    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
    _values.push_back(formatString(LANG("switches","Global").c_str(),STATES_GLOBAL?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
    settingWnd.addSettingItem( STATES_TEXT, _values, _romInfo.saveInfo().getStates() );
    settingWnd.setNeeds(ITEM_STATES,ITEM_SOFTRESET,gs().saveStates,gs().softreset);
#if defined(_STORAGE_ncard)
    _values[2]=formatString(LANG("switches","Global").c_str(),gs().saveStates?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str());
    settingWnd.addSettingItem( LANGDEF("patches","save states","Save States"), _values, _romInfo.saveInfo().getSlots() );
#endif
#endif

#if defined(_STORAGE_rpg)
    _values.clear();
    _values.push_back( LANG("switches", "Disable" ) );
    _values.push_back( LANG("switches", "Enable" ) );
    _values.push_back(formatString(LANG("switches","Global").c_str(),gs().sdsave?LANG("switches","Enable").c_str():LANG("switches","Disable").c_str()));
    settingWnd.addSettingItem( LANG("patches", "sd save" ), _values, _romInfo.saveInfo().getSDSave() );
#endif

    _values.clear();
    _values.push_back( LANG("icon", "transparent" ) );
    _values.push_back( LANG("icon", "as is" ) );
    _values.push_back( LANG("icon", "firmware" ) );
    settingWnd.addSettingItem( LANG("icon", "icon" ), _values, _romInfo.saveInfo().getIcon() );

#if !defined(_STORAGE_ncard)
    ADD_LANGUAGE
#endif

    u32 ret = settingWnd.doModal();
    if( ID_CANCEL == ret )
        return;

#if defined(_STORAGE_ncard)
    const bool slots=_romInfo.saveInfo().isSlots();
#endif
    _romInfo.saveInfo().saveType = cSaveManager::DisplaySaveTypeToSaveType((DISPLAY_SAVE_TYPE)settingWnd.getItemSelection(ITEM_SAVETYPE));

    const char * stLangStrings[] = { "Unknown", "No Save", "4K", "64K", "512K", "2M", "4M", "8M", "Unknown", "Unknown", "1M", "16M", "32M", "64M" };
    if( _romInfo.saveInfo().saveType < sizeof(stLangStrings)/sizeof(char*) ) {
        _saveTypeText = formatString( LANG("rom info", "save type").c_str(),
            LANG("save type", stLangStrings[_romInfo.saveInfo().saveType]).c_str() );
        addCode();
    }
    _romInfo.saveInfo().setFlags
    (
      settingWnd.getItemSelection(ITEM_RUMBLE),
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
      settingWnd.getItemSelection(ITEM_DOWNLOADPLAY),
#elif defined(_STORAGE_r4) || defined(_STORAGE_r4idsn)
      0,
#endif
      settingWnd.getItemSelection(ITEM_SOFTRESET),
      _cheatRow?settingWnd.getItemSelection(ITEM_CHEATS):_romInfo.saveInfo().getCheat(),
      _romInfo.saveInfo().getSlot(),
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i)
      settingWnd.getItemSelection(ITEM_DMA),
      settingWnd.getItemSelection(ITEM_PROTECTION),
#elif defined(_STORAGE_ace3dsp)
      _dmaRow?settingWnd.getItemSelection(ITEM_DMA):_romInfo.saveInfo().getDMA(),
      0,
#elif defined(_STORAGE_r4) || defined(_STORAGE_r4idsn)
      2,
      0,
#endif
      settingWnd.getItemSelection(ITEM_LINKAGE),
      settingWnd.getItemSelection(ITEM_ICON),
#if defined(_STORAGE_rpg)
      settingWnd.getItemSelection(ITEM_SDSAVE),
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
      2,
#endif
      settingWnd.getItemSelection(ITEM_LANGUAGE)
    );
#if defined(_STORAGE_ace3dsp)
    _romInfo.saveInfo().setStates(settingWnd.getItemSelection(ITEM_STATES));
#endif
#if defined(_STORAGE_ncard)
    _romInfo.saveInfo().setSlots(settingWnd.getItemSelection(ITEM_SLOTS));
#endif

    saveManager().updateCustomSaveList( _romInfo.saveInfo() );
#if defined(_STORAGE_ncard)
    const std::string states=NCardSlotFile(_fullName);
    struct stat st;
    if(slots&&!_romInfo.saveInfo().isSlots()&&0==stat(states.c_str(),&st)
      &&ID_YES==messageBox(this,LANGDEF("patches","save states","Save States"),LANGDEF("patches","delete states","Save states are turned off for this game. Delete its state too? This frees 11 MB."),MB_YES_NO)) unlink(states.c_str());
#endif
}

void cRomInfoWnd::pressSaves(void)
{
  WriteStateBackup(_fullName,cSaveManager::generateSaveName(_fullName,_romInfo.saveInfo().getSlot()));
  cSavesWnd savesWnd(_fullName,_romInfo.saveInfo().getSlot());
  savesWnd.used.connect(this,&cRomInfoWnd::useSlot);
  savesWnd.doModal();
  if(savesWnd.changed()) _savesChanged=true;
  showSlot();
}

void cRomInfoWnd::useSlot(u8 aSlot)
{
  _romInfo.saveInfo().setSlot(aSlot);
  saveManager().updateCustomSaveList(_romInfo.saveInfo());
}

void cRomInfoWnd::showSlot(void)
{
  const u8 slot=_romInfo.saveInfo().getSlot();
  const std::string date=FileDate(cSaveManager::generateSaveName(_fullName,slot));
  _slotText=formatString(LANG("saves","info").c_str(),slot+1,(date.empty()?LANG("saves","none"):date).c_str());
}

// Four buttons have to fit
void cRomInfoWnd::placeButtons(void)
{
  cButton* buttons[]={&_buttonOK,&_buttonOpen,&_buttonSaveType,&_buttonCheats,&_buttonSaves};
  s32 x=size().x-1;
  for(size_t ii=0;ii<sizeof(buttons)/sizeof(buttons[0]);++ii)
  {
    if(!buttons[ii]->isVisible()) continue;
    x-=buttons[ii]->size().x+3;
    buttons[ii]->setRelativePosition(cPoint(x,size().y-buttons[ii]->size().y-4));
  }
  arrangeChildren();
}

void cRomInfoWnd::pressOpen(void)
{
  cOpenWith(_fullName,_romInfo.isGbaRom()).choose();
}

void cRomInfoWnd::pressCheats(void)
{
  if(!_romInfo.isDSRom()||_romInfo.isHomebrew()) return;
  showCheats(_fullName);
}

void cRomInfoWnd::showCheats(const std::string& aFileName)
{
  u32 w=256;
  u32 h=179;
  cCheatWnd cheatWnd((256-w)/2,(192-h)/2,w,h,NULL,LANG("cheats","title"));
  if(cheatWnd.parse(aFileName)) cheatWnd.doModal();
}

void cRomInfoWnd::addCode(void)
{
  char gameCode[5];
  memcpy(gameCode,_romInfo.saveInfo().gameCode,sizeof(_romInfo.saveInfo().gameCode));
  gameCode[4]=0;
  if(_saveTypeText.length()) _saveTypeText+=", ";
  _saveTypeText+=formatString(LANG("rom info","game code").c_str(),gameCode);
  if(_romInfo.version()>0)
  {
    _saveTypeText+=formatString("v%02d",_romInfo.version());
  }
}
