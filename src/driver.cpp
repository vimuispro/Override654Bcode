#include "lemlib/api.hpp"
#include "driver.h"
#include "config.h"
#include "autons.h"
#include "ui.h"
#include "main.h"

extern Autons autons;

namespace {
bool seesTeamColor() {
    const std::int32_t proximity = colorSensor.get_proximity();
    const double hue = colorSensor.get_hue();
    const double saturation = colorSensor.get_saturation();

    if (proximity < 80 || hue < 0 || saturation < 0.1) {
        return false;
    }

    const bool seesBlue = hue >= 170 && hue <= 260;
    const bool seesRed = hue <= 30 || hue >= 330;
    return isBlueTeam ? seesBlue : seesRed;
}
}

DriverControl::DriverControl(pros::Controller* controller, lemlib::Chassis* chassis)
    : controller(controller), chassis(chassis) {}

void DriverControl::startPeriod() {
    cascadeLimiterEnabled = false;
    driverControlEnabled = true;
    teamColorSearchActive = false;
    teamColorFound = false;
    toggle_motor.move(0);
}

void DriverControl::update() {
    static bool drivetrainReversed = false; // drive motors are fixed in config.cpp, so no flip needed
    static bool cascadeMacroRunning = false;
    static bool liftTargetMacroRunning = false;
    static bool clawClosed = true;
    static bool clawLiftState = true; // matches the starting state of clawLift in config.cpp


    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_RIGHT)) {
        isBlueTeam = !isBlueTeam;
    }

    // Team and color are shown on the controller by controllerUiStart() in ui.cpp

    if (driverControlEnabled){
    int rightX = controller->get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);
    int leftY = controller->get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
    
    if (drivetrainReversed) {
        leftY = -leftY;
    }

    chassis->arcade(leftY, rightX);
    }
    //---------------------------Test----------------------------------------
    // Autonomous turn test on button press up
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_LEFT)) {
    driverControlEnabled = false; // turn off driver control 
    autonomous(); // run auton
    // LemLib moves run in the BACKGROUND by default, so autonomous() can return while the
    // last move is still driving. Without this, that move keeps running the drive motors
    // (up to its timeout) and fights the sticks -> the "ghost" driving.
    chassis->waitUntilDone();
    chassis->cancelAllMotions();
    autons.stopLift();            // same for a lift move that's still running
    driverControlEnabled = true;  // turn on
    }

    if (!cascadeLimiterEnabled &&
        controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) {
        cascadeLimiterEnabled = true;  // X turns on the height limits (no re-zeroing)
    }


    cascadeVal = getCascadeHeight();

    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2)) {
        cascadeMacroRunning = false;
        autons.liftTo(6);
        liftTargetMacroRunning = true;
    }

    if (liftTargetMacroRunning && !autons.liftMoving()) {
        liftTargetMacroRunning = false;
    }
    
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_UP)) {
        if (liftTargetMacroRunning) {
            autons.stopLift();
            liftTargetMacroRunning = false;
        }
        clawClosed = false;
        autons.startOpeningClaw(); // Y macro opens the claw
        chassis->tank(-127,-127, 800); // back up a little
        cascadeMacroRunning = cascadeVal > CASCADE_MIN_HEIGHT_INCHES;
    }

    // R1/R2 cancel the lowering macro so the driver always gets the lift back
    if (liftTargetMacroRunning && (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1) ||
                                   controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2))) {
        autons.stopLift();
        liftTargetMacroRunning = false;
    }

    if (cascadeMacroRunning && (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1) ||
                                controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2))) {
        cascadeMacroRunning = false;
    }

    if (!liftTargetMacroRunning) {
        if (cascadeMacroRunning) {
            if (cascadeVal > CASCADE_MIN_HEIGHT_INCHES) {
                moveCascade(127);
                if (cascadeDownBlocked) cascadeMacroRunning = false;   // at the bottom / not coming down
            } else {
                cascadeMacroRunning = false;
                moveCascade(0);
            }
        } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2) &&
            (!cascadeLimiterEnabled || cascadeVal > CASCADE_MIN_HEIGHT_INCHES)) {
            moveCascade(127);
        } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1) &&
            (!cascadeLimiterEnabled || cascadeVal < CASCADE_MAX_HEIGHT_INCHES)) {
            moveCascade(-127);
        } else {
            moveCascade(0);
        }
    }
  


    pros::delay(25);

    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
        clawClosed = !clawClosed;
        if (clawClosed) {
            autons.startClosingClaw();
            autons.pushFor(-127, -127, 100); // push forward a little to make sure the claw grips the preload
            const std::uint32_t moveUntil = pros::millis() + 500;
            while (pros::millis() < moveUntil &&
                   getCascadeHeight() < CASCADE_MIN_HEIGHT_INCHES) {
                cascadeMotors.move(-90);
                pros::delay(50);
            }
            cascadeMotors.move(0);
        } else {
            autons.startOpeningClaw();
        }
    }
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L1)) {
        clawClosed = !clawClosed;
        if (clawClosed) {
            autons.startClosingClaw();
        } else {
            autons.startOpeningClaw();
        }
    }
   
    const bool downHeld = controller->get_digital(pros::E_CONTROLLER_DIGITAL_DOWN);
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_DOWN)) {
        teamColorSearchActive = true;
        teamColorFound = false;
    }

    if (!downHeld) {
        teamColorSearchActive = false;
        teamColorFound = false;
    }

    if (teamColorSearchActive && !teamColorFound && seesTeamColor()) {
        teamColorFound = true;
    }

    toggle_motor.move(teamColorSearchActive ? (teamColorFound ? -127 : 127) : 0);

}
































    /*
    

    

    static bool wingState = false;
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_Y)) {
        wingState = !wingState; // flip the state 
        Wing.set_value(wingState);
    }
    
    static bool mlState = false;
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_DOWN)) {
        mlState = !mlState; // flip the state 
        ML.set_value(mlState);
    } 

    static bool mgState = true;
    if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT)) {
        mgState = false; 
        MG.set_value(mgState);
        front_motor.move(107);
        back_motor.move(107);
    }else{
        mgState = true; 
        MG.set_value(mgState);
        if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
        front_motor.move(127);
    } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
        front_motor.move(-127);
    } else {
        front_motor.move(0);
    }

    if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
        back_motor.move(127);
    } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
        back_motor.move(-127);
    } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1)){
        back_motor.move(25);
    }else {
        back_motor.move(0);
    }

    } 

    static bool mdState = false;
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
        mdState = !mdState; // flip the state 
        MD.set_value(mdState);
    } 
    

    pros::delay(25);
 }
*/