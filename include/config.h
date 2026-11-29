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
// tracking wheels
extern lemlib::TrackingWheel vertical;

// extra motors
extern pros::Motor intake_motor;
extern pros::Motor toggle_motor;
extern pros::Motor claw_motor;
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
// lift debugging (shown on the brain screen)
extern std::int32_t cascadeRawMm;   // last raw distance sensor reading, in mm
extern int cascadeBadReads;         // bad sensor readings since the last liftTo()
extern const char* liftStopReason;  // why the last liftTo() ended
// last few lift moves, newest first, e.g. "14.0 -> 10.2  stalled  bad 0" (shown on the brain screen)
constexpr int LIFT_HISTORY_SIZE = 6;
extern char liftHistory[LIFT_HISTORY_SIZE][48];
void recordLiftMove(double target, double endHeight, const char* reason, int badReads);
void addLiftHistoryLine(const char* text);   // put any text line at the top of the history
void clearLiftHistory();
extern bool liftHistoryPaused;               // true = recordLiftMove() adds nothing (lift test)

// ---- Slack guard: stop the winch letting out string the stage isn't using ----
// If the stage stops (at the bottom, or stuck after scoring) but the winch keeps lowering, the
// string just goes slack. This counts how far the winch has unwound SINCE THE STAGE LAST MOVED
// (motor encoder degrees) and refuses to go further than CASCADE_MAX_SLACK_DEG. No zero point,
// so nothing can drift. Any upward command resets the count.
// It has to be bigger than what the winch turns between two distance sensor readings while the
// stage IS moving: going down at full power the winch turns ~3600 deg/s and the sensor only
// updates every few hundredths of a second, so 90 tripped randomly on the way down.
// TUNE: watch "slack:" on the screen while lowering normally - the limit must stay above the
// biggest number you see. If it still trips on the way down, raise it; if there's too much
// slack when the stage is stuck, lower it.
constexpr double CASCADE_MAX_SLACK_DEG = 300;
extern bool cascadeSlackLimited;   // true while the guard is refusing to lower
extern double cascadeSlackDeg;     // current slack, motor degrees (shown on the screen)
extern double cascadeSlackMaxDeg;  // biggest slack since the lift last went up (for tuning)
// Use instead of cascadeMotors.move(). Positive = down, negative = up (same as before).
void moveCascade(int power);



// drivetrain + chassis
extern lemlib::Drivetrain drivetrain;
extern lemlib::ControllerSettings linearController;
extern lemlib::ControllerSettings angularController;
extern lemlib::OdomSensors sensors;
extern lemlib::ExpoDriveCurve throttleCurve;
extern lemlib::ExpoDriveCurve steerCurve;
extern lemlib::Chassis chassis;
extern bool driverControlEnabled;