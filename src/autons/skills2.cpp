#include "lemlib/api.hpp"
#include "config.h"
#include "autons.h"

//-----------------------------------------------------------SKILLS 2 AUTON------------------------------------------
// Pick it on the brain (Auton Select -> "Skills 2") or on the controller (LEFT/RIGHT while disabled).
// After changing it, run  python tools/gen_auton_paths.py  so the auton map shows the new path.
void Autons::skills2Auton() {
rightSideOpening();
//matchload right 1
pushFor(60, 60, 100);
liftTo(0);
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-65, -57, 1000, {.maxSpeed = 70, .minSpeed = 50}, false);
waitUntilLiftDone();
closeClaw();
liftTo(3);
//score right 1
chassis->moveToPoint(-48, -58, 1000, {.forwards = false}, false);
liftTo(25.1, 5000, false); 
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left 
chassis->moveToPoint(-50, -25, 2000, {.maxSpeed = 70}, false);
liftTo(21.4);   // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();
pushFor(-127, -127, 200);

//matchload right 2
pushFor(60, 60, 100);
liftTo(0);
chassis->moveToPoint(-50, -58, 1000, {.forwards = false}, false);
chassis->turnToHeading(270, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left sensor faces the south wall here
chassis->moveToPoint(-65, -57, 1000, {.maxSpeed = 70, .minSpeed = 50}, false);
waitUntilLiftDone();
closeClaw();
liftTo(3);
//score right 2
chassis->moveToPoint(-48, -58, 1000, {.forwards = false}, false);
liftTo(31.3, 5000, false); 
chassis->turnToHeading(0, 1000, {.minSpeed = 20, .earlyExitRange = 2}, false);  // finish the turn BEFORE the reset
distanceReset(true, false);  // left 
chassis->moveToPoint(-50, -25, 2000, {.maxSpeed = 70}, false);
liftTo(28.1);   // lower to scoring height and WAIT, so the claw doesn't drop it from higher up
openClaw();
pushFor(-127, -127, 200);
}
