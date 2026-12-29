/*
    saveswnd - window for the backups of the saves of a game

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "saveswnd.h"
#include "savefiles.h"
#include "settingwnd.h"
#include "systemfilenames.h"
#include "msgbox.h"
#include "globalsettings.h"
#include "uisettings.h"
#include "language.h"
#include "savemngr.h"

using namespace akui;

enum
{
  EWidth=252,
  EHeight=164,
  ETop=6, // the START button can be seen
  ESlotTop=22,
  ESaveTop=44,
  EListTop=60,
  ERows=5,
  ERowHeight=16,
  EDateLeft=124,
  EMargin=8
};

cSavesWnd::cSavesWnd(const std::string& aGame,u8 aSlot):
  cForm((SCREEN_WIDTH-EWidth)/2,ETop,EWidth,EHeight,NULL,LANG("saves","title")),
  _buttonBackup(0,0,46,18,this,""),
  _buttonRestore(0,0,46,18,this,""),
  _buttonCopy(0,0,46,18,this,""),
  _buttonClose(0,0,46,18,this,""),
  _slotLabel(0,0,EWidth/2+EMargin,12,this,LANG("save type","save slot")),
  _slots(0,0,108,18,this,"spin"),
  _list(0,0,EWidth-8,ERows*ERowHeight,this,"backups"),
  _game(aGame),_slot(aSlot),_changed(false),_filling(true)
{
  _slotLabel.setRelativePosition(cPoint(EMargin,ESlotTop+3));
  _slotLabel.setTextColor(uis().formTextColor);
  addChildWindow(&_slotLabel);

  _slots.loadAppearance("");
  _slots.setSize(cSize(EWidth-4-EDateLeft,18));
  _slots.setRelativePosition(cPoint(EDateLeft,ESlotTop));
  addChildWindow(&_slots);

  _list.setRelativePosition(cPoint(4,EListTop));
  _list.insertColumn(0,"name",EDateLeft-4);
  _list.insertColumn(1,"date",_list.size().x-(EDateLeft-4));
  _list.arangeColumnsSize();
  _list.setRowHeight(ERowHeight);
  addChildWindow(&_list);

  initButton(_buttonClose,"\x02 "+LANG("setting window","close"));
  initButton(_buttonCopy,"\x03 "+LANG("start menu","Copy"));
  initButton(_buttonRestore,"\x04 "+LANG("saves","restore"));
  initButton(_buttonBackup,"\x01 "+LANG("saves","backup"));
  cButton* buttons[]={&_buttonClose,&_buttonCopy,&_buttonRestore,&_buttonBackup};
  s32 x=EWidth;
  for(size_t ii=0;ii<sizeof(buttons)/sizeof(buttons[0]);++ii)
  {
    x-=buttons[ii]->size().x+4;
    buttons[ii]->setRelativePosition(cPoint(x,EHeight-buttons[ii]->size().y-4));
  }
  _buttonBackup.clicked.connect(this,&cSavesWnd::onBackup);
  _buttonRestore.clicked.connect(this,&cSavesWnd::onRestore);
  _buttonCopy.clicked.connect(this,&cSavesWnd::onCopy);
  _buttonClose.clicked.connect(this,&cSavesWnd::onClose);

  loadAppearance("");
  fillSlots();
  fillList();
  _slots.changed.connect(this,&cSavesWnd::showSlot);
  _list.selectChanged.connect(this,&cSavesWnd::showButtons);
  _list.selectedRowClicked.connect(this,&cSavesWnd::onRow);
  arrangeChildren();
}

void cSavesWnd::initButton(cButton& aButton,const std::string& aText)
{
  aButton.setStyle(cButton::press);
  aButton.setText(aText);
  aButton.setTextColor(uis().buttonTextColor);
  aButton.loadAppearance(SFN_BUTTON3);
  addChildWindow(&aButton);
}

cWindow& cSavesWnd::loadAppearance(const std::string& aFileName)
{
  _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  _renderDesc.setTitleText(_text);
  return *this;
}

std::string cSavesWnd::slotName(u8 aSlot)
{
  std::string name;
  if(aSlot) name='0'+aSlot;
  else name=LANG("save type","default");
  if(!FileDate(cSaveManager::generateSaveName(_game,aSlot)).empty()) name+="*";
  return name;
}

std::string cSavesWnd::title(void)
{
  std::string name=LANG("saves","title")+": ";
  if(_slot) return name+=(char)('0'+_slot);
  return name+LANG("save type","default");
}

void cSavesWnd::fillSlots(void)
{
  _filling=true;
  for(u8 ii=0;ii<4;++ii)
  {
    _slots.insertItem(slotName(ii),ii);
  }
  _slots.selectItem(_slot);
  _filling=false;
}

void cSavesWnd::showSlot(cSpinBox* aItem)
{
  if(_filling) return;
  _slot=aItem->selectedItemId();
  fillList();
}

void cSavesWnd::fillList(void)
{
  const u32 row=_list.selectedRowId();
  _save=cSaveManager::generateSaveName(_game,_slot);
  _saveDate=FileDate(_save);
  if(_saveDate.empty()) _saveDate=LANG("saves","none");
  _list.removeAllRows();
  _rows.clear();
  for(int ii=1;ii<=SAVE_BACKUPS+1;++ii)
  {
    const int number=ii%(SAVE_BACKUPS+1); // the one of save states is the last
    std::string date=FileDate(BackupName(_save,number));
    if(date.empty())
    {
      if(!number) continue;
      date=LANG("saves","none");
    }
    std::vector<std::string> texts;
    texts.push_back(number?formatString(LANG("saves","number").c_str(),number):LANG("saves","state"));
    texts.push_back(date);
    _list.insertRow(_rows.size(),texts);
    _rows.push_back(number);
  }
  if(HasOldNames(_game))
  {
    std::vector<std::string> texts;
    texts.push_back(formatString(LANG("saves","rename to").c_str(),gs().saveExt?".sav":".nds.sav"));
    _list.insertRow(_rows.size(),texts);
    _rows.push_back(ERename);
  }
  _list.selectRow(row);
  showButtons(_list.selectedRowId());
}

int cSavesWnd::selected(void)
{
  const u32 row=_list.selectedRowId();
  return row<_rows.size()?_rows[row]:(int)ENoBackup;
}

void cSavesWnd::showButtons(u32 aRow)
{
  const int number=aRow<_rows.size()?_rows[aRow]:(int)ENoBackup;
  _buttonBackup.setText("\x01 "+LANG("saves",ERename==number?"rename":"backup"));
  if(number>0||ERename==number) _buttonBackup.show(); else _buttonBackup.hide();
  if(number>=0) _buttonRestore.show(); else _buttonRestore.hide();
}

void cSavesWnd::draw()
{
  _renderDesc.draw(windowRectangle(),_engine);
  cForm::draw();
  gdi().setPenColor(uis().formTextColor,_engine);
  gdi().textOutRect(_position.x+EMargin-4,_position.y+ESaveTop,EDateLeft-EMargin,gs().fontHeight,LANG("saves","now").c_str(),_engine);
  gdi().textOutRect(_position.x+EDateLeft,_position.y+ESaveTop,EWidth-EDateLeft-4,gs().fontHeight,_saveDate.c_str(),_engine);
}

bool cSavesWnd::process(const cMessage& msg)
{
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    ret=true;
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_UP: _list.selectPrev(); break;
      case cKeyMessage::UI_KEY_DOWN: _list.selectNext(); break;
      case cKeyMessage::UI_KEY_LEFT: _slots.selectPrev(); break;
      case cKeyMessage::UI_KEY_RIGHT: _slots.selectNext(); break;
      case cKeyMessage::UI_KEY_A: onBackup(); break;
      case cKeyMessage::UI_KEY_Y: onRestore(); break;
      case cKeyMessage::UI_KEY_X: onCopy(); break;
      case cKeyMessage::UI_KEY_B: onClose(); break;
      default: ret=false; break;
    }
  }
  return ret;
}

bool cSavesWnd::replace(const std::string& aSource,const std::string& aDest,const std::string& aQuestion)
{
  if(FileDate(aSource).empty())
  {
    messageBox(this,title(),LANG("saves",aSource==_save?"no save":"no backup"),MB_OK);
    return false;
  }
  if(ID_YES!=messageBox(this,title(),aQuestion,MB_YES|MB_NO)) return false;
  const bool res=ReplaceFile(aSource,aDest);
  _changed=true;
  fillList();
  messageBox(this,title(),res?LANG("saves","done"):formatString(LANG("saves","failed").c_str(),aSource.substr(aSource.find_last_of('/')+1).c_str()),MB_OK);
  return res;
}

void cSavesWnd::onBackup(void)
{
  const int number=selected();
  if(ERename==number)
  {
    if(ID_YES!=messageBox(this,title(),formatString(LANG("saves","rename text").c_str(),gs().saveExt?".sav":".nds.sav"),MB_YES|MB_NO)) return;
    if(!RenameSaves(_game)) return;
    _changed=true;
    for(u32 ii=0;ii<4;++ii) _slots.removeItem(0);
    fillSlots();
    fillList();
    messageBox(this,title(),LANG("saves","done"),MB_OK);
    return;
  }
  if(number<=0) return;
  const std::string dest=BackupName(_save,number),date=FileDate(dest);
  replace(_save,dest,date.empty()?formatString(LANG("saves","backup text").c_str(),number):formatString(LANG("saves","backup replace").c_str(),number,date.c_str()));
}

void cSavesWnd::onRestore(void)
{
  const int number=selected();
  if(number<0) return;
  const std::string source=BackupName(_save,number);
  if(replace(source,_save,formatString(LANG("saves","restore text").c_str(),FileDate(source).c_str())))
  {
    for(u32 ii=0;ii<4;++ii) _slots.removeItem(0);
    fillSlots();
  }
}

void cSavesWnd::onCopy(void)
{
  if(FileDate(_save).empty())
  {
    messageBox(this,title(),LANG("saves","no save"),MB_OK);
    return;
  }
  cSettingWnd settingWnd(0,0,EWidth,188,NULL,LANG("rom info","copy slot"));
  std::vector<std::string> values;
  for(u8 ii=0;ii<4;++ii) if(_slot!=ii) values.push_back(slotName(ii));
  settingWnd.addSettingItem(LANG("saveslot","target slot"),values,0);
  settingWnd.setConfirmMessage("");
  if(ID_CANCEL==settingWnd.doModal()) return;
  u8 target=settingWnd.getItemSelection(0,0);
  if(target>=_slot) ++target;
  const std::string dest=cSaveManager::generateSaveName(_game,target);
  std::string question=LANG("saveslot","confirm");
  if(!FileDate(dest).empty()) question+=" "+LANG("copy file exists","text");
  if(replace(_save,dest,question))
  {
    for(u32 ii=0;ii<4;++ii) _slots.removeItem(0);
    fillSlots();
  }
}

void cSavesWnd::onClose(void)
{
  cForm::onCancel();
}

void cSavesWnd::onRow(u32 aRow)
{
  if(aRow<_rows.size()&&ERename==_rows[aRow]) onBackup();
}
