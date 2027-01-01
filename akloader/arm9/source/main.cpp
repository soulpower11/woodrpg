/*
    main.cpp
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

//#define NDS_BOOT
//#define DEBUG
#include <string.h>
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "dbgtool.h"
#if defined(_STORAGE_rpg)
#include <iorpg.h>
#endif
#include <ctype.h>
#include <locale.h>

#if defined(_STORAGE_dstt)
#include <ior4.h>
#endif
#include "memcleaner.h"
#include "loader.h"
#include "msgdisplay.h"
#include "rpgmaps.h"
#include "dlditool.h"
#include "patches.h"
#include "encryption.h"
#include "reset.h"

#include "../../share/ipctool.h"
#include "reset.h"
#include "../../share/gamecode.h"

#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_KERNEL_acekard2)
#define _MENU_NAME "/akmenu4.nds"
#elif defined(_KERNEL_ttmenu)
#define _MENU_NAME "/ttmenu.dat"
#elif defined(_KERNEL_scfw)
#define _MENU_NAME "/scfw.sc"
#elif defined(_KERNEL_edgei)
#define _MENU_NAME "/dsedgei.dat"
#elif defined(_KERNEL_gateway) //Gateway Blue, hardware of Ace3DS+
#define _MENU_NAME "/_dsmenu.dat"
#elif defined(_STORAGE_dstt)
#define _MENU_NAME "/r4.dat"
#elif defined(_STORAGE_ezp)
#define _MENU_NAME "/ezds.dat"
#elif defined(_STORAGE_ncard)
#define _MENU_NAME "/xmenu.dat"
#elif defined(_STORAGE_edge)
#define _MENU_NAME "/wood.nds"
#elif defined(_STORAGE_dspico)
#define _MENU_NAME "/_picoboot.nds"
#elif defined(_STORAGE_r4)
#define _MENU_NAME "/_ds_menu.dat"
#elif defined(_STORAGE_r4idsn)
#define _MENU_NAME "/_dsmenu.dat"
#endif
#if defined(_STORAGE_ace3dsp)
#include "acemaps.h"
#endif
#if defined(_STORAGE_ncard)
#include <ncard.h>
#endif
#include "../../share/kernelfile.h"
#include "pico.h"
static bool isKernel(const char* filename)
{
#if defined(KERNEL_ID)
    if(isWoodFile(filename)) return true;
#endif
#if defined(_STORAGE_dspico) || defined(_STORAGE_edge)
    return false; // _picoboot.nds and wood.nds can be other programs
#else
#if defined(KERNEL_FILE_2)
    if(NULL!=strstr(filename,_MENU_NAME_2)) return true;
#endif
    return NULL!=strstr(filename,_MENU_NAME);
#endif
}
// Id of the card at the start of the console. Some games compare it with the answer of the card now and stay white if it is another one.
// A program which starts Wood can write over it: r4.dat of nds-miniboot leaves zeros there. The card gets the command which the game sends too
static void restoreStartValues(void)
{
    vu32* atStart=(vu32*)0x27ff800;
    vu32* now=(vu32*)0x27ffc00;
    if(0!=now[0]&&0xffffffff!=now[0]) return;
    u32 id=0xfc2;
#if !defined(_STORAGE_dstt) // answer of this one is different, its games get the value from here
    const u8 command[8]={0,0,0,0,0,0,0,CARD_CMD_DATA_CHIPID};
    REG_AUXSPICNTH=CARD_CR1_ENABLE|CARD_CR1_IRQ;
#if defined(CARD_PLAIN)
    const u32 answer=cardWriteAndRead(command,0x00184000);
#else
    const u32 answer=cardWriteAndRead(command,0x00586000);
#endif
    if(0!=answer&&0xffffffff!=answer) id=answer;
#endif
    atStart[0]=atStart[1]=now[0]=now[1]=id;
    *(vu16*)0x27ff850=*(vu16*)0x27ffc10=0x5835;
    *(vu16*)0x27ffc40=1; // started from a card
}
static void resetToSlot2()
{
    // make arm9 loop code
    *((vu32*)0x027FFE08) = (u32)0xE59FF014;  // ldr pc, 0x027FFE24
    *((vu32*)0x027FFE24) = (u32)0x027FFE08;  // Set ARM9 Loop address
    *((vu32*)0x027FFE34) = (u32)0x080000c0;

    sysSetCartOwner(BUS_OWNER_ARM7);  // ARM7 has access to GBA cart

    DC_FlushAll();
    DC_InvalidateAll();

    fifoSendValue32(FIFO_USER_01,SYS_BOOT_SLOT2);
    while(true)
    {
      while(REG_IPC_FIFO_CR&IPC_FIFO_RECV_EMPTY);
      u32 res=REG_IPC_FIFO_RX;
      if(FIFO_PACK_VALUE32(FIFO_USER_01,SYS_ARM7_READY_BOOT)==res) break;
    }

    swiSoftReset();
}

#ifdef __cplusplus
extern "C" {
#endif
void initSystem(void)
{
}
#ifdef __cplusplus
}
#endif

#if defined(_STORAGE_ace3dsp)
// 16 - black, 0 - normal. At the start of vblank, otherwise a part of the old picture is seen
static void setScreens( u32 darkness )
{
    while( REG_DISPSTAT & DISP_IN_VBLANK ) ;
    while( !(REG_DISPSTAT & DISP_IN_VBLANK) ) ;
    *(vu16*)0x0400006c = *(vu16*)0x0400106c = darkness ? 0x8000 | darkness : 0;
}
#endif

int main(void)
{
#if defined(_STORAGE_ace3dsp)
    setScreens( 16 ); // menu has done it already. Its memory is used again here, do not show that
#endif
    irqInit();
    fifoInit();
    irqEnable( IRQ_VBLANK );

    sysSetBusOwners( BUS_OWNER_ARM9, BUS_OWNER_ARM9 );

    REG_POWERCNT|=POWER_ALL_2D;
    lcdSwap();

    initMsg();
    showMsg( MSGID_LOADING, MSG_COLOR );
#if defined(_PICO)
    picoVersion();
#endif

    videoSetModeSub(MODE_0_2D | DISPLAY_BG0_ACTIVE );    //sub bg 2 will be used to print text
    vramSetBankH( VRAM_H_SUB_BG );    // 32k
    zeroMemoryITCM(BG_GFX_SUB,32*1024);
#if defined(_STORAGE_ace3dsp)
    BG_PALETTE_SUB[0] = 0;
    setScreens( 0 );
#endif

#ifdef DEBUG
    // init console
    BG_PALETTE_SUB[255] = RGB15(31,31,31);    //by default font will be rendered with color 255
    REG_BG0CNT_SUB = BG_TILE_BASE(0) | BG_MAP_BASE(8) | BG_PRIORITY_0;
    consoleInit(NULL,0,BgType_Text4bpp,BgSize_T_256x256,8,0,false,true);
#endif
    WRAM_CR=3;
    restoreStartValues(); // before the driver starts

    bool succ = (ELM_Mount()&1)?false:true;

    //bool succ = fatInitDefault();
    dbg_printf( "init fat %s\n", succ ? "succ" : "fail" );
    if( !succ ) {
        showMsg( MSGID_FAT_ERROR, MSG_COLOR );
        return 1;
    }

#ifdef NDS_BOOT
    zeroMemoryITCM( (void *)0x2000000, 0x204000 );    // boot nds
#else
    zeroMemoryITCM( (void *)0x2000000, 0x3c0000 );  // normal loader
    zeroMemoryITCM((void*)0x027ff000,0x800); //clear IPC memory
    DC_FlushAll();
#endif//NDS_BOOT

    u32 patchParams[3]={0,0,0};
#ifdef NDS_BOOT
    const char * filename = "fat0:/akmenu4.nds";  // boot nds
#else
    ALIGN(4) char filename[MAX_FILENAME_LENGTH];          // normal loader
    memset( filename, 0, MAX_FILENAME_LENGTH );
#if defined(_STORAGE_rpg)
    ioRpgReadSram( SRAM_LOADING_FILENAME_START, filename, MAX_FILENAME_LENGTH );
    ioRpgReadSram( SRAM_LOADING_FILENAME_START + MAX_FILENAME_LENGTH, &patchParams, sizeof(patchParams) );
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
    ALIGN(4) char savename[MAX_FILENAME_LENGTH];
    memset( savename, 0, MAX_FILENAME_LENGTH );
#if defined(_PICO)
    if( !picoStart(filename,savename,patchParams) ) {
        showMsg( MSGID_SYS_FILE_MISSING, MSG_COLOR );
        return 1;
    }
    picoSaveFile(filename,savename,patchParams);
    picoStates(filename,savename,patchParams);
#else
    memcpy(filename,(void*)0x23fda00,MAX_FILENAME_LENGTH);
    memcpy(savename,(void*)(0x23fda00+MAX_FILENAME_LENGTH),MAX_FILENAME_LENGTH);
    memcpy(patchParams,(u32*)0x23fd900,sizeof(patchParams));
#endif
#endif
#if defined(_STORAGE_r4) || defined(_STORAGE_r4idsn)
    patchParams[0]&=~PATCH_PROTECTION;
    // download play: only used if loadFile() changed the card control of a game that sends itself, see below
    patchParams[0]|=(PATCH_DMA|PATCH_SD_SAVE|PATCH_DOWNLOAD_PLAY);
#if defined(_STORAGE_ncard)
    // The card reads games by itself, and saves are in its own memory. Everything which needs files while a game runs is off
    patchParams[0]&=~(PATCH_DMA|PATCH_SD_SAVE);
    u32 codeSectors[KNCardCodeBlocks];
    memcpy(codeSectors,(void*)KNCardParamCode,sizeof(codeSectors));
    CPatcher::iRtsSlot=(patchParams[0]&PATCH_RTS)?*(u32*)KNCardParamRts:0;
    if(!CPatcher::iRtsSlot) patchParams[0]&=~PATCH_RTS;
    const u32 menuSlot=*(u32*)KNCardParamMenu;
    const u32 menuSum=*(u32*)KNCardParamSum;
    const u32 slot=*(u32*)KNCardParamSlot;
    const u32 slots[2]={slot,*(u32*)KNCardParamSlot2};
    const TNCardSave slotSave=*(TNCardSave*)KNCardParamSave;
    const TNCardBanks banks=*(TNCardBanks*)KNCardParamBanks;
    if(!menuSlot) patchParams[0]&=~PATCH_SOFT_RESET;
    // Code for the game can be there, and it only uses empty memory. The programs which start Wood leave something in it
    memset((void*)0x23fc000,0,0x23fda00+2*MAX_FILENAME_LENGTH-0x23fc000);
    if(banks.bank[0]) patchParams[0]=(patchParams[0]&~PATCH_SAVE_MASK)|PATCH_SD_SAVE|((banks.bank[1]?10:(banks.pages>4096?12:11))<<PATCH_SAVE_SHIFT); //4 Mbit and more, see PatchSDSave_Copy()
#endif
#elif defined(_STORAGE_ak2i)
    patchParams[0]|=PATCH_SD_SAVE;
#endif
#endif//NDS_BOOT

    strlwr( (char *)filename );
    dbg_printf("%s\n", filename );

    if( 0 == strncmp( "slot2:/", filename, 7 ) ){
        resetInterrupts();
        resetARM9Memory();
        resetToSlot2();
    }

    u32 originSpeed = 0;
    u32 changedSpeed = 0;
    u32 sizeMask=0;
    bool hasRSA = false;
    bool loadSucc = loadFile( (char *)filename, originSpeed, changedSpeed, sizeMask, hasRSA );
#if defined(_STORAGE_dstt)
    if( ioFailed() ) { // the memory card does not answer, a part of the game is missing
        showMsg( MSGID_FAT_ERROR, MSG_COLOR );
        return 1;
    }
#endif
    if( loadSucc ) {
        dbg_printf("%08x\n", __NDSHeader->cardControl13 );
#if defined(_KERNEL_scfw)
        const bool isMenu = isKernel( (char *)filename ); // game code is ENG0, but it is not a game
#else
        const bool isMenu = false;
#endif
        if( isMenu || (__NDSHeader->arm7destination >= 0x037F8000 || 0x23232323 == gamecode(__NDSHeader->gameCode)) ) { // 0x23232323 = "####", homebrew programs
#ifndef NDS_BOOT
            if( !isKernel((char *)filename) ) {
                // DLDI patch
#if defined(_STORAGE_rpg)
                static const char * sdPatch = "fat0:/__rpg/rpg_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/rpg_nand.dldi";
#elif defined(_KERNEL_r4dspro) // not the file of ak2: it has the wrong way to write for this card
                static const char * sdPatch = "fat0:/__rpg/ak2_sd_singlewrite.dldi";
                static const char * nandPatch = "fat0:/__rpg/ak2_sd_singlewrite.dldi";
#elif defined(_STORAGE_ak2)
                static const char * sdPatch = "fat0:/__rpg/ak2_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/ak2_sd.dldi";
#elif defined(_STORAGE_dstt)
                static const char * sdPatch = "fat0:/__rpg/dstt_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/dstt_sd.dldi";
#elif defined(_STORAGE_ezp)
                static const char * sdPatch = "fat0:/__rpg/ezp_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/ezp_sd.dldi";
#elif defined(_STORAGE_ncard)
                static const char * sdPatch = "fat0:/__rpg/ncard_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/ncard_sd.dldi";
#elif defined(_KERNEL_cyclods)
                static const char * sdPatch = "fat0:/__rpg/cyclods_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/cyclods_sd.dldi";
#elif defined(_STORAGE_edge)
                static const char * sdPatch = "fat0:/__rpg/edge_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/edge_sd.dldi";
#elif defined(_STORAGE_dspico)
                static const char * sdPatch = "fat0:/__rpg/dspico_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/dspico_sd.dldi";
#elif defined(_KERNEL_r4sdhc) // not the name of the original R4: an older file there writes to wrong places, the addresses are not the same
                static const char * sdPatch = "fat0:/__rpg/r4sdhc_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/r4sdhc_sd.dldi";
#elif defined(_STORAGE_r4ds)
                static const char * sdPatch = "fat0:/__rpg/r4_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/r4_sd.dldi";
#elif defined(_STORAGE_ace3dsp)
                static const char * sdPatch = "fat0:/__rpg/ace3dsp_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/ace3dsp_sd.dldi";
#elif defined(_STORAGE_r4)
                static const char * sdPatch = "fat0:/__rpg/r4_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/r4_sd.dldi";
#elif defined(_STORAGE_ak2i)
                static const char * sdPatch = "fat0:/__rpg/ak2i_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/ak2i_sd.dldi";
#elif defined(_STORAGE_r4idsn)
                static const char * sdPatch = "fat0:/__rpg/r4idsn_sd.dldi";
                static const char * nandPatch = "fat0:/__rpg/r4idsn_sd.dldi";
#endif
                const char * patch = NULL;
                if( 0 == memcmp( filename, "fat0:/", 6 ) || 0 == memcmp( filename, "FAT0:/", 6 ) ) {
                    patch = nandPatch;
                } else if( 0 == memcmp( filename, "fat1:/", 6 ) || 0 == memcmp( filename, "FAT1:/", 6 ) ) {
                    patch = sdPatch;
                }
                if( NULL != patch ) {
                    dldiPatch( patch, (data_t *)__NDSHeader->arm9destination, __NDSHeader->arm9binarySize );
                }
                //argv support
                if(NULL!=patch)
                {
                  __system_argv->argvMagic=ARGV_MAGIC;
                  __system_argv->commandLine=(char*)(__NDSHeader->arm9destination+__NDSHeader->arm9binarySize);
                  __system_argv->length=strlen(filename);
                  memcpy(__system_argv->commandLine,filename,3);
                  memcpy(__system_argv->commandLine+3,filename+4,__system_argv->length-3);
#if defined(_STORAGE_ace3dsp)
                  //homebrew has no save file, menu leaves name of the file to open there
                  if(savename[0])
                  {
                    char* next=__system_argv->commandLine+__system_argv->length;
                    const u32 length=strlen(savename);
                    memcpy(next,savename,3); //fat0:/ -> fat:/
                    memcpy(next+3,savename+4,length-3);
                    __system_argv->length+=length;
                  }
#endif
#if defined(_PICO)
                  __system_argv->commandLine[__system_argv->length++]=0;
                  __system_argv->length+=picoArguments(__system_argv->commandLine+__system_argv->length);
#endif
                }
#if defined(_STORAGE_ncard)
                CPatcher::iMenuSlot=menuSlot;
                CPatcher::iMenuSum=menuSum;
                if(menuSlot) patchHBExit(patchParams[0]);
#elif defined(_STORAGE_ace3dsp)
                patchHBExit(patchParams[0]);
#else
                if(patchParams[0]&PATCH_SOFT_RESET) patchHB();
#endif
            }
#endif
        } else {// official programs
            Decrypt();
#if defined(_STORAGE_ncard)
            CPatcher::iBanks=banks;
            memcpy(CPatcher::iSlots,slots,sizeof(slots));
            CPatcher::iMenuSlot=menuSlot;
            *(vu32*)0x27fff64=0; //see bank.c
#endif
            if( patchParams[0] & PATCH_DOWNLOAD_PLAY ) {
                if( !(hasRSA && __NDSHeader->cardControl13 != originSpeed) ) {
                    patchParams[0] &= ~PATCH_DOWNLOAD_PLAY;
                }
            }

            switch(__NDSHeader->unitCode)
            {
              case 0:
                {
#if defined(_STORAGE_ace3dsp)
                  patchDS(filename,savename,patchParams,originSpeed,sizeMask);
#else
                  patchDS(filename,patchParams,originSpeed,sizeMask);
#endif
                }
                break;
              case 2:
                {
#if defined(_STORAGE_ace3dsp)
                  patchDSi(filename,savename,patchParams,sizeMask);
#else
                  patchDSi(filename,patchParams,sizeMask);
#endif
                }
                break;
#if defined(_STORAGE_ezp)
              default: //only for DSi. Not patched, so it could write to the chip of the card, see PatchCard7()
                showMsg( MSGID_LOADING, MSG_ERROR_MAP_COLOR );
                while(true) swiWaitForVBlank();
#endif
            }
            // this must be put in the end of all disk operations
            // build some reading mappings
#if defined(_STORAGE_rpg)
            rpgBuildMaps((char*)filename,((patchParams[0]&PATCH_PROTECTION)?true:false));
#elif defined(_STORAGE_ncard)
            CPatcher::StoreCode(codeSectors);
            // The last access to the card. The game is there now, and no files
            if(slots[1]&&!ncardCheckTables(slots))
            {
                showMsg( MSGID_TABLE_ERROR, MSG_ERROR_MAP_COLOR );
                while(true) swiWaitForVBlank();
            }
            bool ready=ncardActivate(slot,slotSave);
            if(ready)
            {
                ALIGN(4) u32 header[128];
                ready=ncardReadGame(0,header)&&header[3]==*(u32*)__NDSHeader->gameCode&&header[8]==__NDSHeader->arm9romOffset&&header[12]==__NDSHeader->arm7romOffset;
            }
            if(!ready)
            {
                showMsg( MSGID_FAT_ERROR, MSG_COLOR );
                while(true) swiWaitForVBlank();
            }
            CPatcher::CheckCode();
#elif defined(_STORAGE_ace3dsp)
            //maps are built by the patcher
#elif defined(_STORAGE_r4)
            r4BuildMaps(filename,savename);
#elif defined(_STORAGE_ak2i)
            ak2iBuildMaps(filename,savename,((patchParams[0]&PATCH_PROTECTION)?true:false));
#elif defined(_STORAGE_r4idsn)
            r4idsnBuildMaps(filename,savename);
#endif
        }

        dbg_printf("%08x\n", __NDSHeader->cardControl13 );
        ELM_Unmount();
#if defined(_STORAGE_dstt)
        if( ioFailed() ) {
            showMsg( MSGID_FAT_ERROR, MSG_COLOR );
            return 1;
        }
#endif

        resetInterrupts();
        resetAndLoop();

    }
    else {
        dbg_printf("load (%s)fail\n", filename );
#if defined(NDS_BOOT) || defined(_STORAGE_ace3dsp)
        showMsg( MSGID_SYS_FILE_MISSING, MSG_COLOR ); //do not stay at "loading" if the file could not be opened
#endif
        return 1;
    }

    return 0;
}
