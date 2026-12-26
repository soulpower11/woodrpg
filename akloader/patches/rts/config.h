// Words after the code of the stub, see stub.s
typedef struct
{
  u32 keyMenu,keySave,keyLoad,held;
  u32 start,shift,arm7,arm7back;
  u32 keyReset,cheats,cheatsEnd,slot,wish; //wish: keys which were held
  u32 shared; //0x27fff60 or its mirror 0x2ffff60: arm9 of DSi enhanced games has no cache only there
  u16 owner,port; //0x4000204 and 0x40001a0 of the game
  u32 finish; //offset of the end of the stub: it can not have absolute addresses
  u32 patches;            //list of changes of the loader in the game: count, then address and value. 0 - none
  u32 driver,driverSize;  //code for the save file in the game, see session.c
  u32 lastTarget;         //variable of the loader: last address of dma
  u32 back;               //the code of reset
} SConfig;
enum {ACTION_MENU,ACTION_SAVE,ACTION_LOAD};
