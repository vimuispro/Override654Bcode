#include "pros/apix.h"
#include "liblvgl/lvgl.h"
#include "ui.h"
#include "config.h"
#include <cstring>
#include <cstdio>
#include <atomic>
#include <cmath>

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
static void buildUi() {
    homeScreen = lv_obj_create(NULL);
    fieldScreen = lv_obj_create(NULL);

    initAutonStyles();
    buildHomeScreen();
    buildFieldScreen();

    lv_screen_load(homeScreen);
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
// Calibrating screen: big "MBOTPE" logo, the O is a face (src/mbotpe_face.c) with one
// glowing red eye.
//
// The screen is two "doors" on LVGL's top layer, split by a stepped white seam:
//
//        top    |          (seam at X_TOP)
//           ____|
//    middle|               (seam at X_MID - the face sits on it)
//          |___
//    bottom    |           (seam at X_BOT)
//
// Each door is made of 3 panels (one per band). Every panel holds its own copy of the logo
// placed in screen coordinates, so each panel only shows its piece. uiOpenDoors() shakes the
// doors a little, then slides them apart, splitting the logo and the face, and reveals the
// home screen behind.
// ========================================================================
LV_IMAGE_DECLARE(mbotpe_face);

static const int SCREEN_W = 480;
static const int SCREEN_H = 240;
// seam shape (screen pixels)
static const int Y1 = 62, Y2 = 164;                   // band edges
static const int X_TOP = 262, X_MID = 222, X_BOT = 248;
// logo
static const int FACE = 84;                           // must match mbotpe_face.c
static const int FACE_X = X_MID, FACE_Y = 112;        // face center: on the middle seam
static const int LETTER_SCALE = 346;                  // 256 = normal size, 346 = 1.35x
static const uint32_t BG = 0x0B0B12;

static lv_obj_t* leftDoor = nullptr;
static lv_obj_t* rightDoor = nullptr;
static lv_obj_t* calStatus = nullptr;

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

static void glowCb(void* eye, int32_t v) {
    lv_obj_set_style_shadow_spread(static_cast<lv_obj_t*>(eye), v, 0);
    lv_obj_set_style_shadow_opa(static_cast<lv_obj_t*>(eye), static_cast<lv_opa_t>(120 + v * 20), 0);
}

// A big scaled letter group; (cx, cy) = where its visual center should be, in panel coords.
static void bigText(lv_obj_t* panel, const char* text, int edgeX, bool rightEdge, int cy) {
    lv_obj_t* l = lv_label_create(panel);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_transform_scale(l, LETTER_SCALE, 0);
    lv_obj_set_style_transform_pivot_x(l, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(l, lv_pct(50), 0);
    lv_obj_update_layout(l);
    const int w = lv_obj_get_width(l);
    const int h = lv_obj_get_height(l);
    const int visualW = w * LETTER_SCALE / 256;
    const int cx = rightEdge ? edgeX - visualW / 2 : edgeX + visualW / 2;   // visual center x
    lv_obj_set_pos(l, cx - w / 2, cy - h / 2);   // scaling is around the center, so center = center
}

// The whole logo, drawn into one panel whose top-left is at (px, py) on the screen.
static void addLogo(lv_obj_t* panel, int px, int py) {
    const int fx = FACE_X - px, fy = FACE_Y - py;          // face center in panel coords
    bigText(panel, "MB", fx - FACE / 2 - 6, true, fy);
    bigText(panel, "TPE", fx + FACE / 2 + 6, false, fy);

    lv_obj_t* face = lv_image_create(panel);
    lv_image_set_src(face, &mbotpe_face);
    lv_obj_set_pos(face, fx - FACE / 2, fy - FACE / 2);

    // red cyborg eye (the face's left eye = right side of the picture):
    // metal ring, glowing red lens, bright center
    lv_obj_t* ring = plainBox(face, 15, 15, 0x9AA0A8, true);
    lv_obj_set_style_border_color(ring, lv_color_hex(0x3A3D42), 0);
    lv_obj_set_style_border_width(ring, 1, 0);
    lv_obj_align(ring, LV_ALIGN_CENTER, 17, -5);
    lv_obj_t* eye = plainBox(ring, 9, 9, 0xFF1A1A, true);
    lv_obj_center(eye);
    lv_obj_set_style_shadow_color(eye, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_shadow_width(eye, 16, 0);
    lv_obj_t* core = plainBox(eye, 3, 3, 0xFFD0D0, true);
    lv_obj_center(core);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, eye);
    lv_anim_set_exec_cb(&a, glowCb);
    lv_anim_set_values(&a, 0, 6);
    lv_anim_set_duration(&a, 600);
    lv_anim_set_playback_duration(&a, 600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}

// One panel of a door: a rectangle of the background with its piece of the logo.
static void addPanel(lv_obj_t* door, int x, int y, int w, int h) {
    lv_obj_t* panel = plainBox(door, w, h, BG, false);
    lv_obj_set_pos(panel, x, y);
    addLogo(panel, x, y);
}

static const lv_point_precise_t SEAM_POINTS[] = {
    {X_TOP, 0}, {X_TOP, Y1}, {X_MID, Y1}, {X_MID, Y2}, {X_BOT, Y2}, {X_BOT, SCREEN_H},
};

static lv_obj_t* makeDoor(bool leftSide) {
    lv_obj_t* door = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(door);
    lv_obj_set_size(door, SCREEN_W, SCREEN_H);
    lv_obj_remove_flag(door, LV_OBJ_FLAG_SCROLLABLE);
    if (leftSide) {
        addPanel(door, 0, 0, X_TOP, Y1);
        addPanel(door, 0, Y1, X_MID, Y2 - Y1);
        addPanel(door, 0, Y2, X_BOT, SCREEN_H - Y2);
    } else {
        addPanel(door, X_TOP, 0, SCREEN_W - X_TOP, Y1);
        addPanel(door, X_MID, Y1, SCREEN_W - X_MID, Y2 - Y1);
        addPanel(door, X_BOT, Y2, SCREEN_W - X_BOT, SCREEN_H - Y2);
    }
    // white seam along this door's edge
    lv_obj_t* seam = lv_line_create(door);
    lv_line_set_points(seam, SEAM_POINTS, sizeof(SEAM_POINTS) / sizeof(SEAM_POINTS[0]));
    lv_obj_set_style_line_color(seam, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_line_width(seam, 3, 0);
    return door;
}

static void buildCalibration() {
    leftDoor = makeDoor(true);
    rightDoor = makeDoor(false);

    // status in a dark pill, so the seam doesn't run through the text
    calStatus = plainBox(lv_layer_top(), 370, 36, 0x1E1E2A, false);
    lv_obj_set_style_radius(calStatus, 18, 0);
    lv_obj_set_style_border_color(calStatus, lv_color_hex(0x44445A), 0);
    lv_obj_set_style_border_width(calStatus, 1, 0);
    lv_obj_align(calStatus, LV_ALIGN_BOTTOM_MID, 0, -14);
    lv_obj_t* text = lv_label_create(calStatus);
    lv_label_set_text(text, "Calibrating... don't touch the robot");
    lv_obj_set_style_text_color(text, lv_color_hex(0xDDDDDD), 0);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_16, 0);
    lv_obj_align(text, LV_ALIGN_CENTER, 14, 0);
    lv_obj_t* spin = lv_spinner_create(calStatus);
    lv_spinner_set_anim_params(spin, 1000, 200);
    lv_obj_set_size(spin, 22, 22);
    lv_obj_set_style_arc_width(spin, 3, LV_PART_MAIN);
    lv_obj_set_style_arc_width(spin, 3, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(spin, lv_color_hex(0xFF1A1A), LV_PART_INDICATOR);
    lv_obj_align_to(spin, text, LV_ALIGN_OUT_LEFT_MID, -8, 0);
}

// ---- opening: shake, then slide apart ----
static lv_obj_t* openingLeft = nullptr;
static lv_obj_t* openingRight = nullptr;

static void slideX(void* obj, int32_t x) {
    lv_obj_set_x(static_cast<lv_obj_t*>(obj), x);
}

static void deleteWhenDone(lv_anim_t* a) {
    lv_obj_delete(static_cast<lv_obj_t*>(a->var));
}

static void slideDoor(lv_obj_t* door, int32_t to) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, door);
    lv_anim_set_exec_cb(&a, slideX);
    lv_anim_set_values(&a, 0, to);
    lv_anim_set_duration(&a, 900);
    // speeds up, then slows down toward the end (heavy doors)
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_completed_cb(&a, deleteWhenDone);
    lv_anim_start(&a);
}

// v goes 0 -> 1000: each door rattles on its own (different speed, direction and a little
// up/down), a few pixels, fading out
static void shakeCb(void*, int32_t v) {
    const double t = v / 1000.0;
    const double fade = 1.0 - t;
    const double tau = 2 * 3.14159;
    if (openingLeft) {
        lv_obj_set_x(openingLeft, static_cast<int32_t>(4.0 * fade * std::sin(t * tau * 5)));
        lv_obj_set_y(openingLeft, static_cast<int32_t>(1.5 * fade * std::sin(t * tau * 9 + 1.0)));
    }
    if (openingRight) {
        lv_obj_set_x(openingRight, static_cast<int32_t>(-4.0 * fade * std::sin(t * tau * 7 + 2.0)));
        lv_obj_set_y(openingRight, static_cast<int32_t>(1.5 * fade * std::sin(t * tau * 6 + 0.5)));
    }
}

static void shakeDone(lv_anim_t*) {
    if (openingLeft) lv_obj_set_y(openingLeft, 0);
    if (openingRight) lv_obj_set_y(openingRight, 0);
    if (openingLeft) slideDoor(openingLeft, -SCREEN_W);
    if (openingRight) slideDoor(openingRight, SCREEN_W);
    openingLeft = openingRight = nullptr;
}

static void openDoorsNow() {
    if (calStatus) { lv_obj_delete(calStatus); calStatus = nullptr; }
    openingLeft = leftDoor;
    openingRight = rightDoor;
    leftDoor = rightDoor = nullptr;

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, openingLeft);
    lv_anim_set_exec_cb(&a, shakeCb);
    lv_anim_set_values(&a, 0, 1000);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_completed_cb(&a, shakeDone);
    lv_anim_start(&a);
}

// ========================================================================
// Thread safety
// ------------------------------------------------------------------------
// LVGL may only be used from one task at a time, and this PROS version has no LVGL lock.
// Before, initialize() built the doors / home screen and a separate task updated the labels
// while PROS's LVGL task was animating - they sometimes collided and the screen froze.
// Now ALL screen changes happen in an LVGL timer (it runs inside LVGL's own task). The
// functions below only set flags; the timer does the work.
// ========================================================================
static std::atomic<bool> wantCalibration{false};
static std::atomic<bool> wantUi{false};
static std::atomic<bool> wantOpen{false};
static bool calibrationBuilt = false;
static bool uiBuilt = false;
static bool doorsOpened = false;
static lv_timer_t* uiTimer = nullptr;

static void uiTimerCb(lv_timer_t*) {
    if (wantCalibration && !calibrationBuilt) {
        buildCalibration();
        calibrationBuilt = true;
    }
    if (wantUi && !uiBuilt) {
        buildUi();              // behind the doors (they're on the top layer)
        uiBuilt = true;
    }
    if (wantOpen && uiBuilt && !doorsOpened) {
        if (calibrationBuilt) openDoorsNow();
        doorsOpened = true;
    }
    static uint32_t lastUpdate = 0;
    if (uiBuilt && lv_tick_elaps(lastUpdate) >= 50) {
        lastUpdate = lv_tick_get();
        uiUpdate();
    }
}

static void startUiTimer() {
    if (!uiTimer) uiTimer = lv_timer_create(uiTimerCb, 20, nullptr);
}

void uiShowCalibration() { wantCalibration = true; startUiTimer(); }
void uiInit()            { wantUi = true;          startUiTimer(); }
void uiOpenDoors()       { wantOpen = true;        startUiTimer(); }
