#include "config.h"
#include <cmath>

// controller
pros::Controller controller(pros::E_CONTROLLER_MASTER);

// motor groups
// Real front = the end the robot drives toward when you push the stick forward. These are the old right ports (reversed)
// on the left and the old left ports (reversed) on the right, so LemLib's "forward"
// is the real front and the tracking wheel (port 2, positive) agrees with the motors.
pros::MotorGroup leftMotors({-10, 6}, pros::MotorGearset::blue);
pros::MotorGroup rightMotors({-5, 1}, pros::MotorGearset::blue);
pros::Distance left_distance(9);
pros::Distance back_distance(18);
pros::Distance cascadeDistance(17);
// sensors
pros::Imu imu(7);
pros::Rotation verticalEnc(2); // keep POSITIVE
pros::Optical colorSensor(20);
double cascadeVal = 0.0;
bool isBlueTeam = true;
std::int32_t cascadeRawMm = 0;
int cascadeBadReads = 0;
const char* liftStopReason = "-";
bool cascadeSensorBlocked = false;
bool cascadeWinchZeroed = false;
bool cascadeAtWinchLimit = false;
static bool liftWasAtBottom = false;   // for zeroing the winch when the lift ARRIVES at the bottom

// ---- Jump filter for the cascade distance sensor ----
// When the robot lines up with a goal, the sensor can see the goal instead of the lift and
// the reading jumps 6-7" in ONE reading. The lift can't really do that: even when it gets stuck
// and then falls, it moves at most ~2-2.5" between readings, so a fall shows up as several
// smaller steps and is always trusted. Only a single step bigger than SENSOR_JUMP_INCHES is
// treated as "seeing something else"; the last good height is kept until the reading comes
// back (another big jump, or back near the last good value).
static const double        SENSOR_JUMP_INCHES     = 4.5;   // TUNE: must stay above a real fall step, below the goal jump
static const std::uint32_t SENSOR_BLOCKED_MAX_MS  = 3000;  // safety: trust the sensor again after this long
static double        lastRawInches      = -1;  // previous reading (good or not)
static double        lastTrustedInches  = -1;  // last reading we believed
static std::uint32_t blockedSince       = 0;

double getCascadeHeight() {
    const std::int32_t readingMm = cascadeDistance.get();
    cascadeRawMm = readingMm;
    if (readingMm == PROS_ERR || readingMm <= 0 || readingMm >= 9999) {
        ++cascadeBadReads;   // sensor can't see the lift: reuse the last good height
        return cascadeVal;
    }

    const double readingInches = static_cast<double>(readingMm) / 25.4;

    // jump filter (see SENSOR_JUMP_INCHES above)
    if (lastRawInches < 0) {
        lastRawInches = readingInches;
        lastTrustedInches = readingInches;
    }
    const bool bigJump = std::fabs(readingInches - lastRawInches) > SENSOR_JUMP_INCHES;
    lastRawInches = readingInches;
    if (!cascadeSensorBlocked) {
        if (bigJump) {
            cascadeSensorBlocked = true;   // probably seeing the goal: keep the last good height
            blockedSince = pros::millis();
            return cascadeVal;
        }
    } else {
        const bool backNearTrusted = std::fabs(readingInches - lastTrustedInches) <= SENSOR_JUMP_INCHES;
        const bool blockedTooLong  = pros::millis() - blockedSince > SENSOR_BLOCKED_MAX_MS;
        if (bigJump || backNearTrusted || blockedTooLong) {
            cascadeSensorBlocked = false;  // goal is out of view again
        } else {
            return cascadeVal;
        }
    }
    lastTrustedInches = readingInches;

    double height = std::fabs(readingInches - CASCADE_ZERO_INCHES);
    if (height < 0.0) height = 0.0;
    if (height > CASCADE_MAX_HEIGHT_INCHES) height = CASCADE_MAX_HEIGHT_INCHES;
    // keep the value shown on the screen fresh. Before, only driver control updated it,
    // so during an auton the screen stayed stuck at 0.
    cascadeVal = height;

    // Zero the winch when the lift ARRIVES at the bottom. Only on arrival, not while it sits
    // there: otherwise holding "down" at the bottom would keep moving the zero and the
    // unwind limit would never trigger.
    if (height <= CASCADE_MIN_HEIGHT_INCHES + 0.3) {
        if (!liftWasAtBottom) {
            cascadeMotors.tare_position_all();
            cascadeWinchZeroed = true;
        }
        liftWasAtBottom = true;
    } else if (height > CASCADE_MIN_HEIGHT_INCHES + 1.0) {
        liftWasAtBottom = false;   // clearly left the bottom (1" so sensor noise doesn't count)
    }
    return height;
}

double getWinchDegrees() {
    const double pos = cascadeMotors.get_position();
    if (pos == PROS_ERR_F) return 0;
    // positive motor power lowers the lift, so "up" is the negative direction
    return -CASCADE_WINCH_SIGN * pos;
}

void moveCascade(int power) {
    bool limited = false;
    if (cascadeWinchZeroed && cascadeMotors.get_position() != PROS_ERR_F) {
        const double up = getWinchDegrees();
        if (power > 0 && up <= -CASCADE_WINCH_SLACK_DEG) limited = true;   // would unravel the string
        if (power < 0 && CASCADE_WINCH_TOP_DEG > 0 && up >= CASCADE_WINCH_TOP_DEG) limited = true; // past the top
    }
    cascadeAtWinchLimit = limited;
    if (limited) {
        cascadeMotors.brake();
        return;
    }
    cascadeMotors.move(power);
}


// tracking wheels
lemlib::TrackingWheel vertical(
    &verticalEnc,              // V5 rotation sensor
    lemlib::Omniwheel::NEW_2,  // 2-inch tracking wheel diameter
    0.6,                       // offset from the tracking center, in inches
    1.0                        // gear ratio (1:1)
);

// extra motors
pros::Motor intake_motor(4, pros::MotorGearset::blue);
pros::Motor toggle_motor(-16, pros::MotorGearset::blue);
pros::MotorGroup cascadeMotors({-14, 21, -13}, pros::MotorGearset::blue);
pros::Motor claw_motor(8, pros::MotorGearset::blue); 

// pistons
pros::adi::DigitalOut clawLift('H', true); // piston that moves the claw up/down, starts true

bool driverControlEnabled = true;

// drivetrain + chassis
lemlib::Drivetrain drivetrain(
        &leftMotors,
        &rightMotors,
        11.25,
        lemlib::Omniwheel::NEW_275,
        450,
        2
);

lemlib::ControllerSettings linearController(
    12,  // Proportional gain (kP)
    0,   // Integral gain (kI), disabled
    110,  // Derivative gain (kD)
    3,   // Integral anti-windup error range, in inches
    1,   // Small-error range, in inches
    100, // Time to remain within the small-error range before settling, in milliseconds
    3,   // Large-error range, in inches
    250, // Time to remain within the large-error range before settling, in milliseconds
         // (was 500: any move that stopped 1-3" short sat still for half a second)
    20   // Maximum acceleration (slew)
);
lemlib::ControllerSettings angularController(
    5,    // Proportional gain (kP)
    0.00, // Integral gain (kI), disabled
    45,   // Derivative gain (kD)
    3,    // Integral anti-windup error range, in degrees
    1.5,  // Small-error range, in degrees
    100,  // Time to remain within the small-error range before settling, in milliseconds
    3,    // Large-error range, in degrees
    250,  // Time to remain within the large-error range before settling, in milliseconds
          // (was 500: any turn that stopped 1.5-3 deg short sat still for half a second)
    0     // Maximum acceleration (slew); 0 disables slew limiting
);

lemlib::OdomSensors sensors(
    &vertical, 
    nullptr, 
    nullptr, //horizontal gone
    nullptr, 
    &imu
);

lemlib::ExpoDriveCurve throttleCurve(
    3, 
    10, 
    1.019
);
lemlib::ExpoDriveCurve steerCurve(
    3, 
    10, 
    1.019
);

lemlib::Chassis chassis(
    drivetrain, 
    linearController, 
    angularController,          
    sensors, 
    &throttleCurve, 
    &steerCurve
);