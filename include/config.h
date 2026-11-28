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
constexpr double CASCADE_MIN_HEIGHT_INCHES = 1.5;  // lowest the lift can go; liftTo(0) goes here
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
extern bool cascadeSensorBlocked;   // true while the sensor is ignored because it jumped (sees the goal)

// ---- Winch limits: stop the string from unravelling ----
// The distance sensor rides on the stage, so if the stage gets stuck the sensor can't tell
// that the winch is still letting out string. These limits use the winch motors' own encoders.
// Winch position = degrees the winch has turned UP from the bottom. It's set to 0 ONCE, the first
// time the lift is resting at the bottom (CASCADE_MIN_HEIGHT_INCHES) - normally right at startup,
// so START THE PROGRAM WITH THE LIFT DOWN. It's never re-zeroed after that.
// The limits are off until that has happened.
//
// HARD CODE THESE:
//   1. In driver control, press X, lower the lift fully, then raise it to the top with R1.
//   2. Read "winch: ___" on the brain screen. Put that number in CASCADE_WINCH_TOP_DEG.
//   If "winch" goes NEGATIVE while lifting, set CASCADE_WINCH_SIGN to -1 first.
constexpr double CASCADE_WINCH_TOP_DEG   = 0;   // TUNE: winch degrees bottom -> top. 0 = no top limit yet
constexpr double CASCADE_WINCH_SLACK_DEG = 60;  // TUNE: how far past the zero it may unwind (zero is set a
                                                // little above the very bottom, so keep some room)
constexpr double CASCADE_WINCH_SIGN      = 1;   // flip to -1 if "winch" counts the wrong way
extern bool cascadeWinchZeroed;     // true once the winch has been zeroed at the bottom
extern bool cascadeAtWinchLimit;    // true while moveCascade() is refusing to move
double getWinchDegrees();           // degrees up from the bottom
// Use this instead of cascadeMotors.move(). Negative = up, positive = down (same as before).
// Refuses to unwind past the bottom (+ slack) or wind past the top.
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