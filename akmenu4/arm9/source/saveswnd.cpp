/*
    saveswnd - window for the save slots of a game and their backups

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "saveswnd.h"
#include "savefiles.h"
#include "systemfilenames.h"
#include "msgbox.h"
#include "globalsettings.h"
#include "uisettings.h"
#include "language.h"
#include "savemngr.h"
#include "fontfactory.h"

using namespace akui;

enum
{
  ESaveSlots=4,
  EWidth=252,
  ERowTop=22,
  ERowHeight=20,
  EHeight=145, // as settings with five rows
  EMargin=8,
  ETextLeft=60,
  EButtonWidth=76,
  EButtonLeft=EWidth-EButtonWidth-4
};

cRowButton::cRowButton(void): cButton(0,0,EButtonWidth,18,NULL,""),_row(0),_selected(false)
{
  clicked.connect(this,&cRowButton::onClick);
}

void cRowButton::draw()
{
  const u16 color=_selected?uis().spinBoxFocusColor:uis().spinBoxNormalColor;
  gdi().setPenColor(color,_engine);
  gdi().fillRect(color,color,_position.x,_position.y,_size.x,_size.y,_engine);
  gdi().setPenColor(uis().spinBoxFrameColor,_engine);
  gdi().frameRect(_position.x,_position.y,_size.x,_size.y,uis().thickness,_engine);
  s32 width=font().getStringScreenWidth(_text.c_str(),_text.length());
  if(width>_size.x-4) width=_size.x-4;
  gdi().setPenColor(_selected?uis().spinBoxTextHighLightColor:uis().spinBoxTextColor,_engine);
  gdi().textOutRect(_position.x+(_size.x-width)/2,_position.y+(_size.y-gs().fontHeight)/2,_size.x-(_size.x-width)/2,gs().fontHeight,_text.c_str(),_engine);
}

cSavesWnd::cSavesWnd(const std::string& aGame,u8 aSlot):
  cForm((SCREEN_WIDTH-EWidth)/2,(SCREEN_HEIGHT-EHeight)/2,EWidth,EHeight,NULL,LANG("saves","title")),
  _pages(0,0,EWidth,18,this,"spin"),
  _buttonBack(0,0,46,18,this,""),
  _buttonX(0,0,46,18,this,""),
  _buttonCopy(0,0,76,18,this,""),
  _buttonY(0,0,46,18,this,""),
  _count(0),_row(ENoRow),_page(ESlots),_game(aGame),_slot(aSlot),_used(aSlot),_changed(false),_filling(false)
{
  _pages.loadAppearance("");
  addChildWindow(&_pages);
  _pages.disableFocus();
  _pages.changed.connect(this,&cSavesWnd::onTitle);
  for(u32 ii=0;ii<ERows;++ii)
  {
    _rowButtons[ii].setRow(ii);
    _rowButtons[ii].setRelativePosition(cPoint(EButtonLeft,ERowTop+ii*ERowHeight));
    _rowButtons[ii].rowClicked.connect(this,&cSavesWnd::onRow);
    addChildWindow(&_rowButtons[ii]);
  }
  initButton(_buttonBack,"\x02 "+LANG("saves","back"),SFN_BUTTON3);
  initButton(_buttonX,"\x03 "+LANG("start menu","Delete"),SFN_BUTTON3);
  initButton(_buttonCopy,"\x03 "+LANG("saves","copy slot"),SFN_BUTTON4);
  initButton(_buttonY,"",SFN_BUTTON3);
  _buttonBack.clicked.connect(this,&cSavesWnd::onBack);
  _buttonX.clicked.connect(this,&cSavesWnd::onX);
  _buttonCopy.clicked.connect(this,&cSavesWnd::onX);
  _buttonY.clicked.connect(this,&cSavesWnd::onY);
  loadAppearance("");
  _oldNames=HasOldNames(_game);
  showPage(ESlots);
}

void cSavesWnd::initButton(cButton& aButton,const std::string& aText,const std::string& aFile)
{
  aButton.setStyle(cButton::press);
  aButton.setText(aText);
  aButton.setTextColor(uis().buttonTextColor);
  aButton.loadAppearance(aFile);
  addChildWindow(&aButton);
}

void cSavesWnd::placeButtons(void)
{
  cButton* buttons[]={&_buttonBack,&_buttonX,&_buttonCopy,&_buttonY};
  s32 x=EWidth;
  for(size_t ii=0;ii<sizeof(buttons)/sizeof(buttons[0]);++ii)
  {
    if(!buttons[ii]->isVisible()) continue;
    x-=buttons[ii]->size().x+4;
    buttons[ii]->setRelativePosition(cPoint(x,EHeight-buttons[ii]->size().y-4));
  }
  arrangeChildren();
}

cWindow& cSavesWnd::loadAppearance(const std::string& aFileName)
{
  _titleDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  CIniFile ini(SFN_UI_SETTINGS);
  if(ini.GetInt("setting window","simpleTabs",0)) _renderDesc.loadData("","","");
  else _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  _renderDesc.setTitleText("");
  return *this;
}

std::string cSavesWnd::save(u8 aSlot)
{
  return cSaveManager::generateSaveName(_game,aSlot);
}

std::string cSavesWnd::date(const std::string& aFile)
{
  const std::string text=FileDate(aFile);
  return text.empty()?LANG("saves","none"):text;
}

static std::string Numbered(const char* aItem,int aNumber)
{
  return formatString(LANG("saves",aItem).c_str(),aNumber);
}

std::string cSavesWnd::title(void)
{
  switch(_page)
  {
    case EBackup: return Numbered("backup page",_slot+1);
    case ERestore: return Numbered("restore page",_slot+1);
    case ECopy: return Numbered("copy page",_slot+1);
    default: return LANG("saves","slots");
  }
}

void cSavesWnd::fillTitles(void)
{
  _filling=true;
  while(_pages.items()) _pages.removeItem(0);
  _pages.insertItem(LANG("saves","slots"),ESlots);
  _pages.insertItem(Numbered("backup page",_slot+1),EBackup);
  _pages.insertItem(Numbered("restore page",_slot+1),ERestore);
  _pages.selectItem(ECopy==_page?ESlots:_page); // the page for copying has no title there
  _filling=false;
}

void cSavesWnd::addRow(const std::string& aName,const std::string& aText,int aId,const std::string& aButton)
{
  if(_count>=ERows) return;
  SRow& row=_rows[_count];
  row.name=aName;
  row.text=aText;
  row.id=aId;
  row.button=!aButton.empty();
  _rowButtons[_count].setText(aButton);
  ++_count;
}

void cSavesWnd::fillRows(void)
{
  _count=0;
  const std::string current=save(_slot);
  const bool exists=!FileDate(current).empty();
  if(ESlots==_page||ECopy==_page)
  {
    for(int ii=0;ii<ESaveSlots;++ii)
    {
      if(ECopy==_page&&ii==_slot) continue;
      const std::string file=save(ii);
      const char* button=_used==ii?"in use":"use";
      if(ECopy==_page) button=FileDate(file).empty()?"copy here":"overwrite";
      addRow(Numbered("slot",ii+1),date(file),ii,LANG("saves",button));
    }
    if(ESlots==_page&&_oldNames) addRow(LANG("saves","other ending"),"",ERename,LANG("saves","rename"));
  }
  else
  {
    addRow(LANG("saves","current"),date(current),ENoRow,"");
    for(int ii=1;ii<=SAVE_BACKUPS;++ii)
    {
      const std::string file=BackupName(current,ii);
      const bool empty=FileDate(file).empty();
      std::string button;
      if(EBackup==_page)
      {
        if(exists) button=LANG("saves",empty?"save here":"overwrite");
      }
      else if(!empty) button=LANG("saves","restore");
      addRow(Numbered("number",ii),date(file),ii,button);
    }
    const std::string old=BackupName(current,0);
    if(ERestore==_page&&!FileDate(old).empty()) addRow(LANG("saves","old"),date(old),0,LANG("saves","restore"));
  }
  for(int ii=0;ii<ERows;++ii)
  {
    if(ii<_count&&_rows[ii].button) _rowButtons[ii].show(); else _rowButtons[ii].hide();
  }
  selectRow(_row);
}

void cSavesWnd::showPage(TPage aPage)
{
  _page=aPage;
  _row=ENoRow;
  if(ESlots==_page) _row=_slot;
  fillTitles();
  if(ECopy==_page) _pages.hide(); else _pages.show();
  _titleDesc.setTitleText(title());
  _buttonY.setText("\x04 "+LANG("saves",EBackup==_page?"restore":"backup"));
  fillRows();
}

// Without a button at this row the next one is selected. A new page begins at the first empty place
void cSavesWnd::selectRow(int aRow)
{
  if(aRow<0&&(ECopy==_page||EBackup==_page))
  {
    for(int ii=0;aRow<0&&ii<_count;++ii)
    {
      if(_rows[ii].button&&FileDate(ECopy==_page?save(_rows[ii].id):BackupName(save(_slot),_rows[ii].id)).empty()) aRow=ii;
    }
  }
  if(aRow<0||aRow>=_count) aRow=0;
  _row=ENoRow;
  for(int ii=0;ENoRow==_row&&ii<_count;++ii)
  {
    if(_rows[(aRow+ii)%_count].button) _row=(aRow+ii)%_count;
  }
  for(int ii=0;ii<ERows;++ii) _rowButtons[ii].setSelected(ii==_row);
  const int id=ENoRow==_row?(int)ENoRow:_rows[_row].id;
  if(ESlots==_page&&id>=0&&id!=_slot)
  {
    _slot=id;
    fillTitles();
  }
  const std::string current=save(_slot);
  if(ECopy==_page) _buttonY.hide(); else _buttonY.show();
  if(ESlots==_page&&id>=0&&!FileDate(current).empty()) _buttonCopy.show(); else _buttonCopy.hide();
  if((EBackup==_page||ERestore==_page)&&id>=0&&!FileDate(BackupName(current,id)).empty()) _buttonX.show(); else _buttonX.hide();
  placeButtons();
}

void cSavesWnd::move(int aStep)
{
  if(ENoRow==_row) return;
  int row=_row;
  do row=(row+aStep+_count)%_count; while(!_rows[row].button);
  selectRow(row);
}

void cSavesWnd::draw()
{
  (ECopy==_page?_titleDesc:_renderDesc).draw(windowRectangle(),_engine);
  cForm::draw();
  gdi().setPenColor(uis().formTextColor,_engine);
  for(int ii=0;ii<_count;++ii)
  {
    const s32 y=_position.y+ERowTop+ii*ERowHeight+(18-gs().fontHeight)/2;
    const u32 width=(_rows[ii].text.empty()?EButtonLeft:ETextLeft)-EMargin;
    gdi().textOutRect(_position.x+EMargin,y,width,gs().fontHeight,_rows[ii].name.c_str(),_engine);
    gdi().textOutRect(_position.x+ETextLeft,y,EButtonLeft-ETextLeft,gs().fontHeight,_rows[ii].text.c_str(),_engine);
  }
}

bool cSavesWnd::process(const cMessage& msg)
{
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    ret=true;
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_UP: move(-1); break;
      case cKeyMessage::UI_KEY_DOWN: move(1); break;
      case cKeyMessage::UI_KEY_LEFT:
      case cKeyMessage::UI_KEY_L: if(ECopy!=_page) _pages.selectPrev(); break;
      case cKeyMessage::UI_KEY_RIGHT:
      case cKeyMessage::UI_KEY_R: if(ECopy!=_page) _pages.selectNext(); break;
      case cKeyMessage::UI_KEY_A: onAction(); break;
      case cKeyMessage::UI_KEY_X: onX(); break;
      case cKeyMessage::UI_KEY_Y: onY(); break;
      case cKeyMessage::UI_KEY_B: onBack(); break;
      default: ret=false; break;
    }
  }
  return ret;
}

void cSavesWnd::onTitle(cSpinBox* aItem)
{
  if(!_filling) showPage((TPage)aItem->selectedItemId());
}

void cSavesWnd::onRow(u32 aRow)
{
  selectRow(aRow);
  onAction();
}

bool cSavesWnd::ask(const std::string& aText)
{
  return ID_YES==messageBox(this,title(),aText,MB_YES|MB_NO);
}

void cSavesWnd::done(bool aResult,const std::string& aFile)
{
  _changed=true;
  fillRows();
  if(!aResult) messageBox(this,title(),formatString(LANG("saves","failed").c_str(),aFile.substr(aFile.find_last_of('/')+1).c_str()),MB_OK);
}

void cSavesWnd::onAction(void)
{
  if(ENoRow==_row) return;
  const int id=_rows[_row].id;
  const std::string current=save(_slot);
  if(ESlots==_page)
  {
    if(ERename==id)
    {
      if(!ask(formatString(LANG("saves","rename text").c_str(),gs().saveExt?".sav":".nds.sav"))||!RenameSaves(_game)) return;
      _changed=true;
      _oldNames=HasOldNames(_game);
      _row=_slot;
      fillRows();
    }
    else if(id!=_used)
    {
      _used=id;
      used(_used);
      fillRows();
    }
    return;
  }
  const std::string file=ECopy==_page?save(id):BackupName(current,id);
  const std::string when=FileDate(file);
  if(ERestore==_page)
  {
    if(!ask(formatString(LANG("saves",id?"restore text":"restore old").c_str(),when.c_str()))) return;
    done(RestoreSave(current,id),current);
    return;
  }
  if(!when.empty()&&!ask(formatString(LANG("saves",ECopy==_page?"overwrite slot":"overwrite backup").c_str(),ECopy==_page?id+1:id,when.c_str()))) return;
  const bool res=ReplaceFile(current,file);
  if(res&&ECopy==_page) showPage(ESlots);
  done(res,file);
}

void cSavesWnd::onX(void)
{
  if(_buttonCopy.isVisible()) showPage(ECopy);
  else if(_buttonX.isVisible())
  {
    const std::string file=BackupName(save(_slot),_rows[_row].id);
    if(ask(formatString(LANG("saves","delete backup").c_str(),FileDate(file).c_str()))) done(0==unlink(file.c_str()),file);
  }
}

void cSavesWnd::onY(void)
{
  if(ECopy!=_page) showPage(EBackup==_page?ERestore:EBackup);
}

void cSavesWnd::onBack(void)
{
  if(ESlots==_page) cForm::onCancel(); else showPage(ESlots);
}
