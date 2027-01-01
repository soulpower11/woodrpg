#ifdef CARD_ncard
// Words of the game which are not the same as in the copy of its code, most likely from cheats. The stub puts them back
typedef struct {u32 sector[128];u32 count;struct {u32 address,value;} word[1];} SChanges;
#endif
// Words after the code of the stub, see stub.s
typedef struct
{
  u32 keyMenu,keySave,keyLoad,held; //N-Card has no states. keyLoad: table of the game if it has only one and the menu is in another one, or 0
  u32 start,shift,arm7,arm7back;
  u32 keyReset,cheats,cheatsEnd,slot,wish; //wish: keys which were held
  u32 shared; //0x27fff60 or its mirror 0x2ffff60: arm9 of DSi enhanced games has no cache only there
  u16 owner,port; //0x4000204 and 0x40001a0 of the game
  u32 finish; //offset of the end of the stub: it can not have absolute addresses
  u32 patches;            //list of changes of the loader in the game: count, then address and value. 0 - none
  u32 driver,driverSize;  //code for the save file in the game, see session.c
  u32 lastTarget;         //variable of the loader: last address of dma. N-Card: both tables and the active one, or 0
  u32 back;               //the code of reset
#ifdef CARD_ncard
  u32 sum;                //of the memory at RTS_X
  SChanges* changes;      //1 KB or more in the memory of the loader
  u32 changesMax;
#endif
} SConfig;
enum {ACTION_MENU,ACTION_SAVE,ACTION_LOAD};
