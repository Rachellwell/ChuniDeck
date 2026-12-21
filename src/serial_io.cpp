/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006 (original Nyanithm firmware)
 * Modifications Copyright (c) 2026 Rachellwell (ChuniDeck)
 */

#include <boot_mode.h>
#include <serial_io.h>
#include <controller_config.h>
#include <gpio_def.h>
#include <hw_devices.h>
#include <chunideck_shared.h>
#include <tusb.h>
#include <pico/stdio.h>
#include <pico/time.h>
#include <cstring>

bool hid_working = false;
bool io_connected = false;
uint32_t connected_time = 0;

extern uint8_t touchData32[32];

// ---------------------------------------------------------------------------
// Input latency pipeline
// ---------------------------------------------------------------------------
// One history slot per 2 ms frame.  The pipeline is advanced at a fixed
// cadence in the main loop (core 0); consumers read single 32-bit words, so
// core 1 never observes a torn frame.
#define LATENCY_MAX 15
#define LATENCY_FRAME_US 2000
#define LIFO_IO_TIMEOUT_US 50000

static uint64_t last_tick_us = 0;
static uint32_t rawHistory[LATENCY_MAX + 1];
static uint32_t touchHistory[LATENCY_MAX + 1];
static uint8_t airHistory[LATENCY_MAX + 1];

static uint32_t clampLatency() {
    uint8_t ltc = ControllerConfig.latency;
    return ltc > LATENCY_MAX ? LATENCY_MAX : ltc;
}

static void updateInputPipeline() {
    uint64_t now = time_us_64();
    if(last_tick_us == 0) {
        last_tick_us = now;
        rawHistory[0] = 0;
        touchHistory[0] = 0;
        airHistory[0] = 0;
        return;
    }
    uint64_t elapsed = now - last_tick_us;
    uint32_t ticks = (uint32_t)(elapsed / LATENCY_FRAME_US);
    if(ticks == 0) return;
    if(ticks > LATENCY_MAX) ticks = LATENCY_MAX;
    last_tick_us += (uint64_t)ticks * LATENCY_FRAME_US;

    uint32_t rawNew = (uint32_t)touchData[0] | ((uint32_t)touchData[1] << 8) |
                      ((uint32_t)touchData[2] << 16) | ((uint32_t)touchData[3] << 24);
    uint32_t logNew = 0;
    for(int i = 0; i < 32; i++) {
        if(touchData32[i]) logNew |= (1u << i);
    }
    uint8_t airNew = 0;
    for(int i = 0; i < 6; i++) {
        if(airKeys[i]) airNew |= (uint8_t)(1u << i);
    }
    for(uint32_t t = 0; t < ticks; t++) {
        memmove(&rawHistory[1], &rawHistory[0], sizeof(uint32_t) * LATENCY_MAX);
        memmove(&touchHistory[1], &touchHistory[0], sizeof(uint32_t) * LATENCY_MAX);
        memmove(&airHistory[1], &airHistory[0], sizeof(uint8_t) * LATENCY_MAX);
        rawHistory[0] = rawNew;
        touchHistory[0] = logNew;
        airHistory[0] = airNew;
    }
}

uint32_t getLatencyRawTouch() {
    return rawHistory[clampLatency()];
}

uint32_t getLatencyTouchMask() {
    return touchHistory[clampLatency()];
}

uint8_t getLatencyAirMask() {
    return airHistory[clampLatency()];
}

// ---------------------------------------------------------------------------
// HID keyboard reports (sent from core 1 only)
// ---------------------------------------------------------------------------
static bool zoneAny(uint32_t mask, int lo, int hi) {
    for(int i = lo; i <= hi; i++) {
        if(mask & (1u << i)) return true;
    }
    return false;
}

void hid_task_chuni_input() {
    if(!hid_working) return;

    const uint32_t interval_ms = 2;
    static uint32_t start_ms = 0;
    uint32_t now_ms = to_ms_since_boot(get_absolute_time());
    if(now_ms - start_ms < interval_ms) return;
    // Avoid burst catch-up after a stall: jump forward instead of spinning.
    if(now_ms - start_ms > 50) start_ms = now_ms;

    if(tud_suspended()) {
        tud_remote_wakeup();
    }
    if(!tud_hid_n_ready(0)) return;

    /*
     * report_buf (15-byte NKRO bitmap descriptor)
     * [0] modifiers, [1] reserved
     * [2] usages A-H, [3] I-P, [4] Q-X, [5] Y,Z,1-6
     */
    uint8_t report_buf[15];
    memset(report_buf, 0x00, sizeof(report_buf));

    uint8_t mode = ControllerConfig.controller_mode;
    if(mode == MODE_4K) {
        uint32_t mask = getLatencyTouchMask();
        if(zoneAny(mask, 0, 7)) report_buf[3] |= 0b00000100;   // K
        if(zoneAny(mask, 8, 15)) report_buf[3] |= 0b00000010;  // J
        if(zoneAny(mask, 16, 23)) report_buf[2] |= 0b00100000; // F
        if(zoneAny(mask, 24, 31)) report_buf[2] |= 0b00001000; // D
    } else if(mode == MODE_6K) {
        uint32_t mask = getLatencyTouchMask();
        bool z0 = zoneAny(mask, 26, 29); // L
        bool z1 = zoneAny(mask, 22, 25); // K
        bool z2 = zoneAny(mask, 18, 21); // J
        bool z3 = zoneAny(mask, 10, 13); // D
        bool z4 = zoneAny(mask, 6, 9);   // S
        bool z5 = zoneAny(mask, 2, 5);   // A
        if(z0) report_buf[3] |= 0b00001000;
        if(z1) report_buf[3] |= 0b00000100;
        if(z2) report_buf[3] |= 0b00000010;
        if(z3) report_buf[2] |= 0b00001000;
        if(z4) report_buf[4] |= 0b00000100;
        if(z5) report_buf[2] |= 0b00000001;
    } else {
        uint32_t raw = getLatencyRawTouch();
        if(ControllerConfig.cfg1 & CFG1_BIT_ENABLE_SLIDER_INPUT_AS_KEYBOARD) {
            report_buf[2] = (uint8_t)(raw & 0xFF);
            report_buf[3] = (uint8_t)((raw >> 8) & 0xFF);
            report_buf[4] = (uint8_t)((raw >> 16) & 0xFF);
            report_buf[5] = (uint8_t)((raw >> 24) & 0xFF);
        }
        if(ControllerConfig.cfg1 & CFG1_BIT_ENABLE_AIR_INPUT_AS_KEYBOARD) {
            report_buf[9] = getLatencyAirMask() & 0x3F;
        }
    }

    tud_hid_n_report(0, 0, report_buf, sizeof(report_buf));
}

// ---------------------------------------------------------------------------
// Serial protocol (CDC, compatible with API level 0x11)
// ---------------------------------------------------------------------------
static int readBytes(uint8_t* dst, size_t len) {
    for(size_t i = 0; i < len; i++) {
        int c = getchar_timeout_us(LIFO_IO_TIMEOUT_US);
        if(c < 0) return 0; // truncated frame: drop it, keep running
        dst[i] = (uint8_t)c;
    }
    return 1;
}

void serial_io() {
    updateInputPipeline();

    uint32_t now = to_ms_since_boot(get_absolute_time());
    int processed = 0;
    while(tud_cdc_available() && processed < 16) {
        io_connected = true;
        connected_time = now;
        uint8_t cmd = (uint8_t)getchar();
        processed++;
        if(cmd == CMD_GET_API_LEVEL) {
            putchar(CHUNIDECK_API_LEVEL);
        } else if(cmd == CMD_DEV_DETECT) {
            putchar(CMD_DEV_DETECT);
        } else if(cmd == CMD_GET_INPUT) {
            uint32_t mask = getLatencyTouchMask();
            for(int i = 0; i < 32; i++) {
                putchar((mask & (1u << i)) ? 128 : 0);
            }
            putchar(getLatencyAirMask());
        } else if(cmd == CMD_SET_LED) {
            uint8_t leds[96];
            if(!readBytes(leds, sizeof(leds))) continue;
            for(int i = 0; i < 31; i++) {
                uint8_t b = leds[i * 3 + 0];
                uint8_t r = leds[i * 3 + 1];
                uint8_t g = leds[i * 3 + 2];
                r = (uint8_t)(((uint32_t)r * ControllerConfig.lightLimit) / 255);
                g = (uint8_t)(((uint32_t)g * ControllerConfig.lightLimit) / 255);
                b = (uint8_t)(((uint32_t)b * ControllerConfig.lightLimit) / 255);
                if((i & 1) && (ControllerConfig.cfg0 & CFG0_BIT_DARKER_GAP)) {
                    r >>= 2;
                    g >>= 2;
                    b >>= 2;
                }
                led_controller.setColor(30 - i, r, g, b);
            }
            flushControllerLeds();
        } else if(cmd == CMD_FLASHING) {
            boot_flashing();
        } else if(cmd == CMD_CFG_ERASE) {
            eraseConfigSector();
        } else if(cmd == CMD_CFG_READ) {
            readConfig();
            const uint8_t* ptr = (const uint8_t*)&ControllerConfig;
            for(size_t i = 0; i < sizeof(controller_config); i++) {
                putchar(ptr[i]);
            }
        } else if(cmd == CMD_CFG_SET) {
            setConfig();
        } else if(cmd == CMD_CFG_SAVE) {
            saveConfig();
        } else if(cmd == CMD_LOAD3116CONFIG) {
            uint8_t payload[129];
            if(!readBytes(payload, sizeof(payload))) continue;
            program_cy8cmbr3116_custom(payload[0], payload + 1);
        }
    }
    if(io_connected && (to_ms_since_boot(get_absolute_time()) - connected_time > 2000)) {
        io_connected = false;
    }
}
