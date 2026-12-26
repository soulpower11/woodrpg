/*
    patches_rm.cpp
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

#include "patches.h"

#if defined(WOOD162)
// Rumble with 3in1+. Games do not recognize it, so the check of the rumble pak always succeeds.
// Table of Wood 1.62, recovered from the official kernels for R4 and Acekard R.P.G.
void CDsPatcher::PatchRumble(void)
{
  enum TRumbleType
  {
    ERumbleArm,
    ERumbleArm2,
    ERumbleArm3,
    ERumbleThumb
  };
  struct SRumbleInfo
  {
    u32 iGameCode;
    u8 iVersion;
    bool iCompressed;
    u32 iAddress;
    TRumbleType iType;
  };
  static const SRumbleInfo info[]=
  {
    {0x45325041,0,false,0x020652bc,ERumbleArm2}, //AP2E
    {0x454d5241,0,false,0x0202e35c,ERumbleArm2}, //ARME
    {0x4a4d5241,0,false,0x0202e300,ERumbleArm2}, //ARMJ
    {0x4a325041,0,false,0x02066bf0,ERumbleArm2}, //AP2J
    {0x504d5241,0,false,0x0202e320,ERumbleArm2}, //ARMP
    {0x4a4c5041,0,true,0x020400e8,ERumbleArm2}, //APLJ
    {0x45505341,0,false,0x020cafb8,ERumbleArm2}, //ASPE
    {0x45484d41,0,true,0x020777d8,ERumbleArm2}, //AMHE
    {0x50484d41,0,true,0x02078064,ERumbleArm2}, //AMHP
    {0x50505341,0,false,0x020cc180,ERumbleArm2}, //ASPP
    {0x4a484d41,0,true,0x020794ec,ERumbleArm2}, //AMHJ
    {0x454c5041,0,true,0x0203bfd4,ERumbleArm2}, //APLE
    {0x50445441,0,true,0x02066c66,ERumbleThumb}, //ATDP
    {0x45445441,0,true,0x02066cf6,ERumbleThumb}, //ATDE
    {0x45533641,0,false,0x020d8bf0,ERumbleArm}, //A6SE
    {0x50533641,0,false,0x020d906c,ERumbleArm}, //A6SP
    {0x45534f41,0,true,0x02020c7c,ERumbleArm}, //AOSE
    {0x4a354341,0,false,0x0201cea8,ERumbleArm}, //AC5J
    {0x45495741,0,true,0x020cce88,ERumbleArm}, //AWIE
    {0x4a505841,0,true,0x02021d4c,ERumbleArm}, //AXPJ
    {0x4a495741,0,true,0x020cd174,ERumbleArm}, //AWIJ
    {0x504c5041,0,true,0x020438a0,ERumbleArm2}, //APLP
    {0x4a513541,0,false,0x02012524,ERumbleArm}, //A5QJ
    {0x50495741,0,true,0x020cf030,ERumbleArm}, //AWIP
    {0x4a445441,0,true,0x020684b6,ERumbleThumb}, //ATDJ
    {0x4a385641,0,false,0x02016cc4,ERumbleArm}, //AV8J
    {0x45533341,0,false,0x02002a4c,ERumbleArm}, //A3SE
    {0x50505841,0,true,0x02021ed8,ERumbleArm}, //AXPP
    {0x4a324f41,0,true,0x0201f000,ERumbleArm}, //AO2J
    {0x46533341,0,false,0x02002a4c,ERumbleArm}, //A3SF
    {0x50325041,0,false,0x020670ac,ERumbleArm2}, //AP2P
    {0x46534f41,0,false,0x0201f8b0,ERumbleArm}, //AOSF
    {0x50534f41,0,false,0x0201f8b0,ERumbleArm}, //AOSP
    {0x49534f41,0,false,0x0201f8b0,ERumbleArm}, //AOSI
    {0x53534f41,0,false,0x0201f8b0,ERumbleArm}, //AOSS
    {0x44533341,0,false,0x02002a4c,ERumbleArm}, //A3SD
    {0x45505841,0,true,0x02041ec0,ERumbleArm}, //AXPE
    {0x44534f41,0,false,0x0201f8b0,ERumbleArm}, //AOSD
    {0x50533341,0,false,0x02002a4c,ERumbleArm}, //A3SP
    {0x53533341,0,false,0x02002a4c,ERumbleArm}, //A3SS
    {0x45575741,0,true,0x02014f20,ERumbleArm}, //AWWE
    {0x4a495841,0,false,0x02011438,ERumbleArm}, //AXIJ
    {0x50324a59,0,false,0x0206223c,ERumbleArm3}, //YJ2P
    {0x45324a59,0,false,0x0206222c,ERumbleArm3}, //YJ2E
    {0x49533341,0,false,0x02002a4c,ERumbleArm}, //A3SI
    {0x50385741,0,false,0x020fa544,ERumbleArm}, //AW8P
    {0x58385741,0,false,0x020fa5f4,ERumbleArm}, //AW8X
    {0x45454f59,0,false,0x0200c7c0,ERumbleArm}, //YOEE
    {0x50454f59,0,false,0x0200c7c0,ERumbleArm}, //YOEP
    {0x48533341,0,false,0x02002a4c,ERumbleArm}, //A3SH
    {0x45385741,0,false,0x020fa544,ERumbleArm}, //AW8E
    {0x50524659,0,false,0x0202f284,ERumbleArm}, //YFRP
    {0x4a585859,0,true,0x0201e8e4,ERumbleArm}, //YXXJ
    {0x4a554459,0,false,0x020128f0,ERumbleArm}, //YDUJ
    {0x504d4959,0,false,0x0209eb98,ERumbleArm3}, //YIMP
    {0x454d4959,0,false,0x0209eb84,ERumbleArm3}, //YIME
    {0x45585859,0,true,0x0201e8e4,ERumbleArm}, //YXXE
    {0x4a425841,0,true,0x020eba60,ERumbleArm}, //AXBJ
    {0x50585641,0,false,0x0202d294,ERumbleArm3}, //AVXP
    {0x50585859,0,true,0x0201e8e4,ERumbleArm}, //YXXP
    {0x45364759,0,false,0x0201ec84,ERumbleArm3}, //YG6E
    {0x50364759,0,false,0x0201ec84,ERumbleArm3}, //YG6P
    {0x45524659,0,false,0x0202d028,ERumbleArm3}, //YFRE
    {0x50525443,0,false,0x0201d638,ERumbleArm3}, //CTRP
    {0x50444e43,0,false,0x02028ee4,ERumbleArm3}, //CNDP
    {0x45444e43,0,false,0x02028ee4,ERumbleArm3}, //CNDE
    {0x4a414259,0,true,0x0201aba0,ERumbleArm3}, //YBAJ
    {0x50445441,1,true,0x02067156,ERumbleThumb}, //ATDP
    {0x50484d41,1,true,0x020780d8,ERumbleArm2}, //AMHP
    {0x50495043,0,true,0x02012588,ERumbleArm3}, //CPIP
    {0x50414259,0,true,0x0201abdc,ERumbleArm3}, //YBAP
    {0x4a385643,0,true,0x0201ee68,ERumbleArm}, //CV8J
    {0x45525443,0,false,0x0201d638,ERumbleArm3}, //CTRE
    {0x4a354341,1,false,0x0201cea8,ERumbleArm}, //AC5J
    {0x45393643,0,false,0x0201c1cc,ERumbleArm3}, //C69E
    {0x50393643,0,false,0x0201c1cc,ERumbleArm3}, //C69P
    {0x50385643,0,true,0x0201eeb0,ERumbleArm}, //CV8P
    {0x504e4e42,0,false,0x0201c588,ERumbleArm3}, //BNNP
    {0x50454742,0,false,0x0201c2b8,ERumbleArm3}, //BGEP
    {0x45454742,0,false,0x0201c2b8,ERumbleArm3}, //BGEE
    {0x454e4e42,0,false,0x0201c588,ERumbleArm3}, //BNNE
    {0x4a4e4e42,0,false,0x0201c588,ERumbleArm3}, //BNNJ
    {0x4a554c59,0,true,0x020787a4,ERumbleArm}, //YLUJ
    {0x45385643,0,true,0x0201eeb0,ERumbleArm}, //CV8E
    {0x4a425841,1,true,0x020ebadc,ERumbleArm}, //AXBJ
    {0x50425855,0,true,0x020e8d0c,ERumbleArm}, //UXBP
    {0x45574643,0,false,0x02012388,ERumbleArm3}, //CFWE
    {0x45445441,1,true,0x020671ee,ERumbleThumb}, //ATDE
    {0x50554c59,0,true,0x0207b680,ERumbleArm}, //YLUP
    {0x50325442,0,false,0x020277c4,ERumbleArm3}, //BT2P
    {0x45585641,0,false,0x0202d26c,ERumbleArm3}, //AVXE
    {0x45425641,0,false,0x0202d288,ERumbleArm3}, //AVBE
    {0x45325442,0,false,0x020287e4,ERumbleArm3}, //BT2E
  };
  for(u32 ii=0;ii<ArraySize(info);++ii)
  {
    if(info[ii].iGameCode!=GameCode()||info[ii].iVersion!=__NDSHeader->romversion) continue;
    if(info[ii].iCompressed) NeedUncompressed();
    u32 address=info[ii].iAddress;
    switch(info[ii].iType)
    {
      case ERumbleArm2:
        PatchMem(KArm9,address-0x48,0xe3a00001); //mov r0, #1
        PatchMem(KArm9,address-0x44,0xe12fff1e); //bx lr
        break;
      case ERumbleArm3:
        PatchMem(KArm9,address,0xe1a00000); //nop
        address+=0x22c;
        break;
      case ERumbleThumb:
        PatchMem(KArm9,-(s32)address,0x46c0); //nop
        PatchMem(KArm9,address-0x106,0x47702001); //mov r0, #1|bx lr
        return;
      default:
        break;
    }
    PatchMem(KArm9,address,0xe3a00001); //mov r0, #1
    PatchMem(KArm9,address+4,0xe12fff1e); //bx lr
    return;
  }
}
#endif
