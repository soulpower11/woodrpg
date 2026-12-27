#pragma once
#include <nds/arm9/dldi_asm.h>

#define DRIVER_IOTYPE "R4TF"
#define DRIVER_NAME "R4(DS) - Revolution for DS"

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
