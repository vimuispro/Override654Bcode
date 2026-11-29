#include "autons.h"
#include "config.h"

void Autons::auton4(){
    liftTo(4); 
    waitUntilLiftDone();
    closeClaw(100);  // all the way to the top, and wait (with false, the UP-button test stopped the lift right away)
}
