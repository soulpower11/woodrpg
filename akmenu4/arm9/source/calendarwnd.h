/*
    calendarwnd.h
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

#ifndef _CALENDARWND_H_
#define _CALENDARWND_H_

#include <nds.h>
#include "form.h"
#include "singleton.h"
#include "bmp15.h"
#include <vector>

class cCalendarWnd : public akui::cForm
{
public:

    cCalendarWnd();

    ~cCalendarWnd();

public:

    cWindow& loadAppearance(const std::string& aFileName );

    void init();

    void draw();

    bool animate(); // called every vblank, returns true when top screen must be redrawn

protected:

    void loadFrames();

    cBMP15 _background;

    // skin animation: ui/<skin>/frames/*.bmp, shown in alphabetical order
    std::vector< cBMP15 > _frames;
    akui::cPoint _framesPosition;
    u32 _frame;
    u32 _duration; // of one frame, in vblanks
    u32 _counter;

};


typedef t_singleton< cCalendarWnd > calendarWnd_s;
inline cCalendarWnd & calendarWnd() { return calendarWnd_s::instance(); }


#endif//_CALENDARWND_H_
