#include "autons.h"
#include "config.h"
#include <cstdio>

//-----------------------------------------------------------A4: Lift accuracy test-----------------------------------------
// Runs the lift to each height in TEST_HEIGHTS and shows, for each one, on the brain screen
// (and the PROS terminal):
//   "20.0: end 20.4 (+0.4)  peak 21.1 (+1.1)  reached"
//   end  = where it settled 0.5 s after the move ended (+ = too high, - = too low)
//   peak = furthest it went PAST the target (overshoot), going up = highest, going down = lowest
// Start with the lift at the bottom. Change TEST_HEIGHTS to the heights your autons use.
void Autons::auton4() {
    const double TEST_HEIGHTS[] = {10, 20, 30, 15, 5, 0};  // 0 = all the way down
    const int SETTLE_MS = 500;                             // watch this long after each move

    clearLiftHistory();
    liftHistoryPaused = true;   // show only test results
    std::printf("\n--- lift test ---\n");

    for (const double requested : TEST_HEIGHTS) {
        const double target = requested < CASCADE_MIN_HEIGHT_INCHES ? CASCADE_MIN_HEIGHT_INCHES : requested;
        const bool goingUp = target > liftHeight();
        double peak = liftHeight();

        liftTo(target, 3000, false);
        // track the furthest point while it moves, and for SETTLE_MS after it stops
        std::uint32_t settleUntil = 0;
        while (liftMoving() || pros::millis() < settleUntil) {
            const double h = liftHeight();
            if (goingUp ? h > peak : h < peak) peak = h;
            if (!liftMoving() && settleUntil == 0) settleUntil = pros::millis() + SETTLE_MS;
            pros::delay(10);
        }
        const double end = liftHeight();
        const double peakPast = goingUp ? peak - target : target - peak;  // + = went past

        char line[48];
        std::snprintf(line, sizeof(line), "%.1f: end %.1f (%+.1f) peak %.1f (%+.1f) %s",
                      target, end, end - target, peak, peakPast, liftStopReason);
        addLiftHistoryLine(line);
        std::printf("%s\n", line);
        pros::delay(300);
    }

    liftHistoryPaused = false;
}
