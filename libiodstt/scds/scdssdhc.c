/*
    SuperCard DSONE
    Card IO routines

    Copyright (C) 2023 lifehackerhansol

    SPDX-License-Identifier: Zlib
*/

#include <common/libtwl_ext.h>
#include <libtwl/card/card.h>
#include <nds/ndstypes.h>

#include <common/scdssdhc/scdssdhc.h>
#include <common/sdio.h>

static u32 isSDHC = 0;

// added for Wood: code in games has to know the kind of address
u32 SCDSSDHC_IsSDHC(void) { return isSDHC; }

static u32 SCDSSDHC_SDHostSetMode(u8 sdio, u32 parameter, u8 response_type, u32 latency) {
    u64 command = ((u64)SCDSSDHC_CMD_SD_HOST_PARAM << 56) | ((u64)parameter << 24) |
                  ((u64)sdio << 16) | ((u64)response_type << 8);
    return cardExt_RomReadData4Byte(command, SCDSSDHC_CTRL_READ_4B | MCCNT1_LATENCY1(latency));
}

// added for Wood: a read does not wait forever. An answer can get lost, for example with a bad contact.
// One poll takes about 3 us, so this is more than one second. Cards have to answer after 0.1 seconds
#define POLL_LIMIT 400000
#define INIT_LIMIT 3000  // times to ask if the card is ready, more than one second at 400 kHz
#define READ_ATTEMPTS 3

static u32 pollLimit = 0;  // 0 - no limit: a card may need long to write
static bool timedOut = false;

static u32 SCDSSDHC_IsSDHostBusy(void) {
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_SD_HOST_BUSY;
    card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
    card_romWaitDataReady();
    return card_romGetData();
}

static void SCDSSDHC_WaitSDHost(void) {
    u32 polls = pollLimit;
    if (timedOut) return;
    while (SCDSSDHC_IsSDHostBusy()) {
        if (polls && --polls == 0) {
            timedOut = true;
            return;
        }
    }
}

static u32 SCDSSDHC_SDHostGetResponse(void) {
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_SD_HOST_RESPONSE;
    card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
    card_romWaitDataReady();
    return __builtin_bswap32(card_romGetData());
}

static void SCDSSDHC_SDSendR0Command(u8 sdio, u32 parameter, u32 latency) {
    SCDSSDHC_SDHostSetMode(sdio, parameter, SCDSSDHC_SD_HOST_NORESPONSE, latency);
    SCDSSDHC_WaitSDHost();
}

static u32 SCDSSDHC_SDSendR1Command(u8 sdio, u32 parameter, u32 latency) {
    SCDSSDHC_SDHostSetMode(sdio, parameter, SCDSSDHC_SD_HOST_READ_4B, latency);
    SCDSSDHC_WaitSDHost();
    return SCDSSDHC_SDHostGetResponse();
}

// TODO: save the response to a buffer (also figure out in which order they're sent)
static void SCDSSDHC_SDSendR2Command(u8 sdio, u32 parameter, u32 latency) {
    SCDSSDHC_SDHostSetMode(sdio, parameter, SCDSSDHC_SD_HOST_READ_4B_MULTI, latency);
    SCDSSDHC_WaitSDHost();

    // TODO: parse this response
    SCDSSDHC_SDHostGetResponse();

    for (int i = 0; i < 4; i++) {
        SCDSSDHC_SDHostSetMode(sdio, parameter, SCDSSDHC_SD_HOST_NEXT_4B, latency);
        SCDSSDHC_WaitSDHost();
        // TODO: parse this response
        SCDSSDHC_SDHostGetResponse();
    }
    SCDSSDHC_SDHostSetMode(sdio, parameter, SCDSSDHC_SD_HOST_SEND_STOP_CLK, 0);
    SCDSSDHC_WaitSDHost();
}

void waitByLoop(u32 count);

static void SCDSSDHC_SDHostSetRegister(u8 bits) {
    u64 command = ((u64)SCDSSDHC_CMD_SD_HOST_SET_REGISTER << 56) | ((u64)(0x30 | bits) << 48);
    cardExt_RomReadData4Byte(command, SCDSSDHC_CTRL_READ_4B);
    waitByLoop(0x300);
}

static u32 SCDSSDHC_IsSDFIFOBusy(void) {
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_FIFO_BUSY;
    card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
    card_romWaitDataReady();
    return card_romGetData();
}

static void SCDSSDHC_WaitSDFIFO(void) {
    u32 polls = pollLimit;
    if (timedOut) return;
    while (SCDSSDHC_IsSDFIFOBusy()) {
        if (polls && --polls == 0) {
            timedOut = true;
            return;
        }
    }
}

// Reads max 512 bytes
static void SCDSSDHC_SDFIFOReadData(void* buffer, u32 length) {
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_FIFO_READ_DATA;
    card_romStartXfer(SCDSSDHC_CTRL_READ_512B, false);
    if ((u32)buffer & 3)
        card_romCpuReadUnaligned((u8*)buffer, length);
    else
        card_romCpuRead(buffer, length);
}

// Writes max 512 bytes
static void SCDSSDHC_SDFIFOWriteData(const void* buffer, u32 length) {
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_FIFO_WRITE_DATA;
    card_romStartXfer(SCDSSDHC_CTRL_WRITE_512B, false);
    if ((u32)buffer & 3)
        card_romCpuWriteUnaligned((u8*)buffer, length);
    else
        card_romCpuWrite(buffer, length);
}

static u32 SCDSSDHC_SRAMReadData(u32 address) {
    u64 command = ((u64)SCDSSDHC_CMD_SRAM_READ_DATA << 56) | ((u64)address << 48);
    return cardExt_RomReadData4Byte(command, SCDSSDHC_CTRL_READ_4B);
}

void SCDSSDHC_SDGetSDHCStatusFromSRAM(void) {
    isSDHC = SCDSSDHC_SRAMReadData(0x7F9E0) != 0 ? 1 : 0;
}

static bool SCDSSDHC_SDInitializeOnce(void) {
    u32 isSD20 = 0;
    u32 response = 0;

    isSDHC = 0;
    timedOut = false;

    // TODO: What is this command doing?
    cardExt_RomReadData4Byte(0x6600000000000000ull, 0xA7586000);

    // Reset SD host
    SCDSSDHC_SDHostSetRegister(0);

    // Init
    SCDSSDHC_SDHostSetRegister(SCDSSDHC_SD_HOST_REG_RESET | SCDSSDHC_SD_HOST_REG_400KHZ_CLK |
                               SCDSSDHC_SD_HOST_REG_CLEAN_ROM_MODE);
    SCDSSDHC_SDHostSetMode(0, 0, SCDSSDHC_SD_HOST_SEND_CLK, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
    waitByLoop(0x1000);

    // CMD0
    SCDSSDHC_SDSendR0Command(SDIO_CMD0_GO_IDLE_STATE, 0, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
    SCDSSDHC_SDHostSetMode(SDIO_CMD0_GO_IDLE_STATE, 0, SCDSSDHC_SD_HOST_SEND_STOP_CLK,
                           SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    // CMD8
    SCDSSDHC_SDHostSetMode(SDIO_CMD8_SEND_IF_COND, 0x1AA, SCDSSDHC_SD_HOST_READ_4B,
                           SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    u32 retryCount = 9999;
    while (1) {
        if (!SCDSSDHC_IsSDHostBusy()) {
            response = SCDSSDHC_SDHostGetResponse();
            break;
        }
        if (--retryCount == 0) {
            SCDSSDHC_SDHostSetRegister(0);
            SCDSSDHC_SDHostSetRegister(SCDSSDHC_SD_HOST_REG_RESET |
                                       SCDSSDHC_SD_HOST_REG_400KHZ_CLK |
                                       SCDSSDHC_SD_HOST_REG_CLEAN_ROM_MODE);
            response = 0;
            break;
        }
    }

    if (response == 0x1AA) isSD20 = 1;

    u32 readyCount = INIT_LIMIT;
    do {
        if (timedOut || readyCount-- == 0) return false;
        // CMD55
        SCDSSDHC_SDHostSetMode(SDIO_CMD55_APP_CMD, 0, SCDSSDHC_SD_HOST_READ_4B,
                               SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
        retryCount = 9999;
        while (SCDSSDHC_IsSDHostBusy()) {
            if (--retryCount == 0) {
                SCDSSDHC_SDHostSetRegister(0);
                SCDSSDHC_SDHostSetRegister(SCDSSDHC_SD_HOST_REG_RESET |
                                           SCDSSDHC_SD_HOST_REG_400KHZ_CLK |
                                           SCDSSDHC_SD_HOST_REG_CLEAN_ROM_MODE);
                return false;
            }
        }
        SCDSSDHC_SDHostGetResponse();

        // ACMD41
        u32 parameter = 0x00FC0000;
        if (isSD20) parameter |= BIT(30);
        response = SCDSSDHC_SDSendR1Command(SDIO_ACMD41_SD_SEND_OP_COND, parameter,
                                            SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
    } while (!(response & BIT(31)));

    isSDHC = response & BIT(30) ? 1 : 0;

    // CMD2
    SCDSSDHC_SDSendR2Command(SDIO_CMD2_ALL_SEND_CID, 0, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    // CMD3
    response = SCDSSDHC_SDSendR1Command(SDIO_CMD3_SEND_RELATIVE_ADDR, 0,
                                        SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
    u32 sdio_rca = response & 0xFFFF0000;

    // CMD7
    SCDSSDHC_SDSendR1Command(SDIO_CMD7_SELECT_CARD, sdio_rca, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    // ACMD6
    SCDSSDHC_SDSendR1Command(SDIO_CMD55_APP_CMD, sdio_rca, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);
    SCDSSDHC_SDSendR1Command(SDIO_ACMD6_SET_BUS_WIDTH, 2, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    // CMD16
    SCDSSDHC_SDSendR1Command(SDIO_CMD16_SET_BLOCK_LEN, 512, SCDSSDHC_CTRL_SD_LOW_CLK_LATENCY);

    SCDSSDHC_SDHostSetRegister(0);
    SCDSSDHC_SDHostSetRegister(SCDSSDHC_SD_HOST_REG_RESET | SCDSSDHC_SD_HOST_REG_CLEAN_ROM_MODE);
    if (isSDHC)
        SCDSSDHC_SDHostSetRegister(SCDSSDHC_SD_HOST_REG_RESET |
                                   SCDSSDHC_SD_HOST_REG_CLEAN_ROM_MODE | SCDSSDHC_SD_HOST_REG_SDHC);

    return !timedOut;
}

bool SCDSSDHC_SDInitialize(void) {
    bool result = false;
    pollLimit = POLL_LIMIT;
    for (u32 i = 0; !result && i < READ_ATTEMPTS; i++) result = SCDSSDHC_SDInitializeOnce();
    pollLimit = 0;
    timedOut = false;
    return result;
}

static void SCDSSDHC_StartRead(u8 kind, u32 sector) {
    u64 command = ((u64)kind << 56) | ((u64)(isSDHC ? sector : sector << 9) << 24);
    cardExt_RomReadData4Byte(command, SCDSSDHC_CTRL_READ_4B);
}

bool SCDSSDHC_SDReadSingleSector(u32 sector, void* buffer) {
    for (u32 i = 0; i < READ_ATTEMPTS; i++) {
        if (i && !SCDSSDHC_SDInitialize()) break;
        pollLimit = POLL_LIMIT;
        SCDSSDHC_StartRead(SCDSSDHC_CMD_SD_READ_SINGLE_BLOCK, sector);

        // wait until data ready
        SCDSSDHC_WaitSDFIFO();

        // retrieve data
        if (!timedOut) SCDSSDHC_SDFIFOReadData(buffer, 128);

        const bool done = !timedOut;
        pollLimit = 0;
        timedOut = false;
        if (done) return true;
    }
    return false;
}

// If the card does not answer it is started again, and the rest of the sectors is read
bool SCDSSDHC_SDReadMultiSector(u32 sector, void* buffer, u32 num_sectors) {
    for (u32 i = 0; i < READ_ATTEMPTS; i++) {
        if (i && !SCDSSDHC_SDInitialize()) break;
        pollLimit = POLL_LIMIT;
        SCDSSDHC_StartRead(SCDSSDHC_CMD_SD_READ_MULTI_BLOCK, sector);

        while (1) {
            // wait until data ready
            SCDSSDHC_WaitSDFIFO();
            if (timedOut) break;

            // retrieve data
            SCDSSDHC_SDFIFOReadData(buffer, 128);
            buffer = (u8*)buffer + 0x200;
            sector++;
            num_sectors--;
            if (num_sectors == 0) break;
            SCDSSDHC_SDHostSetMode(0, 0, SCDSSDHC_SD_HOST_NEXT_DATABLOCK, 0);
        }

        // end read
        if (!timedOut) SCDSSDHC_SDSendR1Command(SDIO_CMD12_STOP_TRANSMISSION, 0, 0);

        const bool failed = timedOut;
        pollLimit = 0;
        timedOut = false;
        if (num_sectors == 0) return !failed || SCDSSDHC_SDInitialize();
    }
    return false;
}

void SCDSSDHC_SDWriteSingleSector(u32 sector, const void* buffer) {
    // instruct cart where to write
    SCDSSDHC_SDSendR1Command(SDIO_CMD24_WRITE_SINGLE_BLOCK, isSDHC ? sector : sector << 9, 0);

    // write
    SCDSSDHC_SDFIFOWriteData(buffer, 128);
    while (SCDSSDHC_IsSDHostBusy());

    // end write
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_SD_WRITE_END;
    card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
    card_romWaitDataReady();
    card_romGetData();
    while (SCDSSDHC_IsSDHostBusy());
}

void SCDSSDHC_SDWriteMultiSector(u32 sector, const void* buffer, u32 num_sectors) {
    // instruct cart where to write
    SCDSSDHC_SDSendR1Command(SDIO_CMD25_WRITE_MULTIPLE_BLOCK, isSDHC ? sector : sector << 9, 0);

    while (num_sectors--) {
        // end write
        // well, it's supposed to be end write. But doing it first is a no-op, and it's also
        // a little simpler to write this way
        REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_SD_WRITE_END;
        card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
        card_romWaitDataReady();
        card_romGetData();
        while (SCDSSDHC_IsSDHostBusy());
        // write
        SCDSSDHC_SDFIFOWriteData(buffer, 128);
        while (SCDSSDHC_IsSDHostBusy());
        buffer = (u8*)buffer + 0x200;
    }

    // *really* end write
    SCDSSDHC_SDSendR1Command(SDIO_CMD12_STOP_TRANSMISSION, 0, 0);
    REG_SCDSSDHC_MCCMD[0] = SCDSSDHC_CMD_SD_WRITE_END;
    card_romStartXfer(SCDSSDHC_CTRL_READ_4B, false);
    card_romWaitDataReady();
    card_romGetData();
    while (SCDSSDHC_IsSDHostBusy());
}
