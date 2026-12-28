#pragma once
#include <nds/arm9/dldi_asm.h>

#ifdef _KERNEL_cyclods
#define DRIVER_IOTYPE "CEVO"
#define DRIVER_NAME "CycloDS Evolution, Wood"
#else
#define DRIVER_IOTYPE "EDGE"
#define DRIVER_NAME "EDGE"
#endif

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
