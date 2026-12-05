#include "autons.h"
#include "config.h"   // gives access to motors, pistons, sensors
#include <cmath>
#include <cstdio>
#include <cstdlib>

Autons::Autons(lemlib::Chassis* chassis)
    : chassis(chassis) {}


// ========================================================================
// Cascade lift
// ------------------------------------------------------------------------
// Heights use the cascade distance sensor, in inches:
// height = sensor reading - CASCADE_ZERO_INCHES (config.h), LIFT_MAX = top.
//   autons.liftTo(16);                  // go to 16 inches and WAIT until there
//   autons.liftTo(24, 2000, false);     // start lifting, keep driving
//   autons.liftTo(24, 2000, true, 80);  // cap lift power at 80
//   autons.liftTo(0);                    // lower past zero, or stop at the mechanical limit
//   autons.waitUntilLiftDone();          // wait for a lift started with false
// ========================================================================

static const double LIFT_MAX       = CASCADE_MAX_HEIGHT_INCHES;
// Going UP the lift always uses full power (liftMaxSpeed): any less and it can't lift itself near
// the top (it stalled at 33" even with 60). Gravity stops it fast when the power cuts, so it
// doesn't overshoot much. If it DOES go past the target going up, raise LIFT_UP_EARLY_STOP.
static const double LIFT_UP_EARLY_STOP = 0.0;  // inches before the target to cut power going up
// Going DOWN it slows near the target but keeps at least LIFT_MIN_SPEED_DOWN power.
// 35 was too weak: the lift stopped moving before reaching its height.
// TUNE: if it still stops short going down, raise LIFT_MIN_SPEED_DOWN; if it goes past, lower it.
static const double LIFT_KP_DOWN        = 10.0;  // speed per inch left, going down
static const double LIFT_MIN_SPEED_DOWN = 70;
// liftTo(0) goes to CASCADE_MIN_HEIGHT_INCHES and slows down near it like any other down move.
// (Full power to the bottom made the winch outrun the stage and hit the slack limit at ~3.4".)
static const double LIFT_TOLERANCE = 0.5;  // "close enough" to the target going down
// Going up it never coasts past the target (lift test: peak = end), so stopping 0.5" early left
// it up to 0.5" short. Stop much closer instead. TUNE: raise if it starts going past going up.
static const double LIFT_UP_TOLERANCE = 0.15;
// Stall check: if the lift moves less than LIFT_STALL_DIST inches in LIFT_STALL_MS, it's treated
// as stuck and the move ends. Was 150ms, which ended slow moves early at the wrong height.
static const double LIFT_STALL_DIST = 0.25;
static const int    LIFT_STALL_MS   = 300;
static const std::int32_t LIFT_STALL_WINCH_CDPS = 3000;   // rotation sensor: below 30 deg/s = winch stopped
// Small lifts off the bottom (target within LIFT_SMALL_UP_ZONE of the bottom) use less power.
// The distance sensor lags a little as the stage leaves the bottom, so at full power a
// liftTo(3) went ~0.6" too high; at 70 it's within ~0.2". TUNE: raise if it can't lift a load.
static const double LIFT_SMALL_UP_ZONE  = 3.0;
static const double LIFT_SMALL_UP_SPEED = 70;


static double liftTarget = 0;
static int liftMaxSpeed = 127;
static bool liftActive = false;
static std::uint32_t liftEndTime = 0;
static bool liftTaskStarted = false;
static double liftLastHeight = 0;
static std::uint32_t liftLastMoveTime = 0;
static bool liftGoingUp = false;   // direction is picked once when liftTo() starts
// The lift task and liftTo() run at the same time. This makes them take turns, so the task
// never works with a half-set-up move. (Without it, a move that was still running could
// finish AFTER the next liftTo() started and switch the new move off - the lift then only
// moved a tiny bit unless you used waitUntilLiftDone() first.)
static pros::Mutex liftMutex;

double Autons::liftHeight() {
    return getCascadeHeight();
}


void Autons::liftTo(double height, int timeout, bool wait, int maxSpeed) {
    // clamp the target between the bottom and the top.
    // Anything below CASCADE_MIN_HEIGHT_INCHES (e.g. liftTo(0)) goes to the lowest point, 1.5".
    // First lift since startup: add however far the stage was pushed down during setup
    // (rotation sensor). Only once, until the program restarts.
    if (height > CASCADE_MIN_HEIGHT_INCHES && height > getCascadeHeight()) {
        const double pushed = takeCascadePushdown();
        if (pushed > 0.05) {
            char line[48];
            std::snprintf(line, sizeof(line), "setup push-down: +%.1f in on %.1f", pushed, height);
            addLiftHistoryLine(line);
            height += pushed;
        }
    }
    if (height < CASCADE_MIN_HEIGHT_INCHES) height = CASCADE_MIN_HEIGHT_INCHES;
    if (height > LIFT_MAX) height = LIFT_MAX;
    if (maxSpeed < 0) maxSpeed = 0;
    if (maxSpeed > 127) maxSpeed = 127;

    // start the background lift task the first time we need it
    if (!liftTaskStarted) {
        liftTaskStarted = true;
        pros::Task liftTask([] {
            while (true) {
                liftMutex.take();
                if (liftActive) {
                    const double height = getCascadeHeight();
                    const double error = liftTarget - height;

                    // remember the last time the lift actually moved
                    if (std::fabs(height - liftLastHeight) > LIFT_STALL_DIST) {
                        liftLastHeight = height;
                        liftLastMoveTime = pros::millis();
                    }
                    const std::uint32_t stillFor = pros::millis() - liftLastMoveTime;
                    // Only stuck if the winch has stopped too (rotation sensor). If the winch is
                    // still turning it's taking up slack, and the stage will start moving.
                    const std::int32_t winchCentiDegPerSec = cascadeEnc.get_velocity();
                    const bool winchTurning = winchCentiDegPerSec != PROS_ERR &&
                                              std::abs(winchCentiDegPerSec) > LIFT_STALL_WINCH_CDPS;
                    const bool stalled = stillFor > LIFT_STALL_MS && !winchTurning;

                    // done when: close enough, stuck (hard stop / too heavy), or out of time
                    // The move only ever goes ONE way. Once the lift reaches or passes the target
                    // it stops and holds; it never turns around (that caused bouncing).
                    const bool goingUp = liftGoingUp;
                    const bool targetReached = goingUp
                        ? height >= liftTarget - LIFT_UP_TOLERANCE - LIFT_UP_EARLY_STOP
                        : (liftTarget <= CASCADE_MIN_HEIGHT_INCHES
                               ? cascadeAtBottom(height)                 // bottom: distance sensor must see it there
                               : height <= liftTarget + LIFT_TOLERANCE);
                    if (targetReached || stalled || pros::millis() > liftEndTime) {
                        liftStopReason = targetReached ? "reached" : (stalled ? "stalled" : "timeout");
                        recordLiftMove(liftTarget, height, liftStopReason, cascadeBadReads);
                        stopCascade();   // holds it at this height
                        liftActive = false;
                    } else {
                        double speed = liftMaxSpeed;   // going up: full power the whole way
                        if (goingUp && liftTarget <= CASCADE_MIN_HEIGHT_INCHES + LIFT_SMALL_UP_ZONE &&
                            speed > LIFT_SMALL_UP_SPEED) {
                            speed = LIFT_SMALL_UP_SPEED;   // small lift off the bottom: don't overshoot
                        }
                        if (!goingUp) {
                            // going down: slow down near the target (but never below LIFT_MIN_SPEED_DOWN)
                            speed = LIFT_KP_DOWN * std::fabs(error);
                            if (speed > liftMaxSpeed) speed = liftMaxSpeed;
                            const double minSpeed = liftMaxSpeed < LIFT_MIN_SPEED_DOWN
                                ? liftMaxSpeed : LIFT_MIN_SPEED_DOWN;
                            if (speed < minSpeed) speed = minSpeed;
                        }
                        // negative motor power raises the lift (same as R1 in driver control)
                        moveCascade(static_cast<int>(goingUp ? -speed : speed));
                        if (cascadeDownBlocked) {   // at the bottom, or the stage stopped coming down
                            liftStopReason = cascadeAtBottom(height) ? "reached" : "stalled";
                            recordLiftMove(liftTarget, height, liftStopReason, cascadeBadReads);
                            cascadeMotors.brake();
                            liftActive = false;
                        }
                    }
                }
                liftMutex.give();
                pros::delay(10);
            }
        });
    }

    endCascadeSetup();  // the lift is being used: hold from now on
    liftMutex.take();   // set up the whole move before the lift task looks at it
    if (liftActive) {
        // the previous move hadn't finished yet: this one replaces it
        recordLiftMove(liftTarget, getCascadeHeight(), "replaced", cascadeBadReads);
    }
    liftTarget = height;
    liftMaxSpeed = maxSpeed;
    cascadeBadReads = 0;
    liftStopReason = "moving";
    liftGoingUp = height > getCascadeHeight();
    liftEndTime = pros::millis() + timeout;
    liftLastHeight = getCascadeHeight();
    liftLastMoveTime = pros::millis();   // give it LIFT_STALL_MS to start moving
    liftActive = true;
    liftMutex.give();

    if (wait) waitUntilLiftDone();
}

void Autons::stopLift() {
    liftMutex.take();
    if (liftActive) {
        liftActive = false;
        cascadeMotors.brake();
    }
    liftMutex.give();
}

bool Autons::liftMoving() {
    return liftActive;
}

void Autons::waitUntilLiftDone() {
    while (liftActive) pros::delay(10);
}


// Blocks: the drivetrain must NOT move while the toggle motor is flipping the toggle.
// Start the lift and claw BEFORE calling this so they move during the flip.
void Autons::toggle(int rotations) {
    toggle_motor.move(127);
    pros::delay(200 * rotations);
    toggle_motor.move(0);
}

bool Autons::toggle(ToggleColor color, int timeoutMs) {
    const bool wantBlue = color == blue ||
                          (color == ourColor && isBlueTeam) ||
                          (color == theirColor && !isBlueTeam);
    auto seesIt = [wantBlue] { return wantBlue ? colorSensorSeesBlue() : colorSensorSeesRed(); };

    if (seesIt()) return true;                    // already showing that color

    colorSensor.set_integration_time(20);         // new color reading every 20 ms (react fast)
    toggle_motor.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
    toggle_motor.move(TOGGLE_COLOR_SPEED);
    const std::uint32_t start = pros::millis();
    bool found = false;
    while (pros::millis() - start < static_cast<std::uint32_t>(timeoutMs)) {
        if (seesIt()) { found = true; break; }
        pros::delay(5);
    }
    toggle_motor.brake();                         // stop right there (HOLD)
    toggle_motor.move(0);
    return found;
}

void Autons::openClaw(int waitMs) {
    startOpeningClaw();
    if (waitMs > 0) pros::delay(waitMs);  // let it actually release before driving away
}

void Autons::openClawPartial(int openMs) {
    clawMutex.take();
    claw_motor.set_brake_mode(pros::E_MOTOR_BRAKE_BRAKE);   // when stopped: no holding current
    claw_motor.move(CLAW_OPEN_POWER);
    clawState = 4;                                          // partial open (the claw task stops it)
    clawStatus = "opening part way";
    clawMoveStartTime = pros::millis();
    clawPartialOpenMs = openMs;
    clawMutex.give();
    if (openMs > 0) pros::delay(openMs);
    // stop it here too, so it works even before the claw task has been started
    clawMutex.take();
    if (clawState == 4) {
        claw_motor.move(0);
        claw_motor.brake();
        clawState = 0;
        clawStatus = "part open";
    }
    clawMutex.give();
}

void Autons::closeClaw(int waitMs) {
    startClosingClaw();
    if (waitMs > 0) pros::delay(waitMs);  // let it actually grip before lifting / driving
}

void Autons::pushFor(int leftPower, int rightPower, int ms) {
    chassis->tank(leftPower, rightPower, true);
    pros::delay(ms);
    chassis->tank(0, 0, true);
}

void Autons::startClawMove(int power) {
    if (!clawTaskStarted) {
        const pros::task_t task = pros::Task::create([this] {
            while (true) {
                updateClaw();
                pros::delay(10);
            }
        }, "Claw");
        if (task == nullptr) {
            pros::lcd::print(0, "Claw task failed");
            return;
        }
        clawTaskStarted = true;
    }

    clawMutex.take();
    claw_motor.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
    claw_motor.move(power);
    clawState = power < 0 ? 1 : 3;   // negative = close
    clawStatus = power < 0 ? "closing" : "opening";
    clawMoveStartTime = pros::millis();
    clawStillSince = 0;
    clawMutex.give();
}

void Autons::startOpeningClaw() {
    startClawMove(CLAW_OPEN_POWER);
}

void Autons::startClosingClaw() {
    startClawMove(-CLAW_CLOSE_POWER);
}

void Autons::updateClaw() {
    clawMutex.take();
    if (clawState == 4 && pros::millis() - clawMoveStartTime >= static_cast<std::uint32_t>(clawPartialOpenMs)) {
        claw_motor.move(0);                 // stop part way, no holding power (BRAKE mode)
        claw_motor.brake();
        clawState = 0;
        clawStatus = "part open";
    }
    if (clawState == 1 || clawState == 3) {
        const std::uint32_t now = pros::millis();
        const double rpm = claw_motor.get_actual_velocity();
        const bool still = rpm != PROS_ERR_F && std::fabs(rpm) < CLAW_STOPPED_RPM;
        // ignore the first 150 ms: the motor is still speeding up
        if (still && now - clawMoveStartTime > 150) {
            if (clawStillSince == 0) clawStillSince = now;
        } else {
            clawStillSince = 0;
        }
        const bool stopped = clawStillSince != 0 && now - clawStillSince >= static_cast<std::uint32_t>(CLAW_STOPPED_MS);
        const bool tooLong = now - clawMoveStartTime >= static_cast<std::uint32_t>(CLAW_MAX_MOVE_MS);
        if (stopped || tooLong) {
            if (clawState == 1) {
                claw_motor.move(-CLAW_HOLD_POWER);   // closed: keep a gentle squeeze
                clawState = 2;
                clawStatus = "holding";
            } else {
                // open: keep it open with a small push (CLAW_OPEN_HOLD_POWER).
                // HOLD mode pulled ~1.2 A fighting the open stop; with no push at all the
                // claw sagged and wasn't open wide enough.
                claw_motor.move(CLAW_OPEN_HOLD_POWER);
                clawState = 0;
                clawStatus = "open";
            }
        }
    }
    clawMutex.give();
}

// ========================================================================
// Shared right-side opening
// ------------------------------------------------------------------------
// auton2 and skillsAuton both start with exactly this. Fix/tune it HERE and
// both routines get the change.
// ========================================================================
void Autons::rightSideOpening() {
    closeClaw(0); // close claw on the preload; it keeps closing while the robot starts moving

    chassis->setPose(-61.648, -0.646, 90);
    liftTo(5.8, 2000, false);
    toggle(2);
    
    chassis->moveToPoint(-45, -8.6, 1000, {.maxSpeed = 100, .minSpeed = 80, .earlyExitRange = 5}, true);
    chassis->moveToPoint(-47.5, -18.193, 1000, {.maxSpeed = 100, .minSpeed = 50}, false);

    pushFor(80, 80, 500);  // square up on the goal

    liftTo(0);
    openClaw(0);

    chassis->setPose(-47, -18.6, chassis->getPose().theta);
    
    chassis->moveToPoint(-47, -5, 900, { .forwards = false, .maxSpeed = 100, .minSpeed = 80}, true);
    
    // fast approach, then exit 20" out and finish slowly
    // (earlyExitRange does nothing without minSpeed, so before this the move just ran out its 500ms timeout)
    chassis->moveToPoint(-28.478, -20.31, 1000, {.minSpeed = 50, .earlyExitRange = 20}, true);
    chassis->moveToPoint(-27, -21, 1000, {.maxSpeed = 60}, false);

    closeClaw(0);

    chassis->moveToPoint(-25, -25, 1000, {.maxSpeed = 127, .minSpeed = 80, .earlyExitRange = 1}, true);
    liftTo(11.2);
    chassis->moveToPoint(-41.2, -23.8, 2000, {.minSpeed = 80}, false);
    
    waitUntilLiftDone();
    // swing into the goal while the lift comes down. Before, the swing ran for however long
    // the lift took and was never stopped. TUNE the 300ms on the robot.
    liftTo(6.9, 2000, false);
    pushFor(10, 120, 300);
    waitUntilLiftDone();
    openClaw(0);

    chassis->setPose(-41, -23, chassis->getPose().theta);



    chassis->moveToPoint(-20, -24, 1500, {.forwards = false, .maxSpeed = 100}, true); 
    liftTo(0, 2000, false); // timeout was 5000
    chassis->moveToPoint(-35, -35, 1000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 5}, true);
    chassis->moveToPoint(-43.5, -43.5, 2000, {.maxSpeed = 50}, false);
 
    closeClaw();

    // lift while turning instead of standing still, but make sure it's up before driving in
    liftTo(18, 2000, false);
    chassis->turnToPoint(-47.183, -23, 1000, {}, false);
    waitUntilLiftDone();
    chassis->moveToPoint(-47.183, -23, 1000, {.maxSpeed = 60, .minSpeed = 50}, false);
    liftTo(13.7, 2000, false);
    pushFor(50, 50, 300);
    waitUntilLiftDone();
    openClaw(0);
    pushFor(-127, -127, 100);
}

// ========================================================================
// Position reset from the distance sensors
// ------------------------------------------------------------------------
// The sensor measures how far it is from a wall. We know where the walls are
// (FIELD_WALL), where the sensor is on the robot (the *_MOUNT values in config.h)
// and which way the robot faces (IMU), so we can work out the robot's X or Y.
//
//   chassis->moveToPoint(...);   // stop somewhere a sensor faces a wall
//   distanceReset();             // fixes X and/or Y
// ========================================================================

static const double DR_MAX_ANGLE_OFF   = 20.0;  // skip if the sensor isn't within 20 deg of facing a wall
static const double DR_MAX_RANGE       = 80.0;  // inches; past this the reading is too noisy
static const double DR_MAX_CORRECTION  = 8.0;   // skip if it would move the pose more than this (seeing a robot/goal, not the wall)
static const int    DR_MIN_CONFIDENCE  = 30;    // 0-63
static const int    DR_CONFIDENCE_FROM_MM = 400; // only check confidence for readings farther than this (~16")

static double degToRad(double d) { return d * M_PI / 180.0; }

// Works out the new X or Y from one sensor. Returns false if it can't be trusted.
static bool distanceFix(pros::Distance& sensor, const DistanceSensorMount& mount,
                        const lemlib::Pose& pose, bool& fixesX, double& value,
                        const char*& why, double& reading) {
    why = "";
    reading = 0;
    // average a few readings
    double sum = 0;
    int count = 0;
    for (int i = 0; i < 3; ++i) {
        const std::int32_t mm = sensor.get();
        const std::int32_t conf = sensor.get_confidence();
        // The sensor's confidence is often low for close readings even when they're accurate,
        // so only check it past DR_CONFIDENCE_FROM_MM (it used to reject ~8" walls as "noread").
        const bool valid = mm != PROS_ERR && mm > 0 && mm < 9999 &&
                           (mm < DR_CONFIDENCE_FROM_MM || conf == PROS_ERR || conf >= DR_MIN_CONFIDENCE);
        if (valid) { sum += mm / 25.4; ++count; }
        pros::delay(15);
    }
    if (count == 0) { why = "noread"; return false; }
    reading = sum / count;
    if (reading > DR_MAX_RANGE) { why = "far"; return false; }

    // LemLib heading: 0 = +Y, 90 = +X (clockwise)
    const double h = degToRad(pose.theta);
    // sensor position relative to the tracking center, in field directions
    const double offX = mount.right * std::cos(h) + mount.forward * std::sin(h);
    const double offY = -mount.right * std::sin(h) + mount.forward * std::cos(h);
    // direction the beam points on the field
    const double a = degToRad(pose.theta + mount.angle);
    const double dirX = std::sin(a);
    const double dirY = std::cos(a);

    const double minCos = std::cos(degToRad(DR_MAX_ANGLE_OFF));
    if (std::fabs(dirX) >= minCos) {
        // facing the +X or -X wall
        const double wall = dirX > 0 ? FIELD_WALL : -FIELD_WALL;
        value = wall - reading * dirX - offX;
        fixesX = true;
        if (std::fabs(value - pose.x) > DR_MAX_CORRECTION) { why = "jump"; return false; }
        return true;
    }
    if (std::fabs(dirY) >= minCos) {
        // facing the +Y or -Y wall
        const double wall = dirY > 0 ? FIELD_WALL : -FIELD_WALL;
        value = wall - reading * dirY - offY;
        fixesX = false;
        if (std::fabs(value - pose.y) > DR_MAX_CORRECTION) { why = "jump"; return false; }
        return true;
    }
    why = "angle";
    return false;  // pointing at a corner / at an angle
}

// Describes one sensor's result for the reset log, e.g. "X -46.2 (+0.8)" or "jump 9.1".
static void describeFix(char* out, std::size_t size, bool used, bool ok, bool fixesX, double value,
                        double before, const char* why, double reading) {
    if (!used) {
        std::snprintf(out, size, "off");
    } else if (ok) {
        std::snprintf(out, size, "%s %.1f (%+.1f)", fixesX ? "X" : "Y", value, value - before);
    } else if (why[0] == 'j') {
        std::snprintf(out, size, "jump %.1f", value - before);
    } else {
        std::snprintf(out, size, "%s", why);
    }
    (void)reading;
}

int Autons::distanceReset(bool useLeft, bool useBack) {
    static int resetNumber = 0;
    ++resetNumber;
    const lemlib::Pose start = chassis->getPose();
    lemlib::Pose pose = start;
    int used = 0;

    bool leftX = false, backX = false;
    double leftValue = 0, backValue = 0, leftReading = 0, backReading = 0;
    const char* leftWhy = "";
    const char* backWhy = "";
    bool leftOk = false, backOk = false;

    if (useLeft) {
        leftOk = distanceFix(left_distance, LEFT_DISTANCE_MOUNT, pose, leftX, leftValue, leftWhy, leftReading);
        if (leftOk) { (leftX ? pose.x : pose.y) = leftValue; ++used; }
    }
    if (useBack) {
        backOk = distanceFix(back_distance, BACK_DISTANCE_MOUNT, pose, backX, backValue, backWhy, backReading);
        if (backOk) { (backX ? pose.x : pose.y) = backValue; ++used; }
    }
    if (used > 0) chassis->setPose(pose.x, pose.y, pose.theta);

    // log it (screen + terminal)
    char leftText[20], backText[20], line[48];
    describeFix(leftText, sizeof(leftText), useLeft, leftOk, leftX, leftValue,
                leftX ? start.x : start.y, leftWhy, leftReading);
    describeFix(backText, sizeof(backText), useBack, backOk, backX, backValue,
                backX ? start.x : start.y, backWhy, backReading);
    std::snprintf(line, sizeof(line), "#%d L %s  B %s", resetNumber, leftText, backText);
    addResetLogLine(line);
    std::printf("reset #%d at (%.1f, %.1f, %.0f deg): L %s (read %.1f in)  B %s (read %.1f in)\n",
                resetNumber, start.x, start.y, start.theta, leftText, leftReading, backText, backReading);
    return used;
}
