/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006 (original Nyanithm firmware)
 * Modifications Copyright (c) 2026 Rachellwell (ChuniDeck)
 */

#include <controller_config.h>
#include <hardware/flash.h>
#include <pico/flash.h>
#include <pico/stdlib.h>
#include <pico/time.h>
#include <cstring>

#define FLASH_STORAGE_START (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE)
#define CONFIG_PAGE_COUNT (FLASH_SECTOR_SIZE / FLASH_PAGE_SIZE)
#define CONFIG_IO_TIMEOUT_US 50000

controller_config defaultConfig{
    .magic = CONTROLLER_CONFIG_MAGIC,
    .cfgVer = CONTROLLER_CONFIG_VERSION,
    .hwVer = HW_27_V2,
    .cfg0 = 0x00,
    .cfg1 = 0x00,
    .cfg2 = 0x00,
    .cfg3 = 0x00,
    .controller_mode = MODE_NORMAL,
    .airMax = 400,
    .airMin = 50,
    .heightOffset = {0, 0, 0, 0, 0},
    .lightLimit = 255,
    .latency = 0,
    .xorSum = 0,
};

controller_config ControllerConfig;

static uint8_t config_buf[sizeof(controller_config)];
// 0xFF means the sector is erased / has no valid page yet.
static uint8_t currentPage = 0xFF;
// Last flash operation succeeded (write verification).
static volatile bool lastSaveOk = false;

static uint8_t calcXorSum(const controller_config* cfg) {
    const uint8_t* p = (const uint8_t*)cfg;
    uint8_t sum = 0;
    for(size_t i = 0; i < sizeof(controller_config) - 1; i++) {
        sum ^= p[i];
    }
    return sum;
}

void sanitizeConfig(controller_config* config) {
    config->magic = CONTROLLER_CONFIG_MAGIC;
    config->cfgVer = CONTROLLER_CONFIG_VERSION;
    if(config->hwVer != HW_27_V2 && config->hwVer != HW_32_V2) {
        config->hwVer = HW_27_V2;
    }
    if(config->controller_mode > MODE_6K) {
        config->controller_mode = MODE_NORMAL;
    }
    if(config->airMin < 10) config->airMin = 10;
    if(config->airMin > 1200) config->airMin = 1200;
    if(config->airMax < (uint32_t)config->airMin + 20) config->airMax = config->airMin + 20;
    if(config->airMax > 4000) config->airMax = 4000;
    for(int i = 0; i < 5; i++) {
        if(config->heightOffset[i] < -1000) config->heightOffset[i] = -1000;
        if(config->heightOffset[i] > 1000) config->heightOffset[i] = 1000;
    }
    if(config->latency > 15) config->latency = 15;
    // cfg0 bit 0/1/2/3 valid; cfg1 bit 0/1/2 valid; cfg2 bit 0 valid.
    config->cfg0 &= 0x0F;
    config->cfg1 &= 0x07;
    config->cfg2 &= 0x01;
    config->cfg3 = 0;
    memset(config->reserved, 0, sizeof(config->reserved));
    config->xorSum = calcXorSum(config);
}

void loadDefaultConfig() {
    defaultConfig.magic = CONTROLLER_CONFIG_MAGIC;
    defaultConfig.cfgVer = CONTROLLER_CONFIG_VERSION;
    defaultConfig.xorSum = calcXorSum(&defaultConfig);
    memcpy(&ControllerConfig, &defaultConfig, sizeof(controller_config));
}

static bool saveConfigSafeImpl(void* param) {
    sanitizeConfig(&ControllerConfig);
    if(currentPage >= CONFIG_PAGE_COUNT - 1) {
        flash_range_erase(FLASH_STORAGE_START, FLASH_SECTOR_SIZE);
        currentPage = 0;
    } else if(currentPage == 0xFF) {
        // first write after erase / invalid sector: make sure page 0 is blank
        flash_range_erase(FLASH_STORAGE_START, FLASH_SECTOR_SIZE);
        currentPage = 0;
    } else {
        currentPage++;
    }
    uint32_t offset = currentPage * FLASH_PAGE_SIZE;
    flash_range_program(FLASH_STORAGE_START + offset, (const uint8_t*)&ControllerConfig,
                        sizeof(controller_config));
    const uint8_t* flashPtr = (const uint8_t*)(XIP_BASE + FLASH_STORAGE_START + offset);
    lastSaveOk = (memcmp(flashPtr, &ControllerConfig, sizeof(controller_config)) == 0);
    if(!lastSaveOk) {
        // Do not leave a half written page as the newest one.
        currentPage--;
    }
    return true;
}

static void saveConfigSafe(void* param) {
    saveConfigSafeImpl(param);
}

void saveConfig() {
    // Make sure the page index matches flash content when saving without a prior read.
    lastSaveOk = false;
    int result = flash_safe_execute(saveConfigSafe, nullptr, 100);
    (void)result;
}

static bool eraseConfigSectorSafeImpl(void* param) {
    flash_range_erase(FLASH_STORAGE_START, FLASH_SECTOR_SIZE);
    currentPage = 0xFF;
    return true;
}

static void eraseConfigSectorSafe(void* param) {
    eraseConfigSectorSafeImpl(param);
}

void eraseConfigSector() {
    int result = flash_safe_execute(eraseConfigSectorSafe, nullptr, 100);
    (void)result;
    // Restore defaults in RAM immediately so the controller stays usable and
    // the next CFG_READ / reboot sees a clean default configuration.
    loadDefaultConfig();
}

static bool readConfigSafeImpl(void* param) {
    const uint8_t* base = (const uint8_t*)(XIP_BASE + FLASH_STORAGE_START);
    bool found = false;
    int lastPage = -1;
    for(int page = 0; page < CONFIG_PAGE_COUNT; page++) {
        controller_config tmp;
        memcpy(&tmp, base + page * FLASH_PAGE_SIZE, sizeof(controller_config));
        if(tmp.magic != CONTROLLER_CONFIG_MAGIC || tmp.cfgVer != CONTROLLER_CONFIG_VERSION)
            break;
        if(calcXorSum(&tmp) != tmp.xorSum)
            break;
        memcpy(&ControllerConfig, &tmp, sizeof(controller_config));
        found = true;
        lastPage = page;
    }
    if(found) {
        currentPage = (uint8_t)lastPage;
        sanitizeConfig(&ControllerConfig);
        return true;
    }
    currentPage = 0xFF;
    loadDefaultConfig();
    saveConfigSafeImpl(nullptr);
    return true;
}

static void readConfigSafe(void* param) {
    readConfigSafeImpl(param);
}

void readConfig() {
    flash_safe_execute(readConfigSafe, nullptr, 100);
}

uint8_t getConfigPage() {
    return currentPage;
}

void setConfig() {
    // Read with timeout: a truncated frame must never hang the main loop.
    for(size_t count = 0; count < sizeof(controller_config); count++) {
        int c = getchar_timeout_us(CONFIG_IO_TIMEOUT_US);
        if(c < 0) {
            return; // incomplete frame, keep current config
        }
        config_buf[count] = (uint8_t)c;
    }
    if(checkConfigBuf((controller_config*)config_buf)) {
        sanitizeConfig((controller_config*)config_buf);
        memcpy(&ControllerConfig, config_buf, sizeof(controller_config));
    }
}

bool checkConfigBuf(controller_config* config) {
    if(config->magic != CONTROLLER_CONFIG_MAGIC) return false;
    if(config->cfgVer != CONTROLLER_CONFIG_VERSION) return false;
    return calcXorSum(config) == config->xorSum;
}
