/*
    saveswnd - window for the save slots of a game and their backups

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __SAVESWND_H__
#define __SAVESWND_H__

#include <string>
#include "ui/form.h"
#include "ui/button.h"
#include "ui/spinbox.h"
#include "ui/formdesc.h"

// Button at the end of a row, in the colors of the settings
class cRowButton: public akui::cButton
{
  public:
    cRowButton(void);
    void setRow(u32 aRow) {_row=aRow;}
    void setSelected(bool aSelected) {_selected=aSelected;}
    void draw();
    akui::Signal1<u32> rowClicked;
  protected:
    void onClick(void) {rowClicked(_row);}
    u32 _row;
    bool _selected;
};

// Slots, back up, restore, copy to other slot
class cSavesWnd: public akui::cForm
{
  public:
    cSavesWnd(const std::string& aGame,u8 aSlot);
    ~cSavesWnd() {};
  public:
    void draw();
    bool process(const akui::cMessage& msg);
    cWindow& loadAppearance(const std::string& aFileName);
    bool changed(void) const {return _changed;} // files are new or have other names
    akui::Signal1<u8> used; // other slot for the game
  protected:
    enum TPage {ESlots,EBackup,ERestore,ECopy};
    enum {ERows=5,ENoRow=-1,ERename=-2};
    struct SRow
    {
      std::string name,text;
      int id; // slot or number of the backup, 0 is the old save
      bool button;
    };
    void initButton(akui::cButton& aButton,const std::string& aText,const std::string& aFile);
    void placeButtons(void);
    void addRow(const std::string& aName,const std::string& aText,int aId,const std::string& aButton);
    void fillTitles(void);
    void fillRows(void);
    void showPage(TPage aPage);
    void selectRow(int aRow);
    void move(int aStep);
    void onTitle(akui::cSpinBox* aItem);
    void onRow(u32 aRow);
    void onAction(void);
    void onX(void);
    void onY(void);
    void onBack(void);
    std::string save(u8 aSlot);
    std::string title(void);
    std::string date(const std::string& aFile);
    bool ask(const std::string& aText);
    void done(bool aResult,const std::string& aFile);
  protected:
    akui::cSpinBox _pages;
    cRowButton _rowButtons[ERows];
    akui::cButton _buttonBack;
    akui::cButton _buttonX;
    akui::cButton _buttonCopy;
    akui::cButton _buttonY;
    akui::cFormDesc _renderDesc;
    akui::cFormDesc _titleDesc;
    SRow _rows[ERows];
    int _count;
    int _row;
    TPage _page;
    std::string _game;
    u8 _slot; // selected
    u8 _used; // the game starts with it
    bool _oldNames;
    bool _changed;
    bool _filling;
};

#endif
