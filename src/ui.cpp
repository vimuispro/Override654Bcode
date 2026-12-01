#include "pros/apix.h"
#include "liblvgl/lvgl.h"
#include "ui.h"
#include "config.h"
#include <cstring>
#include <cstdio>

// Screens
static lv_obj_t* homeScreen;
static lv_obj_t* fieldScreen;

// Auton selection enum
AutonMode selectedAuton = AUTON_NONE;

// Auton buttons
static lv_obj_t* skillsBtn;
static lv_obj_t* auton1Btn;
static lv_obj_t* auton2Btn;
static lv_obj_t* auton3Btn;
static lv_obj_t* auton4Btn;
static lv_obj_t* testBtn;
static lv_obj_t* coordLabel;
static lv_obj_t* cascadeLabel;
static lv_obj_t* liftDebugLabel;
static lv_obj_t* liftHistoryLabel;
static lv_obj_t* clawLabel;

// Styles
static lv_style_t selectedStyle;
static lv_style_t normalStyle;

void initAutonStyles() {
    lv_style_init(&selectedStyle);
    lv_style_set_bg_color(&selectedStyle, lv_color_hex(0x00AAFF));
    lv_style_set_bg_opa(&selectedStyle, LV_OPA_80);

    lv_style_init(&normalStyle);
    lv_style_set_bg_color(&normalStyle, lv_color_hex(0x333333));
    lv_style_set_bg_opa(&normalStyle, LV_OPA_80);
}

// ------------------------
// Build Home Screen
// ------------------------
void buildHomeScreen() {
    lv_obj_set_style_bg_color(homeScreen, lv_color_hex(0x111111), LV_PART_MAIN);

    lv_obj_t* fieldBtn = lv_button_create(homeScreen);
    lv_obj_set_size(fieldBtn, 150, 35);
    lv_obj_set_pos(fieldBtn, 165, 205);

    lv_obj_t* label = lv_label_create(fieldBtn);
    lv_label_set_text(label, "Auton Select");
    lv_obj_center(label);

    lv_obj_add_event_cb(fieldBtn, [](lv_event_t* e){
        lv_screen_load(fieldScreen);
    }, LV_EVENT_CLICKED, NULL);
    coordLabel = lv_label_create(homeScreen);
    lv_label_set_text(coordLabel, "X: 0  Y: 0  H: 0");
    lv_obj_set_pos(coordLabel, 10, 10);   // move wherever you want
    cascadeLabel = lv_label_create(homeScreen);
    lv_label_set_text(cascadeLabel, "Cascade: 0");
    lv_obj_set_pos(cascadeLabel, 10, 30);
    liftDebugLabel = lv_label_create(homeScreen);
    lv_label_set_text(liftDebugLabel, "Lift: -");
    lv_obj_set_pos(liftDebugLabel, 10, 50);
    liftHistoryLabel = lv_label_create(homeScreen);   // last lift moves, newest on top
    lv_label_set_text(liftHistoryLabel, "");
    lv_obj_set_pos(liftHistoryLabel, 10, 75);
    clawLabel = lv_label_create(homeScreen);   // claw temperature (V5 motors weaken from 55 C)
    lv_label_set_text(clawLabel, "Claw: -");
    lv_obj_set_pos(clawLabel, 10, 185);

}

// ------------------------
// Build Auton Selector Screen
// ------------------------
void buildFieldScreen() {
    lv_obj_set_style_bg_color(fieldScreen, lv_color_hex(0x000000), LV_PART_MAIN);

    int btnW = 180;
    int btnH = 45;

    // Skills
    skillsBtn = lv_button_create(fieldScreen);
    lv_obj_set_size(skillsBtn, btnW, btnH);
    lv_obj_set_pos(skillsBtn, 20, 20);
    lv_obj_add_style(skillsBtn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* skLabel = lv_label_create(skillsBtn);
    lv_label_set_text(skLabel, "Skills");
    lv_obj_center(skLabel);
    lv_obj_add_event_cb(skillsBtn, [](lv_event_t* e){
        selectedAuton = AUTON_SKILLS;
    }, LV_EVENT_CLICKED, NULL);

    // Auton 1 // change name to whatever
    auton1Btn = lv_button_create(fieldScreen);
    lv_obj_set_size(auton1Btn, btnW, btnH);
    lv_obj_set_pos(auton1Btn, 250, 20);
    lv_obj_add_style(auton1Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* p7Label = lv_label_create(auton1Btn);
    lv_label_set_text(p7Label, "a1");
    lv_obj_center(p7Label);
    lv_obj_add_event_cb(auton1Btn, [](lv_event_t* e){
        selectedAuton = AUTON_auton1;
    }, LV_EVENT_CLICKED, NULL);

    // Auton 2
    auton2Btn = lv_button_create(fieldScreen);
    lv_obj_set_size(auton2Btn, btnW, btnH);
    lv_obj_set_pos(auton2Btn, 250, 80);
    lv_obj_add_style(auton2Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* m3Label = lv_label_create(auton2Btn);
    lv_label_set_text(m3Label, "a2");
    lv_obj_center(m3Label);
    lv_obj_add_event_cb(auton2Btn, [](lv_event_t* e){
        selectedAuton = AUTON_auton2;
    }, LV_EVENT_CLICKED, NULL);

    // Auton 3
    auton3Btn = lv_button_create(fieldScreen);
    lv_obj_set_size(auton3Btn, btnW, btnH);
    lv_obj_set_pos(auton3Btn, 20, 80);
    lv_obj_add_style(auton3Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* awpLabel = lv_label_create(auton3Btn);
    lv_label_set_text(awpLabel, "a3");
    lv_obj_center(awpLabel);
    lv_obj_add_event_cb(auton3Btn, [](lv_event_t* e){
        selectedAuton = AUTON_auton3;
    }, LV_EVENT_CLICKED, NULL);

    // Auton 4
    auton4Btn = lv_button_create(fieldScreen);
    lv_obj_set_size(auton4Btn, btnW, btnH);
    lv_obj_set_pos(auton4Btn, 20, 140);
    lv_obj_add_style(auton4Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* a4Label = lv_label_create(auton4Btn);
    lv_label_set_text(a4Label, "a4");
    lv_obj_center(a4Label);
    lv_obj_add_event_cb(auton4Btn, [](lv_event_t* e){
        selectedAuton = AUTON_auton4;
    }, LV_EVENT_CLICKED, NULL);

    // Test auton
    testBtn = lv_button_create(fieldScreen);
    lv_obj_set_size(testBtn, btnW, btnH);
    lv_obj_set_pos(testBtn, 250, 140);
    lv_obj_add_style(testBtn, &normalStyle, LV_PART_MAIN);
    lv_obj_t* testLabel = lv_label_create(testBtn);
    lv_label_set_text(testLabel, "Test");
    lv_obj_center(testLabel);
    lv_obj_add_event_cb(testBtn, [](lv_event_t* e){
        selectedAuton = AUTON_test;
    }, LV_EVENT_CLICKED, NULL);

    // Back button
    lv_obj_t* backBtn = lv_button_create(fieldScreen);
    lv_obj_set_size(backBtn, 120, 40);
    lv_obj_set_pos(backBtn, 150, 190);

    lv_obj_t* backLabel = lv_label_create(backBtn);
    lv_label_set_text(backLabel, "Back");
    lv_obj_center(backLabel);

    lv_obj_add_event_cb(backBtn, [](lv_event_t* e){
        lv_screen_load(homeScreen);
    }, LV_EVENT_CLICKED, NULL);
}

// ------------------------
// Highlight Logic
// ------------------------
void updateAutonHighlight() {
    lv_obj_add_style(skillsBtn, &normalStyle, LV_PART_MAIN);
    lv_obj_add_style(auton1Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_add_style(auton2Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_add_style(auton3Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_add_style(auton4Btn, &normalStyle, LV_PART_MAIN);
    lv_obj_add_style(testBtn, &normalStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_SKILLS)
        lv_obj_add_style(skillsBtn, &selectedStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_auton1)
        lv_obj_add_style(auton1Btn, &selectedStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_auton2)
        lv_obj_add_style(auton2Btn, &selectedStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_auton3)
        lv_obj_add_style(auton3Btn, &selectedStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_auton4)
        lv_obj_add_style(auton4Btn, &selectedStyle, LV_PART_MAIN);

    if (selectedAuton == AUTON_test)
        lv_obj_add_style(testBtn, &selectedStyle, LV_PART_MAIN);
}

// ------------------------
// Init UI
// ------------------------
void uiInit() {
    homeScreen = lv_obj_create(NULL);
    fieldScreen = lv_obj_create(NULL);

    initAutonStyles();
    buildHomeScreen();
    buildFieldScreen();

    lv_screen_load(homeScreen);

    pros::Task uiTask([] {
        while (true) {
            uiUpdate();
            pros::delay(50);
        }
    });
}

// ------------------------
// Update Loop
// ------------------------
void uiUpdate() {
    if (lv_screen_active() == fieldScreen) {
        updateAutonHighlight();
    }
    // Get pose from your odometry system
    double x = chassis.getPose().x;
    double y = chassis.getPose().y;
    double h = chassis.getPose().theta;

    // Format text
    char buf[96];
    snprintf(buf, sizeof(buf), "X: %.1f  Y: %.1f  H: %.1f", x, y, h);

    // Update label
    lv_label_set_text(coordLabel, buf);
    {
        const double h = getCascadeHeight();   // read the sensors live
        if (CASCADE_INCHES_PER_DEG == 0) {
            snprintf(buf, sizeof(buf), "Cascade: %.1f in  (distance only)", h);
        } else {
            snprintf(buf, sizeof(buf), "Cascade: %.1f in  (dist %.1f)%s", h, cascadeDistHeight,
                     cascadeSensorsAgree ? "" : "  DISAGREE");
        }
    }
    lv_label_set_text(cascadeLabel, buf);
    snprintf(buf, sizeof(buf), "Lift: %s  raw: %ld mm  bad: %d",
             liftStopReason, static_cast<long>(cascadeRawMm), cascadeBadReads);
    lv_label_set_text(liftDebugLabel, buf);
    char history[(LIFT_HISTORY_SIZE > RESET_LOG_SIZE ? LIFT_HISTORY_SIZE : RESET_LOG_SIZE) * 52];
    history[0] = '\0';
    if (SCREEN_SHOW_RESETS) {
        for (int i = 0; i < RESET_LOG_SIZE; ++i) {
            if (resetLog[i][0] == '\0') break;
            std::strcat(history, resetLog[i]);
            std::strcat(history, "\n");
        }
    } else {
        for (int i = 0; i < LIFT_HISTORY_SIZE; ++i) {
            if (liftHistory[i][0] == '\0') break;
            std::strcat(history, liftHistory[i]);
            std::strcat(history, "\n");
        }
    }
    lv_label_set_text(liftHistoryLabel, history);
    const double clawTemp = claw_motor.get_temperature();
    snprintf(buf, sizeof(buf), "Claw: %.0f C  %s%s", clawTemp == PROS_ERR_F ? 0.0 : clawTemp, clawStatus,
             clawTemp != PROS_ERR_F && clawTemp >= 55 ? "  HOT" : "");
    lv_label_set_text(clawLabel, buf);
    pros::delay(50);

}

// ========================================================================
// Controller screen
// ------------------------------------------------------------------------
// The V5 controller only accepts one screen update about every 50 ms, so
// ONE task does all the printing and updates one line at a time.
//
// While the robot is DISABLED (on the field / competition switch, before
// the match):
//   Line 1: Auto:< a1 >   <- LEFT / RIGHT arrows change the auton
//   Line 2: Team: Blue    <- A switches Blue / Red
//   Line 3: Sees: Red     <- what the color sensor sees
// During driver control:
//   Line 1: X and Y position
//   Line 2: Team  (RIGHT arrow still switches it, in driver.cpp)
//   Line 3: What the color sensor sees
// ========================================================================

// Order the LEFT / RIGHT arrows step through
static const AutonMode autonOrder[] = {
    AUTON_NONE, AUTON_SKILLS, AUTON_test, AUTON_auton1, AUTON_auton2, AUTON_auton3, AUTON_auton4
};
static const int autonCount = sizeof(autonOrder) / sizeof(autonOrder[0]);

const char* autonName(AutonMode mode) {
    switch (mode) {
        case AUTON_SKILLS: return "Skills";
        case AUTON_test:   return "Test";
        case AUTON_auton1: return "a1";
        case AUTON_auton2: return "a2";
        case AUTON_auton3: return "a3";
        case AUTON_auton4: return "a4";
        default:           return "None";
    }
}

static void stepAuton(int direction) {
    int index = 0;
    for (int i = 0; i < autonCount; i++) {
        if (autonOrder[i] == selectedAuton) index = i;
    }
    index = (index + direction + autonCount) % autonCount;
    selectedAuton = autonOrder[index];
}

const char* seenColorName() {
    const std::int32_t proximity = colorSensor.get_proximity();
    const double hue = colorSensor.get_hue();
    const double saturation = colorSensor.get_saturation();

    if (proximity < 0 || hue < 0 || saturation < 0) return "Error";
    if (proximity < 80 || saturation < 0.1) return "None";
    if (hue >= 170 && hue <= 260) return "Blue";
    if (hue <= 30 || hue >= 330) return "Red";
    if (hue >= 40 && hue <= 80) return "Yellow";
    return "Other";
}

void controllerUiStart() {
    pros::Task controllerTask([] {
        char wanted[3][20];
        char shown[3][20] = {"", "", ""};
        int nextLine = 0;

        controller.clear();
        pros::delay(60);

        while (true) {
            const bool selecting = pros::competition::is_disabled();

            // Selector buttons only work while disabled, so they never
            // clash with the driver-control buttons.
            if (selecting) {
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_LEFT))  stepAuton(-1);
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_RIGHT)) stepAuton(+1);
                if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A))     isBlueTeam = !isBlueTeam;
            }

            // Line 1
            if (selecting) {
                snprintf(wanted[0], sizeof(wanted[0]), "Auto:< %s >", autonName(selectedAuton));
            } else if (pros::competition::is_autonomous()) {
                snprintf(wanted[0], sizeof(wanted[0]), "Auto: %s", autonName(selectedAuton));
            } else {
                lemlib::Pose pose = chassis.getPose();
                snprintf(wanted[0], sizeof(wanted[0]), "X:%.1f Y:%.1f", pose.x, pose.y);
            }
            // Line 2
            snprintf(wanted[1], sizeof(wanted[1]), "Team: %s", isBlueTeam ? "Blue" : "Red");
            // Line 3
            snprintf(wanted[2], sizeof(wanted[2]), "Sees: %s", seenColorName());

            // Print ONE changed line, taking turns so every line gets updated
            for (int i = 0; i < 3; i++) {
                const int line = (nextLine + i) % 3;
                if (strcmp(wanted[line], shown[line]) != 0) {
                    controller.print(line, 0, "%-15s", wanted[line]); // pad to wipe old text
                    strcpy(shown[line], wanted[line]);
                    nextLine = line + 1;
                    break;
                }
            }

            pros::delay(50);
        }
    });
}

// ========================================================================
// Calibrating screen: "MBOTPE" logo, the O is a cartoon face with one glowing red eye.
// It's built on LVGL's top layer as two "doors" (left and right half of the screen). Each
// door holds a copy of the logo shifted so together they show the whole thing; each door only
// shows the part inside it. uiOpenDoors() slides them apart, splitting the logo (and the face)
// down the middle and revealing the home screen behind.
//
// To use your own picture for the O: convert it to a C array with the LVGL image converter
// (LVGL v9, 46x46 px), add the .c file to src/, then in makeFace() replace the drawn face with:
//     LV_IMAGE_DECLARE(my_face);
//     lv_obj_t* img = lv_image_create(row);
//     lv_image_set_src(img, &my_face);
// ========================================================================
static lv_obj_t* leftDoor = nullptr;
static lv_obj_t* rightDoor = nullptr;
static lv_obj_t* calStatus = nullptr;   // "Calibrating..." + spinner (removed before the doors open)
static const int SCREEN_W = 480;
static const int SCREEN_H = 240;
static const int FACE_SIZE = 46;

static void glowCb(void* eye, int32_t v) {
    lv_obj_set_style_shadow_spread(static_cast<lv_obj_t*>(eye), v, 0);
    lv_obj_set_style_shadow_opa(static_cast<lv_obj_t*>(eye), static_cast<lv_opa_t>(120 + v * 20), 0);
}

static lv_obj_t* plainBox(lv_obj_t* parent, int w, int h, uint32_t color, bool round) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    if (round) lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

// The "O": a cartoon face, left eye normal, right eye glowing red.
static lv_obj_t* makeFace(lv_obj_t* row) {
    lv_obj_t* face = plainBox(row, FACE_SIZE, FACE_SIZE, 0x8D5524, true);    // skin
    lv_obj_t* hair = plainBox(face, FACE_SIZE, 12, 0x111111, false);         // short hair
    lv_obj_align(hair, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_t* leftEye = plainBox(face, 8, 8, 0xFFFFFF, true);
    lv_obj_align(leftEye, LV_ALIGN_CENTER, -9, -2);
    lv_obj_t* pupil = plainBox(leftEye, 4, 4, 0x000000, true);
    lv_obj_center(pupil);
    lv_obj_t* redEye = plainBox(face, 9, 9, 0xFF1A1A, true);
    lv_obj_align(redEye, LV_ALIGN_CENTER, 9, -2);
    lv_obj_set_style_shadow_color(redEye, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_shadow_width(redEye, 14, 0);
    lv_obj_t* mouth = plainBox(face, 14, 3, 0x3B1E0E, false);
    lv_obj_align(mouth, LV_ALIGN_CENTER, 0, 11);

    // pulsing red glow
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, redEye);
    lv_anim_set_exec_cb(&a, glowCb);
    lv_anim_set_values(&a, 0, 6);
    lv_anim_set_duration(&a, 600);
    lv_anim_set_playback_duration(&a, 600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
    return face;
}

static lv_obj_t* logoLetters(lv_obj_t* row, const char* text) {
    lv_obj_t* l = lv_label_create(row);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
    return l;
}

// One door: a half-screen panel with the full logo shifted so its half lines up.
static lv_obj_t* makeDoor(int x, bool leftSide) {
    lv_obj_t* door = plainBox(lv_layer_top(), SCREEN_W / 2, SCREEN_H, 0x0B0B12, false);
    lv_obj_set_pos(door, x, 0);

    lv_obj_t* row = lv_obj_create(door);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 2, 0);
    logoLetters(row, "MB");
    lv_obj_t* face = makeFace(row);
    logoLetters(row, "TPE");
    // put the FACE exactly on the seam (screen center), so the doors split it down the middle
    lv_obj_update_layout(row);
    const int32_t faceCenter = lv_obj_get_x(face) + FACE_SIZE / 2;
    const int32_t seamX = leftSide ? SCREEN_W / 2 : 0;          // seam, in this door's coordinates
    lv_obj_set_pos(row, seamX - faceCenter, (SCREEN_H - lv_obj_get_height(row)) / 2 - 25);

    // red seam where the doors meet
    lv_obj_t* seam = plainBox(door, 2, SCREEN_H, 0xFF1A1A, false);
    lv_obj_align(seam, leftSide ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, 0, 0);
    return door;
}

void uiShowCalibration() {
    leftDoor = makeDoor(0, true);
    rightDoor = makeDoor(SCREEN_W / 2, false);

    calStatus = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(calStatus);
    lv_obj_set_size(calStatus, SCREEN_W, 60);
    lv_obj_align(calStatus, LV_ALIGN_BOTTOM_MID, 0, -15);
    lv_obj_t* text = lv_label_create(calStatus);
    lv_label_set_text(text, "Calibrating... don't touch the robot");
    lv_obj_set_style_text_color(text, lv_color_hex(0xBBBBBB), 0);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_16, 0);
    lv_obj_align(text, LV_ALIGN_CENTER, 18, 0);
    lv_obj_t* spin = lv_spinner_create(calStatus);
    lv_spinner_set_anim_params(spin, 1000, 200);
    lv_obj_set_size(spin, 28, 28);
    lv_obj_set_style_arc_width(spin, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_width(spin, 4, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spin, lv_color_hex(0xFF1A1A), LV_PART_INDICATOR);
    lv_obj_align_to(spin, text, LV_ALIGN_OUT_LEFT_MID, -10, 0);
}

static void slideX(void* obj, int32_t x) {
    lv_obj_set_x(static_cast<lv_obj_t*>(obj), x);
}

static void deleteWhenDone(lv_anim_t* a) {
    lv_obj_delete(static_cast<lv_obj_t*>(a->var));
}

static void slideDoor(lv_obj_t* door, int32_t from, int32_t to) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, door);
    lv_anim_set_exec_cb(&a, slideX);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, 700);
    lv_anim_set_delay(&a, 150);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, deleteWhenDone);
    lv_anim_start(&a);
}

void uiOpenDoors() {
    if (calStatus) { lv_obj_delete(calStatus); calStatus = nullptr; }
    if (leftDoor)  slideDoor(leftDoor, 0, -SCREEN_W / 2);
    if (rightDoor) slideDoor(rightDoor, SCREEN_W / 2, SCREEN_W);
    leftDoor = rightDoor = nullptr;
}
