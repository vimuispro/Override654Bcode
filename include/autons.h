#pragma once
#include <cstdint>
#include "lemlib/api.hpp"
#include "pros/misc.hpp"
#include "pros/rtos.hpp"

class Autons {
public:
    Autons(lemlib::Chassis* chassis);

    // ---- Cascade lift (uses the distance sensor, port 18) ----
    // Heights are in inches: sensor reading - CASCADE_ZERO_INCHES (config.h), 36 = top.
    void liftTo(double height, int timeout = 2000, bool wait = true, int maxSpeed = 127);
    void waitUntilLiftDone();
    bool liftMoving();                                         // true while a liftTo() is still running
    void stopLift();                                           // cancel a lift move that's still running
    double liftHeight();

    // ---- Toggle ----
    // toggle(2)            : spin the toggle 200 ms per rotation (the old way)
    // toggle(red) / toggle(blue)
    // toggle(ourColor) / toggle(theirColor)   : uses the team color (isBlueTeam)
    //                        spin until the color sensor sees that color, then stop.
    //                        Returns true if it found it, false if it gave up after timeoutMs.
    //                        If it already sees the color it doesn't move.
    // Both block: the robot can't drive while the toggle motor is on the toggle.
    enum ToggleColor { red, blue, ourColor, theirColor };
    void toggle(int rotations);
    bool toggle(ToggleColor color, int timeoutMs = 1500);

    // ---- Claw ----
    // openClaw / closeClaw start the claw and WAIT waitMs so the claw has actually
    // gripped / released before the next step. Pass 0 to not wait.
    // startOpeningClaw / startClosingClaw never wait (used by driver control).
    void openClaw(int waitMs = CLAW_WAIT_MS);
    // Opens only part way: runs the claw open for openMs, then stops with no holding power
    // (no current). Waits openMs. closeClaw() after it works as normal.
    // TUNE CLAW_PARTIAL_OPEN_MS below: shorter = opens less.
    void openClawPartial(int openMs = CLAW_PARTIAL_OPEN_MS);
    void closeClaw(int waitMs = CLAW_WAIT_MS);
    void startOpeningClaw();
    void startClosingClaw();

    // ---- Drive helpers ----
    // Drive the motors directly for ms milliseconds, then STOP.
    // Use this instead of chassis->tank() so the robot never keeps driving by accident.
    void pushFor(int leftPower, int rightPower, int ms);

    // ---- Position reset from the distance sensors ----
    // Call when the robot is STOPPED and a sensor faces a field wall. Each sensor that
    // can see a wall straight on fixes X or Y (whichever that wall gives). Heading is not changed.
    // Returns how many sensors were used (0, 1 or 2).
    // useLeft / useBack = false skips that sensor (e.g. when it would see a game element).
    int distanceReset(bool useLeft = true, bool useBack = true);

    // ---- Routines ----
    void testAuton();
    void skillsAuton();
    void skills2Auton();   // src/autons/skills2.cpp

    void auton1();   // LEFT side
    void auton2();   // RIGHT side (just the shared right-side opening)
    void auton3();   // RIGHT side opening + extra scoring
    void auton4();   // lift test: raise lift to the top

    // how long openClaw / closeClaw wait by default (tune this on the robot)
    static constexpr int CLAW_WAIT_MS = 250;
    // openClawPartial(): how long to drive the claw open (ms). Shorter = opens less.
    static constexpr int CLAW_PARTIAL_OPEN_MS = 150;

private:
    lemlib::Chassis* chassis;
    pros::Mutex clawMutex;
    int clawState = 0;                 // 0 idle, 1 closing, 2 holding (closed), 3 opening, 4 partial open
    int clawPartialOpenMs = 0;
    bool clawTaskStarted = false;
    std::uint32_t clawMoveStartTime = 0;
    std::uint32_t clawStillSince = 0;  // when the claw stopped moving (0 = still moving)

    void startClawMove(int power);
    void updateClaw();

    // first part of auton2 / skills (identical in both, so it lives in one place)
    void rightSideOpening();
};
