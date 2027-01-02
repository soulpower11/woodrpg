/*
    patches.h
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2008 somebody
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

#ifndef __PATCHES_H__
#define __PATCHES_H__

#include <nds.h>
#include <elm.h>
#include "../../share/flags.h"
#include "msgdisplay.h"
#if defined(_STORAGE_ncard)
#include <ncard.h>
#endif

#define ArraySize(a) (sizeof(a)/sizeof(a[0]))

//0x027fff60 - unused.
//0x027fff64 - sdState. used for dma and sdsave.
//0x027fff68 - arm7 softreset/cheats - original vblank handler.
//0x027fff6c - softreset state flag.

class CPatcher
{
  public: //param
    inline bool IsNoDMA(void) {return iParam&PATCH_NO_DMA;};
    inline bool IsDownloadPlay(void) {return iParam&PATCH_DOWNLOAD_PLAY;};
    inline bool IsCheats(void) {return iParam&PATCH_CHEATS;};
#if defined(_STORAGE_ace3dsp)
    inline bool IsRts(void) {return iParam&PATCH_RTS;};
#endif
    inline bool IsSoftReset(void) {return iParam&PATCH_SOFT_RESET;};
    inline bool IsDMA(void) {return iParam&PATCH_DMA;};
    inline bool IsSDSave(void) {return iParam&PATCH_SD_SAVE;};
    inline bool IsPSRAM(void) {return iParam&PATCH_PSRAM;};
    inline bool IsProtection(void) {return iParam&PATCH_PROTECTION;};
    inline bool IsLinkage(void) {return iParam&PATCH_LINKAGE;};
    inline bool IsRumble(void) {return iParam&PATCH_RUMBLE;};
    inline bool IsCommon(void) {return (IsCheats()||IsSoftReset());};
    inline u32 CommonParam(void) {return (iParam&(PATCH_SOFT_RESET|PATCH_CHEATS));};
    inline bool IsSoftResetOnly(void) {return CommonParam()==PATCH_SOFT_RESET;};
    inline u32 Language(void) {return ((iParam&PATCH_LANGUAGE_MASK)>>PATCH_LANGUAGE_SHIFT);}
    u32 SaveMask(void);
#if defined(_STORAGE_ncard)
  public:
    static TNCardBanks iBanks; //for saves of 4 Mbit
    static u32 iSlots[2]; //tables of the game, the second one only for games of more than 256 MB
    u32 iProtMe; //not 0: place for the code against the protection
    static u32 iBanksEnd; //end of the memory for its code and the lists after it, or 0
    static u32 iRtsSlot; //the same for the file of the in-game menu, 0: no menu
    static bool StoreCode(const u32* aSectors); //before the card has no files: the code of the game where this menu will run
    static bool CheckCode(void);  //after it: can the menu read it, otherwise it stays off
    static u32 iMenuSlot; //table with the boot file and its first part there, for the way back to the menu
    static u32 iMenuSum; //only for homebrew: sum of the programs in it
#endif
  public:
    inline const char* FileName(void) {return iFileName;};
#if defined(_STORAGE_ace3dsp)
    inline const char* SaveName(void) {return iSaveName;};
#endif
    inline u32 FixedAddr(void) { return iFixedAddr;};
    inline u32 FixedData(void) { return iFixedData;};
    inline u32 UncompressedSize(void) { return iUncompressedSize;};
    inline u32 GameCode(void) {return iGameCode;};
    inline u32 GameCodeAll(void) {return iGameCodeAll;};
  protected:
#if defined(_STORAGE_ace3dsp)
    CPatcher(const char* aFileName,const char* aSaveName,u32* aParams,u32 aSizeMask);
    void InstallReset(u32 anISR,s32 anISRAddress,u32 aDestination);
  public:
    static u32 Hotkey(u32 aFlags);
  protected:
    inline u32 Hotkey(void) {return Hotkey(iParam);}
#if defined(_STORAGE_ace3dsp)
    void PatchRts(void);
#if defined(_STORAGE_ncard)
    bool RtsCode(void);
#endif
    bool OpenRts(u32& aSector);
#endif
#else
    CPatcher(const char* aFileName,u32* aParams,u32 aSizeMask);
#endif
  protected: //arm7 hook
    void SearchArm7(void);
#if defined(_STORAGE_ezp) || defined(_KERNEL_r4dspro)
    void PatchCard7(void);
#endif
#if defined(_STORAGE_ncard)
    void PatchInfrared7(void);
#endif
    void PatchSoftReset7(u32 anArm7Address2);
    void PatchCheats(void);
    void PatchArm7E(u32 anArm7Address2);
  protected: //cheats
    u32 LoadARCodeTable(u32 aPatchEntry7,u32 aPatchEntry7End);
  protected:
    struct SOverlayInfo
    {
      u32 iOverlayId;
      s32 iLoadAddress;
      u32 iPatchAddress;
      u32 iFixAddresses[2];
    };
  protected: //common
    void NeedUncompressed(void);
    u32 UncompressRom(u8* aMainMemory,u32 aCodeLength,u32 aMemOffset);
    void PatchMem(u32 aCpu,s32 anOffset,u32 aValue);
    void PatchOverlay6(u32 aLoadAddress,u32 aPatchAddress);
    void PatchOverlay7(u32 aLoadAddress);
    void PatchOverlay8(u32 aLoadAddress,u32 aPatchAddress,u32 aFirst,u32 aSecond);
    void PatchRepatch(void);
    void PatchRepatch7(u32* aPos);
    u32* PatchRepatch9(void);
    u32* PushRepatch9(u32* aTarget,bool aType);
    u32 CountRepatch9(void);
#if defined(_STORAGE_ace3dsp)
    u32 ReserveRepatch7(void);
    u32 EndITCM(void);
#endif
    void PatchArm7Check(void);
    void FixProtectionRegion2(void);
    void PatchLanguage(bool aDSi);
    void PatchMPU2(s32 anAddress);
  protected: //protection
    enum TFixType
    {
      EFix01,
      EFix02
    };
  protected: //protection
    void PatchOverlay(SOverlayInfo& anInfo);
    void PatchOverlay9(u32 aLoadAddress,u32 aPatchAddress,u32 aShift);
    void PatchOverlay10(u32 aFixAddress1,u32 aFixAddress2,u32 aFixAddress3,u32 aPatchAddress,u32 aCode,u32 aRead,bool aNew,u32 aBack);
    void PatchOverlay11(s32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay12(u32 aLoadAddress,u32 aPatchAddress,u32 aRead,u32 aShift,bool aNew);
    void PatchOverlay13(u32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay14(u32 aLoadAddress,u32 aPatchAddress,u32 anOverlay,u32 anAddress,bool aThumb=false);
    void PatchOverlay15(u32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay16(s32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay17(s32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay18(s32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay19(u32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void PatchOverlay20(u32 aLoadAddress,u32 aPatchAddress,u32 aRead,bool aNew);
    void FixPatch01(const u8* aPatch,u32 aSize,TFixType aType);
    void FixPatch02(const u8* aPatch,u32 aSize,TFixType aType);
    void FixPatch03(const u8* aPatch,u32 aSize);
    void PatchRead(const u8* aPatch,u32 aPatchSize,u32 aRead,bool aNew);
  protected: //sdsave
    enum TOpType
    {
      ESDRead=0,
      ESDWrite=1,
      ESDVerify=2
    };
    enum TSave6Type
    {
      ESave6Type71,
      ESave6Type83,
      ESave6Type88
    };
    enum TSave9Type
    {
      ESave9Type61,
      ESave9Type88
    };
  protected: //sdsave
    void PatchSDSave(void);
    void PatchSDSave0(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction);
    void PatchSDSave1(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction,u32 aShift);
    void PatchSDSave2(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction,u32 aShift);
    void PatchSDSave3(u32 aPatchMem,s32 aPatchCalls,u32 aPatchInstruction);
    void PatchSDSave4(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction,u32 aShift);
    void PatchSDSave5(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction,bool aPatchId);
    void PatchSDSave6(u32 aPatchMem,s32 aPatchCalls,u32 aPatchInstruction,TSave6Type aType);
    void PatchSDSave7(u32 aPatchMem,s32 aPatchCalls,u32 aPatchInstruction);
    void PatchSDSave8(u32 aPatchMem,u32* aPatchCalls,u32 aPatchInstruction);
    void PatchSDSave9(u32 aPatchMem,s32 aPatchCalls,u32 aPatchInstruction,TSave9Type aType);
    void PatchSDSave10(u32 aPatchMem,s32 aPatchCalls,u32 aPatchInstruction);
    void PatchSDSave_Copy(u32 aPatchMem);
#if defined(_STORAGE_ncard)
    void PatchBanks(void);
    void PatchDual(u32 anEntry);
    u32 MemoryEnd(u32 aStart);
    u32 ResetTarget(u32 aUsual);
#endif
    void PatchSDSave_MainFunc(u32 aPatchMem,u32 aPatchInstruction,u32* aCall,TOpType aType,bool aStyle);
    void PatchSDSave_MainFuncThumb(u32 aPatchMem,u32 aPatchInstruction,s32 aCall,TOpType aType,bool anOldStyle);
    void PatchSDSave_UnusedFunc(u32* aCall,u32 aFunc11,u32 aFunc12,u32 aFunc13,u32 aFunc14,u32 aFunc15);
  protected: //dma
    void InitDMA4(void);
#if defined(_STORAGE_ezp)
    u32 FindMulti(void);
    void PatchMulti(u32 aTable);
#endif
    void PatchCardId(s32 aMemory);
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn) || defined(_STORAGE_ace3dsp)
    void PatchCardIdThumb(s32 aMemory);
#endif
#if defined(_STORAGE_ace3dsp)
    void PatchCardReady(void);
#endif
  private:
    CPatcher();
  private: //compression
    bool iUnCompressed;
    u32 iFixedAddr;
    u32 iFixedData;
    u32 iUncompressedSize;
  private:
    const char* iFileName;
#if defined(_STORAGE_ace3dsp)
    const char* iSaveName;
#if defined(_STORAGE_ace3dsp)
    u32 iRtsCheats,iRtsCheatsEnd; //memory for the table of cheats
    u32* iRtsHook; //word of resetpatch9 with address for save states
    u32 iRtsPatches; //list of changes in the game: count, then address and value
    u32 iRtsDriver,iRtsDriverSize; //code for the save file in the game
#endif
#endif
    u32 iParam;
    u32 iGameCode;
    u32 iGameCodeAll;
  protected: //dma
    class CDmaFuncs
    {
      public:
        u32* iFunc2;
        u32* iFunc3;
        u32* iFunc4;
        u32* iFunc5;
        u32* iFunc6;
        u32* iCardId;
        u32* iLastAddr;
      public:
        CDmaFuncs(): iFunc2(NULL),iFunc3(NULL),iFunc4(NULL),iFunc5(NULL),iFunc6(NULL),iCardId(NULL),iLastAddr(NULL) {};
    };
  protected: //dma
    CDmaFuncs iDmaFuncs;
    u32 iPatchDMA4Entry;
    u32 iPatchDMA4Ptr;
    bool iUsePatchData;
    u32 iSizeMask;
  protected: //common
    u32 iPatchArm7Entry;
    bool iProtectionRegion2Fixed;
  protected: //sdsave
    u32 iSDSaveStart;
    u32 iSDSaveEnd;
  protected: //cheats
    u32 iCheatOffset;
    u32 iCheatSize;
  protected: //cheats&softreset
    u32 iVBlank;
    u32 iSoftResetHandler;
    u32 iSoftResetHook;
  protected:
    struct TPatchInfo
    {
      s32 iOffset;
      u32 iValue;
    };
    struct TPatchInfo2
    {
      s32 iOffset[2];
      u32 iValue;
    };
    enum
    {
      KPatchInfoSize7=80,
      KPatchInfoSize9=208,
      KArm7=0,
      KArm9=1,
      KCpus=2
    };
    u32 iPatchSize[KCpus];
    TPatchInfo iPatchData7[KPatchInfoSize7];
    TPatchInfo iPatchData9[KPatchInfoSize9];
  protected: //linkage
    bool IsPokemonGame(void);
    bool IsWiiLinkage(void);
  protected: //memory
    enum
    {
#if defined(_STORAGE_ace3dsp)
      KResetIdle=-2, //see patch7wram_sr.s
#else
      KResetIdle=1,
#endif
      KMemSoftReset=0x23fc000,
      KMemSoftResetITCM=0x1007c00,
      KMemDma=0x23fc800,
#if defined(_STORAGE_ncard)
      KMemResetSize=0x400,
      KMemPokemon7=0x23fd000+KMemResetSize, //Pokemon games with 4 Mbit: the reset is before the code for arm7
      KMemProtMeSize=0x100, //HeartGold, SoulSilver: between them, PatchBanks() needs its usual place
#endif
      KMemRts=0x23feb80, //save states, up to 0x23ff000
      KMemRtsLow=0x2003780, //the same for DSi enhanced games with code at 0x2000000, up to 0x2003c00
      KMemRtsSize=0x480,
      // games with driver and code of reset in itcm: save states are between them
      KMemRtsITCM=0x1007780,
      KMemRtsArm7Low=0x23fefc0, //the part for arm7, it has no itcm
      KMemRtsArm7=0x23ff7c0, //the same for games which use all memory up to 0x23ff000
      KMemRtsArm7Size=0x40,
      KMemList=0x23ff880, //list of changes if cheats need the place before it
      KMemListEnd=0x23ffa80,
      KMemProtMe=0x23fc400, //only for compressed games!
      KMemProtMeAA=0x23fc780 //only for compressed games!
    };
};

class CDsPatcher: public CPatcher
{
  public:
#if defined(_STORAGE_ace3dsp)
    CDsPatcher(const char* aFileName,const char* aSaveName,u32* aParams,u32 aSpeed,u32 aSizeMask);
#else
    CDsPatcher(const char* aFileName,u32* aParams,u32 aSpeed,u32 aSizeMask);
#endif
    void Patch(void);
  private: //soft-reset
    u32 SoftResetTarget(void);
    void PatchArm9(u32& anArm7Address);
  private: //dma
    void PatchDMA4(void);
  private: //common
    void PatchDumbSave(void);
#if defined(_STORAGE_ace3dsp)
    void PatchTyping(u32 aData,u32 aLoad,u32 aSave,u32 aCheck,u32 aNop,u32 aResult);
#endif
    void PatchFlashCardCheck(void);
    void PatchOverlay2(SOverlayInfo& anInfo,u32 aStyle);
    void PatchOverlay3(SOverlayInfo& anInfo);
    void PatchOverlay4(SOverlayInfo& anInfo);
    void PatchOverlay5(u32 aLoadAddress);
    void PatchiDS(void);
    void FixBugs(void);
    void FixIntros(void);
  private: //protection
    void PatchMandM(bool anEuro);
    void PatchCoG2(bool anEuro);
    void PatchCoG3(bool anEuro);
    void PatchCOP(void);
    void PatchLuminousArc2(void);
    void PatchFlashCardCheck2(void);
#if defined(WOOD162)
    bool FixAnimalCrossing(void);
  private: //rumble
    void PatchRumble(void);
#endif
  private: //linkage
    void PatchLinkage(void);
    bool PatchPokemon(void);
    bool PatchIL2(void);
  private: //downloadplay
    void PatchDownloadplay(void);
    void PatchDownloadplayArm(u32* aPtr);
  private:
    CDsPatcher();
  private:
    u32 iSpeed;
  private:
    u32 iGbaGameCode;
    u32 iGbaGameCodeAll;
};

class CDsiPatcher: public CPatcher
{
  public:
#if defined(_STORAGE_ace3dsp)
    CDsiPatcher(const char* aFileName,const char* aSaveName,u32* aParams,u32 aSizeMask);
#else
    CDsiPatcher(const char* aFileName,u32* aParams,u32 aSizeMask);
#endif
    void Patch(void);
  private: //dma
    void PatchDMA4(void);
    void PatchFlashCardCheck3(void);
  private: //soft-reset
    void PatchArm9(u32& anArm7Address);
  private: //common
    enum TType
    {
      EType0,
      EType1,
      EType2
    };
  private: //common
    void PatchFlashCardCheck(void);
    TType Type(void);
    void KeepLow(void);
    void FixRam(void);
    void PatchDumbSave(void);
    void FixBugs(void);
  private:
    u32 iPatchArm9Entry;
  private: //memory
    enum
    {
      KDsiProtMe=0x02003c00
    };
};

class CHbPatcher
{
  public:
    CHbPatcher() {};
    void Patch(void);
#if defined(_STORAGE_ace3dsp)
    void InstallExit(u32 aFlags);
  private:
    enum
    {
      KBootStub=0x23f4000,
      // Programs made before 2010 use memory up to 0x23ff000 and some places after it. 0x23ff4c0-0x23ff800 and
      // 0x23ff880-0x23ffc00 are free. Beginning of the stub is not needed there
      KBootStubOld=0x23ff840,
      KBootLoaderOld=0x23ff4c0
    };
    struct SHook
    {
      u32 loaderStart,loaderEnd,hotkey,dldiStart,dldiEnd,fixed9,pcOffset;
      u32 slots9[4],slots7[4];
    };
    static bool FindIsr(u32 aStart,u32 aEnd,u32* aSlots,u32& anAddress,u32& aFixed);
    bool InstallReset(u32 aStub,u32 aFlags);
#endif
};

#if defined(_STORAGE_ace3dsp)
void patchDS(const char* aFileName,const char* aSaveName,u32* aParams,u32 aSpeed,u32 aSizeMask);
void patchDSi(const char* aFileName,const char* aSaveName,u32* aParams,u32 aSizeMask);
#else
void patchDS(const char* aFileName,u32* aParams,u32 aSpeed,u32 aSizeMask);
void patchDSi(const char* aFileName,u32* aParams,u32 aSizeMask);
#endif
u32 GenerateThumbBL(u32 aSource,u32 aTarget);
u32 GenerateArmBL(u32 aSource,u32 aTarget,bool aType);
void patchHB(void);
void patchHBExit(u32 aFlags);

#endif
