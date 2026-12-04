#pragma once

enum AutonMode {
    AUTON_NONE,
    AUTON_SKILLS,
    AUTON_test,
    AUTON_auton1,
    AUTON_auton2,
    AUTON_auton3,
    AUTON_auton4,
    AUTON_SKILLS2
};

extern AutonMode selectedAuton;

// Startup: the "MBOTPE" calibrating screen (call before chassis.calibrate()), then after
// uiInit() open it like a pair of doors to reveal the home screen.
void uiShowCalibration();
void uiOpenDoors();

void uiInit();

// Records where the robot drives during an auton, for the red "last run" line on the auton map.
void uiRecordPathStart(AutonMode mode);
void uiRecordPathStop();
void uiUpdate();

// Controller screen + controller auton selector (runs in its own task)
void controllerUiStart();

// Short name of an auton, e.g. "a1"
const char* autonName(AutonMode mode);

// What the color sensor sees right now: "Blue", "Red", "Yellow", "Other", "None" or "Error"
const char* seenColorName();