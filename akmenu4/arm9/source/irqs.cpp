/*
    irqs.cpp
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

#include "irqs.h"
#include "dbgtool.h"
#include "userinput.h"
#include "windowmanager.h"
#include "diskicon.h"
#include "calendarwnd.h"
#include "calendar.h"
#include "bigclock.h"
#include "timer.h"
#include "animation.h"
#include "files.h"
#include "userwnd.h"

using namespace akui;


bool cIRQ::_vblankStarted(false);
#ifdef __BLOCKSDS__
vu32 cIRQ::_vblanks(0);
#endif

void cIRQ::init()
{
    irqSet( IRQ_VBLANK, vBlank );
    irqSet( IRQ_CARD_LINE, cardMC );
}

void cIRQ::cardMC()
{
    dbg_printf("cardMC\n");
    diskIcon().blink();
    REG_IF &= ~IRQ_CARD_LINE;
}

void cIRQ::vblankStart()
{
    _vblankStarted = true;
}

void cIRQ::vblankStop()
{
    _vblankStarted = false;
}

#ifdef __BLOCKSDS__
void cIRQ::vBlank()
{
    if( !_vblankStarted )
        return;

    ++_vblanks;

    // main program is busy when copying, only the button register is read here
    if( copyingFile && !stopCopying && !( REG_KEYINPUT & KEY_B ) )
        stopCopying = true;

    timer().updateTimer();

    if( REG_ROMCTRL & CARD_BUSY )
        diskIcon().turnOn();
    else
        diskIcon().turnOff();
}

void cIRQ::idle()
{
    static u32 last = 0, colon = 0;
    static bool active = false;
    if( !_vblankStarted || active )
        return;
    const u32 now = _vblanks;
    u32 passed = now - last;
    if( 0 == passed )
        return;
    last = now;
    active = true;

    colon += passed;
    if( passed > 4 ) // was busy with something, do not hurry to show everything missed
        passed = 4;
    bool redraw = false;
    for( u32 i = 0; i < passed; ++i ) {
        if( calendarWnd().animate() ) redraw = true;
        animationManager().update();
    }
    if( colon > 30 ) {
        colon = 0;
        bigClock().blinkColon();
        redraw = true;
    }
    if( redraw ) {
        calendarWnd().draw();
        calendar().draw();
        bigClock().draw();
        userWindow().draw();
        gdi().present( GE_SUB );
    }
    active = false;
}
#else
void cIRQ::vBlank()
{
    if( !_vblankStarted )
        return;

    // get inputs when file copying because the main route
    // can't do any thing at that time
    if( true == copyingFile) {
        if( false == stopCopying ) {
            INPUT & input = updateInput();
            if( (input.keysDown & KEY_B) ) {
                stopCopying = true;
            }
        }
    }

    timer().updateTimer();

    static u32 vBlankCounter = 0;

    const bool animated = calendarWnd().animate();
    const bool blink = vBlankCounter++ > 30;
    if( blink || animated ) {
        if( blink ) {
            vBlankCounter = 0;
            bigClock().blinkColon();
        }
        calendarWnd().draw();
        calendar().draw();
        bigClock().draw();
        userWindow().draw();
#if 0
        char fpsText[16];
        sprintf( fpsText, "fps %.2f\n", timer().getFps() );
        gdi().setPenColor( 1, GE_SUB );
        gdi().textOut( 40, 178, fpsText, GE_SUB );
#endif

        gdi().present( GE_SUB );
    }

    animationManager().update();

    if( REG_ROMCTRL & CARD_BUSY )
        diskIcon().turnOn();
    else
        diskIcon().turnOff();
}
#endif
