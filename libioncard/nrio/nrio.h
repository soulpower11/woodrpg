#ifndef NRIO_H
#define NRIO_H

#include <nds/ndstypes.h>
#include <stdbool.h> /* after it: bool of libunds is an enum, which keeps other values than 0 and 1 */

/* Wood: registers are here, the names in libunds and BlocksDS are not the same */
#undef CARD_BUSY
#undef CARD_DATA_READY
#undef REG_ROMCTRL
#undef REG_CARD_COMMAND
#undef REG_CARD_DATA_RD
#undef REG_AUXSPICNTH
#undef CARD_SPICNTH_ENABLE
#undef CARD_SPICNTH_IRQ
#define REG_AUXSPICNTH      (*(vu8*)0x040001A1)
#define REG_ROMCTRL         (*(vu32*)0x040001A4)
#define REG_CARD_COMMAND    ((vu8*)0x040001A8)
#define REG_CARD_DATA_RD    (*(vu32*)0x04100010)
#define CARD_BUSY           (1u<<31)
#define CARD_DATA_READY     (1u<<23)
#define CARD_SPICNTH_ENABLE (1<<7)
#define CARD_SPICNTH_IRQ    (1<<6)

/* Driver symbols are local to this image. Hidden declarations let ARM GCC
 * use PC-relative references rather than pointers in a GOT. */
#pragma GCC visibility push(hidden)

#endif
