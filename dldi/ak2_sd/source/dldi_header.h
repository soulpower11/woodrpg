/*
    Copyright (C) 2023 lifehackerhansol

    SPDX-License-Identifier: Zlib
*/

#pragma once

#define DRIVER_IOTYPE "RPGS"
#ifdef _KERNEL_r4dspro
#define DRIVER_NAME "Acekard AK2 (CMD24) (v2)"
#else
#define DRIVER_NAME "Acekard AK2 (v2)"
#endif

#define DRIVER_FEATURES (FEATURE_MEDIUM_CANREAD | FEATURE_MEDIUM_CANWRITE | FEATURE_SLOT_NDS)
