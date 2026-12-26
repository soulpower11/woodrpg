/*
    calendarwnd.cpp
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

#include "calendarwnd.h"
#include "gdi.h"
#include "bmp15.h"
#include "systemfilenames.h"
#include "globalsettings.h"
#include "inifile.h"
#include "language.h"
#include "../../share/timetool.h"
#include "../../share/memtool.h"
#include "romloader.h"
#include <elm.h>
#include <sys/dir.h>
#include <sys/stat.h>
#include <algorithm>

using namespace akui;

cCalendarWnd::cCalendarWnd() : cForm( 0, 0, 256, 192, NULL, "calendar window" ), _frame(0), _duration(3), _counter(0)
{

}

cCalendarWnd::~cCalendarWnd()
{

}

void cCalendarWnd::init()
{
    setEngine( GE_SUB );
    loadAppearance( SFN_UPPER_SCREEN_BG );
    loadFrames();
}

void cCalendarWnd::loadFrames()
{
    enum { EMaxFramesSize = 1024 * 1024 };
    CIniFile ini( SFN_UI_SETTINGS );
    if( !gs().Animation || !ini.GetInt( "animation", "show", 0 ) ) return;

    std::string folder = SFN_UI_CURRENT_DIRECTORY;
    folder += "frames/";
    std::vector< std::string > names;
    DIR_ITER * dir = diropen( folder.c_str() );
    if( NULL == dir ) return;
    struct stat st;
    char name[MAX_FILENAME_LENGTH];
    while( 0 == dirnext( dir, name, &st ) ) {
        std::string item( name );
        if( !(st.st_mode & S_IFDIR) && item.size() > 4 && 0 == stricmp( item.c_str() + item.size() - 4, ".bmp" ) )
            names.push_back( item );
    }
    dirclose( dir );
    std::sort( names.begin(), names.end(), stringComp );

    _framesPosition.x = ini.GetInt( "animation", "x", 0 );
    _framesPosition.y = ini.GetInt( "animation", "y", 0 );
    s32 duration = ini.GetInt( "animation", "duration", 3 );
    _duration = duration < 3 ? 3 : duration;

    std::vector< cBMP15 > frames;
    u32 size = 0;
    for( size_t i = 0; i < names.size() && size < EMaxFramesSize; ++i ) {
        cBMP15 frame = createBMP15FromFile( folder + names[i] );
        if( !frame.valid() ) continue;
        if( _framesPosition.x < 0 || _framesPosition.x + frame.width() > SCREEN_WIDTH ) continue;
        if( _framesPosition.y < 0 || _framesPosition.y + frame.height() > SCREEN_HEIGHT ) continue;
        size += frame.pitch() * frame.height();
        frames.push_back( frame );
    }
    _frames.swap( frames );
}

bool cCalendarWnd::animate()
{
    if( _frames.size() < 2 || ++_counter < _duration ) return false;
    _counter = 0;
    if( ++_frame >= _frames.size() ) _frame = 0;
    return true;
}

cWindow& cCalendarWnd::loadAppearance(const std::string& aFileName )
{
    _background = createBMP15FromFile( aFileName );
    return *this;
}


void cCalendarWnd::draw()
{
    if( _background.valid() )
        gdi().bitBlt( _background.buffer(), 0, 0, 256, 192, selectedEngine() );
    if( _frame < _frames.size() )
        gdi().maskBlt( _frames[_frame].buffer(), _framesPosition.x, _framesPosition.y, _frames[_frame].width(), _frames[_frame].height(), selectedEngine() );
}
