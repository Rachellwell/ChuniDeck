/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright (c) 2026 Catium2006
 */

#include <controller_config.h>
#include <hw_devices.h>
#include <serial_io.h>
#include <pico/stdlib.h>
#include <tca9539.h>

bool tofPresent[5] = {false, false, false, false, false};
bool touchPresent = false;

VL53L0X tof0(1, 0x29);
VL53L0X tof1(1, 0x29);
VL53L0X tof2(1, 0x29);
VL53L0X tof3(1, 0x29);
VL53L0X tof4(1, 0x29);

CY8CMBR3116 MBR3116D(0, 0x43);
CY8CMBR3116 MBR3116E(0, 0x44);

CY8CMBR3116 *p3116l, *p3116r;

PCA954X mux0(1, 0x70, GPIO_PCA9545_RESET);

WS2812 led_controller(pio0, 0, GPIO_LED_CONTROLLER, 31);
WS2812 led_internal(pio0, 1, GPIO_LED_INTERNAL, 1);

TCA9539 iox0(1, 0x74);

bool usingIR = false;

void initToFReset() {
    gpio_init(GPIO_TOF_RESET);
    gpio_set_dir(GPIO_TOF_RESET, true);
    gpio_pull_up(GPIO_TOF_RESET);
    gpio_put(GPIO_TOF_RESET, HIGH);
}

void resetToF() {
    gpio_put(GPIO_TOF_RESET, LOW);
    sleep_ms(1);
    gpio_put(GPIO_TOF_RESET, HIGH);
}

static bool initOneTof(VL53L0X& tof, uint8_t channel, uint16_t budget) {
    mux0.setChannel(channel);
    tof.setTimeout(0);
    if(!tof.forceInit()) {
        return false;
    }
    tof.setMeasurementTimingBudget(budget);
    tof.startContinuous(0);
    return true;
}

void initToF() {

    initToFReset();
    sleep_ms(2);

    tofPresent[0] = initOneTof(tof0, 0, 20000);
    tofPresent[1] = initOneTof(tof1, 1, 20000);
    tofPresent[2] = initOneTof(tof2, 2, 20000);
    tofPresent[3] = initOneTof(tof3, 3, 20000);
    if(ControllerConfig.hwVer == HW_32_V2) {
        tofPresent[4] = initOneTof(tof4, 4, 30000);
    }
}

void initI2C() {
    initI2CBus(0, GPIO_I2C_0_SDA, GPIO_I2C_0_SCL, BR_I2C);
    initI2CBus(1, GPIO_I2C_1_SDA, GPIO_I2C_1_SCL, BR_I2C);
}

void program_cyc8mbr3116_with_address(uint8_t address, uint8_t* cfg) {
    for(uint8_t i = 0; i < 128; i++) {
        uint8_t buf[2] = {i, cfg[i]};
        i2c_write(0, address, buf, 2, false);
    }
    uint8_t buf[2] = {0x86, 0x02}; // 给CTRL_CMD发送命令，检查CRC并保存，地址0x86，写入2
    i2c_write(0, address, buf, 2, false);
    sleep_ms(20);

    buf[1] = 0xff; // 软复位
    i2c_write(0, address, buf, 2, false);
    sleep_ms(20);
}

void detectIR() {
    if(iox0.isConnected()) {
        usingIR = true;
    } else {
        usingIR = false;
    }
}

void initIR() {
    // 使用红外对射组件
    iox0.setConfP0(0x00);
    iox0.setConfP1(0xFF);
    // iox0.setOutputP0(0xFF);
}

void updateIR() {
    static int i = 0;

    uint8_t output_mask = 1 << i;
    iox0.setOutputP0(output_mask);
    sleep_us(100);
    uint8_t ir_state = iox0.getInputP1();
    airKeys[i] = ir_state & output_mask;

    i++;
    if(i == 6) {
        i = 0;
    }
}

bool detect3116(uint8_t addr) {
    // 尝试读取地址寄存器值
    // I2C_ADDR_ADDRESS 是 3116 内部寄存器地址
    uint8_t buf[1] = {I2C_ADDR_ADDRESS};
    i2c_write(0, addr, buf, 1, true);
    buf[0] = 0;
    i2c_read(0, addr, buf, 1, true);
    if(buf[0] != 0) {
        return true;
    }
    return false;
}

void program_cy8cmbr3116_custom(uint8_t addr, uint8_t* cfg) {
    for(uint8_t i = 0; i < 128; i++) {
        uint8_t buf[2] = {i, cfg[i]};
        i2c_write(0, addr, buf, 2, true);
    }
    uint8_t buf[2] = {CTRL_CMD_ADDRESS, 0x02}; // CRC check + save config
    i2c_write(0, addr, buf, 2, true);
    sleep_ms(10);

    buf[1] = 0xff; // soft reset
    i2c_write(0, addr, buf, 2, true);
    sleep_ms(20);
}

void init3116() {
    // White = probing, blue = both touch chips ready, green = single chip
    // fallback, red = no touch chip detected (timeout).
    led_internal.fill(0x40, 0x40, 0x40);
    led_internal.flush();
    absolute_time_t deadline = make_timeout_time_ms(6000);
    bool programmed = false;
    while(!time_reached(deadline)) {
        if(detect3116(0x43) && detect3116(0x44)) {
            touchPresent = true;
            led_internal.fill(0x00, 0x00, 0xff);
            led_internal.flush();
            break;
        } else if(detect3116(0x43)) {
            if(detect3116(0x37)) {
                program_cy8cmbr3116_custom(0x37, cy8cmbr3116_cfg_0x44);
                programmed = true;
            } else {
                led_internal.fill(0, 0xff, 0);
                led_internal.flush();
            }
        } else if(detect3116(0x37)) {
            program_cy8cmbr3116_custom(0x37, cy8cmbr3116_cfg_0x43);
            programmed = true;
        } else {
            led_internal.fill(0xff, 0, 0);
            led_internal.flush();
        }
        sleep_ms(100);
    }
    touchPresent = detect3116(0x43) && detect3116(0x44);
    if(touchPresent) {
        led_internal.fill(0x00, 0x00, 0xff);
    } else if(detect3116(0x43)) {
        led_internal.fill(0x00, 0xff, 0x00);
    } else {
        led_internal.fill(0xff, 0x00, 0x00);
    }
    led_internal.flush();
    (void)programmed;
    if(ControllerConfig.cfg1 & CFG1_BIT_REVERSE_TOUCH) {
        MBR3116D = CY8CMBR3116(0, 0x44);
        MBR3116E = CY8CMBR3116(0, 0x43);
    }
}

void flushControllerLeds() {
    if(ControllerConfig.cfg0 & CFG0_BIT_FORCE16LEDS) {
        led_controller.flushMapped(16);
    } else {
        led_controller.flush();
    }
}

void initHwDevices() {
    initI2C();
    detectIR();
    if(usingIR) {
        initIR();
    } else {
        mux0.init();
        initToF();
    }
    init3116();
}

uint8_t touchData[4];
uint8_t touchData32[32];

#define GET_BIT(UNUM, BIT) (UNUM & (1 << BIT))

bool touchData4k[4];
bool touchData6k[6];

void updateTouch_v2() {
    uint16_t t0 = 0, t1 = 0;
    if(touchPresent) {
        MBR3116D.get_BUTTON_STAT((uint8_t*)&t0);
        MBR3116E.get_BUTTON_STAT((uint8_t*)&t1);
    }

    touchData[0] = *(0 + (uint8_t*)(&t0));
    touchData[1] = *(1 + (uint8_t*)(&t0));
    touchData[2] = *(0 + (uint8_t*)(&t1));
    touchData[3] = *(1 + (uint8_t*)(&t1));

    touchData32[0] = GET_BIT(t1, 4) ? 128 : 0;
    touchData32[1] = GET_BIT(t1, 0) ? 128 : 0;

    touchData32[2] = GET_BIT(t1, 5) ? 128 : 0;
    touchData32[3] = GET_BIT(t1, 1) ? 128 : 0;

    touchData32[4] = GET_BIT(t1, 6) ? 128 : 0;
    touchData32[5] = GET_BIT(t1, 2) ? 128 : 0;

    touchData32[6] = GET_BIT(t1, 7) ? 128 : 0;
    touchData32[7] = GET_BIT(t1, 3) ? 128 : 0;

    //

    touchData32[8] = GET_BIT(t1, 8) ? 128 : 0;
    touchData32[9] = GET_BIT(t1, 15) ? 128 : 0;

    touchData32[10] = GET_BIT(t1, 9) ? 128 : 0;
    touchData32[11] = GET_BIT(t1, 14) ? 128 : 0;

    touchData32[12] = GET_BIT(t1, 10) ? 128 : 0;
    touchData32[13] = GET_BIT(t1, 13) ? 128 : 0;

    touchData32[14] = GET_BIT(t1, 11) ? 128 : 0;
    touchData32[15] = GET_BIT(t1, 12) ? 128 : 0;

    //

    touchData32[16] = GET_BIT(t0, 12) ? 128 : 0;
    touchData32[17] = GET_BIT(t0, 11) ? 128 : 0;

    touchData32[18] = GET_BIT(t0, 13) ? 128 : 0;
    touchData32[19] = GET_BIT(t0, 10) ? 128 : 0;

    touchData32[20] = GET_BIT(t0, 14) ? 128 : 0;
    touchData32[21] = GET_BIT(t0, 9) ? 128 : 0;

    touchData32[22] = GET_BIT(t0, 15) ? 128 : 0;
    touchData32[23] = GET_BIT(t0, 8) ? 128 : 0;

    //

    touchData32[24] = GET_BIT(t0, 3) ? 128 : 0;
    touchData32[25] = GET_BIT(t0, 7) ? 128 : 0;

    touchData32[26] = GET_BIT(t0, 2) ? 128 : 0;
    touchData32[27] = GET_BIT(t0, 6) ? 128 : 0;

    touchData32[28] = GET_BIT(t0, 1) ? 128 : 0;
    touchData32[29] = GET_BIT(t0, 5) ? 128 : 0;

    touchData32[30] = GET_BIT(t0, 0) ? 128 : 0;
    touchData32[31] = GET_BIT(t0, 4) ? 128 : 0;
}

static bool maskRangeAny(uint32_t mask, int lo, int hi) {
    for(int i = lo; i <= hi; i++) {
        if(mask & (1u << i)) return true;
    }
    return false;
}

void updateTouchData4k() {
    uint32_t mask = getLatencyTouchMask();
    for(int i = 0; i < 4; i++) {
        touchData4k[i] = maskRangeAny(mask, i * 8, i * 8 + 7);
    }
}

void updateTouchData6k() {
    uint32_t mask = getLatencyTouchMask();
    // Same zone mapping as the original 6K mode.
    touchData6k[0] = maskRangeAny(mask, 26, 29);
    touchData6k[1] = maskRangeAny(mask, 22, 25);
    touchData6k[2] = maskRangeAny(mask, 18, 21);
    touchData6k[3] = maskRangeAny(mask, 10, 13);
    touchData6k[4] = maskRangeAny(mask, 6, 9);
    touchData6k[5] = maskRangeAny(mask, 2, 5);
}

uint16_t heightDataOriginal[5] = {4095, 4095, 4095, 4095, 4095};
int16_t heightData[5] = {4094, 4094, 4094, 4094, 4094};
bool airKeys[6];

uint8_t heightRange = 10;

void updateAir() {
    static VL53L0X* tofs[5] = {&tof0, &tof1, &tof2, &tof3, &tof4};
    bool updated = false;
    int sensorCount = (ControllerConfig.hwVer == HW_32_V2) ? 5 : 4;
    for(int i = 0; i < 5; i++) {
        if(i >= sensorCount || !tofPresent[i]) {
            heightData[i] = 4094;
            continue;
        }
        mux0.setChannel(i);
        if(tofs[i]->readRangeContinuousMillimetersAsync(heightDataOriginal + i)) {
            heightData[i] = heightDataOriginal[i];
            heightData[i] += ControllerConfig.heightOffset[i];
            updated = true;
        }
    }
    if(!updated) {
        return;
    }
    // dH = (airMax - airMin) / 6, approximated as * 21 / 128
    int16_t dH = ((ControllerConfig.airMax - ControllerConfig.airMin) * 21) >> 7;
    bool reverse = (ControllerConfig.cfg2 & CFG2_BIT_REVERSE_AIR) != 0;
    for(int j = 0; j < 6; j++) {
        bool detected = false;
        for(int i = 0; i < sensorCount; i++) {
            if(ControllerConfig.airMin + dH * j - heightRange <= heightData[i] &&
               ControllerConfig.airMin + dH * (j + 1) + heightRange >= heightData[i]) {
                detected = true;
                break;
            }
        }
        airKeys[reverse ? (5 - j) : j] = detected;
    }
}

void updateInputState() {

    updateTouch_v2();

    if(usingIR) {
        updateIR();
    } else {
        updateAir();
    }
}