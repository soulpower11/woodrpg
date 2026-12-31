/*
    openwithwnd - programs for a file: expansion card, reader for text files, homebrew of associations.ini

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __OPENWITHWND_H__
#define __OPENWITHWND_H__

#include <string>
#include <vector>
#include "ui/form.h"
#include "ui/button.h"
#include "ui/formdesc.h"
#include "saveswnd.h"
#include "dsrom.h"

// All ways to open a file
class cOpenWith
{
  public:
    struct SItem
    {
      std::string id; // path of the program, or one of the menu
      std::string name,button;
      bool starts; // A in the list can do it, the others only put a game on the expansion card
      DSRomInfo icon;
    };
  public:
    cOpenWith(const std::string& aFileName,bool aIsGba);
    size_t size(void) const {return _items.size();}
    void open(void); // with the chosen one, asks if there is none
    void choose(void); // asks always
  private:
    void add(const std::string& aId,const std::string& aName,const char* aButton,bool aStarts,const u8* aBanner);
    int find(const std::string& aId) const;
    void run(size_t aItem);
  private:
    std::string _fileName;
    std::vector<SItem> _items;
};

class cOpenWithWnd: public akui::cForm
{
  public:
    cOpenWithWnd(const std::string& aFileName,std::vector<cOpenWith::SItem>& aItems);
    ~cOpenWithWnd() {};
  public:
    void draw();
    bool process(const akui::cMessage& msg);
    void update();
    cWindow& loadAppearance(const std::string& aFileName);
    size_t selected(void) const {return _selected;}
  protected:
    enum {ERows=5};
    enum TState {EAsk,EFile,EAll};
    TState state(size_t aItem) const;
    std::string stateText(TState aState) const;
    TState nextState(void) const; // after X
    bool isOtherMarked(void) const;
    void initButton(akui::cButton& aButton,const std::string& aText,const std::string& aFile);
    void select(size_t aItem);
    bool isBar(void) const {return _items.size()>ERows;}
    s32 rowWidth(void) const; // without the bar
    void moveToPen(s32 aY);
    void drawSheet(s32 aX,s32 aY);
    void onRow(u32 aRow);
    void onAlways(void);
    void onBack(void) {onCancel();}
  protected:
    cRowButton _rowButtons[ERows];
    akui::cButton _buttonBack;
    akui::cButton _buttonAlways;
    akui::cFormDesc _renderDesc;
    std::vector<cOpenWith::SItem>& _items;
    std::string _fileName;
    std::string _extension;
    size_t _selected;
    size_t _first; // row at the top
    bool _drag; // stylus holds the bar
};

#endif
