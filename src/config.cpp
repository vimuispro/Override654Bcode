#include "config.h"
#include <cmath>
#include <cstdio>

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
char liftHistory[LIFT_HISTORY_SIZE][48] = {};

bool liftHistoryPaused = false;

void addLiftHistoryLine(const char* text) {
    for (int i = LIFT_HISTORY_SIZE - 1; i > 0; --i) {
        std::snprintf(liftHistory[i], sizeof(liftHistory[i]), "%s", liftHistory[i - 1]);
    }
    std::snprintf(liftHistory[0], sizeof(liftHistory[0]), "%s", text);
}

void clearLiftHistory() {
    for (int i = 0; i < LIFT_HISTORY_SIZE; ++i) liftHistory[i][0] = '\0';
}

void recordLiftMove(double target, double endHeight, const char* reason, int badReads) {
    if (liftHistoryPaused) return;
    char line[48];
    std::snprintf(line, sizeof(line), "%.1f -> %.1f  %s  bad %d", target, endHeight, reason, badReads);
    addLiftHistoryLine(line);
}

double getCascadeHeight() {
    const std::int32_t readingMm = cascadeDistance.get();
    cascadeRawMm = readingMm;
    if (readingMm == PROS_ERR || readingMm <= 0 || readingMm >= 9999) {
        ++cascadeBadReads;   // sensor can't see the lift: reuse the last good height
        return cascadeVal;
    }

    const double readingInches = static_cast<double>(readingMm) / 25.4;
    double height = std::fabs(readingInches - CASCADE_ZERO_INCHES);
    if (height < 0.0) height = 0.0;
    if (height > CASCADE_MAX_HEIGHT_INCHES) height = CASCADE_MAX_HEIGHT_INCHES;
    // keep the value shown on the screen fresh. Before, only driver control updated it,
    // so during an auton the screen stayed stuck at 0.
    cascadeVal = height;
    return height;
}


bool cascadeSlackLimited = false;
double cascadeSlackDeg = 0;
double cascadeSlackMaxDeg = 0;
static double slackRefHeight = -1;   // stage height when we last saw it move
static double slackRefDeg    = 0;    // winch position at that moment

void moveCascade(int power) {
    const double height = getCascadeHeight();
    const double deg = cascadeMotors.get_position();   // positive power = down = position goes up
    if (deg == PROS_ERR_F) {        // can't read the encoder: no guard
        cascadeSlackLimited = false;
        cascadeMotors.move(power);
        return;
    }
    // start counting again from here when: the stage moved (string is tight), or we're
    // winding up (taking slack out; this also means a wrong-way encoder can't lock the lift)
    if (slackRefHeight < 0 || std::fabs(height - slackRefHeight) > 0.25 || power < 0) {
        slackRefHeight = height;
        slackRefDeg = deg;
    }
    if (power < 0) cascadeSlackMaxDeg = 0;   // new trip down starts fresh
    double slack = deg - slackRefDeg;          // degrees unwound since the stage last moved
    if (slack < 0) slack = 0;
    cascadeSlackDeg = slack;
    if (slack > cascadeSlackMaxDeg) cascadeSlackMaxDeg = slack;
    cascadeSlackLimited = power > 0 && slack >= CASCADE_MAX_SLACK_DEG;
    if (cascadeSlackLimited) {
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