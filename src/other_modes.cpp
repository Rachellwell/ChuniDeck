/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006 (original Nyanithm firmware)
 * Modifications Copyright (c) 2026 Rachellwell (ChuniDeck)
 */

#include <controller_config.h>
#include <hw_devices.h>
#include <serial_io.h>
#include <pico/stdlib.h>

// HID keyboard reports in 4K/6K modes are produced by hid_task_chuni_input()
// on core 1 (same 2 ms cadence and latency pipeline as normal mode).

void start_4kMode() {
    hid_working = true;
    while(true) {
        updateInputState();
        serial_io();
        updateTouchData4k();

        led_controller.fill(0x08, 0x08, 0x08);
        led_controller.setColor(7, ControllerConfig.lightLimit, 0, ControllerConfig.lightLimit);
        led_controller.setColor(15, ControllerConfig.lightLimit, 0, ControllerConfig.lightLimit);
        led_controller.setColor(23, ControllerConfig.lightLimit, 0, ControllerConfig.lightLimit);

        if(touchData4k[0]) { // K
            for(int j = 0; j < 7; j++)
                led_controller.setColor(30 - j, ControllerConfig.lightLimit, ControllerConfig.lightLimit, 0);
        }
        if(touchData4k[1]) { // J
            for(int j = 0; j < 7; j++)
                led_controller.setColor(22 - j, ControllerConfig.lightLimit, ControllerConfig.lightLimit, 0);
        }
        if(touchData4k[2]) { // F
            for(int j = 0; j < 7; j++)
                led_controller.setColor(14 - j, ControllerConfig.lightLimit, ControllerConfig.lightLimit, 0);
        }
        if(touchData4k[3]) { // D
            for(int j = 0; j < 7; j++)
                led_controller.setColor(6 - j, ControllerConfig.lightLimit, ControllerConfig.lightLimit, 0);
        }
        flushControllerLeds();
        sleep_ms(1);
    }
}

void start_6kMode() {
    hid_working = true;
    while(true) {
        updateInputState();
        serial_io();
        updateTouchData6k();

        led_controller.fill(0, 0, 0);
        led_controller.setColor(2, 25, 0, 0);
        led_controller.setColor(3, 25, 0, 0);
        led_controller.setColor(4, 25, 0, 0);

        led_controller.setColor(6, 0, 25, 0);
        led_controller.setColor(7, 0, 25, 0);
        led_controller.setColor(8, 0, 25, 0);

        led_controller.setColor(10, 0, 0, 25);
        led_controller.setColor(11, 0, 0, 25);
        led_controller.setColor(12, 0, 0, 25);

        led_controller.setColor(18, 25, 0, 0);
        led_controller.setColor(19, 25, 0, 0);
        led_controller.setColor(20, 25, 0, 0);

        led_controller.setColor(22, 0, 25, 0);
        led_controller.setColor(23, 0, 25, 0);
        led_controller.setColor(24, 0, 25, 0);

        led_controller.setColor(26, 0, 0, 25);
        led_controller.setColor(27, 0, 0, 25);
        led_controller.setColor(28, 0, 0, 25);

        uint8_t lim = ControllerConfig.lightLimit;
        if(touchData6k[0]) {
            led_controller.setColor(2, lim, 0, 0);
            led_controller.setColor(3, lim, 0, 0);
            led_controller.setColor(4, lim, 0, 0);
        }
        if(touchData6k[1]) {
            led_controller.setColor(6, 0, lim, 0);
            led_controller.setColor(7, 0, lim, 0);
            led_controller.setColor(8, 0, lim, 0);
        }
        if(touchData6k[2]) {
            led_controller.setColor(10, 0, 0, lim);
            led_controller.setColor(11, 0, 0, lim);
            led_controller.setColor(12, 0, 0, lim);
        }
        if(touchData6k[3]) {
            led_controller.setColor(18, lim, 0, 0);
            led_controller.setColor(19, lim, 0, 0);
            led_controller.setColor(20, lim, 0, 0);
        }
        if(touchData6k[4]) {
            led_controller.setColor(22, 0, lim, 0);
            led_controller.setColor(23, 0, lim, 0);
            led_controller.setColor(24, 0, lim, 0);
        }
        if(touchData6k[5]) {
            led_controller.setColor(26, 0, 0, lim);
            led_controller.setColor(27, 0, 0, lim);
            led_controller.setColor(28, 0, 0, lim);
        }
        flushControllerLeds();
        sleep_ms(1);
    }
}
