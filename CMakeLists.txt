# ChuniDeck firmware - RP2040 / Raspberry Pi Pico
# Based on Nyanithm CMake project by Catium2006 (MPL-2.0)

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Raspberry Pi Pico VS Code extension helper (optional)
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()

set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(ChuniDeck C CXX ASM)

pico_sdk_init()

add_executable(ChuniDeck
        src/ChuniDeck.cpp
        src/pca954x.cpp
        src/usb_device.cpp
        src/usb_descriptors.c
        src/i2c_port.cpp
        src/vl53l0x.cpp
        src/controller_config.cpp
        src/hw_devices.cpp
        src/serial_io.cpp
        src/boot_mode.cpp
        src/cy8cmbr3116.cpp
        src/rainbow.cpp
        src/other_modes.cpp
        src/tca9539.cpp
        src/lamp_array.cpp
        src/ws2812.cpp
        )

pico_set_program_name(ChuniDeck "ChuniDeck")

pico_set_program_version(ChuniDeck "1.0.0")

# generate pio header file
pico_generate_pio_header(ChuniDeck "${CMAKE_CURRENT_LIST_DIR}/src/ws2812.pio")

# stdio is routed to the custom CDC driver in usb_device.cpp
pico_enable_stdio_uart(ChuniDeck 0)
pico_enable_stdio_usb(ChuniDeck 0)

target_link_libraries(ChuniDeck
        pico_stdlib
        tinyusb_device
        tinyusb_board
        hardware_pio
        hardware_i2c
        hardware_spi
        pico_multicore
        pico_flash
        )

target_include_directories(ChuniDeck PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/src/
        ${CMAKE_CURRENT_LIST_DIR}/include/
        ${CMAKE_CURRENT_LIST_DIR}/include/usb/
        ${CMAKE_CURRENT_LIST_DIR}/include/device/
        ${CMAKE_CURRENT_LIST_DIR}/include/config/
        ${CMAKE_CURRENT_LIST_DIR}/include/share/
        ${CMAKE_CURRENT_LIST_DIR}/include/software/
        ${CMAKE_CURRENT_LIST_DIR}/include/pio/
        )

pico_add_extra_outputs(ChuniDeck)
