/*
    bmp15.cpp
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

#include <list>
#include <string>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "bmp15.h"
#include "dbgtool.h"

cBMP15::cBMP15() : _width(0), _height(0), _pitch(0), _buffer(NULL)
{
}

cBMP15::cBMP15( u32 width, u32 height ) : _width(0), _height(0), _pitch(0), _buffer(NULL)
{
    _width = width;
    _height = height;
    _pitch = (width + (width & 1)) << 1;
    //u32 pitch = (((width*16)+31)>>5)<<2;            // Í¨ÓÃËã·¨£¿
}

cBMP15::~cBMP15()
{
    // dbg_printf( "cBMP15 %08x destructed\n", this );
}

cBMP15 createBMP15( u32 width, u32 height )
{
    cBMP15 bmp( width, height );

    u32 pitch = bmp.pitch();           // 15bit bmp pitch Ëã·¨
    //dbg_printf( "pitch: %d bytes\n", pitch );
    //dbg_printf( "buffer %08x\n", bmp.buffer() );

    u32 bufferSize = height * pitch;
    if( bufferSize & 3 ) // Èç¹û bufferSize ²»ÊÇ°´4×Ö½Ú¶ÔÆë£¬¾Í°ÑËûµ÷Õûµ½¶ÔÆë
        bufferSize += 4 - (bufferSize & 3);
    bmp._buffer = new u32[bufferSize>>2];
    return bmp;
}


typedef std::pair< std::string, cBMP15 >  str_bmp_pair;
typedef std::list< str_bmp_pair > str_bmp_list;
static str_bmp_list _bmpPool;

cBMP15 (*missingPicture)( const std::string & filename ) = NULL;

cBMP15 createBMP15FromMem( void * mem )
{
    return cBMP15();
}

struct PACKED SBmpHeader
{
    u16 mark; // "BM"
    u32 fileSize;
    u32 reserved;
    u32 dataOffset;
    u32 headerSize;
    s32 width;
    s32 height; // below 0: the first line is the top one
    u16 planes;
    u16 bits;
    u32 compression; // 0 none, 3 and 6 with the masks below
    u32 unused[5];
    u32 mask[4]; // red, green, blue, alpha
};

// position of the lowest bit of a mask, and how many there are
struct SBmpChannel
{
    u32 shift;
    u32 bits;
    SBmpChannel( u32 mask ) : shift(0), bits(0)
    {
        if( !mask ) return;
        while( !((mask >> shift) & 1) ) ++shift;
        while( shift + bits < 32 && ((mask >> (shift + bits)) & 1) ) ++bits;
    }
    u32 value( u32 pixel ) const { return bits ? (pixel >> shift) & (0xffffffff >> (32 - bits)) : 0; }
    u32 to5( u32 pixel ) const { return bits > 5 ? value( pixel ) >> (bits - 5) : value( pixel ) << (5 - bits); }
};

// 16, 24 and 32 bits. Black is transparent, in 32 bits also every pixel which is more than half transparent.
// A dark color of 24 or 32 bits which is not quite black stays black.
static cBMP15 readBMP( int f )
{
    SBmpHeader header;
    memset( &header, 0, sizeof(header) );
    if( read( f, &header, sizeof(header) ) < 54 || header.mark != 0x4d42 || header.headerSize < 40 ) return cBMP15();

    const u32 bytes = header.bits / 8, width = header.width;
    const u32 height = header.height < 0 ? -header.height : header.height;
    const bool masks = header.compression == 3 || header.compression == 6;
    if( (header.bits != 16 && header.bits != 24 && header.bits != 32) || (header.compression && !masks) ) return cBMP15();
    if( width - 1 >= 4096 || height - 1 >= 4096 || width * height > 0x40000 ) return cBMP15(); // 512 KB of memory
    const u32 pitch = (width * bytes + 3) & ~3;

    if( !masks ) {
        const bool high = header.bits == 16;
        header.mask[0] = high ? 0x7c00 : 0xff0000;
        header.mask[1] = high ? 0x03e0 : 0x00ff00;
        header.mask[2] = high ? 0x001f : 0x0000ff;
        header.mask[3] = header.bits == 32 ? 0xff000000 : 0;
    }
    else if( header.bits != 32 || (header.headerSize < 56 && header.dataOffset < 70) ) header.mask[3] = 0;
    const SBmpChannel red( header.mask[0] ), green( header.mask[1] ), blue( header.mask[2] ), alpha( header.mask[3] );

    cBMP15 bmp = createBMP15( width, height );
    const bool simple = bytes == 2 && header.mask[0] == 0x7c00 && header.mask[1] == 0x03e0 && header.mask[2] == 0x001f; // as most skins
    const u32 lines = pitch < 32768 ? 32768 / pitch : 1; // many at once: single ones are slow
    u8 * line = new u8[pitch * lines];
    const u32 step = bmp.pitch() >> 1;
    memset( bmp.buffer(), 0, bmp.pitch() * height );
    bool useAlpha = false; // many programs leave it 0 everywhere
    for( u32 pass = 0; pass < (alpha.bits ? 2 : 1); ++pass )
    {
        const bool look = alpha.bits && !pass;
        lseek( f, header.dataOffset, SEEK_SET );
        for( u32 y = 0; y < height; ++y )
        {
            if( !(y % lines) ) {
                const u32 wanted = pitch * (height - y < lines ? height - y : lines);
                const int got = read( f, line, wanted );
                const u32 size = got < 0 ? 0 : got;
                if( size < wanted ) memset( line + size, 0, wanted - size ); // the file can be too short
            }
            u16 * out = (u16 *)bmp.buffer() + step * (header.height < 0 ? y : height - 1 - y);
            const u8 * in = line + pitch * (y % lines);
            if( simple ) {
                const u16 * from = (const u16 *)in;
                for( u32 x = 0; x < width; ++x ) {
                    const u32 pixel = from[x];
                    if( pixel & 0x7fff ) out[x] = ((pixel >> 10) & 0x1f) | (pixel & 0x3e0) | ((pixel & 0x1f) << 10) | BIT(15);
                }
                continue;
            }
            for( u32 x = 0; x < width; ++x, in += bytes )
            {
                u32 pixel = in[0] | (in[1] << 8);
                if( bytes > 2 ) pixel |= in[2] << 16;
                if( bytes > 3 ) pixel |= in[3] << 24;
                if( look ) {
                    if( alpha.value( pixel ) ) useAlpha = true;
                    continue;
                }
                if( !(pixel & (header.mask[0] | header.mask[1] | header.mask[2])) ) continue;
                if( useAlpha && !(alpha.value( pixel ) >> (alpha.bits - 1)) ) continue;
                out[x] = red.to5( pixel ) | (green.to5( pixel ) << 5) | (blue.to5( pixel ) << 10) | BIT(15);
            }
            if( look && useAlpha ) break;
        }
    }
    delete[] line;
    return bmp;
}

cBMP15 createBMP15FromFile( const std::string & filename )
{
    //dbg_printf( "createBMP15FromFile (%s)\n", filename );

    str_bmp_list::iterator it;
    for( it = _bmpPool.begin(); it != _bmpPool.end(); ++it )
    {
        if( filename == it->first ) {
            return it->second;
        }
    }

    cBMP15 bmp;
    const int f = open( filename.c_str(), O_RDONLY );
    if( f >= 0 ) {
        bmp = readBMP( f );
        close( f );
    }
    if( !bmp.valid() && missingPicture ) bmp = missingPicture( filename ); // not there, or of a kind which can not be read
    if( bmp.valid() ) _bmpPool.push_back( str_bmp_pair( filename, bmp ) );
    return bmp;
}
