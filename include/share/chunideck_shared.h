/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006 (original Nyanithm firmware)
 * Modifications Copyright (c) 2026 Rachellwell (ChuniDeck)
 */

#ifndef __CHUNIDECK_SHARED_H__
#define __CHUNIDECK_SHARED_H__

#ifdef PICO_SDK_VERSION_MAJOR
#include <stdint-gcc.h>
#else
#include <stdint.h>
#endif

/*
 * Wire protocol / config layout kept compatible with Nyanithm API level 0x11.
 * Existing desktop tools (chunihook plugin, web serial panels) can talk to
 * ChuniDeck without changes.
 */
#define CONTROLLER_CONFIG_MAGIC 0x88
#define CONTROLLER_CONFIG_VERSION 0x03
#define CHUNIDECK_API_LEVEL 0x11

// cfg0
const uint8_t CFG0_BIT_FORCE16LEDS = 0b00000001;
const uint8_t CFG0_BIT_DARKER_GAP = 0b00000010;
const uint8_t CFG0_BIT_ENABLE_LAMPARRAY = 0b00000100;
const uint8_t CFG0_BIT_ENABLE_TOUCH_REFLECT = 0b00001000;
// cfg1
const uint8_t CFG1_BIT_ENABLE_SLIDER_INPUT_AS_KEYBOARD = 0b00000001;
const uint8_t CFG1_BIT_ENABLE_AIR_INPUT_AS_KEYBOARD = 0b00000010;
const uint8_t CFG1_BIT_REVERSE_TOUCH = 0b00000100;
// cfg2 (extensions; zero in old configs = original behaviour)
const uint8_t CFG2_BIT_REVERSE_AIR = 0b00000001;

#define HW_27_V2 3
#define HW_32_V2 4

#define MODE_NORMAL 0
#define MODE_4K 1
#define MODE_6K 2

struct controller_config {
    uint8_t magic;  // must equal CONTROLLER_CONFIG_MAGIC
    uint8_t cfgVer; // config version
    uint8_t hwVer;  // HW_27_V2 (4 ToF) / HW_32_V2 (5 ToF)
    uint8_t cfg0;   // b0: force 16-LED mapping; b1: dim gap LEDs; b2: LampArray; b3: touch reflect
    uint8_t cfg1;   // b0: slider as keyboard; b1: air as keyboard; b2: reverse touch
    uint8_t cfg2;   // b0: reverse air sensor order
    uint8_t cfg3;   // reserved
    uint8_t controller_mode; // MODE_NORMAL / MODE_4K / MODE_6K
    uint16_t airMax;         // air detection upper boundary (mm)
    uint16_t airMin;         // air detection lower boundary (mm)
    int16_t heightOffset[5]; // per-ToF height offset (mm)
    uint8_t lightLimit;      // LED brightness 0..255
    uint8_t latency;         // extra input latency in 2 ms frames (0..15)
    uint8_t reserved[103];
    uint8_t xorSum; // XOR of the first 127 bytes
};

extern controller_config defaultConfig;

typedef enum {
    CMD_GET_API_LEVEL = 0xAF,
    CMD_DEV_DETECT = 0xB0,
    CMD_GET_INPUT,
    CMD_SET_LED,
    CMD_CFG_READ,
    CMD_CFG_SAVE,
    CMD_CFG_ERASE,
    CMD_CFG_SET,
    CMD_LOAD3116CONFIG,
    CMD_FLASHING,
} ChuniDeckCmd;

#endif
