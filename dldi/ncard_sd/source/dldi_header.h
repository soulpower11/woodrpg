#pragma once
#include <nds/arm9/dldi_asm.h>

#define DRIVER_IOTYPE "NRIO"
#define DRIVER_NAME "N-Card (Wood)"

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
