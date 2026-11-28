#include "gesture.h"

void gesture_reset(Gesture *gesture) {
    *gesture = (Gesture) {0};
}

void gesture_open(Gesture *gesture) {
    // the first opening starts the window
    if (gesture->ticks_left == 0) {
        gesture->ticks_left = GESTURE_WINDOW_TICKS;
        gesture->cycles = 0;
    }
    gesture->opened = true;
}

bool gesture_close(Gesture *gesture) {
    // a closing without an opening in the window does not count
    if (!gesture->opened) {
        return false;
    }
    gesture->opened = false;
    if (++gesture->cycles < GESTURE_CYCLES) {
        return false;
    }
    gesture_reset(gesture);
    return true;
}

void gesture_tick(Gesture *gesture) {
    if (gesture->ticks_left != 0 && --gesture->ticks_left == 0) {
        gesture_reset(gesture);
    }
}

bool gesture_active(const Gesture *gesture) {
    return gesture->ticks_left != 0;
}
