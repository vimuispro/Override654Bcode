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
    
    //chassis->moveToPoint(-45, -8.6, 1000, {.maxSpeed = 100, .minSpeed = 80, .earlyExitRange = 5}, true);
    chassis->moveToPoint(-47.5, -18.193, 1000, {.maxSpeed = 100, .minSpeed = 50}, true);
    waitUntilStopped(1000);   // into the goal: end as soon as it hits it

    pushFor(80, 80, 500, true);  // square up on the goal (ends early once it stops)

    liftTo(0);
    openClaw(0);
    lap("score preload");

    chassis->setPose(-50, -17.6, chassis->getPose().theta);
    
    chassis->moveToPoint(-47, -5, 900, { .forwards = false, .maxSpeed = 100, .minSpeed = 80}, true);
    
    // fast approach, then exit 20" out and finish slowly
    // (earlyExitRange does nothing without minSpeed, so before this the move just ran out its 500ms timeout)
    chassis->moveToPoint(-28.478, -20.31, 1000, {.minSpeed = 50, .earlyExitRange = 20}, true);
    chassis->moveToPoint(-27, -21, 1000, {.maxSpeed = 60}, false);

    closeClaw(0);
    lap("grab 1st cup");

    chassis->moveToPoint(-25, -25, 1000, {.maxSpeed = 127, .minSpeed = 80, .earlyExitRange = 1}, true);
    liftTo(11.2);
    chassis->moveToPoint(-41.2, -23.8, 2000, {.minSpeed = 80}, true);
    waitUntilStopped(2000);   // into the goal
    
    waitUntilLiftDone();
    // swing into the goal while the lift comes down. Before, the swing ran for however long
    // the lift took and was never stopped. TUNE the 300ms on the robot.
    liftTo(7.9, 2000, false);
    pushFor(10, 120, 300, true);
    waitUntilLiftDone();
    openClaw(0);
    lap("score 1st cup");
    chassis->setPose(-41, -23, chassis->getPose().theta);
    liftTo(0);
    liftTo(6, 2000, false);
    chassis->moveToPoint(-23, -23, 1000, { .forwards = false}, false);
    chassis->moveToPoint(-23, -1, 1000, {}, false);
    closeClaw();
    lap("grab 2nd");
    liftTo(11, 2000, false);
    chassis->moveToPoint(-23, -31, 2000, { .maxSpeed = 127, .minSpeed = 80, .earlyExitRange = 5}, false);
    chassis->moveToPoint(-23, -47, 1000, { .maxSpeed = 50}, true);
    waitUntilStopped(1000);   // into the goal
    pushFor(100, 100, 200, true);
    liftTo(0, 2000, false);
    waitUntilLiftDone();
    openClaw();
    lap("score 2nd");

    chassis->setPose(-23, -41, chassis->getPose().theta);
    chassis->moveToPoint(-23, -23, 2000, { .forwards = false}, true);
    chassis->moveToPoint(-38, -38, 2000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 5}, false);
    chassis->moveToPoint(-43, -43, 2000, {.maxSpeed = 50}, false);
    closeClaw();
    lap("grab 3rd");
    liftTo(11.2, 2000, false);
    chassis->moveToPoint(-23, -47, 2000, { .maxSpeed = 90}, true);
    waitUntilStopped(2000);   // into the goal
    liftTo(7.9);
    openClaw();
    lap("score 3rd");




}   