#pragma once
#include <nds/arm9/dldi_asm.h>

#define DRIVER_IOTYPE "PICO"
#define DRIVER_NAME "DSpico"

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
