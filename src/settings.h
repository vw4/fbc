#ifndef FBC_SETTINGS_H
#define FBC_SETTINGS_H

// ambient light modes, in the order in which the door gesture selects them
typedef enum {
    AMBIENT_AMBER = 0,
    AMBIENT_COLD = 1,
    AMBIENT_OFF = 2,
    AMBIENT_MODES
} ambient_mode_t;

ambient_mode_t settings_load(void);
void settings_save(ambient_mode_t mode);

#endif //FBC_SETTINGS_H
