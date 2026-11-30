#include "autons.h"
#include "config.h"
#include <cstdio>
#include <cmath>
#include <vector>

// ---- Measure CASCADE_INCHES_PER_DEG ----
// Raises the lift at steady power and records (rotation sensor degrees, distance sensor height)
// pairs, then fits a straight line: height = k * degrees + b. Shows k on the brain screen.
static void measureInchesPerDegree(Autons& autons) {
    clearLiftHistory();
    liftHistoryPaused = true;
    addLiftHistoryLine("Measuring inches per degree...");
    autons.liftTo(0, 3000);
    pros::delay(500);

    std::vector<double> degs, heights;
    const std::uint32_t start = pros::millis();
    cascadeMotors.move(-100);   // up (negative = up)
    while (pros::millis() - start < 4000) {
        const double h = getCascadeDistanceHeight();
        const std::int32_t centiDeg = cascadeEnc.get_position();
        const bool goodDistance = cascadeRawMm != PROS_ERR && cascadeRawMm > 0 && cascadeRawMm < 9999;
        // skip the bottom inch and a half: the winch is still taking up slack there
        if (centiDeg != PROS_ERR && goodDistance && h > CASCADE_MIN_HEIGHT_INCHES + 1.5) {
            degs.push_back(centiDeg / 100.0);
            heights.push_back(h);
        }
        if (h >= CASCADE_MAX_HEIGHT_INCHES - 6) break;   // stop well before the top
        pros::delay(20);
    }
    cascadeMotors.brake();

    const int n = static_cast<int>(degs.size());
    char line[48];
    if (n < 20) {
        std::snprintf(line, sizeof(line), "Not enough data (%d). Check port 3", n);
        addLiftHistoryLine(line);
        std::printf("%s\n", line);
    } else {
        // least squares line fit
        double sx = 0, sy = 0, sxx = 0, sxy = 0;
        for (int i = 0; i < n; ++i) {
            sx += degs[i]; sy += heights[i]; sxx += degs[i] * degs[i]; sxy += degs[i] * heights[i];
        }
        const double k = (n * sxy - sx * sy) / (n * sxx - sx * sx);
        const double b = (sy - k * sx) / n;
        double maxErr = 0;
        for (int i = 0; i < n; ++i) maxErr = std::fmax(maxErr, std::fabs(heights[i] - (k * degs[i] + b)));

        std::snprintf(line, sizeof(line), "k = %.6f in/deg", k);
        addLiftHistoryLine(line);
        std::printf("%s\n", line);
        std::snprintf(line, sizeof(line), "fit: %d points, max error %.2f in", n, maxErr);
        addLiftHistoryLine(line);
        std::printf("%s\n", line);
        addLiftHistoryLine("Put k in CASCADE_INCHES_PER_DEG");
    }

    autons.liftTo(0, 3000);
    liftHistoryPaused = false;
}

//-----------------------------------------------------------A4: Lift accuracy test-----------------------------------------
// Runs the lift to each height in TEST_HEIGHTS and shows, for each one, on the brain screen
// (and the PROS terminal):
//   "20.0: end 20.4 (+0.4)  peak 21.1 (+1.1)  reached"
//   end  = where it settled 0.5 s after the move ended (+ = too high, - = too low)
//   peak = furthest it went PAST the target (overshoot), going up = highest, going down = lowest
// Start with the lift at the bottom. Change TEST_HEIGHTS to the heights your autons use.
void Autons::auton4() {
    // Not calibrated yet: measure CASCADE_INCHES_PER_DEG instead of running the test.
    if (CASCADE_INCHES_PER_DEG == 0) {
        measureInchesPerDegree(*this);
        return;
    }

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
