#pragma once
#include "pros/apix.h"
#include "lemlib/api.hpp"

// controller
extern pros::Controller controller;

// motor groups
extern pros::MotorGroup leftMotors;
extern pros::MotorGroup rightMotors;

// sensors
extern pros::Imu imu;
extern pros::Rotation verticalEnc;
extern pros::Optical colorSensor;
// Does the color sensor see red / blue right now? (close enough and clearly that color)
bool colorSensorSeesRed();
bool colorSensorSeesBlue();
constexpr int TOGGLE_COLOR_SPEED = 70;   // 0-127: toggle speed when looking for a color.
                                         // TUNE: lower if it stops past the color, raise if too slow
extern double cascadeVal;
extern bool isBlueTeam;
extern pros::Distance left_distance;
extern pros::Distance back_distance;

// ---- Distance-sensor position reset (see Autons::distanceReset) ----
// Where each sensor is on the robot, measured from the TRACKING CENTER (middle of the
// drivetrain) to the FRONT FACE of the sensor, in inches:
//   right   = + if the sensor is right of center, - if left
//   forward = + if the sensor is in front of center, - if behind
// TUNE these by measuring on the robot.
struct DistanceSensorMount {
    double right;
    double forward;
    double angle;   // which way it points, relative to the robot's front: 0 front, 90 right, 180 back, -90 left
};
constexpr DistanceSensorMount LEFT_DISTANCE_MOUNT = { -4.75,  0.0, -90 };  // TUNE
constexpr DistanceSensorMount BACK_DISTANCE_MOUNT = {  -3.4, -2.0, 180 };  // TUNE
// Distance from the field center to the INSIDE face of each wall, in inches.
// TUNE: a VEX field is about 140.4" inside, so 70.2. Measure yours if resets are off by a constant amount.
constexpr double FIELD_WALL = 70.2;
extern pros::Distance cascadeDistance;
extern pros::Rotation cascadeEnc;   // rotation sensor on the cascade winch (port 3)
// tracking wheels
extern lemlib::TrackingWheel vertical;

// extra motors
extern pros::Motor toggle_motor;
extern pros::Motor claw_motor;

// ---- Claw strength / heat (5.5 W motor) ----
// Close at full power only until the claw stops moving (closed on the object), then keep
// squeezing gently at CLAW_HOLD_POWER. Straining at full power is what heats the motor, and
// a hot V5 motor cuts its own power, so the claw got weaker later in a run.
// TUNE: raise CLAW_HOLD_POWER if objects slip out; lower it if the motor still gets hot.
constexpr int    CLAW_CLOSE_POWER   = 127;
constexpr int    CLAW_HOLD_POWER    = 30;    // 0-127
constexpr int    CLAW_OPEN_POWER    = 127;
constexpr int    CLAW_OPEN_HOLD_POWER = 12;  // 0-127: small push that keeps it open. TUNE: raise if
                                             // it doesn't stay open wide enough, lower to use less
constexpr double CLAW_STOPPED_RPM   = 15;    // slower than this = claw has stopped moving
constexpr int    CLAW_STOPPED_MS    = 100;   // ...for this long
constexpr int    CLAW_MAX_MOVE_MS   = 1500;  // give up driving hard after this, either way
extern const char* clawStatus;       // "closing" / "holding" / "opening" / "open" (screen)
extern pros::MotorGroup cascadeMotors;

// pistons
extern pros::adi::DigitalOut clawLift; // piston that moves the claw up/down

constexpr double CASCADE_MAX_HEIGHT_INCHES = 36.0; // measured top of the lift
constexpr double CASCADE_MIN_HEIGHT_INCHES = 2.1;  // lowest the lift can go; liftTo(0) goes here
// Lift height = sensor reading (inches) - CASCADE_ZERO_INCHES. It's a fixed number, so the lift
// is never re-zeroed at startup or with X. With 0, the height is just the sensor reading.
// To make the bottom read 0: lower the lift fully, read "raw: ___ mm" on the brain screen,
// and put that number / 25.4 here.
constexpr double CASCADE_ZERO_INCHES = 0.0;
double getCascadeHeight();

// ---- Cascade height: rotation sensor + distance sensor together ----
// Rotation sensor (fast, smooth, can't see the goal) gives the height:
//     height = CASCADE_INCHES_PER_DEG * winch degrees + offset
// The distance sensor keeps the offset right: it slowly pulls it toward its own reading, but
// only when the lift is nearly still (no sensor lag) and the two agree within
// CASCADE_FUSE_GATE_INCHES (so the sensor seeing the goal is ignored). At the bottom, with the
// lift still, the offset is snapped to the distance sensor.
//
// HARD CODE CASCADE_INCHES_PER_DEG: leave it 0, run auton4 (it measures it and shows
// "k = ..." on the brain screen), put that number here. While it's 0 the height comes from
// the distance sensor only, like before.
constexpr double CASCADE_INCHES_PER_DEG   = -0.011325;     // TUNE: from auton4
constexpr double CASCADE_FUSE_GATE_INCHES = 1.5;   // sensors closer than this = agree
constexpr double CASCADE_FUSE_GAIN        = 0.1;   // how fast the distance sensor corrects (0-1, per reading)
constexpr double CASCADE_FUSE_MAX_SPEED   = 4.0;   // in/s: only correct when the lift is slower than this
double getCascadeDistanceHeight();   // distance sensor alone (last good value if no reading)
extern double cascadeEncHeight;      // rotation-sensor height (shown on the screen)
extern double cascadeDistHeight;     // distance-sensor height (shown on the screen)
extern bool   cascadeSensorsAgree;   // false while the distance sensor disagrees (e.g. sees the goal)
// lift debugging (shown on the brain screen)
extern std::int32_t cascadeRawMm;   // last raw distance sensor reading, in mm
extern int cascadeBadReads;         // bad sensor readings since the last liftTo()
extern const char* liftStopReason;  // why the last liftTo() ended
// last few lift moves, newest first, e.g. "14.0 -> 10.2  stalled  bad 0" (shown on the brain screen)
constexpr int LIFT_HISTORY_SIZE = 6;
extern char liftHistory[LIFT_HISTORY_SIZE][48];
void recordLiftMove(double target, double endHeight, const char* reason, int badReads);

// ---- Lowering guard (distance sensor only): keeps the winch from unravelling the string ----
// Use moveCascade() instead of cascadeMotors.move(). Positive = down, negative = up.
// It refuses to lower when:
//   - the sensor says the lift is at the bottom (<= CASCADE_MIN_HEIGHT_INCHES + 0.3), or
//   - it's lowering but the stage hasn't come down 0.25" in CASCADE_DOWN_STOP_MS (stuck, or a
//     bottom that reads a bit higher than the min).
// Going up always works.
constexpr int CASCADE_DOWN_STOP_MS = 250;   // TUNE: raise if it stops while still coming down slowly
extern bool cascadeDownBlocked;             // true while moveCascade() is refusing to lower
// How far below the bottom the ROTATION SENSOR height may read before lowering is stopped
// anyway. Normally lowering stops when the DISTANCE sensor sees the stage at the bottom (so
// rotation-sensor drift can't stop it early); this only matters if the stage is stuck.
constexpr double CASCADE_BOTTOM_EXTRA_INCHES = 2.0;
// Stage at the bottom: the distance sensor sees it there, or the rotation sensor height is
// CASCADE_BOTTOM_EXTRA_INCHES past the bottom (stage stuck, don't unravel the string).
bool cascadeAtBottom(double height);
void moveCascade(int power);

// ---- Lift at rest ----
// Setup mode: from program start the lift COASTS so you can push the stage down by hand (size
// limit). The first time the lift is used (auton start, any liftTo, R1/R2/UP in driver) it
// switches to HOLD for good, like before.
// stopCascade(): stop the lift (coast in setup mode, otherwise hold where it is).
extern bool cascadeSetupMode;
void endCascadeSetup();
void stopCascade();

// ---- Push-down compensation ----
// At program start the winch's rotation sensor position is remembered. However far you push
// the stage down during setup (measured by the ROTATION sensor, in inches) is added ONCE to the
// first liftTo() that lifts. Not again until the program restarts. Using the lift by hand
// first (R1 / R2 / UP in driver control) cancels it.
constexpr double CASCADE_PUSHDOWN_MAX_INCHES = 8.0;   // never add more than this
// Only add it if the DISTANCE sensor shows the stage at its normal bottom when that first lift
// starts (otherwise nothing is added, and it won't be added later either).
constexpr double CASCADE_PUSHDOWN_DIST_MIN = 1.9;
constexpr double CASCADE_PUSHDOWN_DIST_MAX = 2.1;
void recordCascadeSetupStart();      // call once at program start (initialize)
double cascadePushdownInches();      // how far it's pushed down right now (rotation sensor)
double takeCascadePushdown();        // the push-down to add, ONCE (0 afterwards)
void cancelCascadePushdown();        // manual lift use: don't add it
void addLiftHistoryLine(const char* text);   // put any text line at the top of the history
void clearLiftHistory();
extern bool liftHistoryPaused;               // true = recordLiftMove() adds nothing (lift test)

// ---- Distance reset log (brain screen + PROS terminal) ----
// One line per distanceReset(), newest on top, e.g.
//   "#3 L X -46.2 (+0.8)  B Y -60.1 (-0.3)"   = new value (how much it changed)
//   "#4 L jump 9.1  B off"                    = left skipped (would move 9.1"), back not used
// Skip reasons: noread (no valid reading), far (>80"), angle (not facing a wall), jump (> 8" change)
// The log area shows either this or the lift history:
constexpr bool SCREEN_SHOW_RESETS = true;    // false = show the lift history instead
constexpr int  RESET_LOG_SIZE = 6;
extern char resetLog[RESET_LOG_SIZE][48];
void addResetLogLine(const char* text);




// drivetrain + chassis
extern lemlib::Drivetrain drivetrain;
extern lemlib::ControllerSettings linearController;
extern lemlib::ControllerSettings angularController;
extern lemlib::OdomSensors sensors;
extern lemlib::ExpoDriveCurve throttleCurve;
extern lemlib::ExpoDriveCurve steerCurve;
// lemlib::Chassis that lets us change its acceleration limits (slew) while running
class SwayChassis : public lemlib::Chassis {
    public:
        using lemlib::Chassis::Chassis;
        void setSlew(float linear, float angular) {
            lateralSettings.slew = linear;
            angularSettings.slew = angular;
        }
};
extern SwayChassis chassis;

// ---- Less sway with the lift up ----
// With the lift high the robot is top-heavy, so hard starts / stops / turns make it rock.
// Below SWAY_LOW_INCHES nothing changes. Between LOW and HIGH the limits blend in, and at
// SWAY_HIGH_INCHES and above they're at the "HIGH" values.
// Autons: LemLib's acceleration limit (slew, power change per 10 ms; 0 = no limit).
// Driver: joystick changes are rate-limited and top speed is scaled down.
// TUNE: if it still rocks, lower the *_HIGH slews / DRIVE_ACCEL_HIGH; if it's too sluggish, raise them.
constexpr double SWAY_LOW_INCHES        = 8.0;
constexpr double SWAY_HIGH_INCHES       = 28.0;
constexpr float  SWAY_LINEAR_SLEW_LOW   = 20;    // = linearController's slew in config.cpp
constexpr float  SWAY_LINEAR_SLEW_HIGH  = 5;
constexpr float  SWAY_ANGULAR_SLEW_LOW  = 0;     // = angularController's slew (0 = off)
constexpr float  SWAY_ANGULAR_SLEW_HIGH = 6;
constexpr double DRIVE_ACCEL_HIGH       = 350;   // driver: max stick change per second, lift high
constexpr double DRIVE_MAX_HIGH         = 0.8;   // driver: top forward speed (fraction), lift high
constexpr double TURN_MAX_HIGH          = 0.65;  // driver: top turn speed (fraction), lift high
double swayAmount();        // 0 = lift low ... 1 = lift high
void startSwayLimiter();    // call once in initialize(); adjusts the auton slews 20x/s
extern bool driverControlEnabled;