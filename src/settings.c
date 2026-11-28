#include "settings.h"
#include <avr/eeprom.h>
#include <stdint.h>

// the mode and its inverse
static uint8_t EEMEM ee_mode[2];

ambient_mode_t settings_load(void) {
    uint8_t mode = eeprom_read_byte(&ee_mode[0]);
    uint8_t check = eeprom_read_byte(&ee_mode[1]);
    // erased or damaged, for example by a power loss between the two writes
    if (check != (uint8_t) ~mode || mode >= AMBIENT_MODES) {
        return AMBIENT_AMBER;
    }
    return (ambient_mode_t) mode;
}

void settings_save(ambient_mode_t mode) {
    // only changed bytes are written
    eeprom_update_byte(&ee_mode[0], (uint8_t) mode);
    eeprom_update_byte(&ee_mode[1], (uint8_t) ~(uint8_t) mode);
}
