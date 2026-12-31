/*
    listview.cpp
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

//à

#include "ui.h"
#include "listview.h"
#include "font.h"
#include "globalsettings.h"
#include <algorithm>
#include <stdlib.h>
//#include "gdi.h"
//#include "files.h"
//#include "dbgtool.h"

namespace akui {

void cListItem::setText(const std::string& text)
{
  _text=text;
  _lines=1;
  size_t pos=_text.find('\n');
  while(_text.npos!=pos)
  {
    ++_lines;
    pos=_text.find('\n',pos+1);
  }
}

cListView::cListView( s32 x, s32 y, u32 w, u32 h, cWindow * parent, const std::string & text )
    :cWindow( parent, text )
{
    _size = cSize( w, h );
    _position = cPoint( x, y );
    _rowHeight = 12;
    _selectedRowId = 0;
    _firstVisibleRowId = 0;
    _visibleRowCount = 0;
    _rowsPerpage = 0;
    _textColor = uiSettings().listTextColor; //RGB15(24,24,24);
    _textColorHilight = uiSettings().listTextHighLightColor; //RGB15(31,31,31);
    _selectionBarColor1 = BIT(15)|uiSettings().listViewBarColor1; //RGB15(0,0,31);
    _selectionBarColor2 = BIT(15)|uiSettings().listViewBarColor2; //RGB15(0,0,31);
    _selectionBarOpacity = 100;
    _engine = GE_MAIN;
    _touchMovedAfterTouchDown = false;
    _scrollPosition = 0;
    _scrollOffset = 0;
    _scrollStart = 0;
    _scrollVelocity = 0;
    _scrolling = false;
    _scrollKinetic = false;
    _scrollMoved = false;
    _rowBeforeTouch = 0;
}

void cListView::arangeColumnsSize()
{
    u16 offset = 0;
    for( size_t i = 0; i < _columns.size(); ++i )
    {
        _columns[i].offset = offset;
        offset += _columns[i].width;
    }
}

bool cListView::insertColumn( size_t index, const std::string & text, u8 width )
{
    if( index > _columns.size() )
        return false;

    cListColumn aColumn;
    aColumn.width = width;
    if( index > 0 )
        aColumn.offset = _columns[index-1].offset + _columns[index-1].width;
    else
        aColumn.offset = 0;

    _columns.insert( _columns.begin() + index, aColumn );
    return true;
}

bool cListView::insertRow( size_t index, const std::vector< std::string > & texts )
{
    size_t columnCount = _columns.size();
    if( 0 == columnCount || index > _rows.size() )
        return false;
    if( 0 == texts.size() )
        return false;

    _rows.insert( _rows.begin() + index, itemVector() );
    for( size_t col = 0; col < columnCount; ++col )
    {
        std::string itemText;
        if( col >= texts.size() )
            itemText = ""; // Ä¬ÈÏ×Ö·û´®
        else
            itemText = texts[col];

        cListItem aItem;
        aItem.setText(itemText);

        _rows[index].insert( _rows[index].begin() + col, aItem );
    }
    //if( _visibleRowCount > _rows.size() ) _visibleRowCount = _rows.size();

    return true;
}

void cListView::removeRow( size_t index )
{
    if( index >= _rows.size() ) return ;
    _rows.erase( _rows.begin() + index );
}

void cListView::removeAllRows()
{
    _rows.clear();
    _selectedRowId = 0;
    _firstVisibleRowId = 0;
    _scrollOffset = 0;
    _scrolling = false;
    _scrollKinetic = false;
    //_visibleRowCount = 0;
}

void cListView::draw()
{
    //dbg_printf( "cListView::draw %08x\n", this );
    //draw_frame();
    updateKineticScroll();
    if( !_scrolling ) drawSelectionBar();
    drawText();
}

void cListView::drawSelectionBar()
{
    //if( _touchMovedAfterTouchDown )
    //    return;

    s16 x = _position.x - 2;
    s16 y = _position.y + (_selectedRowId - _firstVisibleRowId) * _rowHeight - 1;
    s16 w = _size.x + 4;
    s16 h = _rowHeight;

    //gdi().setPenColor( _selectionBarColor );
    for( u8 i = 0; i < h; ++i ) {
        if( i & 1 )
            gdi().fillRectBlend( _selectionBarColor1, _selectionBarColor2, x, y+i, w, 1, _engine, _selectionBarOpacity );
        else
            gdi().fillRectBlend( _selectionBarColor2, _selectionBarColor1, x, y+i, w, 1, _engine, _selectionBarOpacity );
    }
}

void cListView::drawText()
{
    size_t columnCount = _columns.size();
    size_t total = drawnRowCount();

    cFont::SetClip( std::max( _position.y - 1, 0 ), std::min( (int)(_position.y + _size.y), SCREEN_HEIGHT ) );
    for( size_t i = 0; i < total; ++i )
    {
        for( size_t j = 0; j < columnCount; ++j )
        {
            // hidden columns must not decide whether the row fits
            if( 0 == _columns[j].width ) continue;
            s32 height=_rows[_firstVisibleRowId+i][j].lines()*gs().fontHeight;
            s32 itemX = _position.x + _columns[j].offset;
            s32 itemY = _position.y + (s32)i * _rowHeight - _scrollOffset;
            s32 textY = itemY + ((_rowHeight - height - 1) >> 1);
            if( !_scrolling && textY + height > (s32)(_position.y + _size.y) )
                break;
            if( !_scrolling && _selectedRowId == _firstVisibleRowId+i/* && !_touchMovedAfterTouchDown */)
                gdi().setPenColor( _textColorHilight, _engine );
            else
                gdi().setPenColor( _textColor, _engine );
            if(ownerDraw.size())
            {
              ownerDraw(cOwnerDraw(_firstVisibleRowId+i,j,cPoint(itemX,itemY-1),cSize(_columns[j].width,_rowHeight),textY,height,_rows[_firstVisibleRowId+i][j].text().c_str(),_engine));
            }
            else
            {
              gdi().textOutRect(itemX,textY,_columns[j].width,height,_rows[_firstVisibleRowId+i][j].text().c_str(),_engine);
            }
        }
    }
    cFont::SetClip();
    //dbg_printf( "total %d _visible_row_count %d\n", total, _visible_row_count );
}

u32 cListView::drawnRowCount()
{
    const u32 rows = _visibleRowCount + ( _scrollOffset ? 1 : 0 );
    return std::min( rows, (u32)_rows.size() - _firstVisibleRowId );
}

void cListView::selectRow( int id )
{
    if( 0 == _rows.size() ) return;

    _scrolling = false;
    _scrollKinetic = false;
    _scrollOffset = 0;

    if( id > (int)_rows.size() - 1 ) id = (int)_rows.size() - 1;
    if( id < 0 ) id = 0;

    //if( (int)_selectedRowId == id ) return;

    size_t lastVisibleRowId = _firstVisibleRowId + _visibleRowCount - 1;
    if( lastVisibleRowId > _rows.size() - 1 )
        lastVisibleRowId = _rows.size() - 1;
    if( id < (int)_firstVisibleRowId )
    {
        int offset = _selectedRowId - _firstVisibleRowId;
        scrollTo( id - offset );
    }
    if( id > (int)lastVisibleRowId )
    {
        int offset = _selectedRowId - _firstVisibleRowId;
        scrollTo( id - offset );
    }
    if( _selectedRowId != (u32)id ) {
        _selectedRowId = id;
        onSelectChanged( _selectedRowId );
        selectChanged( _selectedRowId );
    }

}

void cListView::setFirstVisibleIdAndSelectRow(u32 first,u32 row)
{
  if(0==_rows.size()) return;
  if(first>=_rows.size()) return;
  _firstVisibleRowId=first;
  selectRow(row);
}

void cListView::scrollTo( int id )
{
    if( 0 == _rows.size() ) return;
    //if( _rows.size() < _visibleRowCount ) return;
    //dbg_printf("rows size %d, visibleRowCount %d\n", _rows.size(), _visibleRowCount );

    if( id > (int)_rows.size() - 1 )
        id = (int)_rows.size() - 1;
    if( id > (int)_rows.size() - (int)_visibleRowCount)
        id = (int)_rows.size() - (int)_visibleRowCount;
    if( id < 0 )
        id = 0;
    _firstVisibleRowId = id;
    onScrolled( id );
    scrolled( id );
    //dbg_printf("fvri %d, scroll_to %d\n", _first_visible_row_id, id );
}

cWindow& cListView::loadAppearance(const std::string& aFileName )
{
    return *this;
}

u32 cListView::rowBelowPoint( const cPoint & pt )
{
    if( windowRectangle().surrounds( pt ) ) {
        u32 row = _firstVisibleRowId + (pt.y - position().y + _scrollOffset) / _rowHeight;
        if( row > _rows.size() - 1)
            row = (u32)-1;
        return row;
    }
    return (u32)-1;
}

bool cListView::process( const cMessage & msg )
{
    bool ret = false;
    if(isVisible())
    {
        //if( msg.id() > cMessage::keyMessageStart
        //    && msg.id() < cMessage::keyMessageEnd )
        //{
        //    ret = processKeyMessage( (cKeyMessage &)msg );
        //}
        if( msg.id() > cMessage::touchMessageStart
            && msg.id() < cMessage::touchMessageEnd )
        {
            ret = processTouchMessage( (cTouchMessage &)msg );
        }
    }

    return ret;
}

// positive: content goes down
void cListView::scrollByTouch( int distance )
{
    const int limit = std::max( (int)_rows.size() - (int)_visibleRowCount, 0 ) * _rowHeight * 16;
    if( !_scrolling ) {
        _scrolling = true;
        _scrollPosition = _firstVisibleRowId * _rowHeight * 16;
        changeSelection( _rowBeforeTouch ); // the row under the stylus was not meant
    }
    _scrollPosition -= distance;
    if( _scrollPosition <= 0 || _scrollPosition >= limit ) {
        _scrollPosition = _scrollPosition <= 0 ? 0 : limit;
        _scrollKinetic = false;
    }
    const int pixels = _scrollPosition / 16;
    _firstVisibleRowId = pixels / _rowHeight;
    _scrollOffset = pixels % _rowHeight;
    if( ownerDraw.size() ) _scrollOffset = 0; // drawn by somebody else, whole rows only
    keepSelectionVisible();
}

void cListView::changeSelection( u32 id )
{
    if( id >= _rows.size() || id == _selectedRowId ) return;
    _selectedRowId = id;
    onSelectChanged( id );
    selectChanged( id );
}

// the selected row stays the same while it is on the screen, then the nearest one is selected
void cListView::keepSelectionVisible()
{
    const u32 first = _firstVisibleRowId + ( _scrollOffset ? 1 : 0 );
    const u32 last = _firstVisibleRowId + std::max( _visibleRowCount, (u32)1 ) - 1;
    changeSelection( std::max( std::min( _selectedRowId, last ), std::min( first, last ) ) );
}

void cListView::finishScroll()
{
    if( !_scrolling ) return;
    const int rows = _firstVisibleRowId + ( _scrollOffset * 2 >= _rowHeight ? 1 : 0 );
    _scrolling = false;
    _scrollKinetic = false;
    _scrollOffset = 0;
    _scrollVelocity = 0;
    scrollTo( rows );
    keepSelectionVisible();
}

// the list keeps moving after a quick drag and slows down by itself
void cListView::updateKineticScroll()
{
    if( !_scrolling ) return;
    if( _scrollKinetic ) {
        scrollByTouch( _scrollVelocity );
        _scrollVelocity -= _scrollVelocity / 12;
        if( abs( _scrollVelocity ) < 12 ) _scrollKinetic = false;
        if( !_scrollKinetic ) finishScroll();
    }
    else {
        if( !_scrollMoved ) _scrollVelocity /= 2; // stylus rests on the screen
        _scrollMoved = false;
    }
}

bool cListView::processTouchMessage( const cTouchMessage & msg )
{
    bool ret = false;

    if( msg.id() == cMessage::touchMove && isFocused() ) {
        int distance = msg.position().y * ( gs().invertedScrolling ? 16 : -16 );
        _scrollVelocity = ( _scrollVelocity + distance ) / 2;
        _scrollMoved = true;
        if( !_scrolling ) {
            _scrollStart += distance;
            distance = abs( _scrollStart ) > 3 * 16 ? _scrollStart : 0;
        }
        if( distance && _rows.size() > _visibleRowCount ) {
            _touchMovedAfterTouchDown = true;
            scrollByTouch( distance );
        }
        ret = true;
    }

    if( msg.id() == cMessage::touchUp ) {
        if( !_touchMovedAfterTouchDown ) {
            u32 rbp = rowBelowPoint( cPoint(msg.position().x,msg.position().y) );
            if( rbp != (u32)-1 ) {
                if( selectedRowId() == rbp ) {
                    onSelectedRowClicked( rbp );
                    selectedRowClicked( rbp );
                }
            }
        }
        if( _scrolling ) {
            _scrollKinetic = abs( _scrollVelocity ) >= 32;
            if( !_scrollKinetic ) finishScroll();
        }
        _touchMovedAfterTouchDown = false;
        ret = true;
    }

    if( msg.id() == cMessage::touchDown ) {
        // the first touch only stops a moving list
        _touchMovedAfterTouchDown = _scrolling;
        finishScroll();
        _scrollVelocity = 0;
        _scrollStart = 0;
        _rowBeforeTouch = _selectedRowId;
        if( !_touchMovedAfterTouchDown ) {
            u32 rbp = rowBelowPoint( cPoint(msg.position().x,msg.position().y) );
            if( rbp != (u32)-1 ) {
                selectRow( rbp );
            }
        }
        ret = true;
    }

    return ret;
}


} // namespace akui
