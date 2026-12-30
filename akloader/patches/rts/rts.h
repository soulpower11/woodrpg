/*
    rts.h - save states (real time save)
    Parts of the design (list of registers, order of the steps, messages between processors) follow DSInGameMenu
    by Juan David Pernett, zlib license. The code here is for the loader of Wood.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __RTS_H__
#define __RTS_H__

// Layout of the state file, in sectors. The menu of Wood makes the file and writes everything but slots before each start.
#define RTS_MAGIC          0x31535452 // RTS1
#define RTS_VERSION        3    // states of other versions are not loaded
#define RTS_VERSION_PACKED 4    // only in the header of a slot: data is compressed, see pack.c
#define RTS_ENGINE_SECTOR  1    // program of the engine
#define RTS_ENGINE_SECTORS 95
#define RTS_SWAP_SECTOR    96   // memory of the game where the engine runs
#define RTS_SWAP_SECTORS   128
#define RTS_FIRST_SECTORS  224  // this part must be in one piece on the card
#if defined(CARD_ncard) || defined(_STORAGE_ncard)
// N-Card: nothing is written while a game runs. The state file is only this, and it is shown in the table of the game
#define RTS_CODE_SECTORS   640  // memory from RTS_X on: the engine, then the place for two banks of video memory
#define RTS_THEME_SECTOR   736
// Two files: rts/menu.bin is for all games, without the code between engine and theme. rts/<game>.rts starts with RTS_INFO_SECTOR, the code of
// the game is in complete blocks of the chip after that
#define RTS_FILE_SKIP      RTS_CODE_SECTORS
#define RTS_SHARED_PARTS   19   // of 16 KB
#define RTS_INFO_SECTOR    1248
#define RTS_CHEAT_SECTOR   1249
#define RTS_UNDO_SECTOR    1250
#define RTS_SLOT_SECTOR    1312
#define RTS_NCARD_PARTS    41   // of 16 KB
#define RTS_CODE_PART      3    // RTS_SWAP_SECTOR
#define RTS_CODE_PARTS     20
#define RTS_CHEAT_DATA     RTS_SLOT_SECTOR // in the table, after the file: parts of usrcheat.dat with this game
#define RTS_CHEAT_PARTS    48   // up to
#define RTS_RESTART        0x27ffdf8 // "Reset" in the game: two words for the menu of Wood, RTS_MAGIC or RTS_TURN_ON and its inverse
#define RTS_TURN_ON        0x32535452 // the same, and Wood turns save states on
#define RTS_X              0x02010000 // memory for the engine, 64K. Code of the game, it does not change
#define RTS_X_ALL          (RTS_CODE_SECTORS*512)
#define RTS_STATES_SECTOR  RTS_CHEAT_SECTOR // SRtsStates
#define RTS_STATES_NONE    1    // instead of the magic: turned on, but there is no place on the card
#define RTS_STATES_BYTES   (5*1024*1024) // for each of the two places. Must be enough for a state which can not be compressed
#define RTS_SLOTS          1
#else
#define RTS_THEME_SECTOR   1472 // SRtsTheme, then bitmaps
#define RTS_FILE_SKIP      0
#define RTS_INFO_SECTOR    1984 // SRtsInfo
#define RTS_CHEAT_SECTOR   1985 // SRtsCheats
#define RTS_UNDO_SECTOR    1986 // SRtsUndoHeader, then SRtsUndo: what cheats write over
#define RTS_SLOT_SECTOR    2048
#define RTS_X              0x02200000 // memory for the engine, 64K
#define RTS_X_ALL          RTS_X_SIZE
#define RTS_SLOTS          5
#endif
#define RTS_VRAM_SECTOR    224  // banks A-D of the game while the menu or capture uses them
#define RTS_NOW_SECTOR     1248 // picture and thumbnail of the game now
#define RTS_THEME_SECTORS  512
#define RTS_CHEATS_OFF     1
#if defined(CARD_ncard) || defined(_STORAGE_ncard)
#define RTS_UNDO_FILE      (RTS_UNDO_SECTOR-RTS_INFO_SECTOR) // place in the file
#else
#define RTS_UNDO_FILE      RTS_UNDO_SECTOR
#endif
#define RTS_UNDO_MAGIC     0x31444e55 // UND1
#define RTS_UNDO_RULES     2 // of WriteCheatUndo(), only for the menu of Wood: a list with older rules is made again
#define RTS_UNDO_IN_SECTOR 25
#define RTS_UNDO_COUNT     (61*RTS_UNDO_IN_SECTOR)
#define RTS_UNDO_CHECK     0x40000000 // in address: only if the word 8 bytes later is SRtsUndo::check
#define RTS_UNDO_ON        0x80000000 // in pos: the cheat is on
#define RTS_SLOT_SECTORS   10240
#define RTS_QUICK_SLOT     4    // only for the quick keys. Files of older builds end before it
#define RTS_FILE_SECTORS   (RTS_SLOT_SECTOR+RTS_SLOTS*RTS_SLOT_SECTORS)
#define RTS_SMALL_SECTORS  (RTS_SLOT_SECTOR+RTS_QUICK_SLOT*RTS_SLOT_SECTORS)
#define RTS_MAX_RUNS       60

// After the slots, only if there is place: the save file (.sav) for each slot. n - sectors of the save file
#define RTS_SAVE_SECTOR    RTS_FILE_SECTORS      // SRtsSaveMap, written before each start
#define RTS_BACKUP_SECTOR  (RTS_SAVE_SECTOR+1)   // SRtsBackup
#define RTS_SAVE_DATA      (RTS_SAVE_SECTOR+2)   // save file which was replaced by the last load, then slots
#define RTS_SAVE_MAX       2048
#define RTS_SAVE_END(n)    (RTS_SAVE_DATA+(1+RTS_SLOTS)*(n))

// Slot
#if defined(CARD_ncard)
// First block of the place. The header is on its last page and is written last. Data starts at the second block: the picture, then
// the compressed pieces one after another
#define RTS_S_GX           0
#define RTS_S_BITMAP       7
#define RTS_S_PATCHES      10
#define RTS_S_THUMB        34
#define RTS_S_REGS9        39
#define RTS_S_REGS7        40
#define RTS_S_END          41
#define RTS_S_LINES        176  // of the picture, a sector for each. The rest of the screen has text
#define RTS_PATCHES        24
#else
#define RTS_S_HEADER       0
#define RTS_S_BITMAP       1    // 3 sectors, bit is set if the sector of data is not empty. Compressed: places of the pieces
#define RTS_S_REGS9        4
#define RTS_S_REGS7        5
#define RTS_S_DATA         6
#define RTS_S_GX           10006 // matrices of 3d, 7 sectors
#define RTS_S_PATCHES      10013 // list of changes of the loader in the game, up to RTS_PATCHES sectors
#define RTS_PATCHES        24
#define RTS_S_LAST         10040 // last piece of compressed data, there is no place for it at the end of the data
#define RTS_S_PICTURE      9808 // 256x192, then thumbnail
#endif
#define RTS_D_PALETTE      0
#define RTS_D_OAM          4
#define RTS_D_ITCM         8
#define RTS_D_DTCM         72
#define RTS_D_VRAM         104
#define RTS_D_WRAM7        1416
#define RTS_D_RAM          1608
#define RTS_D_COUNT        9800
#define RTS_PICTURE_SECTORS 192
#define RTS_THUMB_SECTORS  5
#define RTS_THUMB_W        38
#define RTS_THUMB_H        28

#define RTS_X_SIZE         0x10000

#ifndef __ASSEMBLER__
typedef struct {unsigned int file,card;} SRtsRun;

// First sector of the file
typedef struct
{
  unsigned int magic,version,runs,slots;
  SRtsRun run[RTS_MAX_RUNS];
  unsigned int content[2];    //which engine and skin are in the file, only for the menu of Wood. 0 - not known
} SRtsFile;

typedef struct
{
  unsigned int settingsCard;  //sector of rts/settings.bin on the card
  unsigned int cheatStart;    //offset of the game in usrcheat.dat. size is 0 without cheats, here is RTS_CHEATS_OFF if there are some and they are turned off
  unsigned int cheatSize;
  char name[256];             //of the game, utf-8
  unsigned int saves;         //1 - SRtsSaveMap is there
} SRtsInfo;

#define RTS_STATES_BLOCKS  40   // of a place if a block has 128 KB

// N-Card: where the states of the game are in the chip, written by the menu of Wood before each start. The engine writes only there
typedef struct
{
  unsigned int magic;         //RTS_MAGIC, RTS_STATES_NONE or 0: turned off
  unsigned int block,count;   //bytes of a block, blocks of a place
  unsigned int id;            //of the file. What another file has left on the card is not valid
  unsigned int warning;       //before a state is saved. 0: until it is hidden, 1: always, 2: never
  unsigned int bank[2];       //places for the save of 4 Mbit, 0 - smaller save
  unsigned int save;          //0 - no save, 1 - 4 Mbit, else 2+TNCardSave
  unsigned int address[2][RTS_STATES_BLOCKS]; //lowest byte: number of the block in the file system, it stays the same in each write
} SRtsStates;

// Pieces of the save file
typedef struct
{
  unsigned int sectors,runs,reserved[2];
  SRtsRun run[RTS_MAX_RUNS];
} SRtsSaveMap;

// pending: the menu of Wood has to write it to <save file>.bak. loaded: sum of the save file which was put by the last load
typedef struct {unsigned int magic,sectors,pending,loaded;} SRtsBackup;

// Pieces of usrcheat.dat with this game
typedef struct
{
  unsigned int runs,reserved;
  SRtsRun run[RTS_MAX_RUNS];
} SRtsCheats;

typedef struct {unsigned int magic,cheatFile,cheatStart,cheatSize,romSize,romCrc,count,rules;} SRtsUndoHeader;
// address: upper 4 bits - RTS_UNDO_CHECK and size (0 - 4 bytes, 1, 2). pos: the cheat in usrcheat.dat, from the start of the game
typedef struct {unsigned int address,value,original,pos,check;} SRtsUndo;

// rts/settings.bin, the same for all games
typedef struct
{
  unsigned int magic;
  unsigned char menu,save,load,ask; //index of the choice in the settings window
  unsigned char restart;      //the menu of Wood starts last game again
} SRtsSettings;

enum {ERtsLower,ERtsFolder,ERtsLight,ERtsButton3,ERtsButton4,ERtsTitleL,ERtsTitleR,ERtsSpinL,ERtsSpinR,ERtsMenu,ERtsProgress,ERtsBar,ERtsImages};
typedef struct {unsigned short w,h,sector,reserved;} SRtsImage; //sector is from the start of the theme, 0 - no such file
typedef struct
{
  SRtsImage image[ERtsImages];
  unsigned short title[16];   //lines of the title bar
  unsigned short formFrame,formBody,formText,formTitle,buttonText;
  unsigned short spinNormal,spinFocus,spinFrame,spinText,spinHigh;
  unsigned short listBar1,listBar2,listText,listHigh;
  unsigned short popText,popHigh,popBar;
  unsigned short mainText,mainHigh,mainBar1,mainBar2,mainOpacity;
  unsigned short folderColor,startColor,startText;
  short folderX,folderY,upX,upY,lightX,lightY;
  short startX,startY,startW,startH;
  short menuX,menuY,itemX,itemY,barLeft,itemH,itemW,spinWidth;
} SRtsTheme;
#endif

#endif
