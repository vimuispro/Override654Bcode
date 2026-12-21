#include "config.h"
#include <cmath>
#include <mutex>
#include <cstdio>

// controller
pros::Controller controller(pros::E_CONTROLLER_MASTER);

// motor groups
// Real front = the end the robot drives toward when you push the stick forward. These are the old right ports (reversed)
// on the left and the old left ports (reversed) on the right, so LemLib's "forward"
// is the real front and the tracking wheel (port 2, positive) agrees with the motors.
pros::MotorGroup leftMotors({-8, -9, -10}, pros::MotorGearset::blue);
pros::MotorGroup rightMotors({1, 2, 3}, pros::MotorGearset::blue);
pros::Distance left_distance(9);
pros::Distance back_distance(18);
pros::Distance cascadeDistance(17);
pros::Rotation cascadeEnc(3);   // cascade winch rotation sensor
// sensors
pros::Imu imu(7);
pros::Rotation verticalEnc(2); // keep POSITIVE
pros::Optical colorSensor(20);

// Same thresholds as the driver team-color search and the brain screen
static bool colorSensorSeesHue(bool blue) {
    const std::int32_t proximity = colorSensor.get_proximity();
    const double hue = colorSensor.get_hue();
    const double saturation = colorSensor.get_saturation();
    if (proximity == PROS_ERR || hue == PROS_ERR_F || saturation == PROS_ERR_F) return false;
    if (proximity < 80 || hue < 0 || saturation < 0.1) return false;
    return blue ? (hue >= 170 && hue <= 260) : (hue <= 30 || hue >= 330);
}
bool colorSensorSeesRed()  { return colorSensorSeesHue(false); }
bool colorSensorSeesBlue() { return colorSensorSeesHue(true); }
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

char resetLog[RESET_LOG_SIZE][48] = {};

void addResetLogLine(const char* text) {
    for (int i = RESET_LOG_SIZE - 1; i > 0; --i) {
        std::snprintf(resetLog[i], sizeof(resetLog[i]), "%s", resetLog[i - 1]);
    }
    std::snprintf(resetLog[0], sizeof(resetLog[0]), "%s", text);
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

double cascadeEncHeight = 0;
double cascadeDistHeight = 0;
bool   cascadeSensorsAgree = true;

// Distance sensor alone. Returns the last good value if there's no reading.
// *isNew = true only when the sensor gave a fresh, valid reading (it updates slower than we ask).
static std::int32_t lastDistMm = -1;
static bool haveDistReading = false;
static double distanceHeight(bool* isNew) {
    const std::int32_t readingMm = cascadeDistance.get();
    cascadeRawMm = readingMm;
    if (readingMm == PROS_ERR || readingMm <= 0 || readingMm >= 9999) {
        ++cascadeBadReads;   // sensor can't see the lift
        if (isNew) *isNew = false;
        return cascadeDistHeight;
    }
    if (isNew) *isNew = readingMm != lastDistMm;
    lastDistMm = readingMm;
    haveDistReading = true;
    double height = std::fabs(static_cast<double>(readingMm) / 25.4 - CASCADE_ZERO_INCHES);
    if (height > CASCADE_MAX_HEIGHT_INCHES) height = CASCADE_MAX_HEIGHT_INCHES;
    cascadeDistHeight = height;
    return height;
}

double getCascadeDistanceHeight() {
    return distanceHeight(nullptr);
}

static double        fuseOffset   = 0;      // height = k * degrees + fuseOffset
static bool          fuseStarted  = false;
static pros::Mutex   fuseMutex;             // several tasks read the height

double getCascadeHeight() {
    std::lock_guard<pros::Mutex> lock(fuseMutex);
    bool newReading = false;
    const double dist = distanceHeight(&newReading);

    const std::int32_t centiDeg = cascadeEnc.get_position();
    if (CASCADE_INCHES_PER_DEG == 0 || centiDeg == PROS_ERR) {
        // not calibrated yet, or rotation sensor unplugged: distance sensor only
        cascadeEncHeight = 0;
        cascadeSensorsAgree = true;
        cascadeVal = dist;
        return dist;
    }
    const double encRaw = CASCADE_INCHES_PER_DEG * (centiDeg / 100.0);
    if (!fuseStarted) {
        if (!haveDistReading) return cascadeVal;   // no distance reading yet to line up with
        fuseOffset = dist - encRaw;   // line the rotation sensor up with the distance sensor
        fuseStarted = true;
    }

    double height = encRaw + fuseOffset;
    const std::int32_t centiDegPerSec = cascadeEnc.get_velocity();
    const double speed = centiDegPerSec == PROS_ERR ? 999
                       : std::fabs(CASCADE_INCHES_PER_DEG * centiDegPerSec / 100.0);   // in/s
    const double diff = dist - height;
    cascadeSensorsAgree = std::fabs(diff) <= CASCADE_FUSE_GATE_INCHES;

    if (dist <= CASCADE_MIN_HEIGHT_INCHES + 0.3) {
        // Stage is sitting at the bottom: the height IS the distance reading. Any winch turning
        // here is just taking up / letting out slack, not moving the stage, so don't let it count
        // (otherwise a small liftTo(3) "reached" 3 while the stage was still at the bottom).
        fuseOffset += diff;
        height = encRaw + fuseOffset;
    } else if (newReading && speed < CASCADE_FUSE_MAX_SPEED) {
        if (dist <= CASCADE_MIN_HEIGHT_INCHES + 0.5 && speed < 0.5) {
            fuseOffset += diff;                        // resting at the bottom: snap to the distance sensor
        } else if (cascadeSensorsAgree) {
            fuseOffset += CASCADE_FUSE_GAIN * diff;    // agree: nudge toward the distance sensor
        }                                              // disagree (sees the goal etc.): ignore it
        height = encRaw + fuseOffset;
    }

    if (height < 0.0) height = 0.0;
    if (height > CASCADE_MAX_HEIGHT_INCHES) height = CASCADE_MAX_HEIGHT_INCHES;
    cascadeEncHeight = height;
    cascadeVal = height;
    return height;
}



bool cascadeDownBlocked = false;
static double        downRefHeight = -1;   // height when we last saw the stage come down
static std::uint32_t downRefTime   = 0;
static bool          wasLowering   = false;

bool cascadeAtBottom(double height) {
    const double bottom = CASCADE_MIN_HEIGHT_INCHES + 0.3;
    return cascadeDistHeight <= bottom || height <= bottom - CASCADE_BOTTOM_EXTRA_INCHES;
}

static int cascadeBrakeMode = -1;   // 0 coast, 1 hold (only send to the motors when it changes)

static void setCascadeBrakeMode(bool hold) {
    if (cascadeBrakeMode != (hold ? 1 : 0)) {
        cascadeMotors.set_brake_mode_all(hold ? pros::MotorBrake::hold : pros::MotorBrake::coast);
        cascadeBrakeMode = hold ? 1 : 0;
    }
}

bool cascadeSetupMode = true;

void endCascadeSetup() {
    cascadeSetupMode = false;
    setCascadeBrakeMode(true);
}

void stopCascade() {
    setCascadeBrakeMode(!cascadeSetupMode);   // coast only while setting up
    cascadeMotors.move(0);
    if (!cascadeSetupMode) cascadeMotors.brake();
}

static double setupStartDeg = 0;
static bool   setupStartValid = false;
static bool   pushdownDone = false;

void recordCascadeSetupStart() {
    const std::int32_t centiDeg = cascadeEnc.get_position();
    setupStartValid = centiDeg != PROS_ERR;
    if (setupStartValid) setupStartDeg = centiDeg / 100.0;
}

double cascadePushdownInches() {
    if (!setupStartValid || CASCADE_INCHES_PER_DEG == 0) return 0;
    const std::int32_t centiDeg = cascadeEnc.get_position();
    if (centiDeg == PROS_ERR) return 0;
    // height = CASCADE_INCHES_PER_DEG * degrees, so pushing down lowers that; flip it to inches pushed
    double inches = -CASCADE_INCHES_PER_DEG * (centiDeg / 100.0 - setupStartDeg);
    if (inches < 0) inches = 0;
    if (inches > CASCADE_PUSHDOWN_MAX_INCHES) inches = CASCADE_PUSHDOWN_MAX_INCHES;
    return inches;
}

double takeCascadePushdown() {
    if (pushdownDone) return 0;
    pushdownDone = true;
    // only if the distance sensor sees the stage at its normal bottom
    const double dist = getCascadeDistanceHeight();
    if (dist < CASCADE_PUSHDOWN_DIST_MIN || dist > CASCADE_PUSHDOWN_DIST_MAX) {
        char line[48];
        std::snprintf(line, sizeof(line), "push-down skipped: dist %.2f in", dist);
        addLiftHistoryLine(line);
        return 0;
    }
    return cascadePushdownInches();
}

void cancelCascadePushdown() {
    pushdownDone = true;
}

void moveCascade(int power) {
    const double height = getCascadeHeight();
    const std::uint32_t now = pros::millis();

    if (power <= 0) {                // going up or stopping: nothing to guard
        wasLowering = false;
        cascadeDownBlocked = false;
        if (power < 0) downRefHeight = -1;
        if (power == 0) {
            stopCascade();               // coasts only during setup, otherwise holds
        } else {
            endCascadeSetup();           // the lift is being used: hold from now on
            cascadeMotors.move(power);
        }
        return;
    }

    // lowering
    endCascadeSetup();
    if (!wasLowering || downRefHeight < 0 || height < downRefHeight - 0.25) {
        downRefHeight = height;      // just started lowering, or the stage came down: OK so far
        downRefTime = now;
    }
    wasLowering = true;
    const bool atBottom = cascadeAtBottom(height);
    const bool notComingDown = now - downRefTime > static_cast<std::uint32_t>(CASCADE_DOWN_STOP_MS);
    cascadeDownBlocked = atBottom || notComingDown;
    if (cascadeDownBlocked) {
        stopCascade();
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
pros::Motor toggle_motor(-16, pros::MotorGearset::blue);
pros::MotorGroup cascadeMotors({-14, 21, -13}, pros::MotorGearset::blue);
pros::Motor claw_motor(8, pros::MotorGearset::blue); 
const char* clawStatus = "-";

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

SwayChassis chassis(
    drivetrain, 
    linearController, 
    angularController,          
    sensors, 
    &throttleCurve, 
    &steerCurve
);

// ---- Less sway with the lift up (see config.h) ----
double swayAmount() {
    const double h = cascadeVal;   // kept fresh by the lift code / screen; no extra sensor read
    double f = (h - SWAY_LOW_INCHES) / (SWAY_HIGH_INCHES - SWAY_LOW_INCHES);
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    return f;
}

void startSwayLimiter() {
    pros::Task([] {
        while (true) {
            getCascadeHeight();   // refresh cascadeVal
            const double f = swayAmount();
            chassis.setSlew(static_cast<float>(SWAY_LINEAR_SLEW_LOW + f * (SWAY_LINEAR_SLEW_HIGH - SWAY_LINEAR_SLEW_LOW)),
                            static_cast<float>(f == 0 ? SWAY_ANGULAR_SLEW_LOW
                                                      : SWAY_ANGULAR_SLEW_HIGH + (1 - f) * 20));
            pros::delay(50);
        }
    });
}
