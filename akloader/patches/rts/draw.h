// see engine9.c and menu.c
#ifndef __DRAW_H__
#define __DRAW_H__
#include "engine.h"
#include <stdbool.h>

#define SCREEN ((u16*)0x6840000)  //bank C, shown by main engine on the lower screen
#define TOP    ((u16*)0x6600000)  //bank D, sprites of sub engine cover the upper screen
#define SPARE_C ((u16*)0x6858000) //32K after the picture
#define SPARE_D ((u16*)0x6618000)
#define THUMBS (SPARE_D+0x1c00)
// They take the place of the thumbnails while a state is saved or loaded, the menu is over then
#define PACK_SECTORS 16
#define PACK_HASH (THUMBS)          // 2K
#define PACK_IN   (THUMBS+0x400)    // 8K
#define PACK_OUT  (THUMBS+0x1400)   // 8K
#if defined(CARD_ezp) //it has the largest one
#define WORK   ((u32*)(RTS_X+0xdc00))
#define WORK_SIZE 0x2400
#elif defined(CARD_dspico)||defined(CARD_r4ds)||defined(CARD_edge)
#define WORK   ((u32*)(RTS_X+0xda00)) //the card needs a larger buffer or compression, see card_ezp.h, card_dspico.h, card_r4ds.h
#define WORK_SIZE 0x2600
#else
#define WORK   ((u32*)(RTS_X+0xd100))
#define WORK_SIZE 0x2f00
#endif

typedef struct
{
  u32 magic,version,game,crc,dtcm,sectors,stub,date,time,picture,gx;
  u32 card,scrolls;         //CARD_ID; scrolls: 1 - scroll is there, 2 - all of SMeasure
  struct SMeasure
  {
    u32 scroll[4];          //x|y<<16 of the backgrounds of main engine
    u16 windows[4],fade;    //registers 0x4000040-0x4000046, 0x4000054
    u16 alpha,alphaSub;     //0x4000052, 0x4001052
  } m;
  u32 patches;              //sectors of the list of changes, 0 - state can not be used on other cards
  struct SFog {u32 there,color,offset,table[8],clear;} fog; //registers 0x4000358, 0x400035c, 0x4000360, 0x4000350
  u32 chip;                 //id of the card, 0 - not known
  u32 saveSectors,saveSum;  //the save file in the state, 0 - it is not there
  u32 list;                 //polygons of 3d the game was sending, see gxSyncList. 0 - not known. 0x40: there were none in memory
#ifdef CARD_ncard
  u32 id,serial,hide;       //of SRtsStates, the higher serial is newer, hide: no warning before the next state
  u32 end,sum,headerSum;    //sectors of the place which are used, sum of them without the header
  u8 order[RTS_STATES_BLOCKS]; //blocks of the place, without the ones that could not be written
#endif
} SHeader;
typedef union {SHeader h;u32 sector[128];} UHeader;

extern UHeader headers[RTS_SLOTS],now;
extern u32 slots; //there is no slot for quick keys if the card had no place for it
extern union UTheme {SRtsTheme t;u32 sector[128];} themeSector;
#define theme themeSector.t
extern union UInfo {SRtsInfo i;u32 sector[128];} infoSector;
#define info infoSector.i
extern union USettings {SRtsSettings s;u32 sector[128];} settingsSector;
#define settings settingsSector.s

// engine9.c
void readSector(u32 sector,u32* p);
void writeSector(u32 sector,const u32* p);
void readCard(u32 sector,u32* p);   //sector of the card
void writeCard(u32 sector,const u32* p);
void flush(void);
void arm7(u32 cmd,u32 from,u32 to,u32 size);
void waitFrames(u32 count);
void waitKeys(void);
u32 getDtcm(void);
extern u32 driver[256];               //session.c. Free while a state is saved. Used by cheatsUndo too
void sessionKeep(const SConfig* c);
void sessionApply(const SConfig* c,u32 keepStart,u32 keepSize,u32 list,u32 sectors,u32 card,u32 chip); //list: sector in the slot, card and chip: of the state
u32 chipId(void);
void fogMeasure(struct SFog* f); //fog.c. Bank A has to be free, matrices are changed
void measure(struct SMeasure* m); //measure.c. Banks A and G have to be free, G is at 0x6000000
bool headerValid(const UHeader* h,const SConfig* c);

#ifdef CARD_ncard
extern u32 slotSector;
extern bool saveHide;    //the next state has "do not show again"
bool stateDelete(const SConfig* c);
void pictureAgain(void); //the game now, on the upper screen
#endif

// pack.c
u32 pack(u16* out,const u16* p,u32 limit);
void unpack(u16* out,u32 sector);

// menu.c
enum {MENU_BACK,MENU_SAVE,MENU_LOAD,MENU_EXIT,MENU_SAVE_EXIT,MENU_RESTART,MENU_TURN_ON};
#ifdef CARD_READONLY
#define isRestart(what) ((what)>=MENU_RESTART)
#else
#define isRestart(what) ((what)==MENU_RESTART)
#endif
u32 menu(SConfig* c);
void uiStart(void);
void menuDraw(void);     //the main window without the upper screen
void quickStart(SConfig* c,bool save);
void progressStart(const char* text,const char* top,u32 slot);
void progress(u32 done,u32 all);
void progressEnd(const char* text,const char* top,u32 slot);
void message(const char* title,const char* text);
void keysApply(SConfig* c);

// cheats.c
u32 cheatsOpen(SConfig* c); //1 - game has no cheats, 2 - they are turned off
void cheatsUndo(bool fromList);
#endif
