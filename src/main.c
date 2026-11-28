#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <util/delay.h>
#include <stdint.h>

#include "channel.h"
#include "io.h"
#include "gamma.h"
#include "events.h"
#include "gesture.h"
#include "settings.h"

// TCB0 runs from CLK_PER / 2 and interrupts every 100ms
#define TICK_ISR_HZ 10
#define TICK_TOP (F_CPU / 2 / TICK_ISR_HZ - 1)
_Static_assert(TICK_TOP <= UINT16_MAX, "TICK_TOP does not fit TCB0.CCMP, raise TICK_ISR_HZ");
_Static_assert(TICK_ISR_HZ <= UINT8_MAX, "TICK_ISR_HZ does not fit the tick counter");

static volatile uint8_t g_prev_state = 0;

static Channel channels[CHANNELS_CNT] = {
    {.state_fn = init_state},
};

static Gesture gesture;
static ambient_mode_t ambient_mode;

static void setup_clock(void);
static void setup_power_reduction(void);
static void setup_isr(void);
static void sleep_if_idle(void);
static inline void emit(channel_t idx, Event event);
static void process_gesture(uint8_t ev, bool is_ambient);
static void update_trigger_events(void);

ISR(PORTA_PORT_vect) {
    sleep_disable();
    // Clear the flags before reading the pins, so that a later edge raises the interrupt again
    // (PORTA and not VPORTA: the MPLAB simulator does not model the virtual port registers)
    uint8_t flags = PORTA.INTFLAGS;
    PORTA.INTFLAGS = flags;
    if (flags & T58B_SENSE_bm) {
        // Done here and not in the main loop, so the select is correct before going back to sleep
        update_ambient_select();
        if (is_ambient_enabled()) {
            add_event(EV_AMBILIGHT_TOGGLE_ON);
        }
    }
    if (flags & DOOR_SENSE_bm) {
        update_trigger_events();
    }
}

ISR(TCB0_INT_vect) {
    static uint8_t ticks = 0;
    TCB0.INTFLAGS = TCB_CAPT_bm;
    sleep_disable();
    if (++ticks >= TICK_ISR_HZ) {
        ticks = 0;
        add_event(EV_TICK_1S);
    }
}

int main(void) {
    cli();
    setup_clock();
    setup_power_reduction();
    setup_io();
    setup_isr();
    // Read the inputs after the interrupt flags are cleared, so that no edge is lost
    ambient_mode = settings_load();
    set_ambient_mode(ambient_mode);
    update_trigger_events();
    sei();

    while (1) {
        uint8_t ev = take_events();
        // Read after taking the events: read before, a T58B event could be taken together with a stale level
        bool is_ambient = is_ambient_enabled();
        process_gesture(ev, is_ambient);
        for (channel_t idx = CHANNEL_MAIN; idx < CHANNELS_CNT; idx++) {
            if (ev & EV_TICK_1S) {
                emit(idx, EVENT_S_TICK);
            }
            if (ev & EV_AMBILIGHT_TOGGLE_ON) {
                emit(idx, EVENT_AMBILIGHT_ON);
            }
            if (ev & EV_CLOSE_BIT(idx)) {
                emit(idx, is_ambient ? EVENT_CLOSE_WITH_AMBILIGHT_ON : EVENT_CLOSE);
            }
            if (ev & EV_OPEN_BIT(idx)) {
                emit(idx, EVENT_OPEN);
            }
            emit(idx, EVENT_NOOP);
            set_pwm_output(idx, get_gamma(channels[idx].duty));
        }
        // the tick timer stops in power-down, so stay awake until the gesture window is over
        if (channels[CHANNEL_MAIN].is_off && !gesture_active(&gesture)) {
            sleep_if_idle();
        }
        _delay_ms(3);
    }
}

static void setup_clock(void) {
    // 16MHz oscillator (OSCCFG fuse) / 16 = F_CPU of 1MHz
    _PROTECTED_WRITE(CLKCTRL.MCLKCTRLB, CLKCTRL_PDIV_16X_gc | CLKCTRL_PEN_bm);
}

static void setup_power_reduction(void) {
    // The ADC and the other unused peripherals are disabled after reset
    // Sleep Mode Select: Power-down
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
}

static void setup_isr(void) {
    // TCB0 periodic interrupt for the 1s tick. It stops in power-down.
    TCB0.CCMP = TICK_TOP;
    TCB0.CTRLB = TCB_CNTMODE_INT_gc;
    TCB0.INTCTRL = TCB_CAPT_bm;
    TCB0.CTRLA = TCB_CLKSEL_CLKDIV2_gc | TCB_ENABLE_bm;

    // Clear pending pin flags !important to do this right before reading the inputs
    PORTA.INTFLAGS = DOOR_SENSE_bm | T58B_SENSE_bm;
}

static void sleep_if_idle(void) {
    cli();
    if (has_pending_events()) {
        sei();
        return;
    }
    sleep_enable();
    sei();
    sleep_cpu();
    sleep_disable();
}

static inline void emit(channel_t idx, Event event) {
    channels[idx].state_fn(&channels[idx], event);
}

// Door cycles while T58B is active select the next ambient mode
static void process_gesture(uint8_t ev, bool is_ambient) {
    if (!is_ambient) {
        gesture_reset(&gesture);
        return;
    }
    if (ev & EV_TICK_1S) {
        gesture_tick(&gesture);
    }
    if ((ev & EV_CLOSE_BIT(CHANNEL_MAIN)) && gesture_close(&gesture)) {
        ambient_mode = (ambient_mode_t) ((ambient_mode + 1) % AMBIENT_MODES);
        set_ambient_mode(ambient_mode);
        settings_save(ambient_mode);
    }
    if (ev & EV_OPEN_BIT(CHANNEL_MAIN)) {
        gesture_open(&gesture);
    }
}

static void update_trigger_events(void) {
    uint8_t curr_state = 0;
    for (channel_t idx = CHANNEL_MAIN; idx < CHANNELS_CNT; idx++) {
        bool is_active = is_trigger_active(idx);
        curr_state |= (is_active << idx);
        bool is_changed = ((g_prev_state ^ curr_state) & (1u << idx));
        if (is_changed) {
            if (is_active) {
                add_event(EV_OPEN_BIT(idx));
                remove_event(EV_CLOSE_BIT(idx));
            } else {
                add_event(EV_CLOSE_BIT(idx));
                remove_event(EV_OPEN_BIT(idx));
            }
        }
    }
    g_prev_state = curr_state;
}
