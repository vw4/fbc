#include "io.h"
#include "gamma.h"
#include <avr/io.h>
#include <util/atomic.h>

// select output of the current ambient mode, 0 when the ambient light is off
static volatile uint8_t g_select_bm = AMBER_SEL_bm;

// PWM_MAX timer steps per period, so that duty PWM_MAX > TOP gives a constant high output
#define PWM_TOP (PWM_MAX - 1)

void setup_io(void) {
    // Outputs low, then enable the drivers
    PORTA.OUTCLR = AMBER_SEL_bm | MAIN_PWM_bm | COLD_SEL_bm;
    PORTA.DIRSET = AMBER_SEL_bm | MAIN_PWM_bm | COLD_SEL_bm;
    // Inputs: both edges, no internal pull-ups (the board has 100k pull-ups; an internal one would
    // lift the door low level, which is one diode drop above ground)
    PORTA.PIN2CTRL = PORT_ISC_BOTHEDGES_gc; // T58B_SENSE
    PORTA.PIN6CTRL = PORT_ISC_BOTHEDGES_gc; // DOOR_SENSE
    // TCA0 single slope PWM on WO0 (PA3, default position), no prescaler - 489Hz with 1MHz clock.
    // The lamp stage lengthens every pulse by about 3us (simulated), so a low frequency keeps the
    // first fade steps dim. At full brightness the output is constant, without PWM.
    TCA0.SINGLE.PER = PWM_TOP;
    TCA0.SINGLE.CMP0 = 0;
    TCA0.SINGLE.CTRLB = TCA_SINGLE_WGMODE_SINGLESLOPE_gc;
    TCA0.SINGLE.CTRLA = TCA_SINGLE_CLKSEL_DIV1_gc | TCA_SINGLE_ENABLE_bm;
}

void set_pwm_output(channel_t idx, uint16_t duty) {
    // Note: the timer stops in power-down and could freeze the waveform output at either level,
    // so at duty 0 the pin is handed back to the port, which holds it low
    switch (idx) {
        case CHANNEL_MAIN:
            TCA0.SINGLE.CMP0BUF = duty;
            if (duty == 0) {
                TCA0.SINGLE.CTRLB &= ~TCA_SINGLE_CMP0EN_bm;
            } else {
                TCA0.SINGLE.CTRLB |= TCA_SINGLE_CMP0EN_bm;
            }
            break;
    }
}

bool is_trigger_active(channel_t idx) {
    switch (idx) {
        case CHANNEL_MAIN:
            return (PORTA.IN & DOOR_SENSE_bm) != 0;
    }
    return false;
}

bool is_ambient_enabled(void) {
    return (PORTA.IN & T58B_SENSE_bm) == 0;
}

void update_ambient_select(void) {
    // The ambient LEDs are fed by T58B, so they can only light while T58B is active. The select is dropped
    // otherwise, because a high select draws about 2mA from the 5V rail, also in power-down.
    uint8_t on = is_ambient_enabled() ? g_select_bm : 0;
    // break before make: both selects must never be high together
    PORTA.OUTCLR = (AMBER_SEL_bm | COLD_SEL_bm) & (uint8_t) ~on;
    PORTA.OUTSET = on;
}

void set_ambient_mode(ambient_mode_t mode) {
    static const uint8_t select[AMBIENT_MODES] = {
        [AMBIENT_AMBER] = AMBER_SEL_bm,
        [AMBIENT_COLD] = COLD_SEL_bm,
        [AMBIENT_OFF] = 0,
    };
    // the pin interrupt uses the select as well
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        g_select_bm = select[mode];
        update_ambient_select();
    }
}
