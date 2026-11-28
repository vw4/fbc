cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_COMPILER avr-gcc)
set(CMAKE_CXX_COMPILER avr-g++)
set(CMAKE_ASM_COMPILER avr-gcc)

set(CMAKE_AR avr-ar)
set(CMAKE_OBJCOPY avr-objcopy)
set(CMAKE_OBJDUMP avr-objdump)
set(CMAKE_SIZE avr-size)

# Prevent host include/library lookup
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

project(fbc C)

set(MCU attiny412)
# 16 MHz oscillator (OSCCFG fuse) / 16, see setup_clock()
set(F_CPU 1000000UL)

set(PROG_STR serialupdi CACHE STRING "avrdude programmer")
set(UPDI_PORT COM3 CACHE STRING "serial port of the UPDI programmer")
set(AVRDUDE avrdude -c ${PROG_STR} -P ${UPDI_PORT} -p ${MCU})

if (NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug)
endif()


add_executable(${PROJECT_NAME}.elf
        src/main.c
        src/io.c
        src/io.h
        src/gamma.c
        src/gamma.h
        src/channel.c
        src/channel.h
        src/events.c
        src/events.h
        src/gesture.c
        src/gesture.h
        src/settings.c
        src/settings.h
)

target_compile_definitions(${PROJECT_NAME}.elf PRIVATE F_CPU=${F_CPU})
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_definitions(${PROJECT_NAME}.elf PRIVATE DEBUG=1 DBG_ENABLED=1)
else()
        target_compile_definitions(${PROJECT_NAME}.elf PRIVATE DEBUG=0 DBG_ENABLED=0)
endif()

target_compile_options(${PROJECT_NAME}.elf PRIVATE
        -mmcu=${MCU}
        -Os
        -ffunction-sections -fdata-sections
        -Wall -Wextra
        -gdwarf-2
)
target_link_options(${PROJECT_NAME}.elf PRIVATE
        -mmcu=${MCU}
        -Wl,--gc-sections
)

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
        COMMAND avr-objcopy ${PROJECT_NAME}.elf -O ihex ${PROJECT_NAME}.hex -R .eeprom
        COMMAND avr-objcopy ${PROJECT_NAME}.elf -O binary ${PROJECT_NAME}.bin -R .eeprom
        COMMAND avr-size --format=berkeley --target=ihex ${PROJECT_NAME}.elf
        BYPRODUCTS ${PROJECT_NAME}.hex ${PROJECT_NAME}.bin
        COMMAND ${CMAKE_SIZE} --format=berkeley --target=ihex --totals $<TARGET_FILE:${PROJECT_NAME}.elf>
)

add_custom_target(flash
        DEPENDS ${PROJECT_NAME}.elf
        COMMAND ${AVRDUDE} -U flash:w:${PROJECT_NAME}.hex:i
        COMMENT "flashes the hex file onto the MCU over UPDI"
        USES_TERMINAL
        VERBATIM
)

# WDTCFG   0x00  watchdog off
# BODCFG   0x46  brown-out detection at 2.6 V: enabled when active, sampled at 1 kHz in sleep
# OSCCFG   0x01  16 MHz oscillator
# TCD0CFG  0x00  TCD0 outputs off
# SYSCFG0  0xF7  no CRC, PA0 stays UPDI (do not change), EEPROM kept on chip erase
# SYSCFG1  0x07  64 ms start-up time
# APPEND, BOOTEND  0x00  no boot section
add_custom_target(fuses
        COMMAND ${AVRDUDE}
                -U wdtcfg:w:0x00:m
                -U bodcfg:w:0x46:m
                -U osccfg:w:0x01:m
                -U tcd0cfg:w:0x00:m
                -U syscfg0:w:0xF7:m
                -U syscfg1:w:0x07:m
                -U append:w:0x00:m
                -U bootend:w:0x00:m
        COMMENT "sets the fuses on the MCU over UPDI"
        USES_TERMINAL
        VERBATIM
)
