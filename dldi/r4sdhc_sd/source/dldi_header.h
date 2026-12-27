#pragma once
#include <nds/arm9/dldi_asm.h>

#define DRIVER_IOTYPE "R4HC"
#define DRIVER_NAME "R4 SDHC (r4sdhc.com, ndslr4.com)"

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
