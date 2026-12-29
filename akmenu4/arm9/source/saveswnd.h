/*
    saveswnd - window for the backups of the saves of a game

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __SAVESWND_H__
#define __SAVESWND_H__

#include <string>
#include <vector>
#include "ui/form.h"
#include "ui/button.h"
#include "ui/spinbox.h"
#include "ui/statictext.h"
#include "ui/listview.h"
#include "ui/formdesc.h"

// Backups of the saves of a game: back up, restore, copy to other slot, rename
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
  protected:
    enum {ENoBackup=-1,ERename=-2};
    void initButton(akui::cButton& aButton,const std::string& aText);
    void fillSlots(void);
    void fillList(void);
    void showSlot(akui::cSpinBox* aItem);
    void showButtons(u32 aRow);
    int selected(void); // number of the backup, 0 is the one of save states
    bool replace(const std::string& aSource,const std::string& aDest,const std::string& aQuestion);
    std::string slotName(u8 aSlot);
    std::string title(void);
    void onBackup(void);
    void onRestore(void);
    void onCopy(void);
    void onClose(void);
    void onRow(u32 aRow);
  protected:
    akui::cButton _buttonBackup;
    akui::cButton _buttonRestore;
    akui::cButton _buttonCopy;
    akui::cButton _buttonClose;
    akui::cStaticText _slotLabel;
    akui::cSpinBox _slots;
    akui::cListView _list;
    akui::cFormDesc _renderDesc;
    std::vector<int> _rows;
    std::string _game;
    std::string _save;
    std::string _saveDate;
    u8 _slot;
    bool _changed;
    bool _filling;
};

#endif
