// menu.c and cheats.c
#include "draw.h"
enum {KEY_A=1,KEY_B=2,KEY_SELECT=4,KEY_START=8,KEY_RIGHT=16,KEY_LEFT=32,KEY_UP=64,KEY_DOWN=128,KEY_R=256,KEY_L=512,KEY_X=1024,KEY_Y=2048};
typedef struct {const char* text;u16 key;u8 wide;s32 x,y;} SButton;
extern u32 pressed,held;
extern s32 touchX,touchY;
void input(void);
void text(s32 x,s32 y,const char* s,u32 color,s32 right);
u32 textWidth(const char* s);
void fill(u16* screen,s32 x,s32 y,s32 w,s32 h,u32 color);
void frame(s32 x,s32 y,s32 w,s32 h,u32 color);
void bar(s32 x,s32 y,s32 w,s32 h,u32 c1,u32 c2,u32 opacity);
void window(s32 x,s32 y,s32 w,s32 h,const char* title,bool center);
u32 buttonWidth(const SButton* b);
void button(const SButton* b,bool down);
void buttonsPlace(SButton* b,u32 count,s32 right,s32 y);
u32 buttonHit(const SButton* b,u32 count);
