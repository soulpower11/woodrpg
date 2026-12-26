/*
    toolswnd.h - "Tools" window: 3in1 settings and CRC32 calculation

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __TOOLSWND_H__
#define __TOOLSWND_H__

#include "form.h"
#include "formdesc.h"
#include "button.h"
#include "message.h"
#include <string>

class cToolsWnd: public akui::cForm
{
  public:
    cToolsWnd(const std::string& aFullPath,const std::string& aShowName);
    ~cToolsWnd() {};
  public:
    void draw();
    bool process(const akui::cMessage& msg);
    cWindow& loadAppearance(const std::string& aFileName);
  protected:
    void initButton(akui::cButton& aButton,const std::string& aText,s32 aY);
    void onExpansion();
    void onCRC32();
    void onCancel();
    void onShow();
  protected:
    akui::cButton _buttonExpansion;
    akui::cButton _buttonCRC32;
    akui::cButton _buttonClose;
    akui::cFormDesc _renderDesc;
    std::string _fullPath;
    std::string _showName;
};

#endif
