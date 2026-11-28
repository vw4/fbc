#ifndef FBC_IO_H
#define FBC_IO_H

#include <stdint.h>
#include <stdbool.h>
#include <avr/io.h>
#include "settings.h"

// Pin map (see pcb/eagle/footwell_tiny.sch), all on PORTA. PA0 is UPDI.
#define AMBER_SEL_bm  PIN1_bm // output, high = route T58B to the amber LED
#define T58B_SENSE_bm PIN2_bm // input, external pull-up, low = T58B active
#define MAIN_PWM_bm   PIN3_bm // output, TCA0 WO0, high = main light on
#define DOOR_SENSE_bm PIN6_bm // input, external pull-up, high = door open
#define COLD_SEL_bm   PIN7_bm // output, high = route T58B to the cold-white LED

#define CHANNELS_CNT 1
typedef enum { CHANNEL_MAIN = 0 } channel_t;

void setup_io(void);
void set_pwm_output(channel_t idx, uint16_t duty);
bool is_trigger_active(channel_t idx);
bool is_ambient_enabled(void);
void update_ambient_select(void);
void set_ambient_mode(ambient_mode_t mode);

#endif //FBC_IO_H
