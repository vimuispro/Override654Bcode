
#include "lemlib/api.hpp"
#include "driver.h"
#include "config.h"
#include "autons.h"
#include "ui.h"
#include "main.h"
//-----------------------------------------------------------SKILLS AUTON--------------------------------------------
void Autons::skillsAuton() {

auton4();


//matchload right 1
liftTo(0, 3000, false);
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 70, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false);

//score right 1
chassis->moveToPoint(-48, -58, 1000, {.forwards = false}, false);
liftTo(18, 5000, false); 
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back
chassis->moveToPoint(-50, -25, 1500, {.maxSpeed = 70}, false);
liftTo(14.7);   // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();

//matchload right 2
liftTo(0, 3000, false);
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 70, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false);

//score right 2
chassis->moveToPoint(-48, -58, 1000, {.forwards = false}, false);
liftTo(25.1, 5000, false); 
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back 
chassis->moveToPoint(-50, -25, 1500, {.maxSpeed = 70}, false);
liftTo(21.4);   // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();


//matchload 3rd pin+cup left
liftTo(0, 3000, false);
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 70, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false);



//score 3rd pin+cup left
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
liftTo(31.3, 5000, false); 
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back sensor only
chassis->moveToPoint(-50, -25, 2000, {.maxSpeed = 60}, false);
liftTo(27.5, 5000);  // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();

//right goal-------------------------------------
//matchload 4th pin+cup right


chassis->moveToPoint(-47, -58, 1000, {.forwards = false}, true);
liftTo(0, 3000, false);
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back sensor only: the left one sees the match load game elements
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false); 
distanceReset(true, false);
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false); 

//score 4th pin+cup right
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
liftTo(18, 2000, false);
chassis->turnToPoint(-32, -48, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
chassis->moveToPoint(-30, -45, 2000, {.maxSpeed = 70, .minSpeed = 30}, false);
pushFor(50, 50, 100);
liftTo(14.7);
openClaw();

//matchload 5th pin+cup right

liftTo(0, 3000, false);
chassis->moveToPoint(-47, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back sensor only: the left one sees the match load game elements
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false); 
distanceReset(true, false);
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false); 

//score 5th pin+cup right
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
liftTo(25.1, 2000, false);
chassis->turnToPoint(-32, -48, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
chassis->moveToPoint(-30, -45, 2000, {.maxSpeed = 70, .minSpeed = 30}, false);
pushFor(50, 50, 100);
liftTo(21.4);
openClaw();


//matchload 6th pin+cup right

liftTo(0, 3000, false);
chassis->moveToPoint(-47, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back sensor only: the left one sees the match load game elements
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false); 
distanceReset(true, false);
chassis->moveToPoint(-65, -58, 1000, {.maxSpeed = 100, .minSpeed = 50, .earlyExitRange = 1}, false);
closeClaw(200);
liftTo(4, 2000, false); 

//score 6th pin+cup right
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
liftTo(31.3, 2000, false);
chassis->turnToPoint(-32, -48, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
chassis->moveToPoint(-30, -45, 2000, {.maxSpeed = 70, .minSpeed = 30}, false);
pushFor(50, 50, 100);
liftTo(28.1);
openClaw();
/*
//matchload 5th pin+cup right
liftTo(0, 2000, false);
chassis->moveToPoint(-50, -57, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-66, -57, 1000, {.maxSpeed = 100, .minSpeed = 50}, false);
pushFor(60, 60, 300);
waitUntilLiftDone();
chassis->setPose(-65, chassis->getPose().y, chassis->getPose().theta);
closeClaw();
liftTo(3);

//score 5th pin+cup right
chassis->moveToPoint(-50, -57, 1000, {.forwards = false}, false);
liftTo(25.1, 2000, false);
chassis->moveToPoint(-32, -48, 3000, {.maxSpeed = 100}, false);
pushFor(50, 50, 200);
liftTo(21.4);
openClaw();
pushFor(-127, -127, 100);

//matchload 6th pin+cup right
liftTo(0, 2000, false);
chassis->moveToPoint(-50, -57, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-66, -57, 1000, {.maxSpeed = 100, .minSpeed = 50}, false);
pushFor(60, 60, 300);
waitUntilLiftDone();
chassis->setPose(-65, chassis->getPose().y, chassis->getPose().theta);
closeClaw();
liftTo(3);

//score 6th pin+cup right
chassis->moveToPoint(-50, -57, 1000, {.forwards = false}, false);
liftTo(31.3, 3000, false);
chassis->moveToPoint(-32, -48, 4000, {.maxSpeed = 80}, false);
pushFor(50, 50, 200);
liftTo(28.1);
pros::delay(100);  // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();
liftTo(0);


//do 7th if theres enough time
//scofre 7th

//go toggle
pushFor(-127, -127, 400);
chassis->moveToPoint(-20, -35, 1000, {.forwards = false}, false);
chassis->moveToPoint(-13, -36, 1000, {.forwards = false}, false);
chassis->moveToPoint(0, -80, 1000, {.forwards = false}, false);
toggle(4);
pros::delay(200);
distanceReset(false, true);
liftTo(6.2, 2000, false);
chassis->moveToPoint(0, -32, 2000, {.maxSpeed = 100}, false);
chassis->moveToPoint(0, -29, 2000, {.maxSpeed = 50}, false);
closeClaw();
liftTo(12, 2000, false);
chassis->moveToPoint(0, -3, 2000, {.maxSpeed = 100}, false);
liftTo(0);
openClaw();
//pushFor(127, 127, 400);
*/
}

















/*
liftTo(0, 2000, false);
chassis->moveToPoint(-47, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(false, true);  // back sensor only: the left one sees the match load game elements
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 3}, true);  // exit when close; the next move steers the rest
chassis->moveToPoint(-66, -57, 1000, {.maxSpeed = 100, .minSpeed = 50}, false);
waitUntilLiftDone();
closeClaw();
liftTo(3); 

//old old olsdo stuffff--------------------------------------------------------
struct PinCycle {
    double liftHeight;
    int liftTimeout;
    bool raiseAboveGoal;   // wait for the lift to reach liftHeight before lowering to score
    double scoreHeight;
};
const PinCycle pinCycles[] = {
    {33.33, 2000, false, 24.0},
    {36.0, 5000, true, 30.67},   // 36 = top (was 40, which the lift can never reach)
};
for (const PinCycle& pin : pinCycles) {
    chassis->moveToPoint(-47, -59, 1000, {.forwards = false}, false);
    liftTo(0, 2000, false);
    chassis->turnToHeading(270, 1000, {}, false);
    chassis->moveToPoint(-63.5, -60, 1000, {}, false);
    closeClaw();
    chassis->moveToPoint(-47, -59, 1000, {.forwards = false}, true);
    liftTo(pin.liftHeight, pin.liftTimeout, false);
    chassis->turnToHeading(0, 1000, {}, false);
    chassis->moveToPoint(-47, -26, 2000, {.maxSpeed = 60}, false);
    if (pin.raiseAboveGoal) {
        // Before this was liftTo(40, 5000, false), which the liftTo() right below replaced
        // straight away, so the lift never went above the goal first.
        waitUntilLiftDone();
    }
    chassis->setPose(-47, -28, chassis->getPose().theta);
    liftTo(pin.scoreHeight, 2000, true, 100);
    openClaw();
}

//pin only
chassis->moveToPoint(-47, -59, 1000, {.forwards = false}, false);
liftTo(0, 2000, false);
chassis->turnToHeading(270, 1000, {}, false);
chassis->moveToPoint(-63.5, -60, 1000, {}, false);
closeClaw();
chassis->moveToPoint(-50, -59, 1000, {.forwards = false}, false);
liftTo(10.67, 5000, false);
chassis->moveToPoint(-34, -47, 1000, {.forwards = false}, false);
chassis->turnToHeading(90, 1000, {}, true);
chassis->moveToPoint(-26, -47, 1000, {}, false);
pushFor(127, 127, 500);
liftTo(0);
openClaw();


struct CupCycle {
    double pickupY;
    double liftHeight;
    bool resetPoseAfter;
};
const CupCycle cupCycles[] = {
    {-50, 16.0, true},
    {-60, 26.67, false},
};
for (const CupCycle& cup : cupCycles) {
    chassis->moveToPoint(-34, -46, 1000, {}, false);
    chassis->moveToPoint(-65, cup.pickupY, 2000, {}, false);
    closeClaw();
    liftTo(cup.liftHeight, 5000, false);
    chassis->moveToPoint(-34, -47, 1000, {.forwards = false}, false);
    chassis->turnToHeading(90, 1000, {}, true);
    chassis->moveToPoint(-26, -47, 1000, {}, false);
    pushFor(127, 127, 500);
    liftTo(0);
    openClaw();
    if (cup.resetPoseAfter) {
        chassis->setPose(-47, -29, chassis->getPose().theta);
    }
}
}
*/