#include "lemlib/api.hpp"
#include "driver.h"
#include "config.h"
#include "autons.h"
#include "ui.h"
#include "main.h"

void Autons::auton4(){
    closeClaw(0); // close claw on the preload; it keeps closing while the robot starts moving

    chassis->setPose(-61.648, -0.646, 90);
    liftTo(5.8, 2000, false);
    toggle(2);
    
    chassis->moveToPoint(-45, -8.6, 1000, {.maxSpeed = 100, .minSpeed = 80, .earlyExitRange = 5}, true);
    chassis->moveToPoint(-47.5, -18.193, 1000, {.maxSpeed = 100, .minSpeed = 50}, false);

    pushFor(80, 80, 500);  // square up on the goal

    liftTo(0);
    openClaw(100);

    chassis->setPose(-47, -18.6, chassis->getPose().theta);
    
    chassis->moveToPoint(-47, -5, 900, { .forwards = false, .maxSpeed = 100, .minSpeed = 80}, true);
    
    // fast approach, then exit 20" out and finish slowly
    // (earlyExitRange does nothing without minSpeed, so before this the move just ran out its 500ms timeout)
    chassis->moveToPoint(-28.478, -20.31, 1000, {.minSpeed = 50, .earlyExitRange = 20}, true);
    chassis->moveToPoint(-27, -21, 1000, {.maxSpeed = 60}, false);

    closeClaw(0);
    chassis->moveToPoint(-25, -25, 1000, {.maxSpeed = 127, .minSpeed = 80, .earlyExitRange = 1}, true);
    //chassis->turnToHeading(270, 1000, { .earlyExitRange = 2}, true); 
    liftTo(11.2);
    chassis->moveToPoint(-41.2, -23.8, 2000, {.minSpeed = 80}, false);
    
    waitUntilLiftDone();
    // swing into the goal while the lift comes down. Before, the swing ran for however long
    // the lift took and was never stopped. TUNE the 300ms on the robot.
    liftTo(7.9, 2000, false);
    pushFor(10, 120, 300);
    waitUntilLiftDone();
    openClaw(0);

    chassis->setPose(-41, -23, chassis->getPose().theta);
    liftTo(0);
    chassis->moveToPoint(-23, -23, 1000, { .forwards = false}, false);
    liftTo(6.3, 2000, false);
    openClaw();
    chassis->turnToHeading(0, 1000, {.earlyExitRange = 2}, true);
    chassis->moveToPoint(-23, -3, 1000, {.maxSpeed = 80}, false);
    waitUntilLiftDone();
    closeClaw();

    liftTo(10, 2000, false);
    closeClaw();
    chassis->moveToPoint(-23, -25, 2000, {.forwards = false, .maxSpeed = 100, .minSpeed = 80, .earlyExitRange = 5}, false);
    chassis->turnToPoint(-23, -47, 1000, {.maxSpeed = 90, .earlyExitRange = 2}, false);
    chassis->moveToPoint(-23, -47, 1000, { .maxSpeed = 50}, false);

    closeClaw();
    liftTo(0, 2000, false);
    pushFor(100, 100, 200);
    waitUntilLiftDone();
    openClaw();
    
    chassis->setPose(-23, -41, chassis->getPose().theta);
    chassis->moveToPoint(-23, -23, 2000, { .forwards = false}, true);
    chassis->moveToPoint(-35, -35, 1000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 5}, true);
    chassis->moveToPoint(-43, -43, 2000, {.maxSpeed = 50}, false);
    closeClaw();
    liftTo(11.2, 2000, false);
    chassis->moveToPoint(-27, -48, 900, { .maxSpeed = 90}, false);
    liftTo(7.9);
    openClaw();




}   