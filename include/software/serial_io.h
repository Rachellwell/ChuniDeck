/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006 (original Nyanithm firmware)
 * Modifications Copyright (c) 2026 Rachellwell (ChuniDeck)
 */

#ifndef __CHUNI_IO_H__
#define __CHUNI_IO_H__

#include <stdint.h>
#include <chunideck_shared.h>

void serial_io();
void hid_task_chuni_input();

// Delayed input snapshots (safe to read from the other core: single 32-bit word).
uint32_t getLatencyRawTouch();     // touchData[0..3] packed little-endian
uint32_t getLatencyTouchMask();    // bit i = logical touch channel i
uint8_t getLatencyAirMask();

extern bool io_connected;
extern bool hid_working;

#endif
