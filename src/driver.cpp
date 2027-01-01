#include "lemlib/api.hpp"
#include "driver.h"
#include "config.h"
#include "autons.h"
#include "ui.h"
#include "main.h"
#include <cstdint>

extern Autons autons;

DriverControl::DriverControl(pros::Controller* controller, lemlib::Chassis* chassis)
    : controller(controller), chassis(chassis) {}

void DriverControl::startPeriod() {
    driverControlEnabled = true;
    toggle_motor.move(0);
}

void DriverControl::update() {
    static bool drivetrainReversed = false; // drive motors are fixed in config.cpp, so no flip needed
    static bool cascadeMacroRunning = false;
    static bool clawClosed = true;
    static bool clawLiftState = true; // matches the starting state of clawLift in config.cpp
    static bool clawL2Active = false;
    static bool manualClawActive = false;
    static std::uint32_t clawL2Start = 0;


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

    // Less sway with the lift up: limit how fast the sticks can change and the top speed
    // (nothing changes with the lift low). See SWAY_* / DRIVE_* in config.h.
    {
        static double throttle = 0, turn = 0;
        static std::uint32_t last = pros::millis();
        const std::uint32_t now = pros::millis();
        const double dt = (now - last) / 1000.0;
        last = now;
        const double f = swayAmount();
        const double wantThrottle = leftY * (1 - f * (1 - DRIVE_MAX_HIGH));
        const double wantTurn = rightX * (1 - f * (1 - TURN_MAX_HIGH));
        if (f == 0) {
            throttle = wantThrottle;
            turn = wantTurn;
        } else {
            const double maxStep = (DRIVE_ACCEL_HIGH + (1 - f) * 2000) * dt;   // per this loop
            auto toward = [maxStep](double cur, double want) {
                return want > cur + maxStep ? cur + maxStep : (want < cur - maxStep ? cur - maxStep : want);
            };
            throttle = toward(throttle, wantThrottle);
            turn = toward(turn, wantTurn);
        }
        chassis->arcade(static_cast<int>(throttle), static_cast<int>(turn));
    }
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

    cascadeVal = getCascadeHeight();
    // moving the lift by hand: don't add the setup push-down to a later liftTo()
    if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1) ||
        controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
        cancelCascadePushdown();
    }

    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_UP)) {
        clawClosed = false;
        autons.startOpeningClaw(); // Y macro opens the claw
        chassis->tank(-127,-127, 800); // back up a little
        cascadeMacroRunning = cascadeVal > CASCADE_MIN_HEIGHT_INCHES;
    }

    const bool downHeld = controller->get_digital(pros::E_CONTROLLER_DIGITAL_DOWN);
    if (downHeld) {
        cascadeMacroRunning = false;
    } else if (cascadeMacroRunning && (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1) ||
                                       controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2))) {
        cascadeMacroRunning = false;
    }

    if (downHeld) {
        moveCascade(0);
    } else if (cascadeMacroRunning) {
        if (cascadeVal > CASCADE_MIN_HEIGHT_INCHES) {
            moveCascade(127);
        } else {
            cascadeMacroRunning = false;
            moveCascade(0);
        }
    } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
        moveCascade(127);
    } else if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
        moveCascade(-127);
    } else {
        moveCascade(0);
    }
  


    pros::delay(25);

    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) {
        clawClosed = !clawClosed;
        if (clawClosed) {
            autons.startClosingClaw();
            autons.liftTo(3);
           
                pros::delay(50);
            
            moveCascade(0);
        } else {
            autons.startOpeningClaw();
        }
    }
    if (controller->get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2)) {
        clawL2Active = true;
        clawL2Start = pros::millis();
    }
    if (controller->get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
        clawClosed = false;
        autons.moveClawManually(CLAW_OPEN_POWER);
        manualClawActive = true;
    } else if (clawL2Active &&
               pros::millis() - clawL2Start < 1000) {
        clawClosed = true;
        autons.moveClawManually(-CLAW_CLOSE_POWER);
        manualClawActive = true;
    } else {
        if (clawL2Active) clawL2Active = false;
        if (manualClawActive) {
            autons.moveClawManually(0);
            manualClawActive = false;
        }
    }
   
    // DOWN held: flip the toggle at full speed; the lift code leaves the toggle motor alone
    // meanwhile. Only act when DOWN changes, so the lift can use the toggle motor otherwise.
    static bool wasDownHeld = false;
    if (downHeld != wasDownHeld) {
        setToggleFlip(downHeld, -127);
        wasDownHeld = downHeld;
    }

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