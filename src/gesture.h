#ifndef FBC_GESTURE_H
#define FBC_GESTURE_H

#include <stdbool.h>
#include <stdint.h>

// number of door cycles (open, then close) which complete the gesture
#define GESTURE_CYCLES 5
// The window is counted in 1s ticks of a free running timer, so it lasts 6..7s from the first opening
#define GESTURE_WINDOW_TICKS 7

typedef struct {
    uint8_t ticks_left; // 0 = no window
    uint8_t cycles;
    bool opened;
} Gesture;

void gesture_reset(Gesture *gesture);
void gesture_open(Gesture *gesture);
// returns true when the gesture is complete
bool gesture_close(Gesture *gesture);
void gesture_tick(Gesture *gesture);
// true while the window is open, the tick timer has to keep running then
bool gesture_active(const Gesture *gesture);

#endif //FBC_GESTURE_H
